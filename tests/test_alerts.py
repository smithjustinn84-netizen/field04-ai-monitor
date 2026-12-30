"""When the display alerts, using chat records shaped like the ones the agents write."""
import importlib.util, json, os, tempfile, time, unittest
from datetime import datetime, timezone

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
spec = importlib.util.spec_from_file_location("bridge", f"{ROOT}/field04_bridge.py")
B = importlib.util.module_from_spec(spec); spec.loader.exec_module(B)
B.load_config = lambda: B.CONFIG


def stamp(): return datetime.now(timezone.utc).isoformat().replace("+00:00", "Z")


class Records(unittest.TestCase):
    def setUp(self):
        t = tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup); B.HOME = t.name
        os.makedirs(f"{t.name}/.claude/projects/p"); os.makedirs(f"{t.name}/.codex/sessions/1/2/3")

    def claude(self, *last):
        a = lambda stop, *c: {"type": "assistant", "timestamp": stamp(), "cwd": "/x/proj", "message": {"model": "claude-opus-5-6", "stop_reason": stop, "content": list(c), "usage": {"input_tokens": 5}}}
        u = lambda c: {"type": "user", "timestamp": stamp(), "message": {"content": c}}
        rows = [u("hi"), a("tool_use", {"type": "tool_use", "name": "Bash"})] + [x(a, u) for x in last]
        with open(f"{B.HOME}/.claude/projects/p/s.jsonl", "w") as f: f.write("\n".join(map(json.dumps, rows)))
        s, = B.Claude().sessions(); return s["busy"], s["end"]

    def test_claude(self):
        self.assertEqual(self.claude(), (True, None))
        self.assertEqual(self.claude(lambda a, u: a("end_turn", {"type": "text", "text": "ok"})), (False, "done"))
        for t in ("AskUserQuestion", "ExitPlanMode"):
            ask = lambda a, u: a("tool_use", {"type": "tool_use", "name": t})
            self.assertEqual(self.claude(ask), (False, "ask"))
            self.assertEqual(self.claude(ask, lambda a, u: u([{"type": "tool_result", "content": "yes"}])), (True, None))
        self.assertEqual(self.claude(lambda a, u: u("[Request interrupted by user]")), (False, None))

    def test_codex(self):
        for last, want in (("task_started", (True, None)), ("task_complete", (False, "done")), ("turn_aborted", (False, None))):
            ev = lambda **p: {"type": "event_msg", "timestamp": stamp(), "payload": p}
            rows = [{"type": "session_meta", "payload": {"id": "1", "source": "cli", "cwd": "/x/p"}},
                    ev(type="token_count", info={"last_token_usage": {"total_tokens": 9}, "model_context_window": 99}), ev(type=last)]
            with open(f"{B.HOME}/.codex/sessions/1/2/3/r.jsonl", "w") as f: f.write("\n".join(map(json.dumps, rows)))
            s, = B.Codex().sessions(); self.assertEqual((s["busy"], s["end"]), want)


    def test_new_claude_chat_before_context(self):
        with open(f"{B.HOME}/.claude/projects/p/new.jsonl", "w") as f:
            json.dump({"type": "user", "timestamp": stamp(), "message": {"content": "hi"}}, f)
        s, = B.Claude().sessions()
        self.assertEqual((s["m"], s["ctx"]), (B.WORKING, -1))

    def test_no_question_on_refusal_or_interruption(self):
        for reason in ("refusal", "max_tokens"):
            self.assertEqual(self.claude(lambda a, u: a(reason)), (False, None))

    def test_codex_settings_do_not_replay_done(self):
        old = datetime.fromtimestamp(time.time() - 90, timezone.utc).isoformat()
        rows = [{"type": "session_meta", "payload": {"id": "1", "source": "cli"}},
                {"type": "event_msg", "timestamp": old, "payload": {"type": "task_complete"}},
                {"type": "event_msg", "timestamp": stamp(), "payload": {"type": "thread_settings_applied"}}]
        p = f"{B.HOME}/.codex/sessions/1/2/3/r.jsonl"
        with open(p, "w") as f: f.write("\n".join(map(json.dumps, rows)))
        s, = B.Codex().sessions()
        self.assertEqual(s["m"], B.IDLE)
        with open(p, "a") as f:
            f.write("\n" + json.dumps({"type": "event_msg", "timestamp": stamp(), "payload": {"type": "task_started"}}))
        s, = B.Codex().sessions()
        self.assertEqual((s["m"], s["ctx"]), (B.WORKING, -1))

    def test_gemini_requires_observed_completion(self):
        g = B.Gemini()
        g.key, g.context = [], lambda cid: (-1, 0, "")
        now = time.time()
        def state(status):
            g.rows = [("chat", "Title", 4, now, status, 0)]
            return g.sessions()[0]["m"]
        self.assertEqual(state("IDLE"), B.IDLE)
        self.assertEqual(state("RUNNING"), B.WORKING)
        self.assertEqual(state("CANCELLED"), B.IDLE)
        self.assertEqual(state("RUNNING"), B.WORKING)
        self.assertEqual(state("IDLE"), B.FINISHED)
        self.assertEqual(state("IDLE"), B.FINISHED)

    def test_state_lifetimes(self):
        self.assertEqual(B.mood_of(True, 899, None), B.WORKING)
        self.assertEqual(B.mood_of(True, 900, None), B.IDLE)
        self.assertEqual(B.mood_of(False, 0, None), B.IDLE)
        self.assertEqual(B.mood_of(False, 29, "done"), B.FINISHED)
        self.assertEqual(B.mood_of(False, 30, "done"), B.IDLE)
        self.assertEqual(B.mood_of(False, 21600, "done"), B.ASLEEP)
        self.assertEqual(B.mood_of(False, 21600, "ask"), B.WAITING)

    def test_question_survives_busy_neighbor_and_row_limit(self):
        ai = B.AI()
        def chat(m, at, title):
            return dict(m=m, at=at, a=0, t=title, u="x", ctx=-1, win=0, model="Opus")
        ai.all[0] = [chat(B.WORKING, i, str(i)) for i in range(1, 11)] + [chat(B.WAITING, 0, "Please choose")]
        snap = ai.snapshot()
        self.assertEqual(snap["ai"][0]["s"], "Your turn")
        self.assertEqual(snap["ses"][0]["t"], "Please choose")
        self.assertEqual(len(snap["ses"]), 7)
        ai.all[0].pop()
        self.assertEqual(ai.snapshot()["ai"][0]["s"], "10 working")
        ai.all[0] = [chat(B.FINISHED, time.time(), "Complete")]
        self.assertEqual(ai.snapshot()["ai"][0]["s"], "Finished")


