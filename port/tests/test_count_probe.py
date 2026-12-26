"""Synthetic cancellation, damage and early defeat cases."""
import unittest

from check_count_probe import compare, parse
from test_field_probe import header


def fixture():
    rows = header()
    tick = 0
    for n, unit in ((9, "1 0 0 20000"), (18, "1 1 0 20000"), (10, "1 0 0 20000"),
                    (50, "1 1 0 20000"), (21, "0 0 1 -1")):
        for _ in range(n):
            tick += 1
            rows.append(f"SC2COUNT T {tick} {unit}")
    return "\n".join([*rows, "SC2COUNT END 108"])


class CountComparison(unittest.TestCase):
    def test_match(self):
        data = fixture()
        self.assertEqual(compare(data, "other\n"+data)["status"], "match")

    def test_failures(self):
        data = fixture()
        for old, new in (("T 28 1 0", "T 28 1 1"), ("T 38 1 1", "T 38 1 0"),
                         ("T 87 1 1 0 20000", "T 87 0 0 1 -1"), ("T 88 0 0 1", "T 88 0 0 0"),
                         ("T 75 ", "T 76 "), ("20000", "19999"), ("END 108", "")):
            with self.subTest(old=old):
                with self.assertRaises(ValueError):
                    parse(data.replace(old, new))
