import unittest

import check_coil_probe as probe


def trial(original, finishes=(1605, 1607, 1609)):
    events = [f"MOVIE {tick} DIALOG_ID_{i}" for i, tick in enumerate(probe.MOVIES, 1)]
    events.extend(["GOAL 16 Objective0 (0/1)", "GOAL 16 Objective1 (0/4)", "GAUGE 220 55000 55000",
                   "GOAL 265 Objective2 (0/1)", "GAUGE 790 55000 55000", "GAUGE 1210 55000 54750",
                   "END 1311 111110"])
    events.extend(f"MOVIE {t} DIALOG_ID_{i}" for i, t in enumerate(probe.CLOSING, 29))
    events.extend(["STRIKE 1315 1048612 ucl0001", "GOAL 1410 Objective0 (1/1)",
                   f"SCORE {finishes[-1]+48} 94 900 5000 5000 10994 2 0 0 5 5",
                   f"RESULT {finishes[-1]+48} SC2_CA_C06 2 true true true"])
    start = 1603
    for i, tick in enumerate(finishes, 1):
        events.extend([f"FILM {start} {i} /movies/{probe.FILMS[i-1]}", f"FINISH {tick} {i}"])
        start = tick
    events.extend(probe.ending(finishes[-1]+1))
    for i, t in enumerate((250, 475, 675, 875)):
        events.append(f"HIT {t} {i+1} {2097152+i} scb3601")
        events.append(f"GOAL {t+(2 if i in (0, 3) else 1)} Objective1 ({i+1}/4)")
    for t in probe.TIMES:
        state = probe.STATES[max(k for k in probe.STATES if k <= t)]
        points = 25+t*.001+5*sum(t>=k for k in (320, 510, 710, 960))
        hp = {1210: 54750, 1220: 54833.9844, 1230: 54917.9688}.get(t, 55000)
        events.append(f"STEP {t} {state} {hp} {points:.3f}")
    events.sort(key=lambda s: int(s.split()[1]))
    tr = probe.TRIAL
    rows = [tr.pc if original else tr.native]
    warning = "callback OnSync UserSync.lua:351: attempt to call method 'GetArmy' (a nil value)"
    if original:
        rows.extend(["SC2POD SIM 4 1048818 2", "SC2POD BEGIN 1048818 missing"])
    else:
        rows.extend([warning, "unavailable enemy escape pod 1048818 tick 4"])
    for event in events:
        if event.startswith("ENDING 1400 "):
            if original:
                rows.extend(["SC2POD SIM 1397 1048622 2", "SC2POD BEGIN 1048622 missing"])
            else:
                rows.extend([warning, "unavailable enemy escape pod 1048622 tick 1397"])
        rows.append(tr.marker+event)
    if original:
        rows.append("SC2POD RESULT SC2_CA_C06 2 true")
    rows.append(tr.marker+"EXIT" if original else tr.passed)
    return "\n".join(("info: " if original else "")+s for s in rows)


class Coil(unittest.TestCase):
    def test_protection(self):
        self.assertEqual(probe.compare(trial(True), trial(False))["checks"],
                         dict(count=201, different=0, first=None))

    def test_bad_coil_damage_or_award(self):
        for old, new in (("2097153", "2097154"), ("(2/4)", "(1/4)"), ("476 110001", "476 110000"),
                         ("GAUGE 790 55000 55000", "GAUGE 790 55000 54750"), ("111111", "111110"),
                         ("30.320", "25.320"), ("25.190", "nan"), ("54833.9844", "55000"),
                         ("GOAL 877", "GOAL 878")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                probe.observations(trial(False).replace(old, new, 1))

    def test_only_expected_selection_after_ejection(self):
        for old, new in (("1048818", "1048819"), ("tick 4", "tick 5"), ("OnSync", "OnTick"),
                         ("GetArmy", "GetPosition"), ("351:", "352:"),
                         ("tick 4", "tick 4\ncallback OnSync error")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                probe.observations(trial(False).replace(old, new, 1))

    def test_victory_and_second_pod(self):
        for old, new in (("1048622", "1048623"), ("tick 1397", "tick 1398"), ("1315 1048612", "1315 0"),
                         ("DIALOG_ID_29", "DIALOG_ID_28"), ("1410 111000", "1410 110000"),
                         ("1610 111111 0", "1610 111111 1"), ("GOAL 1410", "GOAL 1411"),
                         ("1657 SC2_CA_C06", "1657 SC2_CA_C05"), ("true true true", "false true true"),
                         ("ENDING 1550", "callback lua_resume error\nSC2COIL ENDING 1550")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                probe.observations(trial(False).replace(old, new, 1))

    def test_invalid_pc_observation(self):
        for old, new in (("SIM 4", "SIM 5"), ("1048818 missing", "1048818 function"),
                         ("1397 1048622 2", "1397 1048622 1"),
                         ("1048622 missing", "1048622 missing\ninfo: SC2POD RETURN"),
                         ("POD RESULT", "POD UNEXPECTED")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                probe.observations(trial(True).replace(old, new, 1), True)

    def test_recorded_credits(self):
        times = (1609, 1615, 1621)
        text = trial(True, times)
        self.assertEqual(probe.finish_ticks(text), list(times))
        self.assertEqual(probe.compare(text, trial(False, times))["status"], "match")
        self.assertEqual(probe.compare(text, trial(False))["status"], "different")
        # The regular 25 tick observations continue until the actual victory.
        slower = (1609, 1620, 1649)
        self.assertEqual(probe.compare(trial(True, slower), trial(False, slower))["status"], "match")

    def test_bad_cinematic_or_score(self):
        for old, new in (("CREDITS_END", "CYB_OUTRO"), ("FINISH 1605 1", "FINISH 1606 1"),
                         ("FINISH 1607 2", "FINISH 1607 3"), ("FINISH 1609 3", "FINISH 1609 3\\n"),
                         ("FINISH 1609 3", "FINISH 2200 3"), ("FINISH 1605 1", "FINISH 1604 1"),
                         ("SCORE 1657", "SCORE 1656"), ("10994", "10993"), ("2 0 0 5 5", "2 0 0 4 5")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                probe.observations(trial(False).replace(old, new, 1))

    def test_small_difference(self):
        result = probe.compare(trial(True), trial(False).replace("25.190", "25.191", 1))
        self.assertEqual(result["checks"]["different"], 1)


if __name__ == "__main__":
    unittest.main()
