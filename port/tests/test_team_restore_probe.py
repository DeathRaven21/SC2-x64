"""Validate complete team observations, including a defeated local player."""
import unittest

from check_team_restore_probe import compare
from check_trial import MAP


def fixture(start=5900):
    pc = ["Map loader " + MAP, "OnPostLoad", f"SC2LAB LOAD {start}", f"SC2LAB UI {start}"]
    x64 = ["map SC2_MP_001 seed 73531 seats 8", f"restored tick {start} armies 8 view 100 team"]
    for tick in range(start, start + 161):
        a = f"SC2TEAMS U {tick} 2 1048576 ucl0001 10 2 3 0 0 1 1800 0"
        b = f"SC2TEAMS U {tick} 8 7340061 uca0021 2 4 6 1 0 0 20 1 Guard 2 3 4"
        total = f"SC2TEAMS T {tick} 8 2"
        pc.extend([b, a, total])
        x64.extend([a, b, total])
    pc.extend([f"SC2TEAMS END {start+161}", f"SC2LAB FINISH {start+171}", "CloseConnector"])
    x64.append(f"SC2TEAMS END {start+161}")
    return "\n".join(pc), "\n".join(x64)


class TeamRestoreTests(unittest.TestCase):
    def test_late_save_has_its_own_launch_header(self):
        pc, x64 = fixture(18010)
        with self.assertRaises(ValueError):
            compare(pc, x64)
        late = x64.replace("seed 73531", "seed 123869704")
        self.assertEqual(compare(pc, late)["status"], "match")
        rows = pc.splitlines()
        rows[4:6] = ["info: SC2TEAMBATCH 2 " + "|".join(rows[4:6])]
        batched = "\n".join(rows)
        self.assertEqual(compare(batched, late), compare(pc, late))
        with self.assertRaises(ValueError):
            compare(batched.replace("BATCH 2 ", "BATCH 3 "), late)
        with self.assertRaises(ValueError):
            compare(batched.replace("|SC2TEAMS U", "|SC2TEAMS T"), late)
        with self.assertRaises(ValueError):
            compare(pc, late.replace("SC2TEAMS T 18170", "missing"))
        original, other = fixture()
        with self.assertRaises(ValueError):
            compare(original, other.replace("seed 73531", "seed 123869704"))

    def test_ignores_iteration_order(self):
        for tick in (2250, 4180, 5900):
            pc, native = fixture(tick)
            result = compare(pc, native.replace("\n", "\r\n"))
            self.assertEqual(result["status"], "match")
            self.assertEqual(result["unit_samples"], {"pc": 322, "x64": 322})

    def test_exact_fields(self):
        pc, x64 = fixture()
        for label, before, after in (("position", "10 2 3", "10.000001 2 3"),
                                     ("velocity", "0 0 1", "0 0 0.999999"),
                                     ("health", "1800", "1799.9"),
                                     ("blueprint", "uca0021", "uca0022"),
                                     ("queue", "1 Guard 2 3 4", "0")):
            with self.subTest(field=label):
                report = compare(pc, x64.replace(before, after, 1))
                self.assertEqual(report["status"], "different")
                self.assertEqual(report["first_difference"], 5900)
                self.assertEqual(report["changes"][label]["count"], 1)
        changed = x64.replace("7340061", "7340062", 1)
        self.assertEqual(set(compare(pc, changed)["changes"]), {"only_pc", "only_x64"})

    def test_missing_reclaim_position(self):
        pc, x64 = fixture()
        gone = "Reclaim 1.#QNAN 1.#QNAN 1.#QNAN"
        a, b = (log.replace("Guard 2 3 4", gone, 1) for log in (pc, x64))
        self.assertEqual(compare(a, b)["status"], "match")
        self.assertEqual(compare(a, x64)["status"], "different")
        for bad in ("Guard 1.#QNAN 1.#QNAN 1.#QNAN", "Reclaim 1.#QNAN 0 0"):
            with self.assertRaises(ValueError):
                compare(a, b.replace(gone, bad))

    def test_reject_partial_or_invalid(self):
        pc, x64 = fixture()
        for old, new in (("tick 5900", "tick 5901"), ("T 5900 8", "T 5900 7"),
                         ("U 5901", "U 5903"), ("T 5901 8 2", "T 5901 8 3"),
                         ("1 Guard", "2 Guard"), ("0 0 1", "0 nan 1"),
                         ("8 7340061", "2 1048576"), ("8 7340061", "4 7340061"),
                         ("END 6061", "END 6060"), ("SC2TEAMS END", "REMOVED")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                compare(pc, x64.replace(old, new, 1))
        with self.assertRaises(ValueError):
            compare(pc.replace("FINISH 6071", "FINISH 6060"), x64)
        with self.assertRaises(ValueError):
            compare(pc.replace("CloseConnector", "incomplete"), x64)


if __name__ == "__main__":
    unittest.main()
