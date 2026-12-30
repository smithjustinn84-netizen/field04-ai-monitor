"""Mac desktop activity is separate from local Code transcripts. No Claude or hardware required."""
import json
import os
import subprocess
import sys
import tempfile
import time
import unittest
from unittest.mock import patch

import field04_bridge as B


class Desktop(unittest.TestCase):
    def setUp(self):
        self.ai = B.AI()
        self.d = self.ai.desktop = B.ClaudeDesktop()
        self.now = time.time()
        self.ai.found = [-100] * 3
        self.code = dict(a=0, id="code", m=B.IDLE, busy=False, end="done", at=self.now - 2200,
                         t="Local project", u="Terminal", model="Opus", ctx=12345, win=100000)
        self.ai.all[0] = [self.code]

    def test_desktop_overrides_idle_even_when_log_never_changes(self):
        self.assertEqual(self.ai.snapshot()["ai"][0]["m"], B.IDLE)
        self.d.record(b"W", self.now)
        for _ in range(3):
            snap = self.ai.snapshot()
            self.assertEqual((snap["ai"][0]["m"], snap["ai"][0]["s"]), (B.WORKING, "Working"))
            self.assertEqual(snap["ai"][0]["c"], -1)
            self.assertEqual(snap["ses"][0]["t"], "Claude Desktop")
            self.assertEqual(self.ai.shown_app(0), "Claude")
            self.assertEqual(len(snap["ses"]), 2)
        self.assertEqual(self.ai.all[0], [self.code])
        self.assertEqual(self.code["m"], B.IDLE)

    def test_no_code_installation_and_no_transcript(self):
        self.ai.all[0].clear()
        self.d.record(b"W", self.now)
        self.assertEqual(self.ai.snapshot()["ai"][0]["m"], B.WORKING)
        self.d.record(b"C", self.now)
        self.assertEqual(self.ai.snapshot()["ai"][0]["off"], 1)

    def test_question_and_real_alert_still_come_first(self):
        self.ai.alerts.scan([])
        self.code.update(m=B.WAITING, end="ask")
        with patch.object(B, "load_config", return_value={}):
            self.ai.alerts.scan([self.code])
        self.d.record(b"W", self.now)
        snap = self.ai.snapshot()
        self.assertEqual(snap["ai"][0]["s"], "Your turn")
        self.assertEqual(snap["al"]["k"], 1)
        self.assertEqual([s["m"] for s in snap["ses"]], [B.WAITING, B.WORKING])

    def test_no_duplicate_of_running_code_and_preserve_context(self):
        self.code.update(m=B.WORKING, busy=True, end=None)
        self.d.record(b"W", self.now)
        snap = self.ai.snapshot()
        self.assertEqual(len(snap["ses"]), 1)
        self.assertEqual((snap["ai"][0]["s"], snap["ai"][0]["c"]), ("Working", 12))

    def test_quiet_is_not_a_finish_or_question(self):
        self.d.record(b"W", self.now - 80)
        self.d.record(b"Q", self.now)
        snap = self.ai.snapshot()
        self.assertEqual(snap["ai"][0]["s"], "Idle 1m")
        self.assertNotIn("al", snap)
        self.assertEqual(self.ai.alerts.since, {})
        self.code.update(m=B.FINISHED, at=self.now)
        self.assertEqual(self.ai.snapshot()["ai"][0]["s"], "Finished")
        self.assertEqual(len(self.ai.snapshot()["ses"]), 1)

    def test_denied_closed_stale_and_recovery(self):
        for flag, age in [(b"D", 0), (b"C", 0), (b"W", 8), (b"?", 0), (b"bad", 0)]:
            self.d.record(b"W", self.now - 12)
            self.d.record(flag, self.now - age)
            snap = self.ai.snapshot()
            self.assertEqual(snap["ai"][0]["m"], B.IDLE)
            self.assertEqual(len(snap["ses"]), 1)
            if flag != b"C":
                self.assertTrue(snap["ai"][0]["s"].startswith("Code idle"))
            self.d.record(b"W", self.now)
            self.assertEqual(self.ai.snapshot()["ai"][0]["m"], B.WORKING)

    def test_short_gap_and_long_running_thread(self):
        for t in (100, 110, 9000):
            self.d.record(b"W", t)
            self.d.record(b"?", t + 2)
            chats = []
            self.d.merge(chats, t + 3)
            self.assertEqual(chats[0]["m"], B.WORKING)
            chats = []
            self.d.merge(chats, t + 6)
            self.assertEqual(chats, [])
        self.d.record(b"Q", 9001)
        chats = []
        self.d.merge(chats, 9001)
        self.assertEqual(chats[0]["m"], B.IDLE)

    def test_helper_missing_disabled_and_other_platforms(self):
        with patch.object(B, "load_config", return_value={"claude_desktop": False}), patch.object(self.d, "read") as read:
            self.d.record(b"W", self.now)
            self.d.watch(once=True)
            read.assert_not_called()
            self.assertEqual(self.ai.snapshot()["ai"][0]["m"], B.IDLE)
        with patch.object(B, "load_config", return_value={}), patch.object(self.d, "read") as read:
            self.d.app = ""
            self.d.watch(once=True)
            read.assert_not_called()
        with patch.object(B, "installed", return_value=False), patch.object(B, "MAC", False):
            self.assertIsNone(B.AI().desktop)

    @unittest.skipUnless(hasattr(os, "openpty"), "POSIX only")
    def test_silent_helper_limits_coverage_without_blocking(self):
        with patch("select.select", return_value=([], [], [])), patch.object(B.subprocess, "Popen") as popen:
            self.d.read(once=True)
            popen.return_value.wait.assert_called_once_with(timeout=3)
        self.assertEqual(self.d.sample[0], b"?")
        self.assertTrue(self.ai.snapshot()["ai"][0]["s"].startswith("Code idle"))

    @unittest.skipUnless(hasattr(os, "openpty"), "POSIX only")
    def test_private_channel_only_receives_activity_byte(self):
        # Stand in for Launch Services and the signed app.
        popen = subprocess.Popen
        paths = []
        def helper(args, **kwargs):
            path = args[args.index("--stdout") + 1]
            paths.append(path)
            self.assertEqual(args[-1], "--once")
            self.assertEqual(os.stat(path).st_mode & 0o777, 0o600)
            return popen([sys.executable, "-c", "import sys; open(sys.argv[1], 'wb').write(b'W')", path], **kwargs)
        with tempfile.TemporaryDirectory() as app, patch.object(B.subprocess, "Popen", helper), \
             patch.object(B, "load_config", return_value={}):
            self.d.app = app
            self.d.watch(once=True)
        self.assertEqual(len(paths), 1)
        self.assertEqual(self.ai.snapshot()["ai"][0]["m"], B.WORKING)
        self.assertNotIn(paths[0], json.dumps(self.ai.snapshot()))

    @unittest.skipUnless(hasattr(os, "openpty"), "POSIX only")
    def test_read_write_stdout_terminates_on_bridge_shutdown(self):
        # Mac open --stdout uses O_RDWR. A FIFO can keep a reader alive indefinitely.
        child = """
import os, sys, time
fd = os.open(sys.argv[1], os.O_RDWR | os.O_NOCTTY)
os.write(fd, b'W')
for _ in range(80):
    time.sleep(0.01)
    try:
        os.write(fd, b'W')
    except OSError:
        sys.exit(0)
sys.exit(1)
"""
        popen = subprocess.Popen
        processes = []
        def helper(args, **kwargs):
            p = popen([sys.executable, "-c", child, args[args.index("--stdout") + 1]], **kwargs)
            processes.append(p)
            return p
        with patch.object(B.subprocess, "Popen", helper), patch.object(B, "load_config", return_value={"claude_desktop": False}):
            self.d.read()
        self.assertEqual(processes[0].returncode, 0)
        self.assertEqual(self.d.sample, (None, 0, 0))


if __name__ == "__main__":
    unittest.main()
