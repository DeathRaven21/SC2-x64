"""Controlled group capture and order diagnostics."""
import unittest

from check_groups_probe import ACTIONS, KEYS, compare
from check_trial import EXPECTED, MAP


def inputs():
    pc = ["Map loader " + MAP] + ["SC2PAIR " + " ".join(r) for r in EXPECTED]
    player = ["Player window 1280x720", "SC2_MP_001 1024 x 1024 water 1 chunks 12", "finished 199 callback_errors 0 fatal 0"]

    def add(row):
        pc.append("SC2GROUP " + row)

    add("VIEW 1280 729 1280 729 18 2304")
    for i, xyz in enumerate(("669.5 19 345.5", "663 19 339", "663 19 343")):
        add(f"WORLD {i} {xyz}")
        add(f"PROJECT {i} {610+i} {333+i}")
        player.append(f"HUD group unit {i} {xyz}")
    for name, mask in zip(ACTIONS, ("111", "011", "011", "100", "111", "011", "011", "100")):
        row = f"{name} {mask.count('1')} " + " ".join(mask)
        add("SELECT " + row)
        player.append("HUD selection " + row)
    for phase in ("initial", "single"):
        add(f"CAMERA {phase} 669.5 345.5 60 60")
    add("CAMERA commander 669.46 345.33 63.875 63.875")
    add("CAMERA target 663 341 44 44")
    player += ["HUD single 669.5 345.5 669.5 345.5", "HUD group 1 focus 663 341 range 44 expected 663 341 44"]
    for key, name in zip(KEYS, ("Attack", "Patrol", "Repair", "Capture", "Reclaim", "Move", "Move")):
        add(f"BIND {key} StartCommandMode order RULEUCC_{name}")
        add(f"START order RULEUCC_{name}")
        add(f"MODE {key} order RULEUCC_{name}")
        player.append("HUD mode RULEUCC_" + name)
    for actor in (1, 2):
        for i in (1, 2, 3):
            cmd = "FormMove" if i == 3 else "FormAggressiveMove"
            add(f"ROUTE {actor} {i} {cmd} {i} 345.5")
            if actor == 1:
                player.append(f"HUD waypoint {i} {cmd} {i} 345.49")
    player.append("HUD Alt right click, Shift-Alt append and Shift move at tick 10")
    add("END 12")
    return "\n".join(pc), "\n".join(player)


class TestGroups(unittest.TestCase):
    def test_fields(self):
        result = compare(*inputs())
        self.assertEqual(result["status"], "match")
        self.assertEqual(result["checks"]["selections"]["count"], 8)
        self.assertEqual(result["checks"]["modes"]["count"], 7)
        self.assertAlmostEqual(max(result["targets"]["max_per_axis"]), .01)

    def test_unit_mask_mode_order_focus_and_click(self):
        pc, player = inputs()
        for source, dest in [("append 3 1 1 1", "append 2 0 1 1"), ("663 19 339", "663 19 340"),
                             ("341 range 44 expected 663 341", "342 range 44 expected 663 342"),
                             ("RULEUCC_Attack", "RULEUCC_Patrol"), ("FormAggressiveMove", "FormMove"),
                             ("345.49", "345.45")]:
            with self.subTest(source):
                self.assertEqual(compare(pc, player.replace(source, dest, 1))["status"], "different")

    def test_reject_partial_or_invalid_capture(self):
        pc, player = inputs()
        for a, b in [("PROJECT 1 611", "PROJECT 1 -1"), ("END 12", "END 10"),
                     ("ROUTE 2 1", "ROUTE 2 2"), ("MODE A order", "MODE A false"),
                     ("CAMERA single 669.5", "CAMERA single 667"),
                     ("CAMERA initial 669.5", "CAMERA initial nan")]:
            with self.subTest(a), self.assertRaises(ValueError):
                compare(pc.replace(a, b), player)
        with self.assertRaises(ValueError):
            compare(pc, player.replace("callback_errors 0", "callback_errors 2"))


if __name__ == "__main__":
    unittest.main()
