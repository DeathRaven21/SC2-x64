"""Validate controlled result captures, including order delivery and final frame."""
import unittest

from check_results_probe import LABELS, MAP, MUSIC, SETUP, compare


def logs(won=False):
    pc = ["Map loader " + MAP] + ["SC2PAIR " + " ".join(row) for row in SETUP]
    player = [f"Menu launch {MAP} armies 2 sources 1 teams 2 seed 1234",
              "Outcome speed 1 lag 500 lead 6", "Outcome seat ARMY_1 1 1 0 local",
              "Outcome seat ARMY_2 2 2 1 Normal"]
    n = 11 if won else 105
    t = 10 if won else n
    victim = 2 if won else 1
    choice = str(won).lower()
    marks = [f"READY 8 {choice}"]
    if won:
        marks += ["ELIMINATE 10 2"]
    else:
        marks += ["SPEED 8 0"]
        for tick, armed in [(20, True), (34, False), (48, True)]:
            marks.extend([f"SPEED {tick} 1", f"CTRLK {tick} 1", f"ARMED {tick+7} {str(armed).lower()}"])
            player.extend([f"Outcome Ctrl-K {tick}", f"Outcome armed {tick+7} {int(armed)}"])
    marks += [f"DEAD {t} {victim}", f"RECEIVED {n} 1"]
    for name in (["other", LABELS[won]] if won else [LABELS[won], "other"]):
        marks.append(f"MESSAGE {n} 24 15 center {name}")
        player.append("Result label " + name)
    marks += [f"ARMY {n} {victim} defeat", f"ARMY {n} {3-victim} victory", f"CUE {n} {MUSIC[won]}",
              f"VICTORY {n} {choice}", f"SIMSTOP {n+151}", f"END {n+151} true"]
    pc += ["info: SC2RESULT " + row for row in marks]
    result = "victory" if won else "defeat"
    player += [f"Outcome dead {t} army {victim}", f"Skirmish notices {n} end {n+151} cue {MUSIC[won]}",
               f"Skirmish {result} cue, notices, final beat and results tabs passed"]
    return "\n".join(pc), "\n".join(player)


class TestResults(unittest.TestCase):
    def test_both(self):
        for won in [True, False]:
            self.assertEqual(compare(*logs(won))["status"], "match")

    def test_timing(self):
        pc, player = logs()
        for old, new in [("armed 27", "armed 21"), ("dead 105", "dead 104"), ("end 256", "end 255")]:
            report = compare(pc, player.replace(old, new))
            self.assertEqual(report["status"], "different")
            self.assertEqual(report["checks"]["different"], 1)

    def test_bad_capture(self):
        pc, player = logs()
        for old, new in [("SPEED 20 1", "SPEED 20 0"), ("SC2RESULT ARMED 41 false", ""),
                         ("SIMSTOP", "ERROR"), ("END 256 true", "END 256 false"),
                         ("SC2PAIR SEED 1234", "SC2PAIR SEED 13"), ("24 15 center", "24 5 center")]:
            with self.assertRaises(ValueError):
                compare(pc.replace(old, new), player)
        for old in ["lag 500", "Ctrl-K 34", "ARMY_2", "results tabs passed", "MP/Lose", "defeated!", MAP]:
            with self.assertRaises(ValueError):
                compare(pc, player.replace(old, ""))


if __name__ == "__main__":
    unittest.main()
