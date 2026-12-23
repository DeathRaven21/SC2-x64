"""Synthetic REC tests. The original recording stays outside the source tree."""
import unittest

from check_skirmish_recording import compare, parse, reference


def recording():
    rows = ["REC START"]
    for t in range(609, 8881, 9):
        for side in (1, 2):
            rows.append(f"REC E {t} {side} 25 30 2 1 4")
        rows.append(f"REC U {t} 2 42 enemy 8 9 500 500 1")
        if t <= 8862:
            hp = 500 if t < 3156 else 490
            rows.append(f"REC U {t} 1 0 acu 12 14 {hp} 500 1 command")
            for unit in (1, 2):
                rows.append(f"REC U {t} 1 {unit} engineer 2 3 75 75 1")
    return "\n".join(rows)


class RecordingTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = recording()

    def test_boundaries(self):
        data = compare(self.data, self.data, self.data)
        self.assertEqual(data["idle_economy"], dict(total=918, equal=918, first=None))
        self.assertEqual(data["idle_roster"], dict(total=283, equal=283, first=None))
        self.assertEqual((data["pc_damage"], data["pc_loss"]), (3156, 8871))
        self.assertEqual(data["active_roster"]["equal"], 920)
        self.assertIsNone(data["reference_seed"])

    def test_one_different_field(self):
        variant = self.data.replace("REC E 8862 1 25", "REC E 8862 1 26")
        variant = variant.replace("REC U 3147 1 0 acu 12", "REC U 3147 1 0 acu 13")
        variant = variant.replace("REC U 618 1 1 engineer 2 3 75", "REC U 618 1 1 engineer 2 3 65")
        data = compare(self.data, variant, variant)
        self.assertEqual(data["idle_economy"], dict(total=918, equal=917, first=8862))
        self.assertEqual(data["idle_roster"], dict(total=283, equal=281, first=618))
        self.assertEqual(data["x64_damage"], 618)
        self.assertEqual(data["pc_damage"], 3156)

    def test_early_defeat(self):
        prefix = self.data.split("\nREC E 8880 1")[0]
        terminal = prefix + "\nREC STOP 8875 defeat\n"
        data = compare(self.data, self.data, terminal)
        self.assertEqual((data["active_samples"], data["active_stop"], data["after_stop"]), (919, 8875, 1))
        self.assertEqual(data["active_roster"], dict(total=919, equal=919, first=None))
        self.assertEqual(data["x64_loss"], 8871)
        for bad in (prefix, terminal.replace("REC E 618 2", "SKIP"), terminal + "REC STOP 8875 defeat",
                    terminal.replace("8875", "8881"), terminal.replace("defeat", "victory"),
                    prefix.split("\nREC E 8871 1")[0] + "\nREC STOP 8866 defeat",
                    terminal + "REC U 8880 1 0 acu 12 14 490 500 1", self.data + "\nREC STOP 8875 defeat"):
            with self.assertRaises(ValueError):
                compare(self.data, self.data, bad)
        with self.assertRaises(ValueError):
            compare(self.data, terminal, self.data)

    def test_malformed_records(self):
        for text in ("REC E 1", "REC U 1 2", "REC U 1 2 3", "REC E 1 2 3",
                     self.data + "\nREC E 609 1 1 2 3 4 5",
                     self.data + "\nREC U 609 1 0 acu 1 2 3 3 1"):
            with self.assertRaises(ValueError):
                parse(text)
        for row in ("REC E 8880 2", "REC U 609 1 2", "REC U 8862 1 0"):
            with self.assertRaises(ValueError):
                reference(self.data.replace(row, "SKIP"))
        for row in ("REC E 8880 2", "REC U 609 2 42"):
            with self.assertRaises(ValueError):
                compare(self.data, self.data, self.data.replace(row, "SKIP"))


if __name__ == "__main__":
    unittest.main()
