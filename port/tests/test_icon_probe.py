"""Check the pairing of PC console replies and live player observations."""
import unittest

from check_icon_probe import compare, FLAGS, KEYS
from check_trial import EXPECTED, MAP


def inputs():
    pc = ["Map loader " + MAP] + ["SC2PAIR " + " ".join(r) for r in EXPECTED]
    player = ["SC2_MP_001 1024 x 1024 water 1 chunks 12",
              "HUD Alt-L bars 3 to 0 to 3, Ctrl-Y close icons 0 to 3 to 0",
              "HUD Ctrl-W layers 2 Ctrl-I combined 4 cleared 0 Ctrl-O restored tick 10",
              "HUD Ctrl-U hidden then restored 4 range layers tick 10",
              "finished 399 callback_errors 0 fatal 0"]
    state = [1, 0, 1, 0, 0, 1]
    names = ("Alt-L", "Ctrl-Y", "Ctrl-U", "Ctrl-W", "Ctrl-I", "Ctrl-O")
    replies = []
    for i, key in enumerate(("",) + KEYS):
        if key:
            pc.append(f"SC2ICON KEY {i} {key} action")
            pos = names.index(key)
            state[pos] ^= 1
            if pos < 3:
                value = "on" if state[pos] else "off"
                replies.append(f"SC2ICON RENDER {i} toggled {FLAGS[pos]} is now {value}")
        pc.append(f"SC2ICON RANGES {i} " + " ".join(map(str, state[3:])))
        for j, name in enumerate(FLAGS):
            replies.append(f"SC2ICON RENDER {i} bool {name} is " + ("on" if state[j] else "off"))
        player.append(f"HUD indicators {i} " + " ".join(map(str, state)))
    return "\n".join(pc+replies+["SC2ICON END 12"]), "\n".join(player)


class IndicatorTests(unittest.TestCase):
    def test_states(self):
        self.assertEqual(compare(*inputs())["status"], "match")

    def test_hidden_range_loss(self):
        pc, player = inputs()
        loss = player.replace("7 1 0 0 1 1 1", "7 1 0 0 0 0 1")
        result = compare(pc, loss)
        self.assertEqual(result["status"], "different")
        self.assertEqual(result["states"]["first"]["key"], 7)

    def test_missing(self):
        pc, player = inputs()
        for a, b in ((pc.replace("Ctrl-Y", "Ctrl-H"), player),
                     (pc.replace("bool ren_ui", "missing ren_ui"), player),
                     (pc, player.replace("indicators 9", "indicators 8")),
                     (pc, player.replace("restored 4", "restored 2"))):
            with self.assertRaises(ValueError):
                compare(a, b)


if __name__ == "__main__":
    unittest.main()
