"""When the display dims, and what happens with settings that don't make sense."""
import importlib.util, os, unittest
from datetime import datetime

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
spec = importlib.util.spec_from_file_location("bridge", f"{ROOT}/field04_bridge.py")
B = importlib.util.module_from_spec(spec); spec.loader.exec_module(B)
B.load_config = lambda: B.CONFIG


class Night(unittest.TestCase):
    def at(self, hm, **cfg):
        B.CONFIG.clear(); B.CONFIG.update(cfg)
        return B.night_level(datetime.strptime("2026-01-05 " + hm, "%Y-%m-%d %H:%M"))

    def test_normal_hours(self):
        for hm, want in (("21:59", 100), ("22:00", 40), ("00:00", 40), ("06:59", 40), ("07:00", 100), ("12:00", 100)):
            self.assertEqual(self.at(hm), want, hm)

    def test_settings(self):
        self.assertEqual(self.at("23:00", night=False), 100)
        self.assertEqual(self.at("23:00", night={"brightness": 0}), 0)
        self.assertEqual(self.at("23:00", night={"from": "23:30"}), 100)
        n = {"from": "01:00", "to": "05:00", "brightness": 10}   # not across midnight
        self.assertEqual([self.at(t, night=n) for t in ("00:59", "01:00", "04:59", "05:00")], [100, 10, 10, 100])
        self.assertEqual(self.at("23:00", night={"from": "09:00", "to": "09:00"}), 100)

    def test_bad_settings_stay_bright(self):
        said = []; B.log = lambda *a: said.append(a)
        for n in ({"from": "10pm"}, {"brightness": "low"}, {"to": 7}, "x", True):
            self.assertEqual(self.at("23:00", night=n), 100); self.at("23:00", night=n)
        self.assertEqual(len(said), 5)   # once each


if __name__ == "__main__":
    unittest.main()
