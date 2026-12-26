import unittest

import check_soul_probe as probe


def trial(original):
    events = [f"MOVIE {tick} DIALOG_ID_{i}" for i, tick in enumerate(probe.MOVIES, 1)]
    events.extend(["GOAL 12 Objective0 (0/3)", "CREATE 125 1", "CREATE 155 12", "CREATE 185 17",
                   "REMOVE 215 1", "CREATE 245 18", "CREATE 275 19", "END 361 true"])
    count = 0
    for t in probe.TIMES:
        if t in (125, 155, 185, 245, 275):
            count += 1
        if t == 220:
            count -= 1
        points = 17.5 + t*.0008 + (5 if t >= 309 else 0)
        events.append(f"STEP {t} {count} {str(t>=276).lower()} {points:.4f}")
    events.sort(key=lambda s: int(s.split()[1]))
    tr = probe.TRIAL
    rows = [tr.pc if original else tr.native]
    rows.extend(tr.marker+event for event in events)
    rows.append(tr.marker+"EXIT" if original else tr.passed)
    return "\n".join(("info: " if original else "")+s for s in rows)


class Soul(unittest.TestCase):
    def test_sultan(self):
        self.assertEqual(probe.compare(trial(True), trial(False))["checks"],
                         dict(count=97, different=0, first=None))

    def test_premature_or_missing_bonus(self):
        for old, new in (("REMOVE 215 1", "REMOVE 215 12"), ("215 3 false", "215 2 false"),
                         ("220 2", "220 3"), ("245 3 false", "245 4 true"),
                         ("275 4 false", "275 4 true"), ("276 4 true", "276 4 false"),
                         ("22.7472", "17.7472"), ("17.5960", "nan"),
                         ("END 361 true", "END 361 false")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                probe.observations(trial(False).replace(old, new, 1))

    def test_points_difference(self):
        result = probe.compare(trial(True), trial(False).replace("17.5960", "17.5961", 1))
        self.assertEqual(result["checks"]["different"], 1)


if __name__ == "__main__":
    unittest.main()
