import unittest

from check_profile_probe import compare


def pc(accept, reopen=False):
    base = "true 1024,768,100 0 64 4"
    final = "true 1024,768,100 1 0 4" if accept else base
    events = ["OPEN " + (final if reopen else base)]
    if not reopen:
        events += ["EDITING", "PENDING " + base, "AFTER " + final]
    return "\n".join("SC2PREF " + x for x in events + ["EXIT"]) + "\nCloseConnector"


def device(sync, samples, interval):
    return (f"PC display fullscreen 1024x768 refresh 100 adapter 0 exclusive 0\n"
            f"PC display sync {sync} samples {samples} quality 0\n"
            f"Physical swap interval {interval} samples {samples} quality 0")


class ProfileTests(unittest.TestCase):
    def setUp(self):
        lines = ["Local profile retained primary adapter 1024,768,100",
                 "Local profile retained VSync 0 sampling 64"] * 2
        lines += ["Local profile accepted wheel 45", "Local profile reopened and cancelled wheel 45",
                  "Physical swap interval 2147483648 samples 2 quality 0",
                  "Reopened the named profile without changing its identity"]
        self.logs = [pc(True), pc(False), pc(True, True), pc(False, True),
                     "\n".join(lines), device(1, 0, 1), device(0, 2, 2147483648)]

    def test_applied_and_reopened(self):
        self.assertEqual(compare(*self.logs)["status"], "match")
        for i, token in enumerate(("1 0 4", "0 64 4", "1 0 4", "0 64 4",
                                   "identity", "interval 1", "samples 2")):
            changed = self.logs.copy()
            changed[i] = changed[i].replace(token, token + "9")
            with self.subTest(index=i):
                result = compare(*changed)
                self.assertEqual(result["status"], "different")

    def test_same_setting_for_both_controls_fails(self):
        self.logs[0] = self.logs[1]
        self.logs[2] = self.logs[3]
        self.assertEqual(compare(*self.logs)["status"], "different")

    def test_missing_or_nonprivate_control(self):
        for value in ("EDITING", "PENDING", "CloseConnector", "true"):
            broken = self.logs.copy()
            broken[1] = broken[1].replace(value, "bad")
            with self.assertRaises(ValueError):
                compare(*broken)


if __name__ == "__main__":
    unittest.main()
