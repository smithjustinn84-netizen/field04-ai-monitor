"""Per-agent views use the full set, with a small, explicit display request."""
from contextlib import closing
from datetime import datetime, timezone
from pathlib import Path
import io
import json
import os
import sqlite3
import subprocess
import sys
import tempfile
import time
import unittest
from unittest.mock import Mock, patch

import field04_bridge as B


class ThreadView(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.home = Path(directory.name)
        for p in (patch.object(B, "HOME", directory.name), patch.object(B, "installed", return_value=True),
                  patch.object(B, "load_config", return_value={}), patch.object(B, "log")):
            p.start()
            self.addCleanup(p.stop)
        self.now = time.time()
        self.ai = B.AI()
        self.ai.desktop = None

    def chat(self, agent, n, mood=B.WORKING, project="App"):
        return dict(a=agent, id=f"/private/{agent}/session-{n}", project=project, thread=f"Thread {n}",
                    at=self.now - n, m=mood, ctx=-1, win=0, t=f"Session {n}", u="Summary", model="Model",
                    busy=mood == B.WORKING, end="ask" if mood == B.WAITING else None)

    def view(self, agent, page=0, tab=0):
        return self.ai.snapshot((agent, tab, page, 11))["view"]

    def test_page_beyond_global_cutoff_does_not_move_app_targets(self):
        self.ai.all[0] = [self.chat(0, n, B.WAITING) for n in range(10)]
        self.ai.all[1] = [self.chat(1, n, project=f"Site {n % 3}") for n in range(37)]
        self.ai.all[2] = [self.chat(2, 100)]
        snap = self.ai.snapshot()
        self.assertNotIn("view", snap)
        self.assertEqual([s["a"] for s in snap["ses"]], [0] * 7)
        pages = [self.view(1, n) for n in range(10)]
        self.assertEqual({len(p["rows"]) for p in pages}, {1, 4})
        self.assertEqual({r["t"] for p in pages for r in p["rows"]}, {f"Thread {n}" for n in range(37)})
        self.assertTrue(all(p["a"] == 1 and p["active"] == 37 and p["projects"] == 3 for p in pages))
        self.assertEqual(self.ai.shown_app(0), "Claude")
        self.assertNotIn("/private/", json.dumps(pages))
        self.assertEqual(self.view(2)["rows"][0]["t"], "Thread 100")

    def test_waiting_precedence_stable_order_and_page_shrink(self):
        self.ai.all[0] = [self.chat(0, i) for i in range(5)] + [self.chat(0, 30, B.WAITING)]
        before = self.view(0)
        self.assertEqual(before["rows"][0]["m"], B.WAITING)
        self.ai.all[0][3]["at"] += 100
        self.assertEqual([r["t"] for r in self.view(0)["rows"]], [r["t"] for r in before["rows"]])
        for c in self.ai.all[0][:3]:
            c["m"] = B.FINISHED
        page = self.view(0, 1)
        self.assertEqual((page["p"], page["active"], page["recent"]), (0, 3, 3))
        self.assertEqual([r["m"] for r in self.view(0, tab=1)["rows"]], [B.FINISHED] * 3)
        self.ai.all[0].clear()
        self.assertEqual(self.view(0, 55)["rows"], [])

    def test_repeated_titles_across_pages_are_distinguishable_and_stable(self):
        self.ai.all[0] = [dict(self.chat(0, n, B.IDLE), thread="Same name") for n in range(8)]
        self.ai.all[0].append(dict(self.chat(0, 8, B.IDLE, "Elsewhere"), thread="Same name"))
        def titles():
            return {r["key"]: r["t"] for p in range(3) for r in self.view(0, p, tab=1)["rows"]}
        initial = titles()
        self.assertEqual(len(set(initial.values())), 9)
        self.assertEqual(list(initial.values()).count("Same name"), 1)
        self.ai.all[0][0]["at"] -= 100
        self.assertEqual(titles(), initial)
        self.ai.all[0] = [dict(self.chat(0, n), thread="é" * 70 + str(n)) for n in range(2)]
        rows = self.view(0)["rows"]
        self.assertNotEqual(rows[0]["t"], rows[1]["t"])
        self.assertTrue(all(len(r["t"].encode()) <= 128 for r in rows))

    def test_codex_display_name_and_saved_project_with_no_prompt_fallback(self):
        base = self.home / ".codex"
        logs = base / "sessions/2026/12/30"
        logs.mkdir(parents=True)
        with closing(sqlite3.connect(base / "state_5.sqlite")) as db:
            db.executescript("""
                CREATE TABLE projects(id text, name text);
                CREATE TABLE project_roots(project_id text, path text);
                CREATE TABLE threads(id text primary key, name text, project_id text, cwd text, title text);
                INSERT INTO projects VALUES ('p','Game room');
                INSERT INTO project_roots VALUES ('p','/private/dev/game');
                INSERT INTO threads VALUES ('one','Design lighting','p','/worktree/game','secret message');
                INSERT INTO threads VALUES ('two',NULL,NULL,'/private/dev/game','another secret');
            """)
        for cid in ("one", "two"):
            (logs / (cid + ".jsonl")).write_text("\n".join(json.dumps(r) for r in (
                {"type": "session_meta", "payload": {"id": cid, "source": "cli", "cwd": "/private/folder"}},
                {"type": "event_msg", "timestamp": datetime.now(timezone.utc).isoformat(), "payload": {"type": "task_started"}}
            )))
        self.ai.scan()
        rows = self.view(1)["rows"]
        self.assertEqual(len(rows), 2)
        self.assertTrue(all(r["p"] == "Game room" and r["src"] == "CLI" for r in rows))
        self.assertIn("Design lighting", [r["t"] for r in rows])
        self.assertTrue(any(r["t"].startswith("Untitled thread") for r in rows))
        self.assertNotIn("secret", json.dumps(rows))
        self.assertNotIn("/private", json.dumps(rows))

    def test_gemini_uses_the_owning_workspace_and_separates_cli(self):
        app, cli = self.ai.src[2].ROOTS
        for root in (app, cli):
            base = self.home / ".gemini" / root
            base.mkdir(parents=True)
            with closing(sqlite3.connect(base / "conversation_summaries.db")) as db:
                db.execute("""CREATE TABLE conversation_summaries (
                    conversation_id text, title text, status text, nesting_depth int, last_modified_time text,
                    workspace_uris text, app_data_dir text, source text)""")
                def add(cid, title, age, uri, source):
                    ts = datetime.fromtimestamp(self.now - age, timezone.utc).isoformat()
                    db.execute("INSERT INTO conversation_summaries VALUES (?,?,'RUNNING',0,?,?,?,?)",
                               (cid, title, ts, json.dumps([uri]), str(base), source))
                if root == app:
                    add("a", "Build", 1, "file:///Users/a/Launch%20Pad/", "")
                    add("b", "Old", 90, "file:///private/old", "")
                else:
                    add("b", "Ship", 5, "file:///dev/test/Hello%20World", "CORTEX_TRAJECTORY_SOURCE_CLI")
                db.commit()
        self.ai.scan()
        self.assertEqual([(r["p"], r["src"], r["t"]) for r in self.view(2)["rows"]],
                         [("Hello World", "CLI", "Ship"), ("Launch Pad", "Antigravity", "Build")])
        for invalid in ("not json", "{}", '["https://server/user"]', "[3]"):
            self.assertEqual(B.workspace_name(invalid), "")

    def test_claude_code_names_are_top_level_only_and_keep_custom_names(self):
        path = self.home / "Library/Application Support/Claude/claude-code-sessions/a/b"
        path.mkdir(parents=True)
        chats = {cid: dict(project="fallback", thread=None) for cid in ("one", "two", "three")}
        chats["two"]["thread"] = "Renamed"
        for cid in chats:
            data = {"cliSessionId": cid, "message": {"title": "secret"},
                    "originCwd": "/private/dev/friendly", "title": "Saved " + cid,
                    "titleSource": "auto" if cid != "three" else "firstPrompt", "later": "x" * 9000}
            (path / f"{cid}.json").write_text(json.dumps(data))
        with patch.object(B, "MAC", True):
            B.Claude.desktop_titles(chats)
        self.assertEqual(chats["one"], dict(project="friendly", thread="Saved one"))
        self.assertEqual(chats["two"]["thread"], "Renamed")
        self.assertIsNone(chats["three"]["thread"])

    def test_desktop_labels_are_only_requested_and_sent_inside_active_claude(self):
        d = self.ai.desktop = B.ClaudeDesktop()
        d.record(b"W", self.now)
        d.channel = io.BytesIO()
        self.ai.all[0] = [self.chat(0, 1)]
        self.view(2)
        self.view(0, tab=1)
        self.ai.snapshot()
        self.assertFalse(d.channel.getvalue())
        self.view(0)
        self.assertEqual(d.channel.getvalue(), b"L")
        d.observation(b'["W",["Thread 1","Sidebar name"]]', self.now)
        v = self.view(0)
        self.assertEqual(v["active"], 2)
        self.assertEqual({r["t"] for r in v["rows"]}, {"Thread 1", "Sidebar name"})
        self.assertNotIn("Sidebar name", json.dumps(self.ai.snapshot()))
        self.assertNotIn("Sidebar name", json.dumps(self.view(1)))
        d.observation(b"Q", self.now)
        self.assertNotIn("Sidebar name", json.dumps(self.view(0)))
        d.observation(b'["W",["unsolicited"]]', self.now)
        self.assertFalse(d.names)

    def test_duplicate_sidebar_rows_match_one_local_session_only_once(self):
        d = self.ai.desktop = B.ClaudeDesktop()
        d.record(b"W", self.now)
        d.channel = io.BytesIO()
        self.ai.all[0] = [self.chat(0, 1)]
        self.view(0)
        d.observation(b'["W",["Thread 1","Thread 1","Extra"]]', self.now)
        view = self.view(0)
        self.assertEqual(view["active"], 3)
        before = {(r["key"], r["t"], r["p"]) for r in view["rows"]}
        self.assertEqual(len(before), 3)
        d.observation(b'["W",["Extra","Thread 1","Thread 1"]]', self.now)
        self.assertEqual(before, {(r["key"], r["t"], r["p"]) for r in self.view(0)["rows"]})

    @unittest.skipUnless(hasattr(os, "openpty"), "POSIX only")
    def test_private_channel_handles_split_sidebar_response_and_exit(self):
        child = """
import os,sys,time
fd=os.open(sys.argv[1],os.O_RDWR|os.O_NOCTTY)
os.write(fd,b'W')
assert os.read(fd,1)==b'L'
os.write(fd,b'["W",["Work')
time.sleep(.05)
os.write(fd,b' item"]]'+bytes([10]))
time.sleep(.1)
"""
        popen = subprocess.Popen
        def helper(args, **kwargs):
            path = args[args.index("--stdout")+1]
            self.assertEqual(path, args[args.index("--stdin")+1])
            self.assertEqual(os.stat(path).st_mode & 0o777, 0o600)
            return popen([sys.executable, "-c", child, path], **kwargs)
        d = B.ClaudeDesktop()
        got = []
        def config():
            if d.names:
                got.extend(d.names)
                return {"claude_desktop": False}
            d.details([], time.time())
            return {}
        with patch.object(B.subprocess, "Popen", helper), patch.object(B, "load_config", side_effect=config):
            d.read()
        self.assertEqual(got, ["Work item"])
        self.assertIsNone(d.channel)
        self.assertFalse(d.names)

    def test_link_accepts_only_bounded_requests_and_stops_on_close_boot_or_timeout(self):
        self.ai.all[2] = [self.chat(2, 0)]
        read = Mock()
        read.snapshot = self.ai.snapshot
        port = Mock(radio=False)
        link = B.Link(port, Mock(), read)
        link.quiet_until = 0
        req = dict(cmd="threads", a=2, tab=0, p=0, id=1)
        def send(**changes):
            link.line(json.dumps(req | changes).encode())
        for change in ({"a": 3}, {"a": True}, {"tab": 2}, {"id": 0}, {"p": -5}, {"p": 65536}, {"id": "a"}):
            send(**change)
            self.assertIsNone(link.thread_request)
        send()
        link.step(0)
        self.assertEqual(json.loads(port.write.call_args.args[0])["view"]["rows"][0]["t"], "Thread 0")
        send(a=-1)
        self.assertIsNone(link.thread_request)
        send()
        link.line(b'{"evt":"boot"}')
        self.assertIsNone(link.thread_request)
        link.quiet_until = 0
        send()
        link.thread_expiry = 0
        link.step(0)
        self.assertNotIn("view", json.loads(port.write.call_args.args[0]))
        link.mac.handle.assert_not_called()

    def test_utf8_and_transport_budget(self):
        for i in range(3):
            for n in range(10):
                chat = self.chat(i, n)
                chat.update(t='"' * 90, u="\\" * 80, thread='"' * 220,
                            project="\\" * 120, source='"' * 22, model='"' * 30)
                self.ai.all[i].append(chat)
        d = self.ai.snapshot((1, 0, 0, 65535))
        d.update(q=999999999, dim=100, time="20:23", date="Wednesday 30 September",
                 ctl=dict(mt='"'*63, ma='"'*47, vol=100, mut=0, mic=100, mm=1, mp=1, caf=1, bri=100),
                 mac=dict(cpu=100, ram=100, dsk=100, bat=100, rt="100/100 GB", ac=1, up=5000, dn=10000,
                          top=[['"'*27,100]]*4), al=dict(id=12345, a=2, k=1, t='"'*63), toast='"'*60, ok=True)
        self.assertLessEqual(len(json.dumps(d, separators=(",", ":"), ensure_ascii=False).encode())+1, 8191)
        self.ai.all[1] = [dict(self.ai.all[1][0], thread="é" * 100)]
        self.assertEqual(self.view(1)["rows"][0]["t"], "é" * 64)


if __name__ == "__main__":
    unittest.main()
