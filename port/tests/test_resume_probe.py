"""Coverage and first-difference checks for a two-army save comparison."""
import unittest

from check_resume_probe import compare, FIRST, LAST
from check_trial import EXPECTED, MAP


def sample(loaded=False):
    if loaded:
        rows = ["map SC2_MP_001 seed 62861438 seats 2",
                "restored tick 124 armies 2 view 2382 local uul0001 at 669.500000 345.500000"]
    else:
        rows = ["Map loader " + MAP] + ["SC2PAIR " + " ".join(row) for row in EXPECTED]
    rows.append("SC2RESUME ORDER 125 354.5 19.375 678.5")
    for i in range(FIRST, LAST+1):
        if i == 1718:
            rows.append("SC2RESUME HIT 1718 1048579 4000 3600")
        x = "669.5" if i == FIRST else "367.5"
        rows.append(f"SC2RESUME T {i} {x} 19.3359375 345.5 AggressiveMove 19 20000 500 1000 1")
    rows.append(f"SC2RESUME END {LAST}")
    return "\n".join(rows)


class ResumeTest(unittest.TestCase):
    def test_control_and_restore(self):
        for loaded in (False, True):
            result = compare(sample(), sample(loaded))
            self.assertEqual(result["status"], "match")
            self.assertEqual(result["loaded"], loaded)
            self.assertEqual(result["checks"]["commander"]["count"], LAST-FIRST+1)
            self.assertEqual(result["first_hit"], {"pc": 1718, "x64": 1718})

    def test_different_payment(self):
        result = compare(sample(), sample(True).replace("500 1000 1\nSC2RESUME T 893",
                                                        "790 1630 1\nSC2RESUME T 893"))
        self.assertEqual(result["status"], "different")
        self.assertEqual(result["checks"]["economy"]["first"]["key"], 892)
        self.assertEqual(result["checks"]["commander"]["different"], 0)

    def test_incomplete(self):
        for old, new in (("T 632 ", "T 631 "), ("restored tick 124 ", "restored tick 120 "),
                         ("4000 3600", "4000 4000"), ("END 1780", "END 1779"),
                         ("678.5", "680.5"), ("500 1000", "inf 1000")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                compare(sample(), sample(True).replace(old, new))


if __name__ == "__main__":
    unittest.main()
