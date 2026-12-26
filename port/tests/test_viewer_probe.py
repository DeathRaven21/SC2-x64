import unittest

from check_viewer_probe import compare

PC = """SC2VIEW start 12 1 0 0 -1
SC2VIEW hold 12 1 1 0 -1
SC2VIEW hold 12 1 1 0 -1
SC2VIEW hold 12 1 1 0 -1
SC2VIEW resume 18 1 0 0 -1
SC2VIEW first 26 1 0 0 1
SC2VIEW second 31 1 0 0 2
SC2VIEW again 37 1 0 0 1
SC2VIEW faster 158 1 0 10 1
SC2VIEW finish 486 1 0 10 1
""" + "SC2VIEW held 486 1 0 10 -1\n"*6 + """SC2VIEW leaving
CloseConnector
Abandon Joystick Focus [WorldCamera]
Remapped Joystick Bindings
Fidelity Value: 2
"""

NATIVE = """Title replay 485 ticks
Replay remapped Tab pause
Replay menu, pause depth and keypad speed controls passed
Replay local army followed 0, 1 and 0
Replay player tick 486 speed 10 focus 4294967295 observer 255
replay finished 486 beats 485 commands 20
Replay returned to title
"""


class Viewer(unittest.TestCase):
    def test_hold(self):
        self.assertEqual(compare(PC, NATIVE)["stopped_focus"], -1)

    def test_input_or_clock_difference(self):
        for old, new in (("hold 12", "hold 11"), ("0 0 2", "0 0 1"), ("10 -1", "10 1"),
                         ("1 0 10", "1 0 9"), ("CloseConnector", "")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                compare(PC.replace(old, new), NATIVE)

    def test_stale_observer(self):
        for old, new in (("4294967295", "0"), ("486", "485"), ("returned to title", "")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                compare(PC, NATIVE.replace(old, new))


if __name__ == "__main__":
    unittest.main()
