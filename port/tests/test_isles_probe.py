"""Synthetic route checks for Weddell Isles."""
from itertools import permutations
import unittest

from check_isles_probe import compare, FOUR, ISLES, parse, TICKS


def fixture():
    rows = ["PC launch "+ISLES, *["SC2PAIR "+" ".join(r) for r in FOUR]]
    for t in TICKS:
        for i, j in permutations(range(1, 5), 2):
            ok = int({i, j} in ({1, 4}, {2, 3}))
            rows.append(f"SC2ISLES P {t} {i} {j} {i} 5 {j} 5 {ok} {ok}")
    return "\n".join([*rows, "SC2ISLES END 30"])


class IslesComparison(unittest.TestCase):
    def test_match(self):
        data = fixture()
        self.assertEqual(parse(data)[1]["queries"], 72)
        self.assertEqual(compare(data, "other\n"+data)["status"], "match")

    def test_invalid(self):
        data = fixture()
        for old, new in ((" 1 1\n", " 1 0\n"), ("P 30 4 1", "P 30 1 4"), (" 4 5 ", " 3 5 "),
                         ("P 1 1 2 1", "P 1 1 2 0"), (ISLES, "other.scmap"), ("END 30", "")):
            with self.subTest(old=old):
                with self.assertRaises(ValueError):
                    parse(data.replace(old, new))
