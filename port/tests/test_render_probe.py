"""Adversarial checks for PC and x64 frame transfer evidence."""
from pathlib import Path
import tempfile
import unittest

from check_render_probe import HEADER, native, pc


class Transfers(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name)
        self.log = self.folder / "original.log"
        self.log.write_text(
            "info: SC2PAIR SEED 73531\ninfo: /maps/sc2_mp_001/sc2_mp_001.scmap\n"
            "info: SC2PIX OPTIONS 1024,768,60 128 0\ninfo: SC2PIX DUMP true nil\n"
            "info: SC2PIX DUMP true nil\ninfo: SC2PIX DONE\ninfo: CloseConnector\n")
        self.frames, self.backs = [], []
        for i in range(2):
            frame = self.folder / f"SCFrame_test_{i:05d}.bmp"
            back = self.folder / (frame.name + ".b0_a04")
            header = HEADER.pack(b"BM", 70, 0, 0, 54, 40, 2, 2, 1, 32, 0, 0, 0, 0, 0, 0)
            pixels = bytes([50 + i, 7, 9, 0]) + bytes(12)
            frame.write_bytes(header + pixels)
            back.write_bytes(header + pixels[:-1] + b"\xff")
            self.frames.append(frame)
            self.backs.append(back)
        self.player = self.folder / "report.log"
        pair = "Rendered 2x2 coverage 4 colors 2\n" * 2
        self.text = ("Player window 2x2\nPhysical swap interval 2147483648 samples 4 quality 0\n"
                     "armies 2 seed 73531\n" + pair +
                     "Display loss, retry, native reset and restore passed\n" + pair +
                     "Display restored tick 30 same pixels 4 of 4\nPC saved sc2_mp_001 tick 30\n")

    def check_pc(self):
        return pc(self.folder, 4, (2, 2))

    def test_unused_alpha_is_ignored(self):
        self.assertEqual(self.check_pc()["equal_pixels"], 8)

    def test_missing_or_incorrect_sample_count(self):
        self.backs[1].rename(self.folder / "SCFrame_test_00001.bmp.b0_a00")
        self.assertRaisesRegex(ValueError, "physical", self.check_pc)

    def test_failed_export(self):
        self.log.write_text(self.log.read_text().replace("true", "false", 1))
        self.assertRaisesRegex(ValueError, "capture", self.check_pc)

    def test_repeated_frames(self):
        self.frames[1].write_bytes(self.frames[0].read_bytes())
        self.backs[1].write_bytes(self.backs[0].read_bytes())
        self.assertRaisesRegex(ValueError, "repeated", self.check_pc)

    def test_missing_frame_and_extra_readback(self):
        extra = self.folder / "SCFrame_test_00001.bmp.b0_a00"
        extra.write_bytes(self.backs[1].read_bytes())
        self.assertRaisesRegex(ValueError, "two numbered", self.check_pc)
        self.frames[0].unlink()
        extra.unlink()
        self.assertRaisesRegex(ValueError, "two numbered", self.check_pc)

    def test_each_channel(self):
        data = bytearray(self.backs[1].read_bytes())
        for i in (0, 1, 2):
            data[62 + i] ^= 1
            self.backs[1].write_bytes(data)
            self.assertRaisesRegex(ValueError, r"differs .* \(0, 0\)", self.check_pc)
            data[62 + i] ^= 1

    def test_bad_header_and_truncation(self):
        data = self.frames[0].read_bytes()
        for case in (data[:-1], b"00" + data[2:], data[:18] + bytes(4) + data[22:]):
            self.frames[0].write_bytes(case)
            self.assertRaises(ValueError, self.check_pc)

    def test_solid_color(self):
        data = self.frames[0].read_bytes()
        self.frames[0].write_bytes(data[:54] + data[54:58] * 4)
        self.assertRaisesRegex(ValueError, "blank", self.check_pc)

    def test_native(self):
        self.player.write_text(self.text)
        self.assertEqual(native(self.player, 4, (2, 2))["equal_pixels"], 8)
        for before, after in (("samples 4", "samples 0"), ("colors 2", "colors 1"),
                              ("tick 30", "tick 29"), ("armies 2", "armies 3"),
                              ("Display loss", "No loss"), ("PC saved", "save failed"),
                              ("same pixels 4", "same pixels 7"), ("Player", "fatal 1\nPlayer")):
            with self.subTest(change=after):
                self.player.write_text(self.text.replace(before, after, 1))
                self.assertRaises(ValueError, native, self.player, 4, (2, 2))


if __name__ == "__main__":
    unittest.main()
