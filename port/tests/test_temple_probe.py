import unittest

import check_temple_probe as probe


def trial(original):
    events = [f"MOVIE {tick} DIALOG_ID_{i}" for i, tick in enumerate(probe.MOVIES, 1)]
    events.extend(["GOAL 15 Objective0 (0/1)", "GOAL 121 Objective1 (0/1)",
                   "ORDER 125 21 3145752 27000 false", "GOAL 621 Objective2 (0/1)",
                   "OWN 679 23 false", "GOAL 679 Objective1 (1/1)", "END 721 23 true false"])
    for tick in probe.TIMES:
        xyz = "399.4 142 713.1" if tick == 125 else "382.5 142 695.75"
        owner = "-1 false" if tick < 679 else "23 true"
        balance = 20.5 + tick/10000 + (3 if tick >= 712 else 0)
        events.append(f"STEP {tick} {tick-125} {xyz} {owner} {balance:.4f}")
    events.sort(key=lambda s: int(s.split()[1]))
    rows = [probe.PC_START if original else probe.NATIVE_START]
    rows.extend("SC2TEM "+event for event in events)
    rows.append("SC2TEM EXIT" if original else "stockmissions temple passed")
    return "\n".join(("info: " if original else "")+s for s in rows)


class Temple(unittest.TestCase):
    def test_reward(self):
        self.assertEqual(probe.compare(trial(True), trial(False))["checks"],
                         dict(count=189, different=0, first=None))

    def test_bad_order_ownership_or_reward(self):
        for old, new in (("ORDER 125", "ORDER 126"), ("OWN 679", "OWN 678"),
                         ("GOAL 679", "GOAL 680"), ("23 true 20.5679", "-1 false 20.5679"),
                         ("23.5712", "20.5712"), ("23.5712", "23.9"), ("STEP 705", "STEP 706"),
                         ("382.5", "nan"), ("END 721 23 true", "END 721 23 false")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                probe.observations(trial(False).replace(old, new, 1))

    def test_position_change(self):
        result = probe.compare(trial(True), trial(False).replace("382.5", "382.5001", 1))
        self.assertEqual(result["status"], "different")
        self.assertEqual(result["checks"]["different"], 1)


if __name__ == "__main__":
    unittest.main()
