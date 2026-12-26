"""Synthetic SC2PAIR controls. No game process, recordings or player data."""
from contextlib import redirect_stderr, redirect_stdout
import io
import json
from pathlib import Path
import tempfile
import unittest

from check_opening_probe import compare, main, parse


def trace(first=1, early=1, late=9, prefix=""):
    lines = ["SEED 42", "S 1 ARMY_3 1 1 5 true ", "S 2 ARMY_4 2 1 6 false Normal",
             "SCENE /maps/test/test.scmap normal - visible 200 Off"]
    tick = first
    while True:
        for side, uid in ((1, 7), (2, 8)):
            lines.append(f"U {tick} {side} {uid} test{side} 3.000000 4.000000 5.000000 "
                         "90.000000 100.000000 0.900000 BuGu")
            lines.append(f"E {tick} {side} 1 20.000000 40.000000 1.000000 0.500000 0.600000")
        lines.append(f"T {tick}")
        if tick >= 1000:
            break
        tick += early if tick < 90 else late
    lines.append(f"END {tick}")
    return "\n".join(prefix + "SC2PAIR " + row for row in lines) + "\n"


class OpeningTests(unittest.TestCase):
    pc = trace(prefix="info: ")
    native = trace()

    def edit(self, old, new):
        self.assertIn(old, self.native)
        return self.native.replace(old, new, 1)

    def test_companion_tick(self):
        rows = [line.replace("SC2PAIR ", "SC2MOTION ").replace(" 603", " 609")
                for line in trace().splitlines() if " 603" in line]
        self.assertEqual(len(rows), 5)
        base = trace()
        companion = "\n".join(rows) + "\n"
        observed = base + "SC2MOTION T 115 13\n" + companion
        self.assertEqual(compare(observed, observed)["status"], "match")
        changed = base + companion.replace(" 4.000000 ", " 4.000001 ")
        result = compare(observed, changed)
        self.assertEqual(result["status"], "different")
        ai = result["tick_609"]["ai"]
        self.assertTrue(ai["roster_equal"] and ai["economy_equal"])
        self.assertIn("positions", ai["differences"])
        for bad in (base, observed + companion, base + "\n".join(rows[:-1]),
                    base + companion.replace("U 609", "U 610")):
            with self.assertRaises(ValueError):
                compare(bad, observed)

    def test_exact(self):
        result = compare("unrelated log entry\n" + self.pc, self.native)
        self.assertEqual(result["status"], "match")
        self.assertEqual(result["matched_ticks"], 192)
        self.assertIsNone(result["first_different_tick"])
        for side in ("human", "ai"):
            for count in result[side]["categories"].values():
                self.assertEqual(count, dict(matched=192, different=0, unpaired=0, first=None))

    def test_reject_bad_headers(self):
        for old, new in (("SEED 42", "SEED -"), ("SEED 42", "SEED 42\nSC2PAIR SEED 42"),
                         ("S 2", "S 1"), ("ARMY_4", "ARMY_3"), ("false Normal", "true Normal"),
                         ("true ", "false Easy"), ("false Normal", "false "), ("false Normal", "false nil"),
                         ("true \n", "true\n"), ("SCENE /maps/test/test.scmap", "SCENE -"),
                         ("visible 200", "visible"), ("200 Off", "200 -")):
            with self.subTest(old=old, new=new), self.assertRaises(ValueError):
                parse(self.edit(old, new))

    def test_incompatible_configuration(self):
        for old, new, field in (("SEED 42", "SEED 43", "seed"), ("ARMY_3", "ARMY_1", "seats.1.army"),
                                ("1 1 5 true", "1 2 5 true", "seats.1.team"),
                                ("2 1 6 false", "3 1 6 false", "seats.2.faction"),
                                ("5 true", "7 true", "seats.1.color"),
                                ("Normal", "Hard", "seats.2.personality"),
                                ("test.scmap", "other.scmap", "scene.map"),
                                ("normal -", "normal locked", "scene.team_lock"),
                                ("normal -", "other -", "scene.victory"),
                                ("visible", "hidden", "scene.fog"),
                                ("200 Off", "250 Off", "scene.unit_cap"),
                                ("200 Off", "200 On", "scene.prebuilt_units")):
            with self.subTest(field=field):
                report = compare(self.pc, self.edit(old, new))
                self.assertEqual(report["status"], "incompatible")
                self.assertNotIn("matched_ticks", report)
                self.assertEqual(report["configuration_differences"][0]["field"], field)

    def test_structural_failures(self):
        unit = self.native.splitlines()[4]
        economy = self.native.splitlines()[5]
        for old, new in ((unit, ""), (unit, unit+"\n"+unit), ("2 8 test2", "2 7 test2"),
                         ("9 1 7 test1", "9 1 7 nil"), ("BuGu", "MoMo"), ("BuGu", ""),
                         ("5.000000", "-"), ("40.000000", "nan"), ("0.600000", "0.6"),
                         (economy, ""), (economy, economy+"\n"+economy),
                         ("E 1 2 1", "E 1 2 3"), ("E 1 2 1", "E 1 1 1"),
                         ("U 2 2", "U 3 2"), ("T 1\n", "T 2\n"), ("T 1\n", ""),
                         ("END 1008", "END 999"), ("END 1008", "END 1008\nSC2PAIR T 1008"),
                         ("SC2PAIR END 1008", "")):
            with self.subTest(old=old, new=new), self.assertRaises(ValueError):
                parse(self.edit(old, new))
        block = "\n".join(self.native.splitlines()[9:14]) + "\n"
        for replacement in ("", block*2):
            with self.assertRaises(ValueError):
                parse(self.edit(block, replacement), measure=True)

    def test_concrete_fields(self):
        changed = self.native.replace("E 31 2 1 20.000000", "E 31 2 1 20.000001")
        row = next(line for line in changed.splitlines() if "U 40 2 " in line)
        changed = changed.replace(row, row.replace("4.000000", "1.000000")
                                   .replace("100.000000", "99.000000")
                                   .replace("0.900000 BuGu", "1.000000 ."))
        report = compare(self.pc, changed)
        self.assertEqual(report["status"], "different")
        self.assertEqual(report["first_different_tick"], 31)
        self.assertEqual(report["matched_ticks"], 190)
        self.assertEqual(report["human"]["matched_ticks"], 192)
        stats = report["ai"]["categories"]
        self.assertEqual(stats["economy"]["first"],
                         dict(tick=31, field="mass", pc="20.000000", x64="20.000001"))
        for key, field in (("positions", "y"), ("health", "max_hp"),
                           ("progress", "progress"), ("unit_state", "state")):
            self.assertEqual(stats[key]["first"]["field"], field)
            self.assertEqual(stats[key]["first"]["unit"], 8)
            self.assertEqual(stats[key]["matched"], 191)

    def test_missing_or_reused_id_does_not_silently_match(self):
        for replacement in ("2 9 test2", "2 8 another"):
            result = compare(self.pc, self.edit("2 8 test2", replacement))
            details = result["ai"]["categories"]
            self.assertEqual(details["roster"]["first"]["unit"], 8)
            for key in ("positions", "health", "progress", "unit_state"):
                self.assertEqual(details[key]["unpaired"], 1)
                self.assertEqual(details[key]["matched"], 191)

    def test_cadence_measurement_is_not_a_pass(self):
        alternate = trace(1, 2, 10, "info: ")
        with self.assertRaises(ValueError):
            compare(alternate, self.native)
        with self.assertRaises(ValueError):
            compare(trace(first=81), self.native, measure=True)
        report = compare(alternate, self.native, measure=True)
        self.assertEqual(report["status"], "measurement")
        self.assertEqual(report["compared_ticks"], report["matched_ticks"])
        self.assertTrue(report["cadence"]["pc_only"])
        self.assertTrue(report["cadence"]["x64_only"])
        self.assertEqual(compare(self.pc, self.native, measure=True)["status"], "measurement")

    def test_cli_protects_evidence(self):
        with tempfile.TemporaryDirectory() as name, redirect_stdout(io.StringIO()), redirect_stderr(io.StringIO()):
            pc, native, report = (Path(name) / item for item in ("pc.log", "test.log", "test.json"))
            pc.write_text(self.pc, encoding="utf-8")
            native.write_text(self.native, encoding="utf-8")
            args = [str(pc), str(native)]
            self.assertEqual(main([str(pc), str(pc)]), 2)
            self.assertEqual(main(args + ["--report", str(report)]), 0)
            self.assertEqual(json.loads(report.read_text())["status"], "match")
            self.assertEqual(main(args + ["--report", str(report)]), 2)
            self.assertEqual(main(args + ["--measure-cadence"]), 3)
            native.write_text(self.edit("test1", "new"), encoding="utf-8")
            self.assertEqual(main(args), 1)
            native.write_text(self.edit("SEED 42", "SEED 2"), encoding="utf-8")
            self.assertEqual(main(args), 2)


if __name__ == "__main__":
    unittest.main()
