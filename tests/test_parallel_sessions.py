"""Realistic overlapping Codex and Antigravity sources in a disposable home."""
from contextlib import closing
from datetime import datetime, timedelta, timezone
import json
import os
from pathlib import Path
import sqlite3
import tempfile
import time
import unittest
from unittest.mock import patch

import field04_bridge as B


class Parallel(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.home = Path(tmp.name)
        self.now = int(time.time())
        for mock in (patch.object(B, "HOME", tmp.name), patch.object(B, "load_config", return_value={}),
                     patch.object(B, "installed", return_value=True), patch.object(B, "log")):
            mock.start()
            self.addCleanup(mock.stop)
        self.ai = B.AI()
        self.ai.desktop = None
        _, self.codex, self.gem = self.ai.src
        self.logs = self.home / ".codex/sessions/2026/12/29"
        self.logs.mkdir(parents=True)
        self.app, self.cli = [self.home / ".gemini" / d / "conversation_summaries.db"
                              for d in ("antigravity", "antigravity-cli")]

    def stamp(self, ago=0):
        return datetime.fromtimestamp(self.now - ago, timezone.utc).isoformat()

    def rollout(self, cid, kind="task_started", ago=0, *, project="proj", file=None, source="vscode", category="user"):
        p = self.logs / ((file or cid) + ".jsonl")
        meta = {"id": cid, "source": source, "thread_source": category, "cwd": "/work/" + project}
        p.write_text(json.dumps({"type": "session_meta", "payload": meta}) + "\n")
        self.event(p, kind, ago)
        return p

    def event(self, p, kind, ago=0, **data):
        with p.open("a") as f:
            f.write(json.dumps({"type": "event_msg", "timestamp": self.stamp(ago), "payload": {"type": kind, **data}}) + "\n")
        os.utime(p, (self.now - ago,) * 2)

    def index(self, p, status, *, offset=0, turn="turn", started=20, completed=None):
        with closing(sqlite3.connect(self.home / ".codex/thread_history_1.sqlite")) as c:
            c.execute("""create table if not exists thread_turns (
                thread_id text, turn_id text, rollout_ordinal int, status text, started_at int, completed_at int)""")
            c.execute("""create table if not exists thread_history_projection_state (
                thread_id text primary key, next_rollout_byte_offset int)""")
            c.execute("insert into thread_turns values (?,?,(select count(*) from thread_turns),?,?,?)",
                      (p.stem, turn, status, self.now - started, completed))
            c.execute("insert or replace into thread_history_projection_state values (?,?)",
                      (p.stem, p.stat().st_size + offset))
            c.commit()

    def summary(self, db, cid, status="RUNNING", ago=0, *, busy=0, killed=0, depth=0, parent="", steps=1, origin="", clock=None):
        db.parent.mkdir(parents=True, exist_ok=True)
        with closing(sqlite3.connect(db)) as c:
            c.execute("""create table if not exists conversation_summaries (
                conversation_id text primary key, title text, step_count integer, last_modified_time text,
                status text, not_fully_idle int, nesting_depth int, parent_conversation_id text,
                killed int, app_data_dir text)""")
            c.execute("insert or replace into conversation_summaries values (?,?,?,?,?,?,?,?,?,?)",
                      (cid, "Shared title", steps, clock or self.stamp(ago), "CASCADE_RUN_STATUS_" + status,
                       busy, depth, parent, killed, origin))
            c.commit()

    def snapshot(self):
        self.ai.scan()
        return self.ai.snapshot()

    def test_busy_projects_survive_internal_files_and_recent_idle_chats(self):
        self.rollout("a", ago=120, project="alpha")
        self.rollout("b", ago=110, project="beta")
        self.rollout("c", ago=105, project="beta")
        for i in range(48):
            self.rollout("review" + str(i), source={"subagent": {}}, category="guardian_review")
        for i in range(12):
            self.summary(self.app, "idle" + str(i), "IDLE", ago=i)
        self.summary(self.app, "old", ago=60)
        self.summary(self.cli, "cli", ago=90)
        s = self.snapshot()
        self.assertEqual([a["s"] for a in s["ai"][1:]], ["3 working", "2 working"])
        self.assertEqual(len(s["ses"]), 7)
        self.assertEqual([r["m"] for r in s["ses"][:5]], [B.WORKING] * 5)
        self.assertEqual({r["t"] for r in s["ses"] if r["a"] == 1}, {"alpha", "beta"})

    def test_count_all_threads_before_seven_row_limit(self):
        for i in range(45):
            self.rollout("code" + str(i))
            self.summary(self.app, "chat" + str(i))
        with patch.object(self.gem, "context", return_value=(-1, 0, "")) as context:
            snap = self.snapshot()
            self.assertEqual(context.call_count, 7)
        self.assertEqual([a["s"] for a in snap["ai"][1:]], ["45 working", "45 working"])
        self.assertEqual(len(snap["ses"]), 7)

    def test_duplicate_files_and_same_id_in_another_agent(self):
        self.rollout("shared", file="mirror", ago=8)
        self.rollout("shared", file="original", ago=1)
        self.summary(self.app, "shared")
        s = self.snapshot()
        self.assertEqual(len(s["ses"]), 2)
        self.assertEqual(len(self.ai.alerts.since), 2)

    def test_codex_bad_rollout_and_internal_review_are_isolated(self):
        self.rollout("valid")
        self.rollout("internal", category="guardian_review")
        (self.logs / "partial.jsonl").write_bytes(b'{"payload":')
        self.assertEqual([r["m"] for r in self.codex.sessions()], [B.WORKING])

    def test_large_turn_requires_an_actual_start(self):
        for kind in ("task_started", "task_complete", "turn_aborted", "thread_settings_applied"):
            p = self.rollout(kind, kind, 120)
            with p.open("a") as f:
                f.write(json.dumps({"type": "response_item", "timestamp": self.stamp(),
                                    "payload": {"type": "message", "data": "x" * 3100000}}) + "\n")
                f.write(json.dumps({"type": "response_item", "timestamp": self.stamp(),
                                    "payload": {"type": "configuration_update"}}) + "\n")
        sessions = self.codex.sessions()
        self.assertEqual(sum(s["m"] == B.WORKING for s in sessions), 1)
        self.assertFalse(any(s["m"] == B.FINISHED for s in sessions))

    def test_quiet_stale_start_does_not_arm_a_finished_alert(self):
        p = self.rollout("quiet", ago=1900)
        self.summary(self.app, "abandoned", ago=1900)
        self.snapshot()
        self.assertFalse(self.ai.alerts.since)
        self.event(p, "task_complete")
        self.summary(self.app, "abandoned", "IDLE")
        self.assertNotIn("al", self.snapshot())

    def test_one_finishes_another_works_and_stopping_is_quiet(self):
        first = self.rollout("first", ago=120)
        second = self.rollout("second", ago=60)
        self.summary(self.app, "work1", ago=45)
        self.summary(self.cli, "work2", ago=30)
        self.snapshot()
        self.event(first, "task_complete")
        self.summary(self.app, "work1", "IDLE")
        s = self.snapshot()
        self.assertEqual([a["s"] for a in s["ai"][1:]], ["Working", "Working"])
        self.assertEqual([x["m"] for x in s["ses"]], [B.WORKING, B.WORKING, B.FINISHED, B.FINISHED])
        self.event(second, "turn_aborted")
        self.summary(self.cli, "work2", "CANCELLED", busy=1)
        s = self.snapshot()
        self.assertEqual([a["s"] for a in s["ai"][1:]], ["Finished", "Finished"])
        self.assertNotIn("al", s)

    def test_newest_mirror_wins_even_when_utc_offsets_differ(self):
        self.summary(self.app, "a", "RUNNING", ago=0)
        self.summary(self.cli, "a", "IDLE", ago=180)
        self.summary(self.app, "b", "IDLE", ago=5)
        self.summary(self.cli, "b", "RUNNING", ago=75)
        self.summary(self.app, "c", "RUNNING", ago=70)
        self.summary(self.cli, "c", "IDLE", ago=2)
        self.summary(self.app, "d", "RUNNING", ago=60)
        self.summary(self.cli, "d", "IDLE", clock=datetime.fromtimestamp(self.now - 65, timezone(timedelta(hours=3))).isoformat())
        rows = self.gem.sessions()
        self.assertEqual([s["m"] for s in rows], [B.WORKING, B.IDLE, B.IDLE, B.WORKING])

    def test_kill_abort_and_failure_override_dirty_flags(self):
        for i, status in enumerate(("ABORTED", "STOPPED", "FAILED", "CANCELLED", "ERROR", "RUNNING")):
            self.summary(self.app, str(i), status, busy=1, killed=int(i == 5))
        rows = self.gem.sessions()
        self.assertEqual(len(rows), 6)
        self.assertFalse(any(s["busy"] or s["end"] or s["m"] != B.IDLE for s in rows))

    def test_child_threads_and_malformed_times_do_not_hide_cli_root(self):
        self.summary(self.app, "child", depth=1, parent="root")
        self.summary(self.app, "child2", parent="root")
        self.summary(self.app, "bad", clock="pending")
        self.summary(self.cli, "root", busy=1)
        self.assertEqual([s["m"] for s in self.gem.sessions()], [B.WORKING])

    def test_deleting_newest_source_does_not_fake_a_finish(self):
        self.summary(self.app, "same", "IDLE", ago=8)
        self.summary(self.cli, "same", ago=4)
        self.assertEqual(self.gem.sessions()[0]["m"], B.WORKING)
        self.cli.unlink()
        self.assertFalse(any(row["end"] == "done" for row in self.gem.sessions()))

    def test_old_running_mirror_cannot_revive_a_finished_project(self):
        self.summary(self.app, "same", "RUNNING", ago=75)
        self.summary(self.cli, "same", "IDLE", ago=12)
        self.assertEqual(self.gem.sessions()[0]["m"], B.IDLE)
        self.cli.unlink()
        self.assertFalse(any(s["busy"] for s in self.gem.sessions()))
        self.summary(self.app, "same", "RUNNING", ago=2)
        self.assertEqual(self.gem.sessions()[0]["m"], B.WORKING)

    def test_no_finished_alerts_after_sleep(self):
        path = self.rollout("coding", ago=60)
        self.summary(self.app, "project", ago=60)
        self.snapshot()
        self.event(path, "task_complete")
        self.summary(self.app, "project", "IDLE")
        with patch.object(B.time, "time", return_value=self.now + 3600):
            wake = self.snapshot()
            self.assertNotIn("al", wake)
            self.assertEqual([a["m"] for a in wake["ai"][1:]], [B.IDLE, B.IDLE])

    def test_codex_index_must_match_log_length_and_turn(self):
        for name in ("old-index", "wrong-turn", "failed", "interrupted", "done", "running"):
            self.rollout(name, "task_complete", ago=50)
            self.event(self.logs / (name + ".jsonl"), "task_started", ago=10, turn_id="turn")
        self.index(self.logs / "old-index.jsonl", "completed", offset=-5, completed=self.now)
        self.index(self.logs / "wrong-turn.jsonl", "completed", turn="another", completed=self.now)
        for status in ("failed", "interrupted"):
            self.index(self.logs / (status + ".jsonl"), status, completed=self.now)
        self.index(self.logs / "done.jsonl", "completed", completed=self.now)
        self.index(self.logs / "running.jsonl", "completed", completed=self.now - 20)
        self.index(self.logs / "running.jsonl", "inProgress")
        rows = {s["id"]: (s["m"], s["end"]) for s in self.codex.sessions()}
        expected = {"old-index": B.WORKING, "wrong-turn": B.WORKING, "failed": B.IDLE,
                    "interrupted": B.IDLE, "done": B.FINISHED, "running": B.WORKING}
        self.assertEqual(rows, {"codex:" + k: (m, "done" if m == B.FINISHED else None) for k, m in expected.items()})

    def test_codex_quiet_turn_requires_current_index_and_writer(self):
        paths = {name: self.rollout(name, ago=1200) for name in ("closed", "open", "wrong", "lagging", "absent")}
        for name in ("closed", "open", "wrong", "lagging"):
            self.event(paths[name], "task_started", ago=1200, turn_id="current")
            self.index(paths[name], "inProgress", started=1200, offset=-1 if name == "lagging" else 0,
                       turn="old" if name == "wrong" else "current")
        writers = {os.path.normcase(str(p)): self.now - 1500 for k, p in paths.items() if k != "closed"}
        with patch.object(B, "open_session_files", return_value=writers) as check:
            self.assertEqual([s["id"] for s in self.codex.sessions() if s["busy"]], ["codex:open"])
            check.assert_called_once()
        with patch.object(B, "open_session_files", return_value={p: self.now for p in writers}):
            self.assertFalse(any(s["busy"] for s in self.codex.sessions()))
        with patch.object(B.psutil, "process_iter", side_effect=PermissionError):
            self.assertFalse(any(s["busy"] for s in self.codex.sessions()))

    def test_gemini_quiet_summary_requires_live_writer_and_recent_chat_updates(self):
        writers = {}
        for name in ("working", "reopened", "closed", "idle", "stale", "killed"):
            self.summary(self.cli, name, "IDLE" if name == "idle" else "RUNNING", ago=1000, killed=int(name == "killed"))
            path = self.cli.parent / "conversations" / (name + ".db")
            path.parent.mkdir(exist_ok=True)
            path.touch()
            os.utime(path, (self.now - 1000,) * 2)
            if name != "stale":
                Path(str(path) + "-wal").touch()
            if name != "closed":
                writers[os.path.normcase(str(path))] = self.now - (50 if name == "reopened" else 1500)
        self.gem.context = lambda cid: (-1, 0, "")
        with patch.object(B, "open_session_files", return_value=writers) as check:
            self.assertEqual([s["id"] for s in self.gem.sessions() if s["busy"]], ["working"])
            check.assert_called_once()
        with patch.object(B.psutil, "process_iter", side_effect=PermissionError):
            self.assertFalse(any(s["busy"] or s["end"] for s in self.gem.sessions()))

    def test_old_turn_imported_today_and_unavailable_codex_index(self):
        path = self.rollout("imported", "task_started", ago=400)
        self.event(path, "task_complete", completed_at=self.now - 140)
        self.rollout("cli", source="cli")
        (self.home / ".codex/thread_history_1.sqlite").write_bytes(b"not ready")
        rows = {s["id"]: s["m"] for s in self.codex.sessions()}
        self.assertEqual(rows, {"codex:imported": B.IDLE, "codex:cli": B.WORKING})

    def test_activity_for_one_thread_stays_independent_of_other_completions(self):
        self.rollout("coding")
        finished = self.rollout("complete")
        self.summary(self.app, "still-active")
        self.summary(self.cli, "closing")
        with patch.object(B.time, "time", return_value=self.now - 25):
            self.snapshot()
        self.event(finished, "task_complete")
        self.summary(self.cli, "closing", "IDLE")
        s = self.snapshot()
        self.assertEqual([a["s"] for a in s["ai"][1:]], ["Working", "Working"])
        self.assertEqual({a["a"] for a in self.ai.alerts.active}, {1, 2})
        self.assertEqual(s["al"]["a"], 1)
        self.ai.alerts.dismiss(s["al"]["id"])
        self.assertEqual(self.snapshot()["al"]["a"], 2)
        self.assertEqual(len(self.ai.alerts.since), 2)

    def test_unreadable_app_retried_without_losing_cli(self):
        self.summary(self.app, "desktop")
        self.summary(self.cli, "cli")
        read = self.gem.read_rows
        def fail_once(path):
            if path == str(self.app):
                raise OSError("temporary copy error")
            return read(path)
        with patch.object(self.gem, "read_rows", side_effect=fail_once):
            self.assertEqual([s["id"] for s in self.gem.sessions()], ["cli"])
        self.assertEqual({s["id"] for s in self.gem.sessions()}, {"desktop", "cli"})
        self.app.write_bytes(b"updating")
        self.assertEqual([s["id"] for s in self.gem.sessions()], ["cli"])

    def test_older_gemini_schema_and_wal_only_changes(self):
        self.cli.parent.mkdir(parents=True)
        with closing(sqlite3.connect(self.cli)) as c:
            c.execute("pragma journal_mode=wal")
            c.execute("pragma wal_autocheckpoint=0")
            c.execute("""create table conversation_summaries (
                conversation_id text primary key, title text, step_count int, last_modified_time text,
                status text, not_fully_idle int, nesting_depth int, non_top_level int)""")
            c.execute("insert into conversation_summaries values ('cli', '', 1, ?, 'IDLE', 0, 0, 1)", (self.stamp(),))
            c.commit()
            self.assertEqual(self.gem.sessions()[0]["m"], B.IDLE)
            main_time = self.cli.stat().st_mtime_ns
            c.execute("update conversation_summaries set status='RUNNING'")
            c.commit()
            self.assertEqual(self.cli.stat().st_mtime_ns, main_time)
            self.assertEqual(self.gem.sessions()[0]["m"], B.WORKING)
            c.execute("update conversation_summaries set status='IDLE'")
            c.commit()
            self.assertEqual(self.gem.sessions()[0]["m"], B.FINISHED)
        with patch.object(B.time, "time", return_value=self.now + 32):
            self.assertEqual(self.gem.sessions()[0]["m"], B.IDLE)

    def test_fresh_background_activity_and_cancellation_do_not_conflict(self):
        self.summary(self.app, "a", "IDLE", busy=1)
        self.summary(self.cli, "b", "NOT_RUNNING")
        self.summary(self.app, "c", "IDLE", busy="false")
        self.assertEqual([s["id"] for s in self.gem.sessions() if s["busy"]], ["a"])
        self.summary(self.app, "a", "RUNNING", busy=1, killed=1)
        self.assertFalse(any(s["end"] or s["busy"] for s in self.gem.sessions()))

    def test_same_timestamp_explicit_owner_and_kill(self):
        self.summary(self.app, "same", "RUNNING", origin=str(self.app.parent))
        self.summary(self.cli, "same", "IDLE", origin=str(self.app.parent))
        self.assertEqual(self.gem.sessions()[0]["m"], B.WORKING)
        self.summary(self.cli, "same", "RUNNING", busy=1, killed=1, origin=str(self.app.parent))
        self.assertEqual(self.gem.sessions()[0]["m"], B.IDLE)


if __name__ == "__main__":
    unittest.main()
