"""Work surfaces share one set of local identities. No actual app or home directory needed."""
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import tempfile
import time
import unittest
from unittest.mock import Mock, patch

import field04_bridge as B


class Forecast(unittest.TestCase):
    def test_average_rate_warnings_and_time_passage(self):
        now = 1_000_000
        def estimate(percent, elapsed, age=0, span=18000):
            return B.forecast(percent, now + span - elapsed, span, now, now + age)
        self.assertEqual(estimate(30, 9000), 60)
        self.assertEqual(estimate(50, 9000), 100)
        self.assertEqual(estimate(75, 9000), -50)
        self.assertEqual(estimate(75, 9000, 61), -49)
        self.assertEqual(estimate(75, 9000, 3000), 0)
        self.assertEqual(estimate(65, 302400, span=604800), -2714)
        for pct, elapsed, age in ((0, 1300, 0), (-1, 1000, 0), (-2, 1000, 0), (80, 100, 0),
                                  (10, 18000, 0), (100, 1000, 0), (30, 9000, 3601), (40, 4000, -5)):
            self.assertEqual(estimate(pct, elapsed, age), 0)
        self.assertEqual(B.forecast(15, None, 18000, now, now), 0)

    def test_undated_claude_reset_crosses_midnight(self):
        with patch.object(B, "datetime", wraps=datetime) as clock:
            clock.now.return_value = datetime(2026, 12, 31, 23, 30, tzinfo=timezone.utc)
            self.assertEqual(B.Claude.reset("resets 2am (UTC)"), datetime(2027, 1, 1, 2, tzinfo=timezone.utc).timestamp())

    def test_fresh_provider_data_only(self):
        now = time.time()
        with patch.object(B, "installed", return_value=True):
            ai = B.AI()
        src = ai.src[1]
        src.limits = {"h5": (40, now + 3600), "wk": (35, now + 302400)}
        src.spans = {"h5": 7200, "wk": 604800}
        src.read_at = now
        row = ai.snapshot()["ai"][1]
        self.assertEqual((row["h5f"], row["wkf"]), (80, 70))
        src.read_at = now - 4000
        self.assertNotIn("wkf", ai.snapshot()["ai"][1])


