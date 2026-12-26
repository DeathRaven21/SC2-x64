import unittest

import check_colossus_probe as probe


def run(pc):
    times = [11, 18, 25, 32, 986, 993, 1010, 1017, 1059, 1066, 1073, 1080, 1087, 1094,
             1121, 1128, 1135, 1142, 1152, 1159, 1166, 1235, 1242, 1324, 1351, 1368, 1401,
             1441, 1448, 1466, 1473]
    events = [f"MOVIE {t} DIALOG_ID_{i}" for i, t in enumerate(times, 1)]
    events.extend(["GOAL 1152 Objective1 progress (0/6)", "START 1190 true 6"])
    for i in range(6):
        tick = 1190 + i * 9
        blueprint = "uib0002" if i in (0, 5) else "uib0001"
        events.extend([f"FACTORY {tick} {i+1} {blueprint} {1048649+i}",
                       f"GOAL {tick} Objective1 progress ({i+1}/6)"])
    events.extend(["GOAL 1235 Objective1 complete complete", "GOAL 1408 Objective2 progress (0/1)",
                   "GOAL 1441 Objective3 progress (0/1)", "REVEAL 1442 true uix0111",
                   "BASE 1442 start 60000 0 48 0 11"])
    for t in range(1442, 1472):
        i, offset = divmod(t - 1442, 6)
        hp = (42600, 42000, 41990, 41400, 41000)[i] + offset*15
        ownership = "0 48 0 11" if t < 1466 else ("48 48 11 11" if t == 1466 else "48 0 11 0")
        events.append(f"BASE {t} {i+1}-{offset} {hp} {ownership}")
    events.extend(["BASE 1481 end 41225 48 0 11 0", "END 1481 false"])
    events.sort(key=lambda s: int(s.split()[1]))
    out = [probe.PC_START if pc else probe.NATIVE_START] + ["SC2COL " + line for line in events]
    out.append("SC2COL EXIT" if pc else "stockmissions Colossus passed")
    return "\n".join(("info: " if pc else "") + line for line in out)


class Transfer(unittest.TestCase):
    def test_handoff(self):
        self.assertEqual(probe.compare(run(True), run(False))["checks"],
                         dict(count=82, different=0, first=None))

    def test_rejects_invalid_sequence(self):
        for old, new in (("SC2COL EXIT", ""), ("DIALOG_ID_25", "DIALOG_ID_26"), ("1048650", "1048649"),
                         ("(5/6)", "(4/6)"), ("REVEAL 1442", "REVEAL 1443"), ("42015", "42000"),
                         ("48 48 11 11", "48 0 11 0"), ("END 1481 false", "END 1481 true")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                probe.observations(run(True).replace(old, new), pc=True)

    def test_dialogue_time_drift(self):
        result = probe.compare(run(True), run(False).replace("MOVIE 25 ", "MOVIE 26 "))
        self.assertEqual(result["checks"]["different"], 1)
        self.assertEqual(result["status"], "different")


if __name__ == "__main__":
    unittest.main()
