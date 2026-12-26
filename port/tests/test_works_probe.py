"""Coverage checks for a small synthetic build sequence."""
import unittest

from check_works_probe import LAST, compare, parse
from test_field_probe import header


def fixture():
    rows = header()
    for t in range(1, LAST+1):
        if t == 10:
            rows.append("SC2WORK BLOCKED false")
        available = int(t < 21)
        row = f"SC2WORK W {t} {available} {available} 1200 3000 680 342 {30 if t >= 30 else 0}"
        for i, start, done in ((0, 1, 1), (1, 1, 1), (2, 21, 30), (3, 21, 28), (4, 31, 45)):
            if start > t:
                row += " -1 0 0 0 0 - 0"
                continue
            building = (i in (0, 1) and 20 <= t < 28) or (i == 2 and 30 <= t < 45)
            order = ("BuildMobile" if i < 2 else "BuildFactory") if building else "-"
            if i == 4 and 45 <= t < 70:
                order = "Move"
            pos = "718 1 337" if i == 4 and t >= 70 else "680 1 332"
            row += f" {i} {1 if t >= done else 0.5} {pos} {order} {int(building)}"
        rows.append(row)
    return "\n".join([*rows, f"SC2WORK END {LAST}"])


class WorksComparison(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.log = fixture()

    def test_match(self):
        self.assertEqual(parse(self.log)[1]["arrival"], 70)
        self.assertEqual(compare(self.log, "other\n"+self.log)["status"], "match")

    def test_failures(self):
        for before, after in (("BLOCKED false", "BLOCKED true"), ("718 1 337", "712 1 337"),
                              (" Move ", " - "), (" BuildFactory ", " - "), (" 0.5 ", " 1 "),
                              ("W 20 ", "W 21 ")):
            with self.subTest(before=before):
                with self.assertRaises(ValueError):
                    parse(self.log.replace(before, after))
