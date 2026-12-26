import unittest

import check_carrier_probe as probe


def trial(original):
    events = [f"MOVIE {tick} DIALOG_ID_{i}" for i, tick in enumerate(probe.MOVIES, 1)]
    events.extend(["GOAL 12 Objective0 (0/1)", "GOAL 12 Objective1 (0/3)"])
    for t in probe.TIMES:
        for n, (uid, crew, x0, x1, z0, z1) in enumerate(probe.SHIPS, 1):
            events.append(f"SHIP {t} {n} {uid} {crew} {crew} 7000 {x0+5} {z0+5}")
    events.sort(key=lambda s: int(s.split()[1]))
    tr = probe.TRIAL
    rows = [tr.pc if original else tr.native]
    rows.extend(tr.marker+event for event in events)
    rows.append(tr.marker+"EXIT" if original else tr.passed)
    return "\n".join(("info: " if original else "")+s for s in rows)


class Carrier(unittest.TestCase):
    def test_carriers(self):
        self.assertEqual(probe.compare(trial(True), trial(False))["checks"],
                         dict(count=104, different=0, first=None))

    def test_identity_timing_health_and_cargo(self):
        for old, new in (("SHIP 75", "SHIP 76"), ("50 2 1048670", "50 1 1048669"),
                         ("1048671", "1048670"), ("11 11", "10 11"), ("15 15", "15 16"),
                         ("7000 475", "6900 475"), ("475 770", "nan 770"),
                         ("475 770", "475 890"), ("(0/3)", "(0/2)")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                probe.observations(trial(False).replace(old, new, 1))

    def test_small_movement_difference(self):
        result = probe.compare(trial(True), trial(False).replace("475 770", "475 770.001", 1))
        self.assertEqual(result["checks"]["different"], 1)


if __name__ == "__main__":
    unittest.main()
