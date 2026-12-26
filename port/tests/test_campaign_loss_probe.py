import unittest

import check_campaign_loss_probe as probe


EVENTS = """SC2LOSS KILL 80 0
SC2LOSS ENDED 80 false
SC2LOSS RESULT 180 SC2_CA_U01 UEF 2 false false false
"""
PC = f"""info: {probe.PC_START}
info: SC2OP READY 1
info: SC2OP CONTINUE_BEAT 2
info: SC2OP INACTIVE 32 false
{EVENTS}info: SC2LOSS NOTICE 18.12 SC2_CA_U01
info: SC2LOSS DIALOG <LOC CAMPMGR_0001>Operation failed CampaignSummary
info: SC2LOSS FINISHED
info: SC2LOSS EXIT
"""
OPEN = f"""{probe.LAUNCH}
Campaign defeat seed 73531
Campaign ready tick 1
Campaign input tick 40 loaded 1 active 1 locked 0 movie 0 paused 0 stopped 0 dialog 0
"""
RUN = f"""{OPEN}{EVENTS}Campaign loss result tick 180 notice Operation failed
Result action b_1_1 hit b_1_1
Result action btn_replayop hit btn_replayop
{probe.RETRY}
{OPEN}Campaign defeat retry SC2_CA_U01 tick 40
"""


class Defeat(unittest.TestCase):
    def test_match(self):
        report = probe.compare(PC, RUN.replace("\n", "\r\n"))
        self.assertEqual(report["status"], "match")
        self.assertEqual(report["checks"]["count"], 7)

    def test_drift(self):
        for old, new in [("180", "181"), ("ENDED 80", "ENDED 81"),
                         ("false false false", "false true false"), ("failed", "complete")]:
            with self.subTest(change=new):
                self.assertEqual(probe.compare(PC, RUN.replace(old, new))["status"], "different")

    def test_invalid_reference(self):
        for bad in (PC + PC, PC.replace("0\nSC2LOSS", "9\nSC2LOSS"),
                    PC.replace("73531", "1234"), PC.replace("false false false", "true true true"),
                    PC.replace("DIALOG", "OTHER"), PC.replace("EXIT", "TIMEOUT")):
            with self.assertRaises(ValueError):
                probe.compare(bad, RUN)

    def test_incomplete_player(self):
        for bad in (RUN.split("Campaign defeat retry")[0], RUN.replace("hit btn_replayop", "hit ?"),
                    RUN.replace(probe.RETRY, ""), RUN + "callback_errors 1\n",
                    RUN.replace("tick 180", "tick 181"), RUN.replace("KILL 80 0", "KILL 79 0")):
            with self.assertRaises(ValueError):
                probe.compare(PC, bad)


if __name__ == "__main__":
    unittest.main()
