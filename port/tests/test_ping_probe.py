"""Regression tests for timing, style, lock release and overlapping meshes."""
import unittest

from check_ping_probe import compare, PINGS
from check_trial import EXPECTED, MAP


def inputs():
    pc = ["Map loader " + MAP] + ["SC2PAIR " + " ".join(r) for r in EXPECTED]
    sim = []
    for i, spec in enumerate(PINGS, 1):
        pc.extend([f"SC2PING KEY {20*i} F{i+4}", f"SC2PING DISPLAY {20*i+6} " + " ".join(spec)])
    pc.append("SC2PING EXIT 185")
    for tick in range(5, 171):
        for i, spec in enumerate(PINGS, 1):
            if tick == 20*i+66:
                sim.append(f"SC2PING GONE {tick} 1342177280 60")
        count = sum(20*i+6 < tick < 20*i+66 for i in range(1, 4))
        sim.append(f"SC2PING T {tick} {count}")
        for i, spec in enumerate(PINGS, 1):
            if tick == 20*i+5:
                sim.append(f"SC2PING DATA {tick} " + " ".join(spec)
                           + f" 0 6 {660+i*5} 22 {349+i*4} sound")
            if tick == 20*i+6:
                sim.append(f"SC2PING MESH {tick} 1342177280")
    sim.append("SC2PING END 170 3")
    end = ["PC replay steps 194/194 ticks 194 opening 1 paused 0 stopped 0 commands 11/11 startup 5",
           "PC sync matched 4 different 0 total 4 first -1 notices 0"]
    ui = ["SC2_MP_001 1024 x 1024 water 1 chunks 12",
          "HUD F5 alert yellow, F6 move blue, F7 attack red cleared at tick 285",
          "finished 312 callback_errors 0 fatal 0"]
    return tuple("\n".join(lines) for lines in (pc+sim, sim+end, ui))


class PingTests(unittest.TestCase):
    def test_overlapping(self):
        result = compare(*inputs())
        self.assertEqual(result["status"], "match")
        self.assertEqual(result["events"]["count"], 176)

    def test_replay_difference(self):
        pc, replay, ui = inputs()
        for a, b in (("attack red", "attack blue"), ("665 22", "666 22")):
            self.assertEqual(compare(pc, replay.replace(a, b), ui)["status"], "different")

    def test_incomplete(self):
        for i, text in ((0, "DISPLAY 26"), (0, "KEY 40"), (1, "GONE 126"),
                        (1, "T 66 2"), (1, "matched 4"), (2, "cleared")):
            args = list(inputs())
            args[i] = args[i].replace(text, "missing")
            with self.subTest(text=text), self.assertRaises(ValueError):
                compare(*args)


if __name__ == "__main__":
    unittest.main()
