import unittest

import check_stockalliance as probe


def run_log(*ticks):
    lines = [b"BRIDGE %u %032x" % (tick, tick + 1) for tick in ticks]
    lines.append(b"alliance victory SC2_CA_U06 goals 5 unlocked SC2_CA_I01 tick 2")
    return b"\r\n".join(lines)


class TestBridgeTrace(unittest.TestCase):
    def test_complete(self):
        frames = probe.trace(run_log(1, 2))
        self.assertEqual(frames, [b"%032x" % n for n in (2, 3)])

    def test_incomplete_or_duplicate(self):
        for ticks in ((), (1,), (2,), (1, 1, 2), (1, 3), (1, 2, 3)):
            with self.subTest(ticks=ticks), self.assertRaises(RuntimeError):
                probe.trace(run_log(*ticks))

    def test_first_difference(self):
        a = probe.trace(run_log(1, 2))
        with self.assertRaisesRegex(RuntimeError, "tick 2"):
            probe.compare(a, [a[0], a[0]])
        with self.assertRaisesRegex(RuntimeError, "different ticks"):
            probe.compare(a, a[:1])


if __name__ == "__main__":
    unittest.main()
