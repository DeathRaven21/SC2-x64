"""Check legacy packages and the embedded audio resource without game files."""
import hashlib
import struct
import unittest
from pathlib import Path

from check_stockdlc import player_profile
from check_preview_package import check_images, embedded_audio, filenames, release, release_folder


def image(*, x86=False, dll=False, payload=b""):
    data = bytearray(256)
    data[:2] = b"MZ"
    data[60:64] = (128).to_bytes(4, "little")
    data[128:134] = b"PE\0\0" + (b"\x4c\x01" if x86 else b"\x64\x86")
    data[128+23] = 0x20 if dll else 0
    data[152:154] = b"\x0b\x01" if x86 else b"\x0b\x02"
    data[220:222] = b"\x03\x00" if x86 else b"\x02\x00"
    return bytes(data) + payload


def bundled(helper, identity=None, version=26):
    data = bytearray(image() + bytes(256))
    struct.pack_into("<H", data, 134, 1)  # sections
    struct.pack_into("<H", data, 148, 240)
    struct.pack_into("<8sIIII", data, 392, b".rsrc", 88 + len(helper), 4096,
                     88 + len(helper), 512)
    banner = f"SC2-x64-{version} combined Windows player".encode()
    data[256:256+len(banner)] = banner
    data[304:368] = hashlib.sha256(identity if identity is not None else helper).hexdigest().encode()
    for number, value in [(10, 0x80000018), (311, 0x80000030), (1033, 72)]:
        data.extend(struct.pack("<14xHII", 1, number, value))
    data.extend(struct.pack("<IIII", 4096+88, len(helper), 0, 0))
    return bytes(data) + helper


class PackageTests(unittest.TestCase):
    def setUp(self):
        self.player, _ = filenames(26)
        self.helper = image(x86=True, payload=b"--local-audio\0")
        self.combined = bundled(self.helper)

    def test_companion(self):
        self.assertEqual(filenames(26), ["SC2-x64-26.exe", "THIRD-PARTY-NOTICES.txt"])
        self.assertEqual(embedded_audio(self.combined), self.helper)
        check_images({self.player: self.combined}, 26)

    def test_alpha_and_preview_are_distinct(self):
        self.assertEqual(release_folder(release("26")), "Preview-26")
        self.assertEqual(release_folder(release("alpha-1")), "Alpha-1")
        player, notice = filenames("Alpha-1")
        self.assertEqual(player, "SC2-x64-Alpha-1.exe")
        self.assertEqual(notice, "THIRD-PARTY-NOTICES.txt")
        check_images({player: bundled(self.helper, version="Alpha-1")}, "alpha-1")
        with self.assertRaisesRegex(ValueError, "matching combined"):
            check_images({player: self.combined}, "Alpha-1")
        for invalid in ["alpha", "./alpha-1", "../", "Alpha-0"]:
            with self.assertRaises(ValueError):
                release(invalid)

    def test_installed_dlc_profile_tracks_the_player(self):
        for build in ("Alpha-1", "Alpha-2", "Alpha-3", "Alpha-3.1", "Alpha-10"):
            exe = Path("bin") / filenames(build)[0]
            self.assertEqual(player_profile(exe), build)
        self.assertEqual(player_profile(Path("SC2-X64-ALPHA-2.EXE")), "Alpha-2")
        self.assertEqual(player_profile(Path("SC2-x64-26.exe")), "Preview-26")
        for invalid in ["SupremeCommander2.exe", "Alpha-2.exe", "SC2-x64-Alpha-2.old"]:
            with self.assertRaises(ValueError):
                player_profile(Path(invalid))

    def test_alpha_hotfix_is_a_separate_install(self):
        version = release("alpha-3.1")
        self.assertEqual(version, "Alpha-3.1")
        self.assertEqual(release_folder(version), "Alpha-3.1")
        player, notice = filenames(version)
        self.assertEqual(player, "SC2-x64-Alpha-3.1.exe")
        self.assertEqual(notice, "THIRD-PARTY-NOTICES.txt")
        check_images({player: bundled(self.helper, version=version)}, version)
        with self.assertRaisesRegex(ValueError, "matching combined"):
            check_images({player: bundled(self.helper, version="Alpha-3")}, version)
        for bad in ("Alpha-3.", "Alpha-3.0", "Alpha-3.01", "Alpha-3..1", "Alpha-3.1.2",
                    "Alpha-3.1/other", "Alpha-3.1.exe"):
            with self.assertRaises(ValueError):
                release(bad)

    def test_different_companion(self):
        with self.assertRaisesRegex(ValueError, "Mismatched"):
            check_images({self.player: bundled(self.helper + b"other build", self.helper)}, 26)

    def test_wrong_architecture(self):
        with self.assertRaisesRegex(ValueError, "architecture"):
            check_images({self.player: bundled(image())}, 26)

    def test_missing_resource(self):
        with self.assertRaisesRegex(ValueError, "Missing bundled"):
            check_images({self.player: image(payload=b"SC2-x64-26 combined Windows player")}, 26)

    def test_malformed_resource(self):
        with self.assertRaisesRegex(ValueError, "Truncated"):
            check_images({self.player: self.combined[:-1]}, 26)
        for offset, number in ((512+16, 11), (512+24+16, 312), (512+24+20, 0xffffffff),
                               (512+48+20, 0x80000048), (512+72, 0), (512+76, 0xffffffff)):
            with self.subTest(offset=offset):
                data = bytearray(self.combined)
                struct.pack_into("<I", data, offset, number)
                with self.assertRaises(ValueError):
                    check_images({self.player: bytes(data)}, 26)

    def test_unexpected_dll_dependency(self):
        with self.assertRaisesRegex(ValueError, "dependency"):
            check_images({self.player: self.combined + b"ZLIB1.DLL\0"}, 26)

    def test_previous_layout(self):
        for version in (24, 25):
            exe, support, _ = filenames(version)
            self.assertEqual(support, "zlib1.dll")
            banner = f"SC2-x64-{version} combined Windows player".encode()
            check_images({exe: image(payload=banner), support: image(dll=True)}, version)


if __name__ == "__main__":
    unittest.main()
