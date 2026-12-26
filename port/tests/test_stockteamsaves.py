"""Check the warm/fresh comparison without opening a game or renderer."""
import contextlib
import io
import unittest

import check_stockteamsaves as team


class TeamSaveTests(unittest.TestCase):
    def setUp(self):
        self.lines = [f"Team state {tick} {'1'*32} {'2'*32}" for tick in team.TIMELINE]
        self.frames = team.states("\r\n".join(self.lines))

    def compare(self, *args, **kwargs):
        with contextlib.redirect_stdout(io.StringIO()):
            return team.compare(*args, **kwargs)

    def change(self, tick, field):
        lines = self.lines.copy()
        index = team.TIMELINE.index(tick)
        lines[index] = lines[index].replace(field * 32, "0" * 32)
        return team.states("\n".join(lines))

    def test_full_match(self):
        self.assertEqual(len(self.frames), 483)
        self.assertEqual(self.compare(self.frames, self.frames, self.frames, strict_motion=True), [])

    def test_missing_duplicate_or_malformed_frame(self):
        for lines in (self.lines[:-1], self.lines + self.lines[:1], self.lines + ["Team state 1 bad"]):
            with self.assertRaises(SystemExit):
                team.states("\n".join(lines))
        with self.assertRaises(SystemExit):
            self.compare([], [], [])

    def test_fresh_mismatch_always_fails(self):
        with self.assertRaisesRegex(SystemExit, "Fresh processes disagree at tick 4228"):
            self.compare(self.frames, self.frames, self.change(4228, "2"))

    def test_restored_drone_or_later_core_mismatch_always_fails(self):
        for tick, field in [(2250, "2"), (4180, "2"), (5900, "2"), (4228, "1")]:
            with self.assertRaisesRegex(SystemExit, f"disagree at tick {tick}"):
                self.compare(self.change(tick, field), self.frames, self.frames)

    def test_later_drone_motion_is_reported_and_strict_mode_rejects_it(self):
        warm = self.change(4228, "2")
        self.assertEqual(self.compare(warm, self.frames, self.frames), [4228])
        with self.assertRaisesRegex(SystemExit, "drone motion differs.*4228"):
            self.compare(warm, self.frames, self.frames, strict_motion=True)


if __name__ == "__main__":
    unittest.main()
