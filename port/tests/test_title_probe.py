"""End-to-end log checks for the first match after a title launch."""
import unittest

from check_title_probe import compare


PC = """info: SC2TITLE FRONT true false
info: SC2TITLE READY 1
info: SC2PAIR SEED 1234
info: SC2PAIR S 1 ARMY_1 1 1 1 true{space}
info: SC2PAIR S 2 ARMY_2 2 2 2 false Normal
info: SC2TITLE GAME false
info: Map loader /maps/sc2_mp_105/sc2_mp_105.scmap
info: SC2TITLE GAME true
info: SC2TITLE WORLD /maps/SC2_MP_105/SC2_MP_105.scmap 2 1 3.01
info: SC2TITLE ARMY 1 ARMY_1 true 1 false
info: SC2TITLE ARMY 2 ARMY_2 false 2 false
info: SC2TITLE EXIT
""".format(space=" ")

PLAYER = """Title movie 1280x720 1600 frames 30.000 fps
Menu click rb_skirmish (394,491) hit rb_skirmish
Menu click rb_creategame (776,491) hit rb_creategame
Menu click btn_launch (1017,710) hit btn_launch
Menu launch /maps/SC2_MP_105/SC2_MP_105.scmap armies 2 sources 1 teams 2 seed 1234
Loading complete 66 paints 66 movie draws
Seat 1 ARMY_1 team 1 color 1 Human
Seat 2 ARMY_2 team 2 color 2 Normal
Map player sc2_mp_105 uub0702 builds 8 land 24 tabs 5 icons 3 tick 30
"""


class TitleProbe(unittest.TestCase):
    def test_title(self):
        self.assertEqual(compare(PC, PLAYER)["status"], "match")

    def test_setup_differences(self):
        for old, new, field in [("team 2", "team 1", "seats"), ("Normal", "Hard", "seats"),
                                ("seed 1234", "seed 1235", "seed"), ("sources 1", "sources 2", "sources")]:
            result = compare(PC, PLAYER.replace(old, new))
            self.assertEqual(result["checks"]["first"]["key"], field)

    def test_incomplete(self):
        for marker in ("FRONT", "READY", "GAME true", "WORLD", "EXIT", "SEED"):
            with self.assertRaises(ValueError):
                compare(PC.replace(marker, "-"), PLAYER)
        for marker in ("Title movie", "hit rb_skirmish", "Loading complete", "tick 30", "Seat 2"):
            with self.assertRaises(ValueError):
                compare(PC, PLAYER.replace(marker, "-"))

    def test_later_launch_cannot_supply_missing_evidence(self):
        with self.assertRaises(ValueError):
            compare(PC, PLAYER.partition("Map player")[0] + PLAYER)


if __name__ == "__main__":
    unittest.main()
