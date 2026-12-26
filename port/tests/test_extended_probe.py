"""Reject missing PC snapshots, unfinished replays and truncated restores."""
import unittest

from check_extended_probe import compare, SETUP, TICKS
from check_trial import MAP


def fixture():
    live = ["Map loader " + MAP] + ["SC2PAIR " + " ".join(row) for row in SETUP]
    sim = [f"SC2LONG SAMPLE {tick} 8 573 104 867.5 338.5" for tick in TICKS]
    sim.append("SC2LONG ORDER 17991 Move 879.5 338.5")
    replay = sim + ["PC replay steps 18128/18128 ticks 18128 opening 1 paused 0 stopped 0 commands 444/444 startup 4",
                    "PC sync matched 363 different 0 total 363 first -1 notices 0"]
    live.extend(sim)
    save = ["map SC2_MP_001 seed 12 seats 8",
            "restored tick 18005 armies 8 view 50 local uul0001 at 870.500000 338.500000"]
    for tick in range(17990, 18126):
        x = min(879.5, 867.5+(tick-17990)/5)
        busy = int(tick < 18050)
        live.append(f"SC2LONG VIEW {tick} {x} 338.5 {busy}")
        if tick == 18000:
            live.extend(["SC2LONG REQUEST 18000", "SC2LONG SAVED true"])
        if 18005 <= tick < 18105:
            first = "Move 879.5 338.5" if busy else "- 0 0"
            save.append(f"SC2MOVE RESTORE {tick} {x} 338.5 {busy} {first} - 0 0")
    live.append("SC2LONG END 18125")
    save.append("SC2MOVE END 18105")
    return tuple("\n".join(stream) for stream in (live, replay, save))


class ExtendedTests(unittest.TestCase):
    def test_session(self):
        self.assertEqual(compare(*fixture())["status"], "match")

    def test_late_difference(self):
        pc, replay, save = fixture()
        result = compare(pc, replay.replace("17990 8 573", "17990 8 520"), save)
        self.assertEqual(result["observations"]["first"]["key"], 17990)

    def test_invalid(self):
        for i, word in ((0, "SAVED true"), (0, "VIEW 18000"), (1, "different 0"),
                        (1, "SAMPLE 9000"), (2, "RESTORE 18040"), (2, "Move")):
            data = list(fixture())
            data[i] = data[i].replace(word, "missing")
            with self.subTest(word=word), self.assertRaises(ValueError):
                compare(*data)


if __name__ == "__main__":
    unittest.main()
