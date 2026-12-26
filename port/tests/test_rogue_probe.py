import unittest

import check_rogue_probe as probe


def trial(original):
    events = [f"MOVIE {tick} DIALOG_ID_{i}" for i, tick in enumerate(probe.MOVIES, 1)]
    events.extend(["GOAL 12 Objective0 (0/1)", "ORDER 125 0 1048739 2", "END 261 true true",
                   "GOAL 368 Objective2 (0/2)"])
    for tick in probe.TIMES:
        owned = 2 if tick < 181 else 3
        dead, captured, award = [str(tick >= t).lower() for t in (182, 181, 189)]
        points = (tick-125)*.0008 + (10 if tick >= 221 else 5)
        events.append(f"STEP {tick} {tick-125} {owned} {dead} {captured} {award} {points:.4f}")
    events.sort(key=lambda s: int(s.split()[1]))
    tr = probe.TRIAL
    rows = [tr.pc if original else tr.native]
    rows.extend(tr.marker+event for event in events)
    rows.append(tr.marker+"EXIT" if original else tr.passed)
    return "\n".join(("info: " if original else "")+s for s in rows)


class Rogue(unittest.TestCase):
    def test_capture(self):
        self.assertEqual(probe.compare(trial(True), trial(False))["checks"],
                         dict(count=109, different=0, first=None))

    def test_wrong_ownership_objective_or_income(self):
        for old, new in (("ORDER 125 0", "ORDER 125 3"), ("181 56 3", "181 56 2"),
                         ("181 56 3 false", "181 56 3 true"), ("false true false", "false false false"),
                         ("true true true 5", "true true false 5"), ("10.0768", "5.0768"),
                         ("5.0000", "nan"), ("END 261 true true", "END 261 true false")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                probe.observations(trial(False).replace(old, new, 1))

    def test_income_difference(self):
        result = probe.compare(trial(True), trial(False).replace("10.0768", "10.0769", 1))
        self.assertEqual(result["status"], "different")
        self.assertEqual(result["checks"]["different"], 1)


if __name__ == "__main__":
    unittest.main()
