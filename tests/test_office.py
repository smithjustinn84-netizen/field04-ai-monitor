"""FIELD-04 1.17. No personal files, network, app launches or serial devices."""
import json
import os
import subprocess
import tempfile
import time
import unittest
from datetime import datetime, timedelta, timezone
from pathlib import Path
from unittest.mock import Mock, patch

import field04_bridge as B
import field04_office as O


class Fixture(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.now = int(time.time())
        self.cfg = {"github": False}
        for m in (patch.object(B, "HOME", temp.name), patch.object(B, "installed", return_value=True),
                  patch.object(B, "load_config", return_value=self.cfg), patch.object(B, "log"),
                  patch.object(O, "checkout_repo", return_value=None)):
            m.start()
            self.addCleanup(m.stop)
        self.history = self.root / ".office.json"
        self.ai = B.AI(self.history)
        self.ai.desktop = None
        self.port = Mock(radio=False)
        self.link = B.Link(self.port, Mock(), Mock(ai=self.ai, snapshot=self.ai.snapshot))
        self.link.quiet_until = 0

    def event(self, **event):
        self.link.line(json.dumps(event).encode())

    def frame(self):
        self.link.step(0)
        return json.loads(self.port.write.call_args.args[0])

    def chat(self, n=1, a=1, **kw):
        return dict(id=f"codex:aaee1234-1234-1234-1234-{n:012d}", a=a, busy=True, end=None, m=B.WORKING,
                    at=self.now, ctx=3000, win=12000, project="Harbor", model="Neon", u="Test",
                    t=f"Task {n}", thread=f"Task {n}") | kw

    def transcript(self, folder, records):
        p = self.root / folder / "sample.jsonl"
        p.parent.mkdir(parents=True, exist_ok=True)
        stamp = datetime.now(timezone.utc).isoformat()
        p.write_text("\n".join(json.dumps({"timestamp": stamp, **v}) for v in records))


class Actions(Fixture):
    def test_exact_operations_and_no_guessing_from_text(self):
        for tool, code in (("Read", O.READ), ("Edit", O.WRITE), ("WebSearch", O.SEARCH),
                           ("apply_patch", O.WRITE), ("unknown", 0)):
            self.assertEqual(O.tool_cue(tool), code)
        for cmd, op in (("cat notes", O.READ), ("pytest -q", O.TEST), ("tests/run.sh", O.TEST),
                        ("./run.sh", 0), ("python3 -m unittest -v", O.TEST), ("npm run test", O.TEST),
                        ("echo pytest", 0), ("sleep 20", 0), ("python run.py --test", 0)):
            self.assertEqual(O.tool_cue("exec_command", json.dumps({"cmd": cmd})), op, cmd)
        self.assertEqual(O.tool_cue("exec", 'const r = await tools.exec_command({cmd:"rg needle"})'), O.READ)
        self.assertEqual(O.tool_cue("exec", "await tools.web__run({})"), O.SEARCH)
        self.assertEqual(O.tool_cue("exec", "text('tools.apply_patch')"), 0)

    def test_codex_real_record_shape_and_tool_expiration(self):
        self.transcript(".codex/sessions/1/2/3", [
            {"type": "session_meta", "payload": {"id": "x", "source": "cli", "cwd": "/a/project"}},
            {"type": "event_msg", "payload": {"type": "task_started"}},
            {"type": "response_item", "payload": {"type": "function_call", "name": "exec_command",
                                                    "arguments": '{"cmd":"pytest secret_test.py"}'}},
            {"type": "response_item", "payload": {"type": "function_call_output", "output": "secret result"}}])
        self.ai.all[1] = B.Codex().sessions()
        frame = self.frame()
        self.assertEqual(frame["tasks"][0]["op"], O.TEST)
        self.assertNotIn("secret", json.dumps(frame))
        chat = self.ai.all[1][0]
        self.assertEqual(O.current_cue(chat, chat["at"]+60), 0)
        self.assertEqual(O.current_cue(dict(chat, start=chat["at"]+1), chat["at"]+2), 0)

    def test_explicit_failure_never_rewards_an_abort(self):
        for marker, failed in (("turn_failed", True), ("task_failed", True), ("turn_aborted", False)):
            self.transcript(".codex/sessions/1/2/3", [
                {"type": "session_meta", "payload": {"id": "x", "source": "cli"}},
                {"type": "event_msg", "payload": {"type": "task_started"}},
                {"type": "event_msg", "payload": {"type": marker}}])
            self.ai.all[1] = B.Codex().sessions()
            frame = self.frame()
            self.assertEqual(frame["due"], int(failed))
            self.assertEqual(frame["wins"], [0, 0, 0])
            if failed:
                self.assertEqual(frame["tasks"][0]["op"], O.FAILED)
                self.assertEqual(frame["ai"][1]["s"], "Failed")
            else:
                self.assertNotIn("tasks", frame)

    def test_claude_tool_result_then_new_prompt(self):
        rows = [{"type": "user", "message": {"content": "input"}},
                {"type": "assistant", "message": {"content": [{"type": "tool_use", "name": "Read"}],
                                                   "stop_reason": "tool_use", "model": "sonnet"}},
                {"type": "user", "message": {"content": [{"type": "tool_result", "content": "private"}]}}]
        self.transcript(".claude/projects/p", rows)
        self.ai.all[0] = B.Claude().sessions()
        self.assertEqual(self.frame()["tasks"][0]["op"], O.READ)
        self.transcript(".claude/projects/p", [*rows, {"type": "user", "message": {"content": "another"}}])
        self.ai.all[0] = B.Claude().sessions()
        self.assertEqual(self.frame()["tasks"][0]["op"], 0)
        self.transcript(".claude/projects/p", [*rows, {"type": "assistant", "isApiErrorMessage": True, "message": {}}])
        self.ai.all[0] = B.Claude().sessions()
        self.assertEqual(self.frame()["tasks"][0]["op"], O.FAILED)

    def test_gemini_only_reports_confirmed_failures(self):
        agent = B.Gemini()
        for state in ("KILLED", "FAILED", "ERROR", "CANCELLED", "STOPPED"):
            with patch.object(agent, "summaries", return_value=[("id", "example", 2, self.now, state, 0)]), \
                    patch.object(agent, "context", return_value=(-1, 0, "Gemini")):
                chat, = agent.sessions()
                self.assertEqual(chat["failed"], state in ("FAILED", "ERROR"))

    def test_guest_cues_follow_the_correct_seat(self):
        self.ai.all = [[], [self.chat(1, cue=(O.READ, self.now)),
                            self.chat(2, model="Astra", at=self.now-1, cue=(O.WRITE, self.now))], []]
        frame = self.frame()
        self.assertEqual({r["i"]: r["op"] for r in frame["tasks"]},
                         {r["i"]: O.READ if r["n"] == "Neon" else O.WRITE for r in frame["seats"]})


class Desk(Fixture):
    def test_upgrade_honors_existing_wins_and_names_remain_local(self):
        chat = self.chat()
        old = {"totals": [0, 5, 0], "entries": [{"at": self.now, "a": 1, "id": 5, "new": True,
                                                   "chat": B.fingerprint(1, chat["id"])}]}
        self.history.write_text(json.dumps(old))
        ai = B.AI(self.history)
        ai.desktop = None
        ai.all[1] = [chat]
        data = ai.snapshot()
        self.assertEqual(data["wins"], old["totals"])
        self.assertEqual(data["unread"], 1)
        today, _ = data["paper"]
        self.assertEqual((today["wins"], today["aw"], today["top"]), ([0, 1, 0], [0, 2, 0], [["Harbor", 1]]))
        ai.alerts.history.save()
        raw = self.history.read_text()
        self.assertFalse(any(t in raw for t in (chat["id"], "Harbor", chat["t"], "pytest")))
        self.assertEqual(B.WorkHistory(self.history).news.days, ai.alerts.history.news.days)
        if os.name != "nt":
            self.assertEqual(self.history.stat().st_mode & 0o777, 0o600)

    def test_daily_rollover_survives_inbox_eviction_and_restart(self):
        chat = self.chat()
        noon = datetime.now().replace(hour=12, minute=0)
        yesterday = (noon-timedelta(days=1)).timestamp()
        hist = self.ai.alerts.history
        hist.finish(chat, yesterday)
        for _ in range(85):
            hist.finish(chat, self.now)
        news = B.WorkHistory(self.history).news
        papers = news.paper([[], [chat], []], self.now, B.clean)
        self.assertEqual(len(hist.entries), 64)
        self.assertEqual(papers[0]["wins"], [0, 85, 0])
        self.assertEqual(papers[0]["top"], [["Harbor", 85]])
        self.assertEqual(papers[1]["aw"], [0, 1, 0])
        self.assertEqual(papers[0]["aw"], [0, 14, 0])
        news.trim((noon+timedelta(days=2)).timestamp())
        self.assertEqual(news.days, {})

    def test_personal_styles_bounded_persistent_and_prank_deduplication(self):
        self.event(cmd="style", a=1, style=6)
        self.event(cmd="style", a=1, style=True)
        self.event(cmd="style", a=-1, style=1)
        self.assertFalse(self.history.exists())
        self.ai.alerts.history.finish(self.chat(), self.now)
        self.event(cmd="style", a=1, style=2)
        for n in (1, 1, 2, -1, True):
            self.event(evt="prank", n=n)
        self.assertEqual(self.frame()["paper"][0]["jokes"], 2)
        restored = B.WorkHistory(self.history)
        self.assertEqual(restored.news.styles, [0, 2, 0])
        self.assertEqual(restored.totals, [0, 1, 0])

    def test_weather_is_local_and_predictable(self):
        for month, season in ((12, 0), (2, 0), (3, 1), (7, 2), (11, 3)):
            self.assertEqual(O.scenery(datetime(2026, month, 1).timestamp(), {"weather": "snow"}), (season, 2))

    def test_attention_includes_hidden_rows_without_fabricating_a_question(self):
        self.ai.all[1] = [self.chat(n) for n in range(10)]
        quiet = self.chat(88, at=self.now-401)
        self.ai.all[1].append(quiet)
        self.ai.all[0] = [self.chat(777, a=0, m=B.WAITING, busy=False, end="ask")]
        self.ai.all[2] = [self.chat(444, a=2, m=B.IDLE, busy=False, failed=True)]
        self.ai.src[1].limits = {"h5": (95, self.now+600)}
        self.event(cmd="attention", p=0, id=10)
        frame = self.frame()
        self.assertEqual(len(frame["ses"]), 7)
        self.assertNotIn("Task 88", str(frame["ses"]))
        self.assertEqual(frame["due"], 4)
        self.assertEqual(frame["view"]["a"], B.ATTENTION)
        rows = frame["view"]["rows"]
        self.assertEqual([r["reason"] for r in rows], [1, 2, 4, 5])
        self.assertEqual(self.link.targets[rows[2]["key"]][1]["id"], quiet["id"])
        self.ai.all[1].pop()
        self.frame()
        with patch.object(B, "open_chat") as launch:
            self.event(cmd="go", key=rows[2]["key"])
            launch.assert_not_called()

    def test_attention_paging_and_expiry(self):
        self.ai.all[1] = [self.chat(i, at=self.now-310-i) for i in range(12)]
        for value in (True, -1, "a", 10**15):
            self.event(cmd="attention", p=value, id=1)
            self.assertIsNone(self.link.thread_request)
        self.event(cmd="attention", p=2, id=25)
        self.assertEqual(self.frame()["view"]["p"], 2)
        self.link.thread_expiry = 0
        self.assertNotIn("view", self.frame())

    def test_review_fits_the_transport_with_escaped_labels(self):
        text = '"\\' * 80
        self.ai.all = [[self.chat(n=10*a+i, a=a, at=self.now-301-i, thread=text, project=text,
                                  t=text, u=text, model=text) for i in range(7)] for a in range(3)]
        data = self.ai.snapshot((B.ATTENTION, 0, 0, 32))
        data.update(mac={"top": [[text[:27], 100]] * 4}, ctl={"mt": text[:63], "ma": text[:47]})
        self.assertNotIn("paper", data)
        self.link.send(data)
        payload = self.port.write.call_args.args[0]
        self.assertLessEqual(len(payload), 8191)
        frame = json.loads(payload)
        self.assertEqual(len(frame["view"]["rows"]), 4)
        self.assertEqual(frame["view"]["active"], 21)
        self.assertTrue(all(row["key"] for row in frame["view"]["rows"]))


class Builds(Fixture):
    def setUp(self):
        super().setUp()
        self.cfg["github"] = {"repo": "studio/demo", "branch": "main"}
        self.target = "studio/demo", "main"
        self.run_data = {"id": 12345678900, "name": "Board tests", "run_number": 24, "head_branch": "main",
                         "head_sha": "abcd567890abcdef", "status": "in_progress"}
        self.jobs = {"jobs": [{"name": "build", "status": "completed", "conclusion": "success", "id": 23},
                              {"name": "deploy", "status": "in_progress", "id": 24}], "total_count": 2}
        self.read = Mock(side_effect=lambda url: self.jobs if "/jobs?" in url else {"workflow_runs": [self.run_data]})

    def test_passing_running_failed_and_cancelled(self):
        status, url = O.build_status(self.target, B.clean, self.read)
        self.assertEqual((status["s"], status["job"], status["done"], status["total"]), (O.RUNNING, "deploy", 1, 2))
        self.assertEqual(url, "https://github.com/studio/demo/actions/runs/12345678900")
        for conclusion, state in (("success", O.PASSED), ("failure", O.BROKEN), ("cancelled", O.STOPPED)):
            self.jobs["jobs"][1].update(status="completed", conclusion=conclusion)
            self.run_data.update(status="completed", conclusion=conclusion)
            status, actual = O.build_status(self.target, B.clean, self.read)
            self.assertEqual(status["s"], state)
            self.assertEqual(actual, url+"/job/24" if state == O.BROKEN else url)

    def test_no_network_for_unconfigured_and_invalid_targets(self):
        for value in (False, None, "../../demo", "not a repo", "my/repo?branch=main",
                      {"repo": "my/demo", "branch": "../bad"}):
            self.assertIsNone(O.monitor_target(value))
            with patch.object(O, "build_status") as read:
                self.ai.builds.refresh({"github": value})
                read.assert_not_called()

    def test_only_last_displayed_github_link_can_be_opened(self):
        data, url = O.build_status(self.target, B.clean, self.read)
        data["s"] = O.BROKEN
        with patch.object(O, "build_status", return_value=(data.copy(), url)):
            self.ai.builds.refresh(self.cfg)
        self.event(cmd="attention", p=0, id=1234)
        frame = self.frame()
        key = frame["gh"]["key"]
        self.assertNotIn("https:", json.dumps(frame))
        self.assertEqual(frame["view"]["rows"][0]["key"], key)
        with patch.object(O, "launch_run") as open_url:
            self.event(cmd="build", key=key, url="https://example.org")
            open_url.assert_called_once_with(url)
            open_url.reset_mock()
            with patch.object(O, "build_status", return_value=(data.copy(), url+"1")):
                self.ai.builds.refresh(self.cfg)
            self.event(cmd="build", key=key)
            self.event(cmd="build", key=True)
            self.event(cmd="build", key="123")
            open_url.assert_not_called()
            key = self.frame()["gh"]["key"]
            self.cfg["github"] = False
            self.event(cmd="build", key=key)
            open_url.assert_not_called()

    def test_offline_expired_and_empty_states_are_honest(self):
        self.run_data.update(status="completed", conclusion="success")
        row, url = O.build_status(self.target, B.clean, self.read)
        with patch.object(O, "build_status", return_value=(row, url)):
            self.ai.builds.refresh(self.cfg)
        self.assertEqual(self.frame()["gh"]["s"], O.PASSED)
        self.ai.builds.last -= 110
        self.assertEqual(self.frame()["gh"], {"s": O.OFFLINE})
        with patch.object(O, "build_status", side_effect=subprocess.TimeoutExpired("gh", 9)):
            self.ai.builds.refresh(self.cfg)
        self.assertNotIn("key", self.frame()["gh"])
        empty, url = O.build_status(self.target, B.clean, lambda path: {"workflow_runs": []})
        self.assertEqual(empty["s"], O.EMPTY)
        self.assertIsNone(url)

    def test_only_get_requests_go_to_github(self):
        with patch.object(O.shutil, "which", return_value="/path/gh"), patch.object(O.subprocess, "run") as cmd:
            cmd.return_value.stdout = b"{}"
            O.gh_read("repos/studio/demo/actions/runs")
            self.assertEqual(cmd.call_args.args[0][1:6], ["api", "--hostname", "github.com", "--method", "GET"])
            self.assertFalse(cmd.call_args.kwargs.get("shell"))
            self.assertEqual(cmd.call_args.kwargs["env"]["GH_PROMPT_DISABLED"], "1")

    def test_ignore_other_branches_and_forks(self):
        runs = [dict(self.run_data, head_branch="topic", id=90),
                dict(self.run_data, head_repository={"full_name": "fork/demo"}, id=91),
                dict(self.run_data, head_repository={"full_name": "Studio/Demo"})]
        row, url = O.build_status(self.target, B.clean, lambda path: self.jobs if "/jobs?" in path else {"workflow_runs": runs})
        self.assertEqual(row["s"], O.RUNNING)
        self.assertEqual(url, "https://github.com/studio/demo/actions/runs/12345678900")

    def test_watcher_logs_only_state_changes_and_job_counts(self):
        note = Mock()
        row, url = O.build_status(self.target, B.clean, self.read)
        with patch.object(O, "build_status", return_value=(row, url)), \
                patch.object(O.time, "sleep", side_effect=[None] * 15 + [StopIteration()]):
            with self.assertRaises(StopIteration):
                self.ai.builds.poll(B.load_config, note)
        note.assert_called_once_with("GitHub Actions", "running", "(1/2 jobs)")


if __name__ == "__main__":
    unittest.main()
