"""Sensitivity checks for the combat event and offline mixer comparison."""
import unittest

from check_mix_probe import REQUESTS, compare


def inputs():
    records = ["SC2MIX TICK 10", "SC2MIX MUTE 0"]
    records += [f"SC2MIX PLAY {name} true SC2/example/{name}" for name in REQUESTS]
    records += ["SC2MIX STOP track", "SC2MIX END"]
    pc = ["Audio: Verbose logging enabled", "Audio: Initialization complete",
          "FMOD version: 1", "FMOD::LoadFEV: Loaded file", "/maps/SC2_MP_001/map",
          *records, "CloseConnector"]
    x64 = ["Player audio source SC2_PCM_BANKS", "Player audio opened offline events 2730 banks 9",
           "SC2_MP_001 1024 x 1024 water 1",
           *records, "Combat audio starts 9",
           "Player audio muted frames 4800 signal 0 active 11 starts 10 missing 0 errors 0",
           "Player audio audible frames 48000 signal 45210 active 10 starts 10 missing 0 errors 0",
           "finished 10 callback_errors 0 fatal 0"]
    return "\n".join("info: " + s for s in pc), "\n".join(x64)


class TestCombatAudio(unittest.TestCase):
    def test_complete(self):
        self.assertEqual(compare(*inputs())["status"], "match")

    def test_installed_player(self):
        pc, x64 = inputs()
        x64 = x64.replace("SC2_PCM_BANKS", "stock PC projects")
        helper = "Player audio helper profile Audio-0123456789abcdef/SC2-StockAudio32.exe\n"
        layout = "Player audio layout 2 speakers\n"
        self.assertEqual(compare(pc, helper + layout + x64), compare(pc, x64))
        for bad in (helper * 2, layout * 2, layout.replace("2", "0"),
                    helper.replace("profile", "failed"), "Player audio missing 1\n"):
            with self.subTest(line=bad), self.assertRaises(ValueError):
                compare(pc, bad + x64)

    def test_reference(self):
        pc, x64 = inputs()
        for old, new in [("PLAY tank true", "PLAY tank false"), ("MUTE 0", "MUTE 1"),
                         ("CloseConnector", "FMOD error\nCloseConnector"),
                         ("SC2MIX STOP track", "SC2MIX STOP halt"), ("TICK 10", "TICK 11")]:
            with self.subTest(old=old), self.assertRaises(ValueError):
                compare(pc.replace(old, new), x64)

    def test_mixer(self):
        pc, x64 = inputs()
        for old, new in [("signal 0", "signal 1"), ("signal 45210", "signal 0"),
                         ("offline", "XAudio"), ("errors 0", "errors 1"), ("missing 0", "missing 1"),
                         ("SC2/example/step", "SC2/example/other"), ("PLAY move", "PLAY stop"),
                         ("SC2MIX END", ""), ("audio starts 9", "audio starts 8")]:
            with self.subTest(old=old), self.assertRaises(ValueError):
                compare(pc, x64.replace(old, new))


if __name__ == "__main__":
    unittest.main()
