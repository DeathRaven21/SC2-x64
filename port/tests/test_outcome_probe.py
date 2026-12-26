"""Synthetic controls for the long offline recorder."""
import unittest
from check_outcome_probe import compare, parse
from test_opening_probe import trace


def outcome(loss=627, first_damage=618):
    rows = []
    for t in range(609, loss+1, 9):
        if t < loss:
            rows.append(f"U {t} 1 0 uul0001 1 2 3 20000 20000 1")
        hp = 1750 if t >= first_damage else 1800
        rows.extend([f"U {t} 1 1 uul0002 2 3 4 {hp} 1800 1", f"U {t} 1 2 uul0002 3 4 5 1800 1800 1"])
        n = 3 if t < loss else 2
        rows.append(f"E {t} 1 {n} {n} 10 20 1 0.1 0.5")
        if (t-609) % 90 == 0:
            rows.append(f"U {t} 2 134 ucl0001 6 7 8 20000 20000 1")
        rows.extend([f"E {t} 2 1 1 10 20 1 0.1 0.5", f"T {t}"])
    rows.append(f"DONE {loss} loss")
    return "".join("SC2LIFE " + row + "\n" for row in rows)


def launch():
    return (trace().replace("SEED 42", "SEED 73531")
            .replace("/maps/test/test.scmap normal", "/maps/sc2_mp_001/sc2_mp_001.scmap demoralization"))


class OutcomeTests(unittest.TestCase):
    def test_two_events(self):
        rows = outcome()
        pc = launch() + rows.replace("SC2LIFE", "info: SC2LIFE")
        result = compare(pc, launch()+rows)
        self.assertEqual(result["status"], "match")
        self.assertEqual(result["loss_tick"]["pc"], 627)
        self.assertEqual(result["contact"]["pc"]["tick"], 618)
        self.assertEqual(result["contact"]["pc"]["hp"], "1750")

    def test_independent_events(self):
        start = launch()
        result = compare(start+outcome(), start+outcome(loss=636))
        self.assertTrue(result["contact"]["match"])
        self.assertFalse(result["loss_tick"]["match"])
        result = compare(start+outcome(), start+outcome(first_damage=627))
        self.assertFalse(result["contact"]["match"])
        self.assertTrue(result["loss_tick"]["match"])

    def test_tiny_delta_is_visible(self):
        start = launch()+outcome()
        report = compare(start, start.replace("6 7 8", "6 7.000001 8"))
        self.assertEqual(report["units"]["different"], 1)
        self.assertEqual(report["units"]["first"]["key"], (609, 2, 134))
        self.assertEqual(report["status"], "different")
        self.assertTrue(report["contact"]["match"])

    def test_missing_evidence(self):
        rows = outcome()
        for invalid in (rows[:-7], rows + rows,
                        rows.replace("T 618", "T 619"),
                        rows.replace("U 609 1 1", "U 609 1 0"),
                        rows.replace("E 618 1 3", "E 618 1 2"),
                        rows.replace("0.1 0.5", "nan 0.5"),
                        rows.replace("1750", "1e999"),
                        rows.replace("627 loss", "627 limit")):
            with self.assertRaises(ValueError):
                parse(invalid)

    def test_wrong_seed(self):
        data = launch()+outcome()
        with self.assertRaises(ValueError):
            compare(data, data.replace("73531", "73532"))


if __name__ == "__main__":
    unittest.main()
