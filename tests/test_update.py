"""Board updates, end to end: the real bridge code talks to the real ota.cpp, running in a stand-in board."""
import glob, hashlib, importlib.util, json, os, re, subprocess, sys, tempfile, unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
spec = importlib.util.spec_from_file_location("bridge", f"{ROOT}/field04_bridge.py")
B = importlib.util.module_from_spec(spec); spec.loader.exec_module(B)
FAKE = os.environ["FAKE_BOARD"]


def image(version, size=300_001):
    b = bytearray(b"\xe9" + bytes(11) + b"\x09\0" + os.urandom(size)); t = b"\0field04-ai " + version.encode() + b"\0"
    b[5000:5000 + len(t)] = t
    return bytes(b) + hashlib.sha256(b).digest()


class Port:
    """The stand-in board behind the few serial-port methods the bridge uses."""
    def __init__(self, d, cut=None):
        self.p = subprocess.Popen([FAKE, d], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        os.set_blocking(self.p.stdout.fileno(), False)
        self.left, self.in_waiting = cut, 0

    def write(self, b):
        if self.left is not None:
            self.left -= 1
            if self.left < 0:
                self.p.kill(); raise B.serial.SerialException("unplugged")
        try:
            self.p.stdin.write(b); self.p.stdin.flush()
        except BrokenPipeError:
            raise B.serial.SerialException("gone") from None

    def read(self, _):
        r = self.p.stdout.read()
        if r is None:
            B.time.sleep(0.0005)
        elif r == b"" and self.p.poll() is not None:
            raise B.serial.SerialException("gone")
        return r or b""

    def close(self):
        self.p.kill(); self.p.communicate()


class Updates(unittest.TestCase):
    def setUp(self):
        t = tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup); self.d = t.name
        B.TRIES = f"{self.d}/tries"; B.CONFIG.clear(); B.load_config = lambda: B.CONFIG
        self.logs = []; B.log = lambda *a: self.logs.append(" ".join(map(str, a)))
        self.board("1.3")

    def board(self, version):
        for s in "01":
            with open(f"{self.d}/slot{s}", "wb") as f: f.write(image(version))
        with open(f"{self.d}/boot", "w") as f: f.write("0 0")

    def connect(self, bundled, cut=None):
        """One USB connection, up to the end of the update check. Returns the link."""
        s = Port(self.d, cut)
        try:
            k = B.Link(s, None, None)
            k.send({}); end = B.time.time() + 5
            while not k.acked and B.time.time() < end: k.pump(0.02)   # a newly built program can be slow to start
            k.check_board(bundled)
            return k
        except B.UpdateFailed as e:
            self.logs.append(f"stopped: {e}")
        except B.serial.SerialException:
            self.logs.append("link lost")
        finally:
            s.close()

    def boot(self):
        with open(f"{self.d}/boot") as f: return f.read()

    def test_updates_then_keeps_it(self):
        new = image("1.4")
        self.connect((B.version_of("field04-ai 1.4"), new))
        with open(f"{self.d}/slot1", "rb") as f: self.assertEqual(f.read(), new)
        self.assertEqual(self.boot(), "1 1")
        k = self.connect(((1, 4), new))
        self.assertEqual(self.boot(), "1 0"); self.assertEqual(k.fw, (1, 4))
        self.assertIn("updated to 1.4", k.toast["toast"]); self.assertFalse(os.path.exists(B.TRIES))
        self.assertEqual(self.connect(((1, 4), new)).toast, {})

    def test_leaves_alone(self):
        for have, new, conf in (("1.3", "1.3", {}), ("2.0", "1.4", {}), ("1.3", "1.4", {"update_board": False})):
            self.board(have); B.CONFIG.clear(); B.CONFIG.update(conf)
            self.connect((B.version_of(f"field04-ai {new}"), image(new)))
            self.assertEqual(self.boot(), "0 0"); self.assertFalse(os.path.exists(B.TRIES))
        self.connect(None)

    def test_old_firmware_only_gets_a_hint(self):
        self.board("1.2")
        k = self.connect(((1, 4), image("1.4")))
        self.assertIn("field04 flash", k.toast["toast"]); self.assertEqual(self.boot(), "0 0")

    def test_bad_firmware_goes_back_and_stops_after_three_tries(self):
        bad = image("9.9")
        for _ in range(3):
            self.connect(((9, 9), bad))
            self.assertEqual(self.boot(), "1 1")
            s = Port(self.d); s.p.wait(5); s.close()  # crashes as it starts
        k = self.connect(((9, 9), bad))
        self.assertEqual(k.fw, (1, 3)); self.assertEqual(self.boot(), "0 0"); self.assertIn("didn't work", self.logs[-1])

    def test_unplugged_partway(self):
        self.connect(((1, 4), image("1.4")), cut=20)
        self.assertIn("link lost", self.logs); self.assertEqual(self.boot(), "0 0")
        self.connect(((1, 4), image("1.4")))  # and the second try works
        self.assertEqual(self.boot(), "1 1")

    def test_board_rejects(self):
        open(f"{self.d}/fail-check", "w").close()
        self.connect(((1, 4), image("1.4")))
        self.assertIn("stopped: it failed its check", self.logs); self.assertEqual(self.boot(), "0 0")
        s = Port(self.d); k = B.Link(s, None, None)
        for msg, why in (({"ota": "data", "at": 0, "b": "AAAA"}, "not updating"), ({"ota": "begin", "size": 9 << 20}, "doesn't fit"), ({"ota": "begin"}, "doesn't fit")):
            with self.assertRaisesRegex(B.UpdateFailed, why): k.ask(msg)
        k.ask({"ota": "begin", "size": 10})
        with self.assertRaisesRegex(B.UpdateFailed, "damaged"): k.ask({"ota": "data", "at": 3, "b": "AAAA"})
        s.close()
        for bad in ("AA*A", "A" * 6000, ""):
            s = Port(self.d); k = B.Link(s, None, None); k.ask({"ota": "begin", "size": 5000})
            with self.assertRaisesRegex(B.UpdateFailed, "damaged"): k.ask({"ota": "data", "at": 0, "b": bad})
            s.close()

    def test_firmware_file(self):
        p, good = f"{self.d}/f", image("1.4")
        for b, ok in ((good, True), (good[:-1], False), (good[:9000] + b"x" + good[9001:], False), (b"", False), (b"\x01" + good[1:], False)):
            with open(p, "wb") as f: f.write(b)
            self.assertEqual(B.load_firmware(p), ((1, 4), good) if ok else None)
        self.assertIsNone(B.load_firmware(f"{self.d}/none"))
        built = f"{ROOT}/firmware/.pio/build/field04/firmware.bin"
        with open(f"{ROOT}/firmware/src/main.cpp") as f: v = re.search(r'#define FW "(.*)"', f.read())[1]
        self.assertEqual(B.load_firmware(built)[0], B.version_of(v))  # the real one


if __name__ == "__main__":
    unittest.main()