class Moments(unittest.TestCase):
    def setUp(self): B.CONFIG.clear(); self.al = B.Alerts(); self.t = 1000.0

    def scan(self, after, *chats):
        self.t += after
        self.al.scan([{"id": i, "a": a, "busy": st == "busy", "end": None if st == "busy" else st, "at": at, "t": f"chat {i}"} for i, a, st, at in chats], self.t)
        x = self.al.current(self.t); return x and (x["a"], x["k"], x["t"])

    def test_finished(self):
        self.assertIsNone(self.scan(0, (1, 1, "done", 1)))           # already so at the start
        self.assertIsNone(self.scan(2, (1, 1, "busy", 2)))
        self.assertEqual(self.scan(30, (1, 1, "done", 3)), (1, 0, "chat 1"))
        self.assertIsNotNone(self.scan(14, (1, 1, "done", 3)))
        self.assertIsNone(self.scan(2, (1, 1, "done", 3)))            # goes away, and stays away
        self.assertIsNone(self.scan(2, (1, 1, "done", 3)))

    def test_quick_or_stopped_is_quiet(self):
        self.scan(0, (1, 0, "busy", 1)); self.assertIsNone(self.scan(5, (1, 0, "done", 2)))
        self.scan(1, (1, 0, "busy", 3)); self.assertIsNone(self.scan(99, (1, 0, None, 4)))

    def test_question(self):
        self.assertIsNone(self.scan(0, (1, 0, "ask", 1)))             # already so at the start
        self.scan(1, (1, 0, "busy", 2))
        self.assertEqual(self.scan(1, (1, 0, "ask", 3)), (0, 1, "chat 1"))
        self.assertIsNotNone(self.scan(600, (1, 0, "ask", 3)))        # stays
        self.assertIsNone(self.scan(1, (1, 0, "busy", 4)))            # answered
        self.assertIsNotNone(self.scan(1, (1, 0, "ask", 5)))          # asks again
        self.assertEqual(self.al.dismiss(self.al.n), 0); self.assertIsNone(self.al.dismiss(self.al.n))
        self.assertIsNone(self.scan(1, (1, 0, "ask", 5)))

    def test_question_comes_first_then_the_rest(self):
        self.scan(0, (1, 1, "busy", 1), (2, 0, "busy", 1))
        self.assertEqual(self.scan(30, (1, 1, "done", 2), (2, 0, "ask", 2)), (0, 1, "chat 2"))
        self.assertEqual(self.scan(5, (1, 1, "done", 2), (2, 0, "busy", 3)), (1, 0, "chat 1"))

    def test_settings(self):
        B.CONFIG.update(alert_finished=False, alert_needs_input=False)
        self.scan(0, (1, 1, "busy", 1), (2, 0, "busy", 1)); self.assertIsNone(self.scan(30, (1, 1, "done", 2), (2, 0, "ask", 2)))
        B.CONFIG.update(alert_finished=True, alert_after_seconds=60)
        self.scan(0, (1, 1, "busy", 3)); self.assertIsNone(self.scan(30, (1, 1, "done", 4)))


class Buttons(unittest.TestCase):
    def test_seen(self):
        class R: pass
        r = R(); r.ai = R(); r.ai.alerts = B.Alerts(); done = []
        m = R(); m.handle = lambda c: done.append(c)
        B.log = lambda *a: None
        k = B.Link(None, m, r)
        for open_, want in ((1, [{"cmd": "app", "name": "ChatGPT"}]), (0, [])):
            r.ai.alerts.add({"id": "x", "a": 1, "t": "t"}, "done", time.time()); done.clear()
            k.line(json.dumps({"cmd": "seen", "id": r.ai.alerts.n, "open": open_}).encode())
            self.assertEqual(done, want); self.assertEqual(k.toast, {}); self.assertFalse(r.ai.alerts.active)

    def test_older_firmware_gets_a_message_once(self):
        class S:
            in_waiting = 0
            def __init__(self): self.sent = []
            def write(self, b): self.sent.append(json.loads(b))
            def read(self, n): return b""
        class R:
            def snapshot(self): return {"al": {"id": 1, "a": 0, "k": 1, "t": "Fix it"}}
        for fw, want in ((None, 1), ((1, 3), 1), ((1, 4), 0)):
            k = B.Link(S(), None, R()); k.quiet_until, k.acked, k.fw = 0, 1, fw
            k.step(0); k.step(0)
            self.assertEqual([d["toast"] for d in k.s.sent if "toast" in d], ["Claude needs your answer: Fix it"] * want)


if __name__ == "__main__":
    unittest.main()
