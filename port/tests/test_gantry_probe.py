"""Gantry deployment, build cost and turret evidence without game data."""
import unittest

from check_gantry_probe import LAST, compare, parse
from test_field_probe import header


def fixture():
    rows = header()
    for t in range(1, LAST+1):
        research = sum(1 << i for i, tick in enumerate((36, 56, 76)) if t >= tick)
        mass, energy = ("1600", "4000") if t < 92 else ("1000.1", "1650.5")
        entity = -1 if t < 92 else 4
        complete = 1 if t >= 1000 else .5 if entity == 4 else 0
        command = "BuildFactory" if 91 <= t < 1000 else "-"
        release = 1000 if t >= 1000 else 0
        volleys = (1010, 1040, 1070)
        fired = 3*sum(t > tick for tick in volleys)
        hp = -1 if t < 1000 else 6000 if t < 1030 else 5700
        rows.append(f"SC2GANTRY G {t} {research} {mass} {energy} 20 {command} {entity} {complete} "
                    f"0 0 0 {release} {fired} {hp}")
        if t in volleys:
            rows.extend([f"SC2GANTRY F {t} MainTurret01 300"]*3)
    return "\n".join([*rows, f"SC2GANTRY END {LAST}"])


class GantryComparison(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.log = fixture()

    def test_deployment(self):
        self.assertEqual(parse(self.log)[1]["impact"], 1030)
        self.assertEqual(compare(self.log, "other\n"+self.log)["status"], "match")

    def test_balance_difference(self):
        report = compare(self.log, self.log.replace("4000 20", "4000 19", 1))
        self.assertEqual(report["status"], "different")
        self.assertEqual(report["checks"]["gantry"]["different"], 1)

    def test_incomplete(self):
        for old, new in (("1000.1", "1005.1"), (" 0.5 ", " 1 "), ("5700", "6000"),
                         ("MainTurret01", "LeftTurret01"), ("F 1040", "F 1010"),
                         ("G 36 1", "G 36 3"), (f"END {LAST}", "END 0")):
            with self.subTest(old=old):
                with self.assertRaises(ValueError):
                    parse(self.log.replace(old, new))

    def test_shots_after_shutdown_do_not_count(self):
        with self.assertRaises(ValueError):
            parse(self.log + "\nSC2GANTRY F 1670 MainTurret01 300")
