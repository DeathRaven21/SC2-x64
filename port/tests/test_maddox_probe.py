import unittest

import check_maddox_probe as probe


def trial(original):
    events = [f"MOVIE {tick} DIALOG_ID_{i}" for i, tick in enumerate(probe.MOVIES, 1)]
    events.extend(["GOAL 15 Objective0 (0/3)", "HIT 250 1 2097152 uul0001",
                   "GOAL 252 Objective0 (1/3)", "GOAL 264 Objective2 (0/2)",
                   "HIT 450 2 4194304 ucl0001", "GOAL 469 Objective0 (2/3)",
                   "HIT 650 3 3145728 uil0001", "GOAL 696 Objective0 (3/3)", "END 901 111011100"])
    for tick in probe.TIMES:
        flags = "0000"
        for t, state in ((252, "1000"), (469, "1100"), (696, "1110")):
            if tick >= t:
                flags = state
        goals = "11100" if tick >= 696 else "01100" if tick >= 650 else "00000"
        rp = 25 + (3 if tick >= 290 else 0) + (5 if tick >= 320 else 0) + (5 if tick >= 500 else 0)
        events.append(f"STATE {tick} {flags} {goals} {rp+tick/1000:.3f}")
    events.sort(key=lambda s: int(s.split()[1]))
    tr = probe.TRIAL
    rows = [tr.pc if original else tr.native]
    rows.extend(tr.marker+event for event in events)
    rows.append(tr.marker+"EXIT" if original else tr.passed)
    return "\n".join(("info: " if original else "")+s for s in rows)


class Maddox(unittest.TestCase):
    def test_final_hit_and_death_are_separate(self):
        self.assertEqual(probe.compare(trial(True), trial(False))["checks"],
                         dict(count=112, different=0, first=None))

    def test_wrong_timing_or_loss(self):
        for old, new in (("GOAL 696", "GOAL 650"), ("HIT 450 2", "HIT 450 3"),
                         ("650 1100 01100", "650 1100 00000"), ("696 1110", "696 1111"),
                         ("STATE 469", "STATE 468"), ("33.320", "28.320"),
                         ("38.500", "nan"), ("END 901", "END 902"),
                         ("DIALOG_ID_3", "DIALOG_ID_2"), ("stockmissions maddox passed", "")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                probe.observations(trial(False).replace(old, new, 1))

    def test_small_economy_difference(self):
        result = probe.compare(trial(True), trial(False).replace("38.820", "38.821", 1))
        self.assertEqual(result["status"], "different")
        self.assertEqual(result["checks"]["different"], 1)


if __name__ == "__main__":
    unittest.main()
