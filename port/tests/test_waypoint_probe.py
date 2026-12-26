"""Test moving save comparisons with and without an arrival delay."""
import unittest

from check_trial import EXPECTED, MAP
from check_waypoint_probe import compare


def step(t, delay):
    if t < 128+delay:
        return f"{670+t/4} 345.5 2 Move 701.5 345.5 Move 701.5 377.5"
    if t < 256+delay:
        return f"701.5 {345.5+(t-128-delay)/4} 1 Move 701.5 377.5 - 0 0"
    return "701.5 377.5 0 - 0 0 - 0 0"


def scenario(delay=0):
    pc = ["Map loader " + MAP] + ["SC2PAIR " + " ".join(r) for r in EXPECTED]
    pc.append("SC2MOVE ORDERS 42 Move 701.5 345.5 Move 701.5 377.5")
    player = ["map SC2_MP_001 seed 123 seats 2",
              "restored tick 85 armies 2 view 20 local uul0001 at 691.250000 345.500000"]
    for t in range(40, 491):
        pc.append(f"SC2MOVE VIEW {t} {step(t, 0)}")
        if t == 80:
            pc.append("SC2MOVE REQUEST 80")
        if t == 86:
            pc.append("SC2MOVE SAVED true")
        if 85 <= t < 490:
            player.append(f"SC2MOVE RESTORE {t} {step(t, delay)}")
    pc.append("SC2MOVE END 490")
    player.append("SC2MOVE END 490")
    return "\n".join(pc), "\n".join(player)


class WaypointTests(unittest.TestCase):
    def test_exact(self):
        self.assertEqual(compare(*scenario())["status"], "match")

    def test_queue_survives_delay(self):
        result = compare(*scenario(17))
        self.assertEqual(result["status"], "different")
        self.assertTrue(result["completed"])
        self.assertEqual(result["at_restore"]["different"], 0)
        self.assertEqual(result["transitions"]["x64_loaded"], [145, 273])

    def test_wrong_save_or_order(self):
        pc, x64 = scenario()
        for a, b in ((pc.replace("SAVED true", "SAVED false"), x64),
                     (pc, x64.replace("RESTORE 116", "RESTORE 115")),
                     (pc, x64.replace("Move 701.5 377.5", "Move 701.5 377.75")),
                     (pc, x64.replace("691.250000", "691.500000"))):
            with self.assertRaises(ValueError):
                compare(a, b)


if __name__ == "__main__":
    unittest.main()
