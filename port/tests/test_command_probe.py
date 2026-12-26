"""Synthetic PC and player samples. No installation required."""
import unittest

from check_command_probe import LAST, TECH, compare
from test_field_probe import header


def generated():
    pc = header()
    player = []
    inputs = [
        "KEY 35 LeftBracket UI_Lua UISetNextSelectionFireMode()", "MIXED 63 -1 0 1",
        "KEY 63 LeftBracket UI_Lua UISetNextSelectionFireMode()", "CYCLED 91 -1 1 2",
        "GROUND 119 2 2 2", "KEY 119 Tab ToggleResearchMenu",
    ]
    for name, count in zip(("LAND", "AIR", "NAVAL", "STRUCTURES", "COMMANDER"), (24, 23, 16, 25, 25)):
        inputs.append(f"TAB 141 UEF_{name} ROOT {count} 2")
        player.append(f"Tab {name} {count} nodes")
    for i, (name, t, cost) in enumerate(zip(TECH, (150, 190, 2005), (3, 2, 2))):
        inputs += [f"BUY {t} {name} {i} {cost} 5", f"PREDICT {t} {name} {cost} 1"]
        player.append(f"Commander research {name} id {i} cost {cost} balance {cost} to 0 at tick 50")
    player.extend(["HUD LeftBracket cycled the commander and tank independently",
                   "HUD mixed commander and tank switched to Hold Ground",
                   "HUD K activated Hunker from the ability keymap",
                   "HUD Hunker slot 8 active 245 cooldown 285 ready 340",
                   "Placement at 662 351 status 0 tiles 36 draws 2",
                   "Placement at 662 351 status 1 tiles 36 draws 2",
                   "Construction effects 20 particles 4 beams 3 draws",
                   "finished 500 callback_errors 0 fatal 0"])
    inputs += ["KEY 2040 Tab ToggleResearchMenu"]
    inputs += [f"KEY {t} K UICommandSpecAbil acu_hunker" for t in (2060, 2100, 2180)]
    inputs.append("STOP 2460 13")
    pc.extend("SC2ORDERS " + s for s in inputs)
    series = []
    for t in range(1, LAST+1):
        if t in (20, 340):
            series.append(f"SC2COMMAND SITE {t} {int(t == 20)}")
        hp, regen, hunker = (int(t >= n) for n in (175, 219, 2048))
        balance = 5 + (t-1)*.001 - 3*(t >= 171) - 2*(t >= 215) - 2*(t >= 2044)
        state = "1 0 1 0" if 2104 <= t < 2151 else "1 0 0 1" if 2151 <= t < 2200 else "0 1 0 0"
        tank = "-1 -1" if t < 10 else f"3 {int(t >= 41) + int(t >= 73)}"
        building = "1 4" if t >= 30 else "0 -1"
        progress = max(0, min(1, (t - 30) / 241))
        series.append(f"SC2COMMAND T {t} {balance} {hp} {regen} {hunker} {20000+5000*hp} "
                      f"{state} {int(t >= 73)+int(t >= 97)} {tank} {building} "
                      f"{progress} {int(30 <= t < 271)} {6*int(t >= 31)}")
    series.append(f"SC2COMMAND END {LAST}")
    tail = ["PC replay steps 2510/2510 ticks 2510 opening 1 paused 0 stopped 0 commands 76/76 startup 5",
            "PC sync matched 50 different 0 total 50 first -1 notices 0"]
    return "\n".join(pc+series), "\n".join(series+tail), "\n".join(player)


class CommandComparison(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.logs = generated()

    def test_match(self):
        result = compare(*self.logs)
        self.assertEqual(result["status"], "match")
        self.assertEqual(result["events"]["hunker"], [2104, 2151, 2200])

    def test_reject_incomplete(self):
        for i, old, new in ((0, "K UICommand", "F UICommand"), (0, "SITE 340 0", "SITE 340 1"),
                            (0, "MIXED 63 -1", "MIXED 63 1"), (1, "76/76", "75/76"),
                            (1, "different 0", "different 1"), (1, f"END {LAST}", ""),
                            (2, "AIR 23", "AIR 24"), (2, "3 to 0", "3 to 1"),
                            (2, "fatal 0", "fatal 1")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                logs = list(self.logs)
                logs[i] = logs[i].replace(old, new)
                compare(*logs)

    def test_first_difference(self):
        pc, x64, player = self.logs
        changed = x64.replace("SC2COMMAND T 2 5.001 ", "SC2COMMAND T 2 5.002 ")
        result = compare(pc, changed, player)
        self.assertEqual(result["frames"]["first"]["key"], 2)
        self.assertEqual(result["status"], "different")


if __name__ == "__main__":
    unittest.main()
