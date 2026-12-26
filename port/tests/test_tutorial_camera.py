import unittest

from check_stocktutorial import check_camera, recorded_camera


BEFORE = "433 57.2 772.4 50 2.8 .6"
AFTER = "432.95 57.3 772.53 49.81 2.8 .6"
PC = f"""info: SC2TUT START /maps/SC2_CA_TUT_01/SC2_CA_TUT_01.scmap 73531 4 2
info: SC2TUT BEFORE 12.1 {BEFORE}
info: SC2TUT AFTER 12.1 {AFTER}
info: SC2TUT INPUT 12.20000005
info: SC2TUT POSE 12.2 {AFTER}
info: SC2TUT POSE 12.3 {AFTER}
info: SC2TUT POSE 12.4 {AFTER}
info: SC2TUT EXIT
"""
NATIVE = f"tutorial camera before {BEFORE}\ntutorial camera after {AFTER}\n"


class TutorialCamera(unittest.TestCase):
    def test_replay(self):
        check_camera(NATIVE.replace("49.81", "49.810005"), recorded_camera(PC))

    def test_bad_recording(self):
        for old, new in (("73531", "73532"), ("AFTER 12.1", "AFTER 12.2"),
                         ("POSE 12.3", "POSE 11"), ("EXIT", ""), ("57.2", "nan"),
                         ("POSE 12.4 432.95", "POSE 12.4 433.2"), (" 50 ", " 51 ")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                recorded_camera(PC.replace(old, new))

    def test_bad_reprojection(self):
        for old, new in (("before", "after"), ("49.81", "50"), ("57.3", "inf"),
                         ("2.8", "2.7"), ("772.53", "772.5")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                check_camera(NATIVE.replace(old, new), recorded_camera(PC))


if __name__ == "__main__":
    unittest.main()
