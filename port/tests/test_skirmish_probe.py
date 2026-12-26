"""Synthetic Lua callback records, no game data required."""
import unittest

from check_skirmish_probe import audit


TRACE = """REC START every 10 ticks, tick 609
REC E 609 1 4 5 6 7 8
REC N 609 1 0 commander
REC U 609 1 0 commander 2 3 20 20 1.00 .
REC E 609 2 4 5 6 7 8
REC N 609 2 7 drone
REC U 609 2 7 drone 4 5 10 10 1.00 BuGu
REC E 618 1 4 5 6 7 8
REC U 618 1 0 commander 2 3 19 20 1.00 .
REC E 618 2 4 5 6 7 8
REC D 618 7
REC E 627 1 4 5 6 7 8
REC E 627 2 4 5 6 7 8
REC N 627 2 7 tank
REC U 627 2 7 tank 3 4 30 30 1.00 Mo
REC D 627 0
REC STOP 628 defeat
"""


class LuaProbeTests(unittest.TestCase):
    def test_reuse_and_loss(self):
        report = audit(TRACE)
        self.assertEqual(report["samples"], 3)
        self.assertEqual(report["reused_ids"], 1)
        self.assertEqual(report["commander_gone"], 627)
        self.assertEqual(report["first_damage"][0]["tick"], 618)
        self.assertEqual(report["state_tags"][2], {"BuGu": 1, "Mo": 1})

    def test_reject_invalid_trace(self):
        for old, new in (("618", "619"), ("REC D 627 0", ""), ("REC D 618 7", "REC D 618 7\nREC D 618 7"),
                         ("REC N 627 2 7 tank", ""), ("BuGu", "?"), ("REC STOP 628 defeat", "")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                audit(TRACE.replace(old, new))


if __name__ == "__main__":
    unittest.main()
