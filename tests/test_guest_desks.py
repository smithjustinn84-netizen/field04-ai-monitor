"""Exercise provider/seat isolation without opening real histories or the desktop helper."""
import io
import json
import os
from pathlib import Path
import tempfile
import time
import unittest
from unittest.mock import Mock, patch

import field04_bridge as B


class GuestDesks(unittest.TestCase):
    def setUp(self):
        home = tempfile.TemporaryDirectory()
        self.addCleanup(home.cleanup)
        for mock in (patch.object(B, "HOME", home.name), patch.object(B, "load_config", return_value={})):
            mock.start()
            self.addCleanup(mock.stop)
        with patch.object(B, "installed", return_value=True):
            self.ai = B.AI()
        self.ai.desktop = None
        self.now = time.time()
        self.count = 0

    def add(self, provider, model, mood=B.WORKING, ctx=23000, source="CLI"):
        self.count += 1
        ident = f"Thread {self.count}"
        row = dict(a=provider, id=f"/private/{ident}", project="Meadow", thread=ident, t=ident, source=source,
                   at=self.now - self.count, m=mood, ctx=ctx, win=100000, model=model, u="", busy=mood == B.WORKING,
                   end="ask" if mood == B.WAITING else None)
        self.ai.all[provider].append(row)
        return row

    def arrangement(self):
        return {d["i"]: d for d in self.ai.snapshot().get("seats", [])}

    def view(self, seat, tab=0, page=0):
        return self.ai.snapshot((seat["a"], tab, page, 21, seat["r"])).get("view")

    def test_families_and_an_unfamiliar_badge(self):
        for name, family in (
                ("claude-sonnet-5-6", "Sonnet"), ("Opus 5.6", "Opus"), ("Fable 5.2", "Fable"),
                ("Haiku 5.5", "Haiku"), ("Gemini Neon (High)", "Neon"), ("Carbon (Low)", "Carbon"),
                ("GPT-6.3 Astra", "Astra"), ("GPT 6.2 Sol", "Sol"), ("GPT-6 Luna", "Luna"),
                ("GPT 6.1 Terra", "Terra"), ("Helium", "Helium"), ("Hydrogen", "Hydrogen"), ("Argon", "Argon"),
                ("Gemini 3.5 Flash Lite", "Flash Lite"), ("Solstice (High)", "Solstice"), ("Kite 9", "Kite 9")):
            self.assertEqual(B.model_name({"model": name}), family)
        for generic in ("Claude", "Codex", "Claude Code", "Claude Desktop", "Antigravity", "Gemini",
                        "<synthetic>", "unknown", "Auto", None, "", "/private/a", "🙂", "(High)"):
            self.assertFalse(B.model_name({"model": generic}))

    def test_no_guesses_or_phantom_extra_models(self):
        self.add(1, "GPT-6.3 Astra")
        self.add(1, "Codex")
        self.add(1, "GPT 6.3 Astra")
        self.add(1, "GPT 6.2 Sol", B.IDLE)
        self.add(1, "Terra", B.FINISHED)
        self.add(2, "Neon (High)")
        self.add(2, "Neon (Low)")
        self.assertFalse(self.arrangement())
        self.add(1, "GPT 6.2 Sol")
        seats = self.arrangement()
        self.assertEqual(seats[0]["n"], "Sol")
        self.assertEqual((seats[1]["n"], seats[1]["s"]), ("", "3 working"))
        self.assertEqual(self.view(seats[1])["active"], 3)

    def test_owner_always_reclaims_even_idle_or_just_finished(self):
        self.add(0, "Opus")
        second = self.add(0, "Sonnet", ctx=39000)
        self.add(1, "Codex", B.IDLE)
        original = self.add(2, "Neon", B.ASLEEP)
        for returning in (B.IDLE, B.WORKING, B.FINISHED, B.WAITING):
            original["m"] = B.ASLEEP
            seats = self.arrangement()
            self.assertEqual([d["n"] for d in seats.values()], ["Opus", "Sonnet"])
            self.assertEqual((seats[2]["c"], seats[2]["w"]), (39, 100))
            self.assertEqual(self.view(seats[2])["rows"][0]["t"], second["thread"])
            original["m"] = returning
            self.assertFalse(self.arrangement())
            self.assertIsNone(self.view(seats[2]))
            self.assertIsNone(self.view(seats[0]))
            combined = self.ai.snapshot((0, 0, 0, 1))["view"]
            self.assertEqual(combined["active"], 2)
            self.assertIn("Sonnet", combined["rows"][1]["src"])

    def test_group_counts_paging_quotas_alerts_and_legacy_views(self):
        self.add(0, "Opus", ctx=6000)
        self.add(1, "Astra")
        for _ in range(9):
            self.add(0, "Sonnet 5.6")
        self.add(0, "Sonnet 5.6", B.IDLE)
        self.add(0, "Opus", B.IDLE)
        self.add(0, "Sonnet", B.WAITING, ctx=77000)
        self.ai.src[0].limits = {"h5": (44, None), "wk": (19, None)}
        self.ai.src[0].read_at = self.now
        self.ai.alerts.scan([], self.now)
        self.ai.alerts.scan(self.ai.all[0], self.now)
        # The existing active Opus lead can keep its seat while Sonnet asks.
        self.ai.all[0][-1]["m"] = B.WORKING
        self.arrangement()
        self.ai.all[0][-1]["m"] = B.WAITING
        snap = self.ai.snapshot()
        self.assertEqual((snap["al"]["a"], snap["al"]["k"]), (0, 1))
        self.assertEqual((snap["ai"][0]["m"], snap["ai"][0]["c"], snap["ai"][0]["h5"]), (B.WAITING, 77, 44))
        home, guest = snap["seats"]
        self.assertEqual((home["s"], home["c"]), ("Working", 6))
        self.assertEqual((guest["s"], guest["c"]), ("Your turn", 77))
        self.assertFalse(any(k in guest for k in ("wk", "h5")))
        self.assertEqual(len(snap["ses"]), 7)
        self.assertEqual(self.ai.shown_app(0), B.APPS[0])
        self.assertEqual(self.view(guest)["active"], 10)
        self.assertEqual(self.view(guest)["rows"][0]["m"], B.WAITING)
        self.assertEqual(len(self.view(guest, page=2)["rows"]), 2)
        self.assertEqual(self.view(guest, tab=1)["recent"], 1)
        self.assertEqual(self.view(home, tab=1)["recent"], 1)
        self.assertEqual(self.ai.snapshot((0, 0, 0, 7))["view"]["active"], 11)
        self.assertNotIn("/private", json.dumps(snap))

    def test_stability_two_visitors_and_true_absence_first(self):
        self.ai.found[2] = -100
        self.add(0, "Opus")
        friend = self.add(0, "Sonnet")
        self.assertEqual(self.arrangement()[2]["n"], "Sonnet")
        self.add(0, "Fable")
        first = self.arrangement()
        self.assertEqual([s["n"] for s in first.values()], ["Opus", "Fable", "Sonnet"])
        friend["at"] += 50
        self.ai.all[0].reverse()
        self.assertEqual(first, self.arrangement())
        self.add(1, "Astra")
        second = self.arrangement()
        self.assertEqual(first[2], second[2])
        self.assertEqual(second[0]["n"], "")
        self.assertEqual(self.view(second[0])["active"], 2)
        self.assertIsNone(self.view(first[0]))
        self.assertIsNone(self.view(first[1]))
        self.assertEqual(self.view(first[2])["active"], 1)
        self.ai.all[0].clear()
        self.assertFalse(self.arrangement())
        self.assertIsNone(self.view(first[2]))

    def test_sidebar_names_stay_at_home_and_never_leak_into_a_guest(self):
        self.add(0, "Opus")
        self.add(0, "Sonnet")
        d = self.ai.desktop = B.ClaudeDesktop()
        d.channel = io.BytesIO()
        d.record(b"W", self.now)
        home, guest = self.ai.snapshot()["seats"]
        self.assertEqual(self.view(guest)["active"], 1)
        self.assertFalse(d.channel.getvalue())
        self.view(home)
        d.observation(b'["W",["Thread 2","Project plan"]]', time.time())
        self.assertEqual({r["t"] for r in self.view(home)["rows"]}, {"Thread 1", "Project plan"})
        self.assertNotIn("Project plan", json.dumps(self.view(guest)))
        self.assertNotIn("Project plan", json.dumps(self.ai.snapshot()))

    def test_link_rejects_bad_routes_and_uses_real_provider(self):
        self.add(2, "Carbon")
        self.add(2, "Neon")
        seat = self.arrangement()[0]
        link = B.Link(Mock(radio=False), Mock(), Mock())
        request = dict(cmd="threads", a=seat["a"], tab=0, p=0, id=23)
        for invalid in (0, -1, False, "test", 2**31):
            link.line(json.dumps(request | {"r": invalid}).encode())
            self.assertIsNone(link.thread_request)
        link.line(json.dumps(request | {"r": seat["r"]}).encode())
        self.assertEqual(link.thread_request, (2, 0, 0, 23, seat["r"]))
        self.assertEqual(self.ai.snapshot(link.thread_request)["view"]["rows"][0]["t"], "Thread 2")
        self.assertNotIn("view", self.ai.snapshot((0, 0, 0, 23, seat["r"])))
        link.line(b'{"cmd":"threads","a":-1}')
        self.assertIsNone(link.thread_request)
        link.mac.handle.assert_not_called()

    def test_gemini_rotates_through_extra_roots_in_budget(self):
        gem = self.ai.src[2]
        rows = [(str(i), "Build", 1, self.now - i, "RUNNING", True) for i in range(15)]
        def context(cid):
            data = (-1, 0, "Carbon" if cid == "14" else "Neon (High)")
            gem.cache[cid] = ([], data)
            return data
        with patch.object(gem, "summaries", return_value=rows), patch.object(gem, "context", side_effect=context) as read:
            for scan in range(5):
                self.ai.all[2] = gem.sessions()
                self.assertEqual(read.call_count, (scan + 1) * 7)
                if scan >= 2:
                    self.assertEqual(self.arrangement()[0]["n"], "Carbon")
                    self.assertEqual(self.arrangement()[2]["s"], "14 working")

    def test_large_codex_turn_matching_and_stale_model_rejection(self):
        codex = self.ai.src[1]
        path = Path(B.HOME) / "large.jsonl"
        source = dict(type="session_meta", payload=dict(id="code", source="cli"))
        context = dict(type="turn_context", payload=dict(turn_id="one", model="gpt-6.3-astra"))
        started = dict(type="event_msg", payload=dict(type="task_started", turn_id="one", started_at=self.now))
        huge = dict(type="response_item", payload=dict(type="output", data="x" * (codex.TAIL + 1)))
        path.write_text("\n".join(map(json.dumps, (source, started, context, huge))))
        for turn in (None, ("one", "inProgress", self.now, None), ("other", "inProgress", self.now, None)):
            record = codex.parse(path)
            self.assertNotIn("model", record)
            codex.activity(path, os.path.getsize(path), record, turn)
            self.assertEqual(record.get("model"), None if turn and turn[0] == "other" else "gpt-6.3-astra")
        started["payload"]["turn_id"] = "two"
        path.write_text("\n".join(map(json.dumps, (source, context, started))))
        self.assertFalse(codex.parse(path).get("model"))

    def test_claude_turn_change_has_no_guessed_model_before_first_response(self):
        path = Path(B.HOME) / "claude.jsonl"
        def record(kind, **details):
            return json.dumps(dict(type=kind, timestamp="2026-01-01T12:00:00Z", message=details))
        opus = record("assistant", model="claude-opus-5-6", usage={"input_tokens": 47})
        user = record("user", content="Start again")
        result = record("user", content=[{"type": "tool_result"}])
        sonnet = record("assistant", model="claude-sonnet-5-6")
        for lines, name, ctx in (((opus, user), "", -1), ((opus, result), "Opus", 47),
                                 ((opus, user, sonnet), "Sonnet", -1)):
            path.write_text("\n".join(lines))
            chat = self.ai.src[0].parse(path)
            self.assertEqual((B.model_name(chat), chat["ctx"]), (name, ctx))

    def test_three_seat_wire_budget_including_titles_and_padding(self):
        self.ai.office.serial = 2000000000
        for i in range(15):
            row = self.add(0, ("Red", "Green", "Blue")[i % 3] + '"' * 24, ctx=1000000)
            row.update(t='"'*80, u='"'*70, thread='"'*200, project='"'*100, source='"'*80)
        data = self.ai.snapshot((0, 0, 0, 65535))
        self.assertEqual(len(data["seats"]), 3)
        self.assertEqual(len(data["view"]["rows"]), 4)
        data.update(q=999999999, dim=100, time="20:23", date="Wednesday 30 September",
                    ctl=dict(mt='"'*63, ma='"'*47, vol=100, mut=0, mic=100, mm=1, mp=1, caf=1, bri=100),
                    mac=dict(cpu=100, ram=100, dsk=100, bat=100, rt="100/100 GB", ac=1, up=5000, dn=10000,
                             top=[['"'*27, 100]]*4), al=dict(id=12345, a=2, k=1, t='"'*63), toast='"'*60, ok=True)
        self.assertLessEqual(len(json.dumps(data, separators=(",", ":"), ensure_ascii=False).encode())+1, 8191)


if __name__ == "__main__":
    unittest.main()