class Work(unittest.TestCase):
    def setUp(self):
        home = tempfile.TemporaryDirectory()
        self.addCleanup(home.cleanup)
        self.path = Path(home.name) / ".office.json"
        self.now = int(time.time())
        self.config = {"alert_after_seconds": 0}
        for p in (patch.object(B, "HOME", home.name), patch.object(B, "installed", return_value=True),
                  patch.object(B, "load_config", return_value=self.config), patch.object(B, "log")):
            p.start()
            self.addCleanup(p.stop)
        self.restart()

    def restart(self):
        self.ai = B.AI(self.path)
        self.ai.desktop = None
        self.alerts = self.ai.alerts
        self.history = self.alerts.history
        self.pc = Mock()
        self.pc.handle.return_value = ("Opened app", True)
        self.port = Mock(radio=False)
        r = Mock(ai=self.ai, snapshot=self.ai.snapshot)
        self.link = B.Link(self.port, self.pc, r)
        self.link.quiet_until = 0

    def chat(self, a=1, number=1, **kw):
        uid = f"aaaa2222-1111-2345-a123-{number:012x}"
        cid = [f"/private/logs/{uid}.jsonl", f"codex:{uid}", uid][a]
        return dict(id=cid, a=a, m=B.WORKING, at=self.now, busy=True, end=None, ctx=0, win=100000,
                    project="Shipyard", thread="Build the crane", model="Neon", t="Build the crane", u="Example") | kw

    def add_finish(self, chat):
        self.alerts.scan([chat], self.now - 3)
        done = dict(chat, m=B.FINISHED, busy=False, end="done")
        self.alerts.scan([done], self.now)
        self.ai.all[chat["a"]] = [done]
        return done

    def send(self, **request):
        self.link.line(json.dumps(request).encode())

    def frame(self):
        self.link.step(0)
        return json.loads(self.port.write.call_args.args[0])

    def inbox(self, tab=0, page=0, token=8):
        self.send(cmd="inbox", tab=tab, p=page, id=token)
        return self.frame()["view"]

    def test_observed_turns_only_with_or_without_banners(self):
        c = self.chat()
        stopped = dict(c, busy=False, end="done")
        self.alerts.scan([stopped])
        for kind in (None, "ask"):
            self.alerts.scan([c])
            self.alerts.scan([dict(stopped, end=kind)])
        self.alerts.scan([c])
        self.alerts.scan([])
        self.alerts.scan([stopped])
        self.assertFalse(self.path.exists())
        self.config.update(alert_finished=False)
        self.add_finish(c)
        self.alerts.scan([stopped])
        self.assertIsNone(self.alerts.current())
        self.config.update(alert_finished=True, alert_after_seconds=60)
        self.add_finish(c)
        self.assertIsNone(self.alerts.current())
        self.assertEqual(self.history.totals, [0, 2, 0])
        rows = self.inbox()["rows"]
        self.assertEqual(len({r["key"] for r in rows}), 2)
        self.assertTrue(all(r["new"] for r in rows))
        self.assertNotIn("codex:", json.dumps(rows))

    def test_inbox_survives_restart_without_saving_names(self):
        done = self.add_finish(self.chat())
        raw = self.path.read_text()
        for private in (done["id"], done["thread"], done["project"], "private", "codex"):
            self.assertNotIn(private, raw)
        if os.name != "nt":
            self.assertEqual(self.path.stat().st_mode & 0o777, 0o600)
        self.restart()
        self.ai.all[1] = [done]
        self.alerts.scan([done])
        v = self.inbox()
        self.assertEqual((v["active"], v["recent"], v["through"]), (1, 1, 1))
        self.assertEqual(v["rows"][0]["t"], done["thread"])
        self.assertEqual(v["rows"][0]["exact"], 1)
        self.send(cmd="read", key=v["rows"][0]["key"])
        self.assertEqual(self.inbox(1)["rows"], [])
        self.restart()
        self.assertEqual(self.frame()["wins"], [0, 1, 0])
        self.assertEqual(self.frame()["unread"], 0)
        missing = self.inbox()["rows"][0]
        self.assertNotIn("exact", missing)
        self.assertIn("no longer", missing["t"])
        self.send(cmd="go", key=missing["key"])
        self.pc.handle.assert_called_once_with({"cmd": "app", "name": "ChatGPT"})

    def test_mark_all_is_bounded_by_the_tapped_frame(self):
        for i in range(7):
            self.add_finish(self.chat(2, i))
        first = self.inbox()
        self.assertEqual(first["active"], 7)
        self.assertEqual(len(self.inbox(page=1)["rows"]), 3)
        self.add_finish(self.chat(0))
        self.frame()
        self.send(cmd="read", through=first["through"])
        self.assertEqual(self.frame()["unread"], 1)
        self.send(cmd="read", through=999999)
        self.assertEqual(self.inbox(1)["rows"][0]["a"], 0)
        self.send(cmd="threads", a=-1)
        self.send(cmd="read", through=8)
        self.assertEqual(self.frame()["unread"], 1)
        self.assertNotIn("view", self.frame())

    def test_bounded_storage_and_expiry_do_not_take_back_awards(self):
        for i in range(76):
            self.add_finish(self.chat(i % 3, i))
        self.assertEqual(self.frame()["wins"], [26, 25, 25])
        self.assertEqual(self.frame()["unread"], B.MAX_FINISHES)
        self.assertEqual(len(self.inbox(page=15)["rows"]), 4)
        self.alerts.scan([], self.now + B.RECENT)
        self.restart()
        self.assertEqual(self.frame()["wins"], [26, 25, 25])
        self.assertEqual(self.inbox()["rows"], [])

    def test_corrupt_history_left_alone(self):
        self.path.write_text('{"totals": [3, 2, 1], "entries": [null]}')
        before = self.path.read_bytes()
        self.restart()
        self.add_finish(self.chat())
        self.assertEqual(self.frame()["unread"], 1)
        self.assertEqual(self.path.read_bytes(), before)

    def test_failed_open_and_dismissal_do_not_consume_inbox(self):
        self.add_finish(self.chat(2))
        alert = self.frame()["al"]
        self.send(cmd="seen", id=alert["id"], open=0)
        self.assertEqual(self.frame()["unread"], 1)
        self.pc.handle.return_value = ("Unavailable", False)
        v = self.inbox()
        self.send(cmd="go", key=v["rows"][0]["key"])
        self.assertEqual(self.frame()["unread"], 1)
        self.send(cmd="go", key=v["rows"][0]["key"], url="file:///private")
        self.pc.handle.assert_called_with({"cmd": "app", "name": "Antigravity"})

    def test_route_reuse_and_stale_inbox(self):
        self.add_finish(self.chat(2))
        key = self.inbox()["rows"][0]["key"]
        self.link.thread_expiry = 0
        self.send(cmd="go", key=key)
        self.send(cmd="read", key=key)
        self.assertEqual(self.frame()["unread"], 1)
        for req in (dict(tab=2), dict(tab=True), dict(p=16), dict(id=0), dict(id="3")):
            self.send(**(dict(cmd="inbox", p=0, tab=1, id=10) | req))
            self.assertIsNone(self.link.thread_request)
        self.send(cmd="go", key=key)
        self.pc.handle.assert_not_called()
        self.assertNotIn("view", self.frame())

    def test_two_guests_get_distinct_times_and_provider_targets(self):
        threads = [self.chat(1, i, start=self.now - 60 * (i + 1), model=name, project=f"Project {i}")
                   for i, name in enumerate(("Neon", "Astra", "Sol"))]
        self.ai.all[1] = threads
        frame = self.frame()
        self.assertEqual(len(frame["tasks"]), 3)
        for t in frame["tasks"]:
            i = int(t["p"][-1])
            self.assertEqual(t["a"], 1)
            self.assertEqual(t["g"], f"{i+1}m")
            self.assertEqual(self.link.targets[t["key"]][1], threads[i])
        self.alerts.scan(threads, self.now - 100)
        self.alerts.scan([dict(t, busy=False, end="done") for t in threads], self.now)
        self.assertEqual(self.frame()["wins"], [0, 3, 0])

    def test_full_display_and_escaped_titles_fit_usb_and_bluetooth(self):
        # Every quotation mark costs two bytes in JSON, even if it fits the font.
        quoted = '"' * 128
        chats = [self.chat(1, i, project=quoted, thread=str(i) + quoted, t=quoted, u=quoted,
                           model=f"Model{i}" + quoted, source=quoted) for i in range(7)]
        self.ai.all[1] = chats
        self.ai.taps.serial = 2_000_000_000
        for chat in chats:
            self.history.finish(chat, self.now)
        self.alerts.add(chats[0], "ask", self.now)
        for s in self.ai.src:
            s.limits = {"h5": (79, self.now + 10000), "wk": (80, self.now + 372000)}
            s.read_at = self.now
        self.pc.caffeinated.return_value = True
        readings = B.Readings(self.pc)
        readings.ai = self.ai
        readings.update({"mp": 1, "mt": quoted[:63], "ma": quoted[:47], "top": [[quoted[:27], 100]] * 4})
        self.link.r = readings
        for who in (1, B.INBOX):
            self.link.thread_request = who, 0, 0, 65535
            self.link.thread_expiry = time.monotonic() + 12
            self.link.toast = {"toast": quoted[:60], "ok": True}
            frame = self.frame()
            self.assertEqual([len(frame[x]) for x in ("ses", "seats", "tasks")], [7, 3, 3])
            self.assertEqual(len(frame["view"]["rows"]), 4)
            self.assertLessEqual(len(self.port.write.call_args.args[0]), 8191)

    @patch.object(B, "MAC", False)
    def test_pc_link_handlers_and_unavailable_handler_fallback(self):
        chat = self.chat()
        url = B.thread_url(1, chat)
        with patch.object(B.sys, "platform", "win32"), patch.object(B.os, "startfile", create=True) as launch:
            self.assertTrue(B.open_chat(self.pc, 1, chat)[1])
            launch.assert_called_once_with(url)
            launch.side_effect = OSError
            B.open_chat(self.pc, 1, chat)
            self.pc.handle.assert_called_once_with({"cmd": "app", "name": "ChatGPT"})
        self.pc.reset_mock()
        with patch.object(B.sys, "platform", "linux"), patch.object(B, "pc", create=True) as pc:
            pc.run.side_effect = ["codex.desktop", "", None]
            self.assertTrue(B.open_chat(self.pc, 1, chat)[1])
            pc.run.assert_called_with("xdg-open", url)
            self.pc.handle.assert_not_called()
            B.open_chat(self.pc, 1, chat)
            pc.run.assert_called_with("xdg-mime", "query", "default", "x-scheme-handler/codex")
            self.pc.handle.assert_called_once_with({"cmd": "app", "name": "ChatGPT"})

    def test_elapsed_time_survives_new_activity_and_unavailable_start(self):
        c = self.chat(2)
        self.ai.all[2] = [c]
        self.alerts.scan([c], self.now - 722)
        c.update(at=self.now)
        self.alerts.scan([c], self.now)
        self.assertEqual(self.frame()["tasks"][0]["g"], "12m")
        c.update(m=B.WAITING)
        self.assertEqual(self.frame()["tasks"][0]["g"], "Ask")
        c.update(m=B.IDLE)
        self.assertNotIn("tasks", self.frame())

    @patch.object(B, "MAC", True)
    @patch.object(B.subprocess, "run")
    def test_only_verified_thread_destinations_and_live_handles(self, launch):
        launch.return_value.returncode = 0
        c = self.chat()
        self.ai.all[1] = [c, self.chat(1, 2)]
        frame = self.frame()
        key = frame["tasks"][0]["key"]
        self.assertEqual(key, frame["ses"][0]["key"])
        self.assertNotIn(c["id"][6:], json.dumps(frame))
        self.ai.all[1].reverse()
        self.frame()
        self.send(cmd="go", key=key, url="https://example.com", name="Other")
        self.assertEqual(launch.call_args.args[0], ["/usr/bin/open", "-a", "ChatGPT", "codex://threads/" + c["id"][6:]])
        self.ai.all[1].remove(c)
        self.frame()
        for value in (key, True, 0, str(key), [1], None, {}, -1):
            self.send(cmd="go", key=value)
        launch.assert_called_once()
        self.pc.handle.assert_not_called()
        self.send(evt="boot")
        self.assertFalse(self.link.targets)

    @patch.object(B, "MAC", True)
    @patch.object(B.subprocess, "run")
    def test_alert_opens_its_thread_after_another_has_started(self, launch):
        launch.return_value.returncode = 0
        c = self.add_finish(self.chat())
        self.ai.all[1].insert(0, self.chat(1, 2))
        alert = self.frame()["al"]
        self.send(cmd="seen", id=alert["id"], open=1)
        self.assertEqual(launch.call_args.args[0][-1], "codex://threads/" + c["id"][6:])
        self.assertEqual(self.frame()["unread"], 0)
        self.send(cmd="seen", id=alert["id"], open=1)
        launch.assert_called_once()

    @patch.object(B, "MAC", True)
    def test_desktop_association_and_fallback(self):
        c = self.chat(0)
        cli = Path(c["id"]).stem
        desktop = "local_11112222-1111-2345-a123-123456789012"
        folder = self.path.parent / "Library/Application Support/Claude/claude-code-sessions/a/b"
        folder.mkdir(parents=True)
        path = folder / (desktop + ".json")
        path.write_text(json.dumps(dict(sessionId=desktop, cliSessionId=cli, title="secret", titleSource="firstPrompt")))
        B.Claude.desktop_titles({cli: c})
        self.assertEqual(B.thread_url(0, c), "claude://code/" + desktop)
        self.assertNotEqual(c["thread"], "secret")
        self.ai.all[0] = [c]
        frame = self.frame()
        self.assertNotIn(desktop, json.dumps(frame))
        self.assertNotIn(cli, json.dumps(frame))
        with patch.object(B.subprocess, "run", side_effect=OSError):
            self.send(cmd="go", key=frame["ses"][0]["key"])
        self.pc.handle.assert_called_once_with(dict(cmd="app", name="Claude"))
        for bad in ("", "last", "new", "../new", desktop + "?message=bad", "file:///tmp", cli + "/"):
            self.assertIsNone(B.thread_url(0, dict(c, desktop_id=bad)))
            self.assertIsNone(B.thread_url(1, dict(id="codex:" + bad)))


if __name__ == "__main__":
    unittest.main()
