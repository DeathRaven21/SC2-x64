import sys
from pathlib import Path
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from compare_beats import compare


def beat(i, value=b"a"):
    return b"info: beat %d final checksum: %s\r\n" % (i, value * 32)


class BeatTest(unittest.TestCase):
    def test_sparse(self):
        self.assertEqual(compare([beat(1), b"extra", beat(101)], [beat(1, b"A"), beat(101)]), 2)

    def test_first_difference(self):
        with self.assertRaisesRegex(ValueError, "after 1 matches"):
            compare([beat(1), beat(2)], [beat(1), beat(2, b"0")])

    def test_invalid(self):
        for a, b in [([], []), ([beat(1)], []), ([], [beat(1)]),
                     ([beat(1)], [beat(2)]), ([beat(1), beat(1)], [beat(1), beat(1)]),
                     ([beat(1)[:-4]], [beat(1)[:-4]])]:
            with self.subTest(a=a, b=b), self.assertRaises(ValueError):
                compare(a, b)


if __name__ == "__main__":
    unittest.main()
