import unittest

import check_cannon_probe as probe


def trial(original):
    events = [f"MOVIE {tick} DIALOG_ID_{i}" for i, tick in enumerate(probe.MOVIES, 1)]
    events.extend(["GOAL 15 Objective0 (0/2)", "CANNON 360 2097194 true",
                   "BEFORE 360 2097152 3145728 false", "HIT 360 85 false",
                   "DEATH 362 false", "GOAL 362 Objective0 (1/2)",
                   "START 452 2097194 ARMY_ENEM01 10 uul0101",
                   "END 734 10 10 false", "GOAL 876 Objective1 (0/3)"])
    for slot, fire in enumerate((468, 475, 489, 496, 505, 519, 526, 535, 549, 556), 1):
        tank = f"{slot} {100+slot}"
        events.append(f"LOAD {442+10*slot} {tank} uul0101 CANNON_AMMO_PATROL_CHAIN_FROM_AIR")
        if slot > 1:
            events.append(f"LAYER {fire-7} {tank} Land Air 515 179 253")
            events.append(f"LAYER {fire-7} {tank} Air Land 515 179 253")
        events.append(f"LAYER {fire} {tank} Land Air 512 178 255")
        events.append(f"LAYER {643+9*slot} {tank} Air Land 492 178 623")
    events.sort(key=lambda s: int(s.split()[1]))
    rows = [probe.PC_START if original else probe.NATIVE_START]
    rows.extend("SC2GUN " + event for event in events)
    rows.append("SC2GUN EXIT" if original else "stockmissions cannon passed")
    return "\n".join(("info: " if original else "")+s for s in rows)


class Cannon(unittest.TestCase):
    def test_volley(self):
        self.assertEqual(probe.compare(trial(True), trial(False))["checks"],
                         dict(count=82, different=0, first=None))

    def test_rejects_invalid_volley(self):
        for old, new in (("DEATH 362", "DEATH 361"), ("(1/2)", "(2/2)"),
                         ("LOAD 462 2 102", "LOAD 462 2 101"), ("LOAD 462", "LOAD 461"),
                         ("Air Land 515 179 253", "Air Land 492 178 623"),
                         ("Air Land 492 178 623", "Air Land 515 179 253"),
                         ("492 178 623", "nan 178 623"), ("10 110 Land", "9 109 Land"),
                         ("END 734 10 10", "END 734 10 9"), ("stockmissions cannon passed", "")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                probe.observations(trial(False).replace(old, new, 1))

    def test_single_coordinate_difference(self):
        result = probe.compare(trial(True), trial(False).replace("492 178 623", "492 178 623.01", 1))
        self.assertEqual(result["status"], "different")
        self.assertEqual(result["checks"]["different"], 1)


if __name__ == "__main__":
    unittest.main()
