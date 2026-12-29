"""The Linux and Windows parts, run on those systems. None has a board, and a test machine may have no sound or screen."""
import json, os, sys, tempfile, unittest

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import field04_bridge as B
import field04_pc as pc


class Pc(unittest.TestCase):
    def test_readings(self):
        m = pc.computer(); r = B.Readings(m)
        c = m.controls(); self.assertIn("bri", c); print("controls:", c)
        pc.busiest(); sum(range(20_000_000)); top = B.top_apps()["top"]; print("top:", top); self.assertTrue(top)
        self.assertEqual(set(B.now_playing()), {"mt", "ma", "mp"})
        r.update(c | B.now_playing() | {"top": top}); r.ai.scan(); s = r.snapshot()
        self.assertEqual(s["pc"], 1); self.assertGreater(s["mac"]["dsk"], 0); json.dumps(s)

    def test_every_button_answers(self):
        """Without the hardware, each must say so rather than fail."""
        m = pc.computer()
        for c in ({"cmd": "vol", "val": 30}, {"cmd": "mic", "val": 30}, {"cmd": "mute"}, {"cmd": "mic_mute"}, {"cmd": "bright", "delta": 1},
                  {"cmd": "media", "act": "playpause"}, {"cmd": "app", "name": "calc"}, {"cmd": "nonsense"}, {"cmd": "sys", "act": "nonsense"},
                  {"cmd": "notify", "title": "a'b", "msg": "$(x)"}, {"cmd": "sys", "act": "plain_paste"}, {"cmd": "sys", "act": "hide_others"}):
            r = m.handle(c); print(c, "->", r); self.assertTrue(r is None or (isinstance(r[0], str) and isinstance(r[1], bool)))
        for _ in range(2):
            print(m.handle({"cmd": "sys", "act": "caffeinate"}), m.caffeinated())
        self.assertFalse(m.caffeinated())

    def test_apps(self):
        for i in range(3): self.assertIsInstance(B.installed(i), bool)
        self.assertFalse(pc.computer().open_app("No Such App"))

    def test_one_at_a_time(self):
        with tempfile.TemporaryDirectory() as d:   # not the usual place, where an installed bridge may hold it
            self.addCleanup(setattr, tempfile, "tempdir", tempfile.tempdir); tempfile.tempdir = d
            self.one_at_a_time()

    def one_at_a_time(self):
        a = B.only_one()
        with self.assertRaises(SystemExit): B.only_one()
        a.close()


@unittest.skipUnless(sys.platform == "linux", "Linux only")
class LinuxOutputs(unittest.TestCase):
    """What the Linux sound tools print, for a test machine that has none."""
    def test_sound(self):
        m, real, which = pc.Linux(), pc.run, pc.shutil.which
        self.addCleanup(lambda: (setattr(pc, "run", real), setattr(pc.shutil, "which", which)))
        pc.shutil.which = lambda n: n == "wpctl"
        for out, want in (("Volume: 0.45", (45, False)), ("Volume: 1.20 [MUTED]", (100, True)), (None, None)):
            pc.run = lambda *a, **k: out
            self.assertEqual(m.level("out"), want)
        pc.shutil.which = lambda n: None
        pc.run = lambda *a, **k: "Mute: yes" if "mute" in a[1] else "Volume: front-left: 29491 /  45% / -20.81 dB,   front-right: 29491 /  45%"
        self.assertEqual(m.level("mic"), (45, True))


if __name__ == "__main__":
    unittest.main()
