"""Synthetic checks for the five controlled campaign comparisons."""
import unittest

from check_campaign_trigger_probe import CASES, compare, milestones, observations, trial


def takeover(pc):
    # Test records carry invented unit IDs and research values.
    case = trial("takeover")
    data = [f"MOVIE {j} DIALOG_ID_{j}" for j in range(1, 24)]
    data.extend([
        "GOAL 21 Objective0 (0/1)", "GOAL 21 Objective1 (0/2)",
        "START 180 active 444444 12", "HIT 180 90 false", "GOAL 180 Objective1 (1/2)",
        "HIT 205 91 false", "GOAL 205 Objective1 (2/2)", "GOAL 313 Objective3 (0/1)",
        "ENTER 360 done active 444444 15", "CLEAR 385 16 444444",
        "LEAVE 418 55", "RESET 429 444444", "RETURN 464 56", "END 870 555555 done active 20",
    ])
    for tick, n in zip((385, 407, 418, 429, 476, 487, 498, 509, 520, 531, 581),
                       (0, 1, 2, 0, 1, 2, 3, 4, 5, 6, 6)):
        flags = ("done" if n == 6 else "active") + (" active" if tick == 581 else " -")
        data.append(f"TAKE {tick} {'5'*n}{'4'*(6-n)} {flags}")
    data.sort(key=lambda row: int(row.split()[1]))
    body = [case.marker + row for row in data]
    if pc:
        return "\n".join("info: " + line for line in [case.pc, *body, case.marker + "EXIT"])
    return "\n".join([case.native, *body, case.passed])


class TriggerProbes(unittest.TestCase):
    def test_rollback(self):
        self.assertEqual(compare(takeover(True), takeover(False))["status"], "match")

    def test_difference(self):
        log = takeover(False).replace("HIT 180 90", "HIT 180 97")
        report = compare(takeover(True), log)
        self.assertEqual(report["status"], "different")
        self.assertEqual(report["checks"]["different"], 1)
        self.assertEqual(report["checks"]["first"]["pc"], "HIT 180 90 false")

    def test_invalid_evidence(self):
        source = takeover(False)
        for old, new in (
            ("TAKE 429 444444", "TAKE 429 554444"),
            ("TAKE 418", "TAKE 99"),
            ("SC2_CA_U04", "SC2_CA_I01"),
            ("DIALOG_ID_2\n", "DIALOG_ID_1\n"),
            ("20\nstockmissions", "nan\nstockmissions"),
            ("stockmissions takeover passed", ""),
            ("SC2STAGE RETURN 464 56", ""),
            ("TAKE 476 544444", "OTHER 476 544444"),
        ):
            self.assertIn(old, source)
            with self.subTest(old=old), self.assertRaises(ValueError):
                observations(source.replace(old, new))
        with self.assertRaises(ValueError):
            compare(takeover(True).replace("73531", "73532"), source)

    def test_missing_milestones(self):
        for name in CASES:
            with self.subTest(name=name), self.assertRaises(ValueError):
                milestones(name, [["END", "0"]])


if __name__ == "__main__":
    unittest.main()
