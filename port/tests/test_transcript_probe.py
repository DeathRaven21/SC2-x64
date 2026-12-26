"""The replay check must reject missing evidence as well as state changes."""
import tempfile
import unittest
from pathlib import Path

from collect_replay_trace import collect, completed
from io import BytesIO

from check_transcript_probe import ZERO, compare, recorded, reports

A = "01" * 16
B = "02" * 16
C = "03" * 16
D = "04" * 16
FILE = b"match\x03\x17\x00" + bytes.fromhex(A) + b"\0\0\0\0orders"
BEATS = {0: (A, A), 1: (B, ZERO), 2: (C, ZERO), 3: (D, ZERO), 4: (D, ZERO)}
ONE = """SC2WATCH U 1 12 1 uul0001 7 2 3 30 1 0
SC2WATCH U 1 13 2 ucl0001 8 2 3 50 1 0
SC2WATCH E 1 1 0 20 3 0
SC2WATCH E 1 2 0 2 40 0
SC2WATCH T 1 2
"""
TWO = """SC2WATCH E 2 1 0 22 3 0
SC2WATCH E 2 2 1 2 43 0
SC2WATCH X 2 13
SC2WATCH T 2 1
"""
PC = "info: SC2REVERSE playback\n" + ONE + TWO + """info: SC2REVERSE finishing 2 0
info: SC2REVERSE done 2
"""
X64 = f"""SC2BEAT 0 0 0 {A} {A}
{ONE}SC2BEAT 1 1 0 {B} {ZERO}
{TWO}SC2BEAT 2 2 0 {C} {ZERO}
SC2BEAT 3 2 1 {D} {ZERO}
PC terminal frames 0 tick 2 stopped 1
PC replay steps 3/3 ticks 2 opening 1 paused 0 stopped 1 commands 0/0 startup 1 trailing 0
PC sync matched 1 different 0 total 1 first -1 notices 0
"""


def check(pc=PC, x64=X64, beats=BEATS, finish="victory"):
    return compare(BytesIO(pc.encode()), BytesIO(x64.encode()), beats, 2, 2, finish, FILE, FILE)


class Transcript(unittest.TestCase):
    def test_whole_population(self):
        result = check()
        self.assertEqual((result["status"], result["frames"], result["unit_samples"],
                          result["army_samples"], result["pc_idle"]), ("match", 4, 3, 4, 1))

    def test_cutoff(self):
        log = X64.replace("frames 0", "frames 2").replace("3/3 ticks 2", "1/1 ticks 1")
        log = log.replace("paused 0 stopped 1", "paused 0 stopped 0")
        self.assertEqual(check(x64=log, finish="cutoff")["terminal_frames"], 2)
        with self.assertRaises(ValueError):
            check(x64=log)

    def test_carried_unit_and_economy(self):
        log = X64.replace("7 2 3 30", "7 2 3 29").replace("22 3 0", "23 3 0")
        result = check(x64=log)
        self.assertEqual(result["differences"], dict(units=2, economy=1, beats=0))
        self.assertEqual(result["first"]["units"]["id"], 12)

    def test_unpublished_beat(self):
        result = check(x64=X64.replace(C, D))
        self.assertEqual(result["first"]["beats"]["beat"], 2)

    def test_refuse_incomplete_evidence(self):
        for before, after in (("SC2BEAT 3", "missing 3"), ("3 2 1", "3 2 0"),
                              ("SC2WATCH E 1 2", "SC2WATCH E 1 1"), ("30 1 0", "nan 1 0"),
                              ("SC2WATCH X 2 13", "SC2WATCH X 2 17"), ("SC2WATCH T 2 1", ""),
                              ("SC2WATCH T 1 2", "SC2WATCH T 1 3"), ("notices 0", "notices 1")):
            with self.subTest(before=before), self.assertRaises(ValueError):
                check(x64=X64.replace(before, after))
        with self.assertRaises(ValueError):
            check(pc=PC.replace("done 2", "done 3"))
        with self.assertRaises(ValueError):
            check(beats={**BEATS, 4: (B, ZERO)})

    def test_rotating_logs(self):
        zero = f"0 {A} {A}"
        one = f"1 {B} {ZERO}"
        self.assertEqual(reports([one, zero]), {0: (A, A), 1: (B, ZERO)})
        for rows in ([], [one], [zero, zero], [zero, "1 missing " + ZERO]):
            with self.assertRaises(ValueError):
                reports(rows)

    def test_collection_waits_for_completed_logs(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            end, start = root / "beat00001.log", root / "beat00000.log"
            start.write_text(f"Sync start: {A}\n")
            self.assertIsNone(completed(start))
            start.write_text(f"Sync start: {A}\nbeat 0 final checksum: {A}\n")
            end.write_text(f"Sync start: {B}\n" + "cleanup\n" * 3000 +
                           f"beat 1 final checksum: {ZERO}\n")
            output = root / "beats.txt"
            self.assertEqual(collect(root, output, 1, 1), 2)
            self.assertEqual(reports(output.read_text().splitlines())[1], (B, ZERO))
            with self.assertRaises(FileExistsError):
                collect(root, output, 1, 1)
            end.write_text(f"beat 1 final checksum: {ZERO}\n")
            with self.assertRaises(ValueError):
                completed(end)

    def test_only_checksync_can_change(self):
        old = FILE.replace(bytes.fromhex(A), bytes.fromhex(B))
        self.assertEqual(recorded(old, FILE, BEATS, 3), 1)
        for wrong in (FILE[:-1], FILE.replace(b"orders", b"orders!"), FILE.replace(b"match", b"other"),
                      FILE.replace(b"orders", b"battle")):
            with self.assertRaises(ValueError):
                recorded(wrong, FILE, BEATS, 3)
        with self.assertRaises(ValueError):
            recorded(FILE, old, BEATS, 3)


if __name__ == "__main__":
    unittest.main()
