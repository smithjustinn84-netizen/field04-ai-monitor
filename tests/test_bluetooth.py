"""Bluetooth without a radio: the real bridge code talks to the real wireless.cpp."""
import importlib.util, json, os, subprocess, sys, tempfile, time, unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
spec = importlib.util.spec_from_file_location("bridge", f"{ROOT}/field04_bridge.py")
B = importlib.util.module_from_spec(spec); spec.loader.exec_module(B)
B.MAC = True   # Bluetooth is only offered on a Mac, but these tests run anywhere
FAKE = os.environ["FAKE_RADIO"]
KEY, OTHER = bytes(range(32)), bytes(32)


class Board:
    def __init__(self, key=KEY, size=185):
        self.size, self.p = size, subprocess.Popen([FAKE, key.hex(), str(size)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
        self.id = self.p.stdout.readline().strip()

    def open(self, key=KEY):
        self.p.stdin.write("open\n"); m = B.Private(key)
        self.put(m.hello())
        return m

    def chunks(self, b):
        n = self.size - 1
        return [bytes([i + n >= len(b)]) + b[i:i + n] for i in range(0, len(b), n)]

    def put(self, b):
        for c in self.chunks(b): self.raw(c)

    def raw(self, c):
        self.p.stdin.write(c.hex() + "\n"); self.p.stdin.flush()

    def get(self):
        s = self.p.stdout.readline().strip()
        return s if s == "drop" else bytes.fromhex(s)

    def read(self, m):
        while (r := m.feed(self.get())) is None: pass
        return r

    def close(self):
        self.p.kill(); self.p.communicate()


class Conversation(unittest.TestCase):
    def board(self, *a):
        b = Board(*a); self.addCleanup(b.close); return b

    def ready(self, b):
        m = b.open(); self.assertEqual(b.read(m), b""); return m

    def ask(self, b, m, d):
        b.put(m.seal(json.dumps(d, ensure_ascii=False).encode())); return json.loads(b.read(m))

    def test_talks(self):
        for size in (20, 185, 512):
            b = self.board(KEY, size); m = self.ready(b)
            self.assertEqual(b.id, B.board_id(KEY))
            for q, n in enumerate((0, 1, 150, 3000, 8100)):
                self.assertEqual(self.ask(b, m, {"q": q, "x": "é" * (n // 2)})["q"], q)

    def test_too_long(self):
        b = self.board(); m = self.ready(b)
        b.put(m.seal(b"x" * 8192)); self.assertEqual(b.get(), "drop")

    def test_only_the_cable_can_do_these(self):
        b = self.board(); m = self.ready(b)
        for d in ({"ota": "begin", "size": 10}, {"key": "00" * 32}, {"key": ""}, {"shot": True}):
            self.assertEqual(self.ask(b, m, d)["why"], "only over USB")
        self.assertEqual(self.ask(b, m, {"q": 1})["q"], 1)

    def test_a_stranger_gets_nothing(self):
        b = self.board(); m = b.open(OTHER)
        with self.assertRaises(B.Untrusted): b.read(m)
        m.keys = OTHER, OTHER
        b.put(m.seal(b'{"q":1}')); self.assertEqual(b.get(), "drop")
        for first in (b'{"q":1}', b"\1" + bytes(15), b"\1" + bytes(17), b"\2" + bytes(16), b""):
            b.p.stdin.write("open\n"); b.raw(b"\1" + first); self.assertEqual(b.get(), "drop")
            b.raw(b"\1" + m.hello()); self.assertEqual(b.get(), "drop")  # no second try on the same connection
        self.ready(b)

    def test_another_board_gets_nothing(self):
        b = self.board(OTHER); m = b.open(KEY)
        self.assertNotEqual(b.id, B.board_id(KEY))
        with self.assertRaisesRegex(B.Untrusted, "this Mac's key"): b.read(m)

    def test_damage_repeats_and_gaps(self):
        def fails(tamper):
            b = self.board(); m = self.ready(b); self.assertEqual(self.ask(b, m, {"q": 1})["q"], 1)
            for c in tamper(b, m): b.raw(c)
            self.assertEqual(b.get(), "drop")
            b.put(m.seal(b'{"q":9}')); self.assertEqual(b.get(), "drop")
        def flip(b, m): c = bytearray(m.seal(b'{"q":2}')); c[3] ^= 1; return b.chunks(bytes(c))
        def lost(b, m): c = b.chunks(m.seal(b'{"x":"' + b"y" * 900 + b'"}')); return c[:2] + c[3:]
        def skipped(b, m): m.seal(b"{}"); return b.chunks(m.seal(b'{"q":3}'))
        def plain(b, m): return [b'\1{"q":2}']
        def kind(b, m): return [b"\7" + m.seal(b"{}")]
        for t in (flip, lost, skipped, plain, kind): fails(t)
        b = self.board(); m = self.ready(b); one = m.seal(b'{"q":1}')
        b.put(one); b.read(m); b.put(one); self.assertEqual(b.get(), "drop")   # repeated
        m = self.ready(b); b.put(one); self.assertEqual(b.get(), "drop")       # from an earlier connection
        m = self.ready(b); b.put(m.seal(b'{"q":1}')); c = b.get()
        self.assertTrue(m.feed(c))
        with self.assertRaises(B.Untrusted): m.feed(c)                          # and the same the other way


class Bridge(unittest.TestCase):
    """The whole Mac side, with the bleak package swapped for tests/stub/bleak."""
    def setUp(self):
        t = tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup); self.d = t.name
        self.logs = []; B.log = lambda *a: self.logs.append(" ".join(map(str, a)))
        B.CONFIG = {"bluetooth": True}; B.load_config = lambda: B.CONFIG
        # The radio process loads its key from beside the program, so it gets its own copy of the program.
        with open(f"{ROOT}/field04_bridge.py") as f, open(f"{self.d}/field04_bridge.py", "w") as g: g.write(f.read())
        B.KEY_FILE = f"{self.d}/.bluetooth-key"; B.__file__ = f"{self.d}/field04_bridge.py"
        os.environ |= {"PYTHONPATH": f"{ROOT}/tests/stub{os.pathsep}{ROOT}", "BOARD_KEY": KEY.hex()}
        with open(B.KEY_FILE, "w") as f: f.write(KEY.hex())
        self.air = B.Radio(); self.addCleanup(self.air.stop)

    def port(self, seconds=15):
        end = time.time() + seconds
        while time.time() < end:
            p = self.air.poll()
            if p: self.addCleanup(p.close); return p
            time.sleep(0.05)

    def test_connects_and_runs(self):
        class R: snapshot = lambda _: {"time": "10:00"}
        p = self.port(); k = B.Link(p, None, R())
        k.quiet_until = 0; t = time.time()
        for _ in range(20): k.step(0.01)
        self.assertEqual((k.acked, k.bad, k.q), (20, 0, 20)); self.assertLess(time.time() - t, 5)
        self.assertEqual((k.fw, k.bt), ((1, 7), B.board_id(KEY)))
        pid = p.p.pid; p.close()
        with self.assertRaises(OSError): os.kill(pid, 0)

    def test_buttons(self):
        class R: snapshot = lambda _: {"press": "sleep"}
        class M:
            got = []
            def handle(self, m): self.got.append(m["cmd"])
        k = B.Link(self.port(), M(), R()); k.quiet_until = 0
        k.step(0.01); self.assertEqual(M.got, ["sleep"])

    def test_lost_connection(self):
        k = B.Link(self.port(), None, None); cut = f"{KEY.hex()}.cut"
        open(cut, "w").close(); self.addCleanup(os.remove, cut)
        k.send({})
        with self.assertRaisesRegex(B.serial.SerialException, "lost"): k.pump(5)

    def test_only_when_wanted(self):
        B.CONFIG = {}; self.assertIsNone(self.air.poll()); self.assertIsNone(self.air.port)
        B.CONFIG = {"bluetooth": True}; os.remove(B.KEY_FILE); self.air.poll(); self.assertIsNone(self.air.port)

    def test_someone_elses_board_is_ignored(self):
        os.environ["BOARD_KEY"] = OTHER.hex()
        self.assertIsNone(self.port(2)); self.assertEqual(self.logs, [])

    def test_missing_part_backs_off(self):
        os.environ["PYTHONPATH"] = ROOT
        with open(f"{self.d}/bleak.py", "w") as f: f.write("raise ImportError(name='bleak')")
        self.assertIsNone(self.port(4)); self.assertEqual(len(self.logs), 1); self.assertIn("missing (bleak)", self.logs[0])
        self.assertGreater(self.air.fails, 0)


class Cable(unittest.TestCase):
    """Giving the board its key over USB."""
    class Port:
        in_waiting = 0
        def __init__(self, fw="1.7", bt="", works=True): self.fw, self.bt, self.works, self.keys, self.out, self.dead = fw, bt, works, [], b"", False
        def restart(self): self.dead, self.out = False, b""; self.bt = (B.board_id(bytes.fromhex(self.keys[-1])) if self.works else "failed") if self.keys[-1] else ""
        def write(self, b):
            if self.dead: raise B.serial.SerialException("restarting")
            m = json.loads(b); a = {"evt": "ack", "q": m["q"], "fw": f"field04-ai {self.fw}", "ota": 1}
            if "key" in m:
                self.keys.append(m["key"]); self.dead = True; a = {"evt": "key", "ok": True}
            elif self.fw >= "1.7": a["bt"] = self.bt
            self.out += json.dumps(a).encode() + b"\n"
        def read(self, _): b, self.out = self.out, b""; b or time.sleep(0.001); return b

    def setUp(self):
        t = tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup)
        B.KEY_FILE = f"{t.name}/k"; self.logs = []; B.log = lambda *a: self.logs.append(" ".join(map(str, a)))
        B.load_config = lambda: B.CONFIG

    def run_link(self, port, on):
        B.CONFIG = {"bluetooth": on} if on is not None else {}
        class R: snapshot = lambda _: {}
        k = B.Link(port, None, R()); k.quiet_until = 0
        try:
            for _ in range(4): k.step(0.01)
        except B.serial.SerialException: port.restart()
        return port

    def test_on_and_off(self):
        p = self.run_link(self.Port(), True)
        self.assertEqual(p.keys, [B.load_key().hex()]); self.assertEqual(os.stat(B.KEY_FILE).st_mode & 0o777, 0o600)
        self.assertNotIn("unplug", " ".join(self.logs))           # not before Bluetooth is known to work
        self.assertEqual(len(self.run_link(p, True).keys), 1)   # already has it
        self.assertEqual(sum("unplug the cable" in x for x in self.logs), 1)
        self.assertEqual(self.run_link(p, False).keys[1:], [""]); self.assertFalse(os.path.exists(B.KEY_FILE))
        self.assertNotIn(p.keys[0], " ".join(self.logs))

    def test_never_unasked(self):
        self.assertEqual(self.run_link(self.Port(), None).keys, []); self.assertFalse(os.path.exists(B.KEY_FILE))
        self.assertEqual(self.run_link(self.Port(bt="someone else's"), None).keys, [])

    def test_moves_to_this_mac(self):
        self.assertEqual(len(self.run_link(self.Port(bt="someone else's"), True).keys), 1)

    def test_older_or_failed_board(self):
        self.assertEqual(self.run_link(self.Port(fw="1.6"), True).keys, []); self.assertIn("1.7", self.logs[0]); self.assertEqual(len(self.logs), 1)
        self.logs.clear(); p = self.run_link(self.Port(works=False), True); self.run_link(p, True)
        self.assertEqual(len(p.keys), 1); self.assertIn("couldn't start Bluetooth", self.logs[-1]); self.assertNotIn("unplug", " ".join(self.logs))


if __name__ == "__main__":
    unittest.main()
