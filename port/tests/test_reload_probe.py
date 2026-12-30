"""The original load needs its own baseline, including the restart transition."""
import unittest

from check_reload_probe import compare
from check_trial import MAP
from test_resume_probe import sample
from test_waypoint_probe import scenario


def reloaded(log, tick=124):
    end = {85: 505, 124: 1790, 18010: 18181}[tick]
    return "\n".join(["Map loader " + MAP, "OnPostLoad", f"SC2LAB LOAD {tick}",
                      f"SC2LAB UI {tick}", *log.splitlines()[2:], f"SC2LAB FINISH {end}",
                      "CloseConnector"])


def restart():
    pc = ["Map loader " + MAP, "OnPostLoad", "SC2LAB LOAD 124"]
    player = []
    for seat, tick in (("loaded", 124), ("fresh", 10)):
        pc += [f"SC2RESTART ACTORS {seat} {tick} uul0001 ucl0001",
               f"SC2RESTART WORLD {seat} {tick} {MAP.upper()} 2 1 true",
               f"SC2RESTART ARMY {seat} 1 ARMY_1 true 1 false",
               f"SC2RESTART ARMY {seat} 2 ARMY_2 false 2 false"]
        pc.append("SC2RESTART REQUEST 144" if tick == 124 else "SC2RESTART EXIT 30")
        player += [f"Restart world {seat} {tick} sc2_mp_001 2 1",
                   f"Restart army {seat} 1 ARMY_1 human 1 uul0001",
                   f"Restart army {seat} 2 ARMY_2 ai 2 ucl0001"]
    pc.append("CloseConnector")
    return "\n".join(pc), "\n".join(player)


class ReloadTests(unittest.TestCase):
    def test_combat_after_load(self):
        x64 = sample(True)
        result = compare(reloaded(x64), x64)
        self.assertEqual((result["status"], result["check"]), ("match", "old_save"))
        self.assertEqual(result["first_hit"], {"pc": 1718, "x64": 1718})
        changed = x64.replace("500 1000", "500 999", 1)
        self.assertEqual(compare(reloaded(x64), changed)["status"], "different")

    def test_route_after_load(self):
        x64 = scenario(17)[1]
        result = compare(reloaded(x64, 85), x64)
        self.assertEqual((result["status"], result["check"]), ("match", "move_save"))
        self.assertEqual(compare(reloaded(x64, 85), scenario(0)[1])["status"], "different")
        missing = reloaded(x64, 85).replace("SC2MOVE RESTORE 90 ", "REMOVED 90 ")
        with self.assertRaises(ValueError):
            compare(missing, x64)

    def test_late_order_compares_two_restored_games(self):
        observations = ["map SC2_MP_001 seed 123869704 seats 8",
                        "restored tick 18010 armies 8 view 100 local uul0001 at 872.5 338.5"]
        for tick in range(18010, 18110):
            x = min(879.5, 872.5 + (tick - 18010) / 5)
            order = "1 Move 879.5 338.5" if tick < 18048 else "0 - 0 0"
            observations.append(f"SC2MOVE RESTORE {tick} {x} 338.5 {order} - 0 0")
        x64 = "\n".join([*observations, "SC2MOVE END 18110"])
        pc = reloaded(x64, 18010)
        result = compare(pc, x64)
        self.assertEqual((result["check"], result["status"]), ("long", "match"))
        self.assertEqual(result["arrivals"], {"pc": [18048], "x64": [18048]})
        self.assertEqual(compare(pc.replace("18181", "18120"), x64)["status"], "match")
        self.assertEqual(compare(pc, x64.replace("872.7", "872.8"))["status"], "different")
        for old in ("FINISH 18181", "RESTORE 18109", "UI 18010"):
            with self.assertRaises(ValueError):
                compare(pc.replace(old, "missing"), x64)
        with self.assertRaises(ValueError):
            compare(pc, x64.replace("seats 8", "seats 2"))

    def test_requires_one_complete_load(self):
        x64 = sample(True)
        pc = reloaded(x64)
        for token in ("LOAD 124", "OnPostLoad", "Map loader", "FINISH 1790", "CloseConnector"):
            with self.subTest(token=token), self.assertRaises(ValueError):
                compare(pc.replace(token, "missing"), x64)
        with self.assertRaises(ValueError):
            compare(pc + "\nSC2MOVE END 490", x64)

    def test_restart(self):
        pc, x64 = restart()
        result = compare(pc, x64)
        self.assertEqual((result["status"], result["check"]), ("match", "restart"))
        for token in ("fresh 10", "human", "ucl0001", "ARMY_2"):
            with self.subTest(token=token):
                self.assertEqual(compare(pc, x64.replace(token, "wrong"))["status"], "different")
        with self.assertRaises(ValueError):
            compare(pc, x64.rsplit("\n", 1)[0])
        for token in ("REQUEST 144", "EXIT 30", "ACTORS fresh", "ARMY_1"):
            with self.subTest(token=token), self.assertRaises(ValueError):
                compare(pc.replace(token, "bad"), x64)


if __name__ == "__main__":
    unittest.main()
