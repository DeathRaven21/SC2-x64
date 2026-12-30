"""Keep exact process-history comparisons separate from strict repeatability."""
import unittest

from check_stockteamsaves import BEATS, STAGES, TIMELINE
from check_team_history import verify
from check_team_motion_probe import FIRST, LAST, compare, motion_hash
from check_trial import MAP


def transcripts(warm):
    log = ["Map loader " + MAP]
    if warm:
        for i, a in enumerate((1, 6, 5, 8, 3, 4, 2, 7)):
            who = "true" if not i else "false Cheat" if i == 7 else "false Normal"
            log.append(f"SC2PRE S {i+1} ARMY_{a} {i%3+1} {i//4+2} {i} {who}")
        log.extend(["SC2PRE SEED 73531", "SC2PRE START 0", "SC2WARM ENTER 1 action function"])
        for t in sorted([*range(250, FIRST, 250), 4180, 5899, FIRST]):
            n = {2250: 172, 4180: 270, 5900: 338}.get(t, 10)
            log.append(f"SC2PRE T {t} {n}")
        log += ["SC2WARM ASK 5900", "SC2WARM RESULT true true", "SC2WARM ENTER 5900 action function"]
    log += ["OnPostLoad", "SC2LAB LOAD 5900", "SC2LAB UI 5900"]
    native = []
    for t in TIMELINE:
        digest = "1" * 32
        if t >= FIRST:
            y = 0.25 if warm and t == LAST else 0.0
            log.append(f"SC2MOTION U {t+1} 1048591 1 {y} 3 0 0 0")
            log.append(f"SC2MOTION T {t+1} 1")
            digest = motion_hash(t, {1048591: (1, y, 3, 0, 0, 0)})
        native.append(f"Team state {t} {'0'*32} {digest}")
    log += ["SC2MOTION END 6061", "SC2LAB FINISH 6071", "CloseConnector"]
    return "\n".join(log), "\n".join(native)


class TeamMotionTests(unittest.TestCase):
    def setUp(self):
        self.pc, self.fresh = transcripts(False)
        self.prior, self.warm = transcripts(True)

    def test_matches_each_history_including_last_physics_step(self):
        result = compare(self.pc, self.prior, self.fresh, self.warm)
        self.assertEqual(result["status"], "match")
        self.assertEqual(result["pc_variation"]["first"], LAST)
        self.assertEqual(result["pc_variation"]["max_distance"], 0.25)
        swapped = compare(self.pc, self.prior, self.warm, self.fresh)
        self.assertEqual(swapped["status"], "different")
        self.assertEqual(swapped["mismatches"]["warm"], [6060])

    def test_mismatch_outside_drone_motion(self):
        for field, old in (("core", "0" * 32), ("early_motion", "1" * 32)):
            changed = self.warm.replace(old, "a" * 32, 1)
            result = compare(self.pc, self.prior, self.fresh, changed)
            self.assertEqual(result["mismatches"][field], [2250])
            self.assertEqual(result["status"], "different")

    def test_each_process_history_repeats_without_hiding_the_difference(self):
        lead = [f"Team reference {t} at Team_copy_{t}.sav" for t, _ in STAGES]
        lead.append("finished 5900 callback_errors 0 fatal 0")
        resumed = [f"Team resumed {t} to {t+BEATS} commander {alive}" for t, alive in STAGES]
        cold = "\n".join([self.fresh, *resumed])
        warm = "\n".join([*lead, self.warm, *resumed])
        result = verify(self.pc, self.prior, cold, warm, cold, warm)
        self.assertEqual(result["status"], "match")
        self.assertEqual(result["strict_cross_history"], {"status": "different", "different_ticks": [LAST]})
        for bad in (warm.replace("0"*32, "a"*32, 1), warm.replace("Team reference", "Team save"),
                    warm.replace("finished 5900", "finished 5899"), warm.replace("commander 1", "commander 0")):
            with self.assertRaises(ValueError):
                verify(self.pc, self.prior, cold, warm, cold, bad)
        with self.assertRaises(ValueError):
            verify(self.pc, self.prior, cold, warm, cold.replace("1"*32, "b"*32, 1), warm)
        identical = "\n".join([*lead, cold])
        forced = verify(self.pc, self.prior, cold, identical, cold, identical)
        self.assertEqual(forced["strict_cross_history"]["status"], "identical")
        self.assertEqual(forced["status"], "different")

    def test_reject_missing_or_incompatible(self):
        for token in ("SC2PRE START", "SEED 73531", "RESULT true true", "ARMY_6", "2250 172",
                      "LOAD 5900", "T 6061 1", "END 6061", "CloseConnector"):
            with self.subTest(token=token), self.assertRaises(ValueError):
                compare(self.pc, self.prior.replace(token, "missing"), self.fresh, self.warm)
        for value in ("nan", "1e50", "not-a-number"):
            with self.subTest(value=value), self.assertRaises(ValueError):
                compare(self.pc, self.prior.replace("0.25", value), self.fresh, self.warm)
        with self.assertRaises(ValueError):
            compare(self.pc, self.prior, self.fresh, self.warm.rsplit("\n", 1)[0])
        with self.assertRaises(ValueError):
            compare(self.pc, self.prior.replace("0.25", "0.0"), self.fresh, self.warm)


if __name__ == "__main__":
    unittest.main()
