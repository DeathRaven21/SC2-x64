"""Exercise preview layout checks with tiny synthetic PE headers, no game data."""
import hashlib
import unittest

from check_preview_package import check_images, filenames


def image(*, x86=False, dll=False, payload=b""):
    data = bytearray(256)
    data[:2] = b"MZ"
    data[60:64] = (128).to_bytes(4, "little")
    data[128:134] = b"PE\0\0" + (b"\x4c\x01" if x86 else b"\x64\x86")
    data[128+23] = 0x20 if dll else 0
    data[152:154] = b"\x0b\x01" if x86 else b"\x0b\x02"
    data[220:222] = b"\x03\x00" if x86 else b"\x02\x00"
    return bytes(data) + payload


class PackageTests(unittest.TestCase):
    def setUp(self):
        self.player, self.helper, _ = filenames(26)
        helper = image(x86=True, payload=b"--local-audio\0")
        identity = hashlib.sha256(helper).hexdigest().encode()
        self.files = {self.player: image(payload=b"SC2-x64-26 combined Windows player\0" + identity),
                      self.helper: helper}

    def test_companion(self):
        self.assertEqual(self.helper, "SC2-StockAudio32.exe")
        check_images(self.files, 26)

    def test_different_companion(self):
        self.files[self.helper] += b"other build"
        with self.assertRaisesRegex(ValueError, "Mismatched"):
            check_images(self.files, 26)

    def test_wrong_architecture(self):
        self.files[self.helper] = self.files[self.player]
        with self.assertRaisesRegex(ValueError, "architecture"):
            check_images(self.files, 26)

    def test_unexpected_dll_dependency(self):
        self.files[self.player] += b"ZLIB1.DLL\0"
        with self.assertRaisesRegex(ValueError, "dependency"):
            check_images(self.files, 26)

    def test_previous_layout(self):
        for version in (24, 25):
            exe, support, _ = filenames(version)
            self.assertEqual(support, "zlib1.dll")
            banner = f"SC2-x64-{version} combined Windows player".encode()
            check_images({exe: image(payload=banner), support: image(dll=True)}, version)


if __name__ == "__main__":
    unittest.main()
