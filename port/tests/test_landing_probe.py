import unittest

import check_landing_probe as probe


def battle(original):
    out = [probe.PC_START if original else probe.NATIVE_START, "SC2LAND START 12 1"]
    for i in range(45):
        kind = "uil0101" if i < 28 else "uil0103"
        out.append(f"SC2LAND UNIT {1048655+i} {kind}")
    out.append("SC2LAND GOAL 12 progress (0/45)")
    for i in range(45):
        tick = 100 + i
        out.append(f"SC2LAND LOSS {tick} {1048655+i}")
        if i == 44:
            out.append("SC2LAND DONE 144 45")
        out.append(f"SC2LAND GOAL {tick} progress ({i+1}/45)")
    out.extend(["SC2LAND GOAL 144 complete complete", "SC2LAND SECOND 184 6 uix0101"])
    for i in range(8):
        rp = 7 + .0008 * i + (5 if i >= 5 else 0)
        out.append(f"SC2LAND RESEARCH {212+i} {rp:.9g}")
    out.append("SC2LAND EXIT" if original else probe.END)
    return "\n".join(("info: " if original else "") + line for line in out)


PC = battle(True)
PLAYER = battle(False)


class TestLanding(unittest.TestCase):
    def test_full_wave(self):
        self.assertEqual(probe.compare(PC, PLAYER)["checks"], dict(count=148, different=0, first=None))

    def test_early_failures(self):
        for old, new in (("73531", "73532"), ("UNIT 1048655", "UNIT 1048656"),
                         ("LOSS 100 1048655", "LOSS 100 1048656"), ("(3/45)", "(2/45)"),
                         ("SECOND 184", "SECOND 183"), ("6 uix0101", "5 uix0101"),
                         ("RESEARCH 217 12", "RESEARCH 217 7"), ("SC2LAND EXIT", "")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                probe.compare(PC.replace(old, new), PLAYER)

    def test_different_coherent_history(self):
        # Move one death and its associated counter together. The local
        # sequence remains valid and the comparison names the first mismatch.
        other = PLAYER.replace("LOSS 100 ", "LOSS 99 ").replace("GOAL 100 ", "GOAL 99 ")
        report = probe.compare(PC, other)
        self.assertEqual(report["status"], "different")
        self.assertEqual(report["checks"]["different"], 2)
        self.assertEqual(report["checks"]["first"]["pc"], "LOSS 100 1048655")


if __name__ == "__main__":
    unittest.main()
