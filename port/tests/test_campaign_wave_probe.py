from pathlib import Path
import tempfile
import unittest

import check_campaign_wave_probe as wave


def session():
    messages = [
        "PLAY 12 DIALOG_ID_1 1.70000 /movies/test.sfd",
        "UPDATE 13 Objective0 progress (0/25)",
        "FINISHED 34 DIALOG_ID_1",
        "POS 40 1 2 3 0",
        wave.TRIGGER,
        *(f"POS {t} 1 2 3 1" for t in [41, 42, 50, 83]),
        *(f"UPDATE {i+100} Objective0 progress ({i}/25)" for i in range(1, 26)),
        "UPDATE 125 Objective0 complete complete",
        "RESEARCH_OPEN 201", "BUY 241 11.25", "RESEARCH 276 true true",
        "INVASION 301", "SEND 346 40 572.974731 110.023438 477.940582",
        *(f"UNIT 346 {i+1} uul0101" for i in range(40)),
        "LOSS 384", "UPDATE 417 Objective4 progress (1/2)",
        "SEND 418 1 600.038574 114.427925 478.107971", "UNIT 418 5 uul0101",
        "UPDATE 508 Objective4 complete complete",
        "RESULT 620 SC2_CA_U01 UEF 2 true true true",
    ]
    data = "".join("SC2WAVE " + line + "\n" for line in messages)
    pc = "info: " + wave.LAUNCH + "\n" + data + """SC2WAVE NOTICE 62.01 SC2_CA_U01
SC2WAVE DIALOG <LOC CAMPMGR_0000>Operation completed CampaignSummary
SC2WAVE FINISHED
SC2WAVE EXIT
"""
    native = """new SC2_CA_U01 tick 0 armies 4 difficulty 2 skip 1
PC movie input 34 1
""" + data + """Wave dialog 620 Operation completed
Wave briefing UEF SC2_CA_U02 2
stockmissions wave passed
"""
    return pc, native


class Wave(unittest.TestCase):
    def setUp(self):
        self.pc, self.player = session()

    def test_inputs_are_separate(self):
        result = wave.compare(self.pc, self.player)
        self.assertEqual(result["status"], "match")
        self.assertEqual(result["movieInputs"], 1)
        self.assertEqual(result["pcEvents"], len(wave.records(self.pc)) - 5)
        with tempfile.TemporaryDirectory() as root:
            log, inputs = Path(root) / "pc.log", Path(root) / "controls.txt"
            log.write_text(self.pc)
            self.assertEqual(wave.main([str(log), "--controls", str(inputs)]), 0)
            self.assertEqual(inputs.read_text(), "34 1\n")

    def test_wrong_or_incomplete_data(self):
        for source, old, new in [
            ("pc", "1234", "4321"), ("pc", "LOSS 384", "LOSS 100"),
            ("pc", "FINISHED 34", "FINISHED 10"), ("pc", "EXIT", "TIMEOUT"),
            ("pc", "SC2WAVE UPDATE 110", "MISSING UPDATE 110"),
            ("player", "PC movie input 34", "PC movie input 35"),
            ("player", "FINISHED 34", "FINISHED 35"), ("player", "UNIT 346 5 ", "UNIT 346 6 "),
            ("player", "UNIT 418 5 ", "UNIT 418 80 "), ("player", "wave passed", "wave aborted"),
        ]:
            with self.subTest(old=old), self.assertRaises(ValueError):
                wave.compare(self.pc.replace(old, new) if source == "pc" else self.pc,
                             self.player.replace(old, new) if source == "player" else self.player)

    def test_real_differences(self):
        for old, new in [("PLAY 12", "PLAY 13"), ("11.25", "11.5"),
                         ("POS 50 1", "POS 50 2"), ("LOSS 384", "LOSS 406"),
                         ("UPDATE 110", "UPDATE 111"), ("true true true", "true true false"),
                         ("Operation completed", "Operation failed")]:
            with self.subTest(old=old):
                result = wave.compare(self.pc, self.player.replace(old, new))
                self.assertEqual(result["status"], "different")
                self.assertIsNotNone(result["first"])


if __name__ == "__main__":
    unittest.main()
