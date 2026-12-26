import unittest

import check_brain_probe as probe


def trial(original):
    events = [f"MOVIE {tick} DIALOG_ID_{i}" for i, tick in enumerate(probe.MOVIES, 1)]
    events.extend(["OPEN 75 16 2097152 10000", "GOAL 138 Objective1 (0/1)", "GOAL 218 Objective2 (0/1)",
                   "RESEARCH 219", "BUY 528 CBB_BUILDTIME", "BUY 1483 CBB_HEALTH",
                   "BUY 2533 CBU_SHIELDGENERATOR", "BUILD 2545 ucb0202", "CREATE 2548 0",
                   "GOAL 2730 Objective1 (1/1)", "SHIELD 2731 0", "END 2776 true false false"])
    for tick in probe.TIMES:
        phase = 1 if tick < 528 else 2 if tick < 1483 else 3 if tick < 2533 else 5
        points = .7 + (5 if tick >= 2763 else 0)
        state = "-1 false" if tick < 2548 else "0 false" if tick < 2731 else "0 true"
        events.append(f"STEP {tick} {phase} 491 548.4 10000 {points:.1f} 1000 4000 {state}")
    events.sort(key=lambda s: int(s.split()[1]))
    tr = probe.TRIAL
    rows = [tr.pc if original else tr.native]
    rows.extend(tr.marker+event for event in events)
    rows.append(tr.marker+"EXIT" if original else tr.passed)
    return "\n".join(("info: " if original else "")+s for s in rows)


class Brain(unittest.TestCase):
    def test_shield_reward(self):
        self.assertEqual(probe.compare(trial(True), trial(False))["checks"],
                         dict(count=120, different=0, first=None))

    def test_bad_order_damage_or_missing_reward(self):
        for old, new in (("BUY 1483", "BUY 1482"), ("BUILD 2545", "BUILD 2544"),
                         ("CREATE 2548 0", "CREATE 2548 -1"), ("GOAL 2730", "GOAL 2731"),
                         ("SHIELD 2731", "SHIELD 2730"), ("10000 0.7", "9950 0.7"),
                         ("5.7 1000", "0.7 1000"), ("0.7 1000", "0.7 nan"),
                         ("END 2776 true false", "END 2776 true true")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                probe.observations(trial(False).replace(old, new, 1))

    def test_energy(self):
        result = probe.compare(trial(True), trial(False).replace("4000", "4001", 1))
        self.assertEqual(result["status"], "different")
        self.assertEqual(result["checks"]["different"], 1)


if __name__ == "__main__":
    unittest.main()
