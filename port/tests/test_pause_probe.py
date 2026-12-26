"""Generated replay summaries for a single pause."""
import unittest

from check_pause_probe import compare
from test_field_probe import header


class PauseComparison(unittest.TestCase):
    def setUp(self):
        self.pc = "\n".join([*header(), "SC2PAUSE request 32 0", "SC2PAUSE hold 36 1",
                             *(["SC2PAUSE hold 37 1"]*3), "SC2PAUSE resume 37 0", "SC2PAUSE finish 160 0"])
        self.replay = """PC replay pause step 38 previous 37 tick 37
PC replay resume step 39 previous 37 tick 38
PC replay steps 166/166 ticks 165 opening 1 paused 1 stopped 0 commands 10/10 startup 5 trailing 0
PC sync matched 4 different 0 total 4 first -1 notices 0"""

    def test_valid(self):
        self.assertEqual(compare(self.pc, self.replay)["status"], "match")

    def test_shifted_resume(self):
        self.assertEqual(compare(self.pc, self.replay.replace("tick 38", "tick 39"))["status"], "different")

    def test_incomplete(self):
        for old, new in (("hold 37", "hold 38"), ("finish 160", "finish 155"), ("166/166", "165/166"),
                         ("paused 1", "paused 0"), ("total 4", "total 5"), ("different 0", "different 1")):
            with self.subTest(old=old):
                with self.assertRaises(ValueError):
                    compare(self.pc.replace(old, new), self.replay.replace(old, new))
