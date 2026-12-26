"""Checks for missing, malformed and divergent camera observations."""
import unittest

from check_camera_probe import compare
from check_trial import EXPECTED, MAP


def captures():
    pc = ["Map loader " + MAP] + ["SC2PAIR " + " ".join(row) for row in EXPECTED]
    rows = [
        "VIEW 1280 720 1280 720 18 2304", "LIMITS 18 2304", "HUD 10 1.12 1600.9 4004.5",
        "CAP 10 2 500", "TANK 3 680 325", "MOVED 3 686 323", "MINI 0 1080 51 192 192",
        "MAP 1 192 192 512 511.875 1024", "DOT 1 96 96 1080 51", "DOT 2 110 87 1080 51", "MINIMIZED true",
        "CAMERA tracked 685.8 323 63 63", "CAMERA wide 512 511.875 2304 2304", "CAMERA pan 705 345 60 60",
    ]
    for name, target in [("commander", 63), ("jump", 63), ("start", 63), ("near", 19),
                         ("nearer", 18), ("out", 64), ("return", 64)]:
        rows.append(f"CAMERA {name} 669 345 {target} 63")
    rows.append("END 15")
    pc += ["info: SC2GROUP " + line for line in rows]
    player = """Player window 1280x720
SC2_MP_001 1024 x 1024 water 1 chunks 12
HUD map camera SC2_MP_001 1.5 0.5 1.77777779 2304
HUD clock 00:00:01 mass 1600 energy 4004 units 2/500 minimap 3 ACU 1 engineers 2
HUD commander 669 345 63
HUD limits 18 2304
HUD zoom 63 19 18 64
HUD overview 512 512 2304 2304
HUD pan 669 345 675 345 669 345
HUD tracking indicator followed T and cleared
HUD track 693 338 701 336 701 336.08
HUD minimap +14 -9 expected 586.666687 464 actual 586.666687 464.034
HUD menu, confirmation, pause, minimap drag, builders and orders passed
finished 199 callback_errors 0 fatal 0"""
    return "\n".join(pc), player


class CameraProbe(unittest.TestCase):
    def test_projection(self):
        result = compare(*captures())
        self.assertEqual(result["status"], "match")
        self.assertEqual(result["pc_projection"], [14, -9])
        self.assertAlmostEqual(result["drag_error"], .034)

    def test_differences(self):
        pc, player = captures()
        for a, b in [("1.5 0.5", "1.1 0.1"), ("19 18 64", "29 18 64"),
                     ("336.08", "331"), ("464.034", "465"), ("2/500", "3/500")]:
            with self.subTest(a):
                self.assertEqual(compare(pc, player.replace(a, b))["status"], "different")

    def test_incomplete_capture(self):
        pc, player = captures()
        for a, b in [("END 15", "END 12"), ("tracked 685.8", "tracked nan"),
                     ("MINIMIZED true", "MINIMIZED false"), ("110 87", "96 96")]:
            with self.assertRaises(ValueError):
                compare(pc.replace(a, b), player)
        with self.assertRaises(ValueError):
            compare(pc, player + "\nHUD limits 18 2304")


if __name__ == "__main__":
    unittest.main()
