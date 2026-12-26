"""Controlled three-army and free-for-all evidence without a game install."""
import unittest
from check_seats_probe import compare, parse, TICKS


def log(count):
    teams = count == 3
    sides = (3, 2, 3) if teams else (1,)*8
    prefix = "ui" if teams else "uu"
    lines = ["SC2PAIR SEED 73531"]
    for i, team in enumerate(sides, 1):
        role = "true " if i == 1 else "false Normal"
        lines.append(f"SC2PAIR S {i} ARMY_{i} {3 if teams else 1} {team} {i} {role}")
    fog = "none" if teams else "explored"
    lines.append(f"SC2SEATS SCENE /maps/sc2_mp_001/sc2_mp_001.scmap sandbox nil {fog} 500 Off")
    for t in TICKS:
        for i in range(1, count+1):
            roster = ["l0001", "l0002", "l0002"]
            if i > 1 and t >= 300:
                roster.append("b0701")
            for j, bp in enumerate(roster):
                lines.append(f"SC2SEATS U {t} {i} {i*10+j} {prefix}{bp} 2 3 4 100 100 1")
            lines.append(f"SC2SEATS E {t} {i} {len(roster)} 200 30 1 0.1 0.5")
        lines.append(f"SC2SEATS T {t}")
    lines.append("SC2SEATS END 600")
    return "\n".join(lines)+"\n"


class SeatTests(unittest.TestCase):
    def test_complete_launch(self):
        for count, case in [(8, "ffa"), (3, "teams")]:
            x64 = log(count)
            report = compare(x64.replace("SC2", "info: SC2"), x64)
            self.assertEqual(report["status"], "match")
            self.assertEqual(report["scenario"], case)
            self.assertEqual(len(report["buildings"]["pc"]), count-1)

    def test_different_value(self):
        data = log(3)
        result = compare(data, data.replace("200 30 1", "200 31 1", 1))
        self.assertEqual(result["status"], "different")
        self.assertEqual(result["economies"]["first"]["key"], (1, 1))

    def test_incomplete(self):
        data = log(3)
        for bad in (data[:-9], data+data, data.replace("ARMY_2", "ARMY_1"),
                    data.replace("T 90", "T 91"), data.replace("U 30 1 11", "U 30 1 10"),
                    data.replace("E 1 2 3 ", "E 1 2 2 "), data.replace("uib0701", "uia0021"),
                    data.replace("73531", "1"), data.replace("100 100", "nan 100")):
            with self.assertRaises(ValueError):
                parse(bad)
        with self.assertRaises(ValueError):
            compare(log(8), data)


if __name__ == "__main__":
    unittest.main()
