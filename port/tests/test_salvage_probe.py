"""Check that partial combat and missing resource payouts cannot earn a pass."""
import unittest

from check_salvage_probe import compare, parse
from test_field_probe import header


def fixture():
    rows = header()
    for t in range(1, 851):
        if t >= 40:
            hp = 0 if 200 <= t < 600 else 5000 if t == 199 else 10000
            station = 6000 if t < 205 else 5900
            rows.append(f"SC2SALVAGE D {t} {hp} 1500 {station}")
        if t <= 550:
            phase = sum(t >= v for v in (20, 30, 380, 390, 394))
            hp = (1000 if phase in (1, 3) else 500 if t == 30 else 900 if t == 394 else -1)
            order = "Reclaim" if t in (30, 394) else "-"
            income = 19 if t in (31, 395) else 1
            rows.append(f"SC2SALVAGE R {t} {phase} {hp} {order} 5 10 1000 2000 {income} 2")
    return "\n".join([*rows, "SC2SALVAGE END 850"])


class SalvageComparison(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.log = fixture()

    def test_match(self):
        self.assertEqual(compare(self.log, "other\n"+self.log)["status"], "match")

    def test_resource_difference(self):
        other = self.log.replace("1000 2000", "1001 2000", 1)
        result = compare(self.log, other)
        self.assertEqual(result["status"], "different")
        self.assertEqual(result["checks"]["reclaim"]["different"], 1)

    def test_incomplete(self):
        for before, after in ((" 19 2", " 18 2"), (" 19 2", " 19 3"), ("D 600 10000", "D 600 0"),
                              ("5 900 Reclaim", "5 999 Reclaim"), ("D 400", "D 399"),
                              ("D 199 5000 1500 6000", "D 199 5000 1500 5500"),
                              (" 5900", " 6000"), ("END 850", "")):
            with self.subTest(before=before):
                with self.assertRaises(ValueError):
                    parse(self.log.replace(before, after))
