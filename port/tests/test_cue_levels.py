"""Synthetic checks for the two-process audio trace comparison."""
from pathlib import Path
import csv
import re
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import Mock, patch

import measure_cues

from check_cue_levels import CUES, compare, read_trace


class CueTrace(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.path = Path(tmp.name)
        self.trace(self.path)

    @staticmethod
    def trace(path, skip=None):
        with (path / "timing.tsv").open("w", encoding="ascii") as f:
            f.write("800\tREADY 8 0.05\n")
            for cue, (tick, duration) in CUES.items():
                level = "0.31622776" if cue in ("result", "lose") else "1"
                f.write(f"{tick*100}\tPLAY {cue} {tick} true {level}\n")
                f.write(f"{(tick+duration)*100}\tSTOP {tick+duration}\n")
            f.write("20300\tEND 203\n")
        triggers = {100*tick+30 for cue, (tick, _) in CUES.items() if cue != skip}
        with (path / "meter.csv").open("w", encoding="ascii", newline="") as f:
            table = csv.writer(f)
            table.writerow(("first_frame", "frames", "packet_ms", "peak", "rms", "flags"))
            for t in range(0, 20400, 10):
                p = .6 if t in triggers else 0
                table.writerow((48*t, 480, t, p, p/2, 0))

    def change(self, filename, old, new):
        p = self.path / filename
        s = p.read_text(encoding="ascii")
        self.assertIn(old, s)
        p.write_text(s.replace(old, new, 1), encoding="ascii")
        return lambda: p.write_text(s, encoding="ascii")

    def test_schedules_agree(self):
        # The Lua observer, C++ player and analyzer must request the same cues.
        parent = Path(__file__).resolve().parent
        pattern = r'\{(\d+),"(\w+)","(\w+)",(\d+),"([^"]+)"\}'
        a, b = [re.findall(pattern, (parent / name).read_text(encoding="utf8"))
                for name in ("probes/audio_cues.lua", "port_stockplay_cues.cpp")]
        self.assertEqual(a, b)
        self.assertEqual([(name, (int(tick), int(length))) for tick, name, _, length, _ in a],
                         list(CUES.items()))

    def test_marks_and_origin(self):
        rows = (self.path / "timing.tsv").read_text().splitlines()
        expected = [(1000000 + int(ms)*10000, tag)
                    for ms, tag in (row.split("\t") for row in rows)]
        log = self.path / "game.log"
        log.write_text("other line\n" + "".join("info: SC2CUE " + tag + "\n"
                       for _, tag in expected), encoding="ascii")
        meter = Mock()
        meter.poll.return_value = None
        with patch.object(measure_cues, "now", side_effect=[t for t, _ in expected]):
            self.assertEqual(measure_cues.original_marks(log, meter), expected)
        player = "startup\n" + "".join(f"CUE {t}\t{tag}\n" for t, tag in expected)
        self.assertEqual(measure_cues.player_marks(player.encode("ascii")), expected)
        (self.path / "ready.txt").write_text("123,1000000\n", encoding="ascii")
        with self.assertRaisesRegex(RuntimeError, "PID"):
            measure_cues.save_marks(self.path, expected, 124)
        (self.path / "timing.tsv").unlink()
        info = measure_cues.save_marks(self.path, expected, 123)
        self.assertEqual(info["cues"]["menu"]["onset_ms"], 30)
        with self.assertRaises(FileExistsError):
            measure_cues.save_marks(self.path, expected, 123)

    def test_gap_in_playback(self):
        other = self.path / "second"
        other.mkdir()
        self.trace(other, skip="menu")
        result = compare(self.path, other)
        self.assertEqual(result["matching_audibility"], 8)
        self.assertEqual(result["reference"]["cues"]["menu"]["onset_ms"], 30)
        self.assertIsNone(result["player_minus_reference"]["menu"]["rms_db"])
        self.assertEqual(result["player_minus_reference"]["voice"]["onset_ms"], 0)

    def test_incomplete_or_unmatched_runs(self):
        for before, after in (("true", "false"), ("READY 8 0.05", "READY 8 0.1"),
                              ("READY 8 0.05", "READY 8"), ("0.31622776", "0.2"), ("END 203", "END 202"),
                              ("2900\tSTOP", "2400\tSTOP"), ("20300\t", "inf\t")):
            with self.subTest(before=before):
                restore = self.change("timing.tsv", before, after)
                with self.assertRaises(ValueError):
                    read_trace(self.path)
                restore()

    def test_bad_measurement(self):
        target = "97440,480,2030,0.6,0.3,0"
        for replacement in (target.replace("97440", "123"), target.replace("480", "240"),
                            target[:-1]+"1", target[:-1]+"4", target.replace("0.6", "nan"),
                            target.replace("0.3", "1.2")):
            with self.subTest(row=replacement):
                restore = self.change("meter.csv", target, replacement)
                with self.assertRaises(ValueError):
                    read_trace(self.path)
                restore()

    def test_partial_coverage(self):
        p = self.path / "meter.csv"
        rows = p.read_text(encoding="ascii").splitlines()
        p.write_text("\n".join(rows[:1950])+"\n", encoding="ascii")
        with self.assertRaisesRegex(ValueError, "coverage"):
            read_trace(self.path)

    def test_obscured_onset(self):
        self.change("meter.csv", "95520,480,1990,0,0.0", "95520,480,1990,0.5,0.2")
        entry = read_trace(self.path)["cues"]["menu"]
        self.assertTrue(entry["audible"])
        self.assertIsNone(entry["onset_ms"])


if __name__ == "__main__":
    unittest.main()
