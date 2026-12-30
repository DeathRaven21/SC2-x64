"""Tests for the original campaign log comparator."""
import unittest

from check_campaign_probe import compare


PC = """info: SC2OP START /maps/SC2_CA_U02/SC2_CA_U02.scmap 73531 3 2 true uef true
info: SC2OP READY 1
info: SC2OP UIREADY 0.2 false
info: SC2OP CONTINUE_BEAT 2
info: SC2OP GOAL 12 Objective0 primary <LOC SCENARIO_0426>Example
info: SC2OP GOAL 12 Objective1 primary <LOC SCENARIO_0428>Example two
info: SC2OP PANEL 1.3 Objective1 primary <LOC SCENARIO_0428>Example two
info: SC2OP PANEL 1.3 Objective0 primary <LOC SCENARIO_0426>Example
info: SC2OP INACTIVE 31 false
info: SC2OP ACTIVE 3.3
info: SC2OP UNIT 170 0 uul0001 399.92429 111.54688 591.75897
info: SC2OP UNIT 240 0 uul0001 399.92429 111.54688 591.75897
info: SC2OP EXIT 24.5
"""

PLAYER = """queued /maps/SC2_CA_U02/SC2_CA_U02.scmap 3 armies 1 sources 3 teams
new SC2_CA_U02 tick 0 armies 3 difficulty 2 skip 1
startup ready 1 objective 12 active 31
commander uul0001 entity 0 bones 55
save tick 170 units 163 commander 0 position 399.92429 111.54688 591.75897 objectives 2
objective Objective1 primary <LOC SCENARIO_0428>Example two (0/9) incomplete
objective Objective0 primary <LOC SCENARIO_0426>Example (0/15) incomplete
commander uul0001 entity 0 bones 55
continuous tick 240 units 165 commander 0 position 399.92429 111.54688 591.75897 objectives 2
loaded SC2_CA_U02 tick 170 armies 3 difficulty 2 skip 1
stockmissions passed
"""


class CampaignComparison(unittest.TestCase):
    def test_goal_order_is_independent_of_table_iteration(self):
        self.assertEqual(compare(PC, PLAYER)["status"], "match")

    def test_difficulty_must_match_both_logs(self):
        for level in (1, 3):
            pc = PC.replace("73531 3 2 true", f"73531 3 {level} true")
            native = PLAYER.replace("difficulty 2", f"difficulty {level}")
            with self.subTest(level=level):
                self.assertEqual(compare(pc, native, level)["status"], "match")
                for a, b, option in ((pc, native, 2), (PC, native, level), (pc, PLAYER, level), (pc, native, 4)):
                    with self.assertRaises(ValueError):
                        compare(a, b, option)

    def test_different(self):
        for old, new, field in (("active 31", "active 32", "active"),
                                ("399.92429", "399.92430", "170"),
                                ("objective 12", "objective 13", "objective"),
                                ("SCENARIO_0428", "SCENARIO_0430", "goals")):
            result = compare(PC, PLAYER.replace(old, new, 1))
            self.assertEqual(result["checks"]["first"]["key"], field)

    def test_wrong_or_missing_pc_input(self):
        for old, new in ((" 73531 ", " 73532 "), (" uef ", " cybran "),
                         ("PANEL 1.3 Objective1", "UNKNOWN"), ("EXIT", "UNFINISHED"),
                         ("UNIT 240", "UNIT 241"), ("111.54688", "NaN"),
                         ("CONTINUE_BEAT 2", "CONTINUE_BEAT 1")):
            with self.assertRaises(ValueError):
                compare(PC.replace(old, new), PLAYER)

    def test_bad_player_evidence(self):
        for old, new in (("skip 1", "skip 0"), ("stockmissions passed", "stopped"),
                         ("objective Objective0", "unavailable"), ("tick 240", "tick 239"),
                         ("continuous tick", "loaded SC2_CA_U02\ncontinuous tick")):
            with self.assertRaises(ValueError):
                compare(PC, PLAYER.replace(old, new))


if __name__ == "__main__":
    unittest.main()
