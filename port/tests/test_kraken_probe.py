import unittest

import check_kraken_probe as probe


PRE = """SC2SEA START 50 Water
SC2SEA MOVE 51 Cruise Stopped false table true
SC2SEA RESULT 51 true nil
SC2SEA AFTER 51 true table
SC2SEA NEXT 52 true nil
SC2SEA MOVE 52 Stopped Cruise true nil true
SC2SEA RESULT 52 false /data/Units/Cybran/UCX0113/UCX0113_script.lua:91: """
POST = "\nSC2SEA END 57 true\n"
PC = "info: " + probe.PC_START + "\n" + PRE + "function expected instead of nil" + POST + "info: SC2SEA EXIT\n"
NATIVE = (probe.NATIVE_START + "\n" + PRE.replace("/", "\\") +
          "attempt to call method 'WeaponHasTarget' (a nil value)" + POST + probe.END + "\n")


class TestKraken(unittest.TestCase):
    def test_same_timing(self):
        report = probe.compare(PC, NATIVE)
        self.assertEqual(report["status"], "match")
        self.assertEqual(report["checks"], dict(count=8, different=0, first=None))

    def test_missing_witness(self):
        for old, new in (("73531", "73532"), ("SC2SEA EXIT", ""), ("START 50 Water", "START 50 Land"),
                         ("NEXT 52", "NEXT 53"), ("AFTER 51 true table", "AFTER 51 true nil"),
                         ("function expected instead of nil", "unrelated error")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                probe.compare(PC.replace(old, new), NATIVE)

    def test_unexpected_failure(self):
        for old, new in (("WeaponHasTarget", "Aim"), ("lua:91:", "lua:92:"), ("UCX0113_script", "UCX0013_script"),
                         ("Stopped Cruise true nil", "Stopped Cruise true table"),
                         ("END 57 true", "END 57 true\nSC2SEA END 57 true"),
                         (probe.END, "callback OnKilled failed\n" + probe.END),
                         (probe.END, "fatal 1\n" + probe.END), (probe.END, "")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                probe.compare(PC, NATIVE.replace(old, new))


if __name__ == "__main__":
    unittest.main()
