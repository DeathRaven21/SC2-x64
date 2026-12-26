import unittest

import check_teleport_probe as probe


def trial(original):
    rows = [probe.PC_START if original else probe.NATIVE_START]
    for i, tick in enumerate((34, 41, 49, 57, 284), 1):
        rows.append(f"SC2WARP MOVIE {tick} DIALOG_ID_{i}")
    rows.extend(["SC2WARP START 292 uil0001 21 true", "SC2WARP TECH 301 true"])
    energy = 2300.
    for tick in range(301, 482):
        if tick == 301:
            rows.append("SC2WARP ORDER 301 464 540 nil")
        if tick in (336, 436):
            rows.append(f"SC2WARP ORDER {tick} 427 565 nil")
        pos = "428.1 36.3 565.3" if tick < 314 else ("464 38.5 540" if tick < 425 else "427 36.3 565")
        hp = 20000 if tick < 392 else 15000
        rows.append(f"SC2WARP POSE {tick} {tick-301} {pos} {hp} {energy} 6.2")
        energy += .5
        if tick in (301, 336, 436):
            energy -= 300
    rows.extend(["SC2WARP END 482 false", "SC2WARP EXIT" if original else "stockmissions teleport passed"])
    return "\n".join(("info: " if original else "") + s for s in rows)


class Teleport(unittest.TestCase):
    def test_full_run(self):
        self.assertEqual(probe.compare(trial(True), trial(False))["checks"],
                         dict(count=192, different=0, first=None))

    def test_rejects_regressions(self):
        for old, new in (("TECH 301 true", "TECH 301 false"), ("ORDER 336", "ORDER 337"),
                         ("POSE 314 13 464", "POSE 314 13 428"), ("POSE 425 124 427", "POSE 425 124 464"),
                         ("1718.0", "2018.0"), ("15000", "nan"), ("END 482 false", "END 482 true")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                probe.observations(trial(False).replace(old, new))

    def test_one_hitpoint(self):
        result = probe.compare(trial(True), trial(False).replace("15000", "14999", 1))
        self.assertEqual(result["status"], "different")
        self.assertEqual(result["checks"]["different"], 1)


if __name__ == "__main__":
    unittest.main()
