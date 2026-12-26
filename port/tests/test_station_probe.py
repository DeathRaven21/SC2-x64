import unittest

import check_station_probe as probe


def trial(original):
    events = [f"MOVIE {tick} DIALOG_ID_{i}" for i, tick in enumerate(probe.MOVIES, 1)]
    events.extend(["OPEN 75 1048594 2 0", "GOAL 288 Objective1 (0/1)", "END 560 true 1"])
    hp = 110000
    for tick in probe.TIMES:
        hp = probe.HEALTH.get(tick, hp)
        units = 21 if tick < 405 else 24
        energy = 2187+(tick-75)*.5
        events.append(f"STEP {tick} 3 {units} 3 {hp} 10.3 950 {energy}")
    events.sort(key=lambda s: int(s.split()[1]))
    tr = probe.TRIAL
    rows = [tr.pc if original else tr.native]
    rows.extend(tr.marker+event for event in events)
    rows.append(tr.marker+"EXIT" if original else tr.passed)
    return "\n".join(("info: " if original else "")+s for s in rows)


class Station(unittest.TestCase):
    def test_station(self):
        self.assertEqual(probe.compare(trial(True), trial(False))["checks"],
                         dict(count=109, different=0, first=None))

    def test_wrong_damage_wave_cache_or_economy(self):
        for old, new in (("1048594", "1048595"), ("GOAL 288", "GOAL 287"),
                         ("400 3 21", "400 3 24"), ("405 3 24", "405 3 21"),
                         ("21 3 109490", "21 2 109490"), ("93745", "93746"),
                         ("82040", "0"), ("10.3", "nan"), ("2187.0", "2186.0"),
                         ("END 560 true", "END 560 false")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                probe.observations(trial(False).replace(old, new, 1))

    def test_intermediate_difference(self):
        result = probe.compare(trial(True), trial(False).replace("10.3", "10.31", 1))
        self.assertEqual(result["status"], "different")
        self.assertEqual(result["checks"]["different"], 1)


if __name__ == "__main__":
    unittest.main()
