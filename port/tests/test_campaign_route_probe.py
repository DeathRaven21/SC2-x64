"""Regressions for comparing campaign command recordings on PC and Windows x64."""
import unittest

from check_campaign_route_probe import FIELDS, chapters, compare


def logs(chapter=False):
    op = "SC2_CA_I01" if chapter else "SC2_CA_U02"
    faction = "Illuminate" if chapter else "UEF"
    story = [
        f"1 MAP /maps/{op}/{op}.scmap 2 false", "1 READY",
        "1 ECON 40 200 0", "10 ECON 40 200 0", "40 FILM DIALOG_ID_1 1.1 /movies/example.sfd",
        "52 DONE DIALOG_ID_1", "54 GOAL Objective0 primary First target", "55 UI false",
        "170 CDR 0 unit 3 5 4 9999", "170 ECON 42 212 0", "200 CDR 0 unit 3 5 4 9999",
        "200 ECON 44 214 0", "225 UPDATE Objective0 complete complete",
        "230 CDR 0 unit 3 5 4 9999", "230 ECON 46 218 0", f"230 RESULT {op} {faction} 2 true true false",
    ]
    if not chapter:
        story.insert(2, "1 CDR 0 unit 3 5 4 9999")
        story.insert(4, "10 CDR 0 unit 3 5 4 9999")
    trace = ["SC2STORY "+line for line in story]
    path = "/movies/FMV_ILL_OPENING"
    if chapter:
        trace.extend([f"SC2VIDEO START 2 1 {path}", "SC2VIDEO FINISH 92 1"])
    score = [f"{k}="+("false" if k == "IsTutorial" else "422") for k in sorted(FIELDS)]
    pc = ["SC2STORY_UI REPLAY -1", "SC2STORY_UI POV 1", *trace,
          "BEGIN SCORE SUMMARY:", *("  "+row+"," for row in score),
          "SC2STORY_UI RESULT 230", "SC2STORY_UI EXIT 230", "CloseConnector"]
    source = [*trace, "SC2RECORDED 231", f"stockdemo passed {op}"]
    playback = ["SC2ACCOUNT READY 1", *trace, *("SC2ACCOUNT SCORE 230 "+row for row in score),
                f"Score playback {op} tick 231 beats 231 commands 42"]
    if chapter:
        playback.append(f"Chapter playback 2 {path}")
    return "\n".join("info: "+line for line in pc), "\n".join(source), "\n".join(playback)


def alternate(branch):
    """Small synthetic transcripts including the two ways to earn an objective."""
    def goal(tag, code, kind="primary"):
        return f"GOAL Obj{tag} {kind} <LOC SCENARIO_{code}>Example"

    def achieved(tag):
        return f"UPDATE Obj{tag} complete complete"

    if branch == "lynch":
        op = "SC2_CA_U05"
        goals = [goal(1, "0471"), goal(2, "0475", "secondary"), goal(3, "0473"), goal(4, "0477")]
        changes = [(217, achieved(1)), (218, achieved(2)), (219, "UPDATE Obj4 progress (0/2)"),
                   (220, achieved(3)), (221, "UPDATE Obj4 progress (1/2)"),
                   (222, "UPDATE Obj4 progress (2/2)"), (222, achieved(4))]
    else:
        op = "SC2_CA_U06"
        goals = [goal(1, "0484"), goal(2, "0486"), goal(3, "0490", "secondary"),
                 goal(5, "0494", "secondary"), goal(4, "0488")]
        changes = [(217, achieved(1)), (218, achieved(2)), (219, achieved(3)), (223, achieved(4))]
    events = [f"SC2STORY {201+i} {q}" for i, q in enumerate(goals)]
    events.extend(f"SC2STORY {tick} {q}" for tick, q in changes)
    if branch == "bridge":
        events += ["SC2VIDEO START 2 1 /movies/FMV_UEF_CLOSING", "SC2VIDEO FINISH 92 1"]
    result = []
    for i, sample in enumerate(logs()):
        sep = "\ninfo: " if i == 0 else "\n"
        sample = sample.replace("SC2_CA_U02", op).replace("true true false", "true true true")
        sample = sample.replace("SC2STORY 54 GOAL Objective0 primary First target"+sep, "")
        sample = sample.replace("SC2STORY 225 UPDATE Objective0 complete complete", sep.join(events))
        if i == 2 and branch == "bridge":
            sample += "\nChapter playback 2 /movies/FMV_UEF_CLOSING"
        result.append(sample)
    return result


class AlternateWins(unittest.TestCase):
    def test_lynch_first(self):
        runs = alternate("lynch")
        result = compare(*runs, branch="lynch")
        self.assertEqual(result["status"], "match")
        self.assertEqual(result["steps"], dict(lynch=220, firstSilo=221, secondSilo=222))
        for before, after in (("221 UPDATE Obj4", "220 UPDATE Obj4"),
                              ("(1/2)", "(2/2)"), ("0473", "0477"), ("0477", "9999")):
            with self.subTest(before=before), self.assertRaises(ValueError):
                compare(*(row.replace(before, after) for row in runs), branch="lynch")

    def test_bridge_interception(self):
        runs = alternate("bridge")
        result = compare(*runs, branch="bridge")
        self.assertEqual(result["branch"], "bridge")
        self.assertEqual(result["steps"], dict(interception=204, reactorGoal=205, reactor=223))
        for before, after in (("205 GOAL", "204 GOAL"), ("0494", "9999"),
                              ("GOAL Obj5 secondary", "GOAL Obj5 primary"),
                              ("true true true", "true true false")):
            with self.subTest(before=before), self.assertRaises(ValueError):
                compare(*(row.replace(before, after) for row in runs), branch="bridge")

    def test_hidden_award_at_victory_does_not_prove_interception(self):
        samples = alternate("bridge")
        # A matching secondary award when the reactor falls is insufficient.
        late = []
        for i, log in enumerate(samples):
            sep = "\ninfo: " if i == 0 else "\n"
            award = "SC2STORY 204 GOAL Obj5 secondary <LOC SCENARIO_0494>Example"
            end = "SC2STORY 223 UPDATE Obj4 complete complete"
            log = log.replace(award + sep, "")
            late.append(log.replace(end, end + sep + award.replace("204", "223")))
        self.assertEqual(compare(*late)["status"], "match")
        with self.assertRaises(ValueError):
            compare(*late, branch="bridge")

    def test_wrong_route(self):
        for branch in ("bridge", "lynch"):
            with self.subTest(branch=branch), self.assertRaises(ValueError):
                compare(*logs(), branch=branch)
        ordinary = compare(*logs())
        self.assertNotIn("branch", ordinary)
        self.assertNotIn("steps", ordinary)

    def test_mismatch_keeps_first_difference(self):
        pc, source, player = alternate("bridge")
        result = compare(pc, source, player.replace("0494", "9999"), branch="bridge")
        self.assertEqual(result["status"], "different")
        self.assertIn("0494", result["first"]["pc"])
        self.assertNotIn("steps", result)


class RouteTests(unittest.TestCase):
    def test_complete(self):
        for chapter in (False, True):
            with self.subTest(chapter=chapter):
                result = compare(*logs(chapter))
                self.assertEqual(result["status"], "match")
                self.assertEqual(result["commands"], 42)
                self.assertEqual(result["score"]["changed"], [])
                self.assertEqual(len(result["chapters"]), int(chapter))

    def test_first_event_difference(self):
        pc, source, player = logs()
        r = compare(pc, source, player.replace("44 214", "44 216"))
        self.assertEqual(r["status"], "different")
        self.assertEqual(r["first"]["replay"], "200 ECON 44 216 0")
        self.assertEqual(r["score"]["changed"], [])

    def test_score_does_not_hide_event_and_vice_versa(self):
        pc, source, player = logs()
        changed = player.replace("CombatStars=422", "CombatStars=4")
        for original in (pc, pc.replace("9999", "9990")):
            result = compare(original, source, changed)
            self.assertEqual(result["score"]["changed"], ["CombatStars"])
            self.assertEqual(result["status"], "different")
            self.assertEqual(result["first"] is None, original == pc)

    def test_missing_or_invalid_data(self):
        samples = logs()
        for index, key, value in (
            (0, "SC2STORY_UI POV 1", "SC2STORY_UI POV -1"), (0, "CloseConnector", ""),
            (0, "BEGIN SCORE SUMMARY:", ""), (0, "CombatPoints=422", "CombatPoints=nan"),
            (1, "SC2RECORDED 231", "SC2RECORDED 170"), (1, "SC2STORY 200 ECON ", ""),
            (1, "SC2STORY 230 RESULT ", ""), (1, "SC2STORY 40 FILM ", ""),
            (1, "52 DONE", "52 DONE_CHANGED"), (1, "SC2STORY 10 CDR", "SC2STORY 11 CDR"),
            (1, "UPDATE Objective0", "UPDATE Objective9"), (1, "UI false", "UI true"),
            (2, "beats 231", "beats 230"), (2, "commands 42", "commands 0"),
            (2, "SC2ACCOUNT READY 1", "SC2ACCOUNT READY 2"),
            (2, "SC2ACCOUNT READY 1", "SC2ACCOUNT UNSCORED 1"),
            (2, "SC2ACCOUNT SCORE 230", "SC2ACCOUNT SCORE 229"),
            (2, "MedalType=422", "TimePoints=422"),
            (2, "true true false", "false false false"),
        ):
            with self.subTest(index=index, key=key):
                bad = list(samples)
                self.assertIn(key, bad[index])
                bad[index] = bad[index].replace(key, value)
                with self.assertRaises(ValueError):
                    compare(*bad)
        for trailer in ("desync", "SC2STORY 232 RESULT failed", "SC2STORY 400 UI true"):
            with self.assertRaises(ValueError):
                compare(samples[0]+"\ninfo: "+trailer, *samples[1:])

    def test_movies_are_required_and_must_be_delivered(self):
        pc, source, player = logs(True)
        for key in ("Chapter playback 2", "SC2VIDEO FINISH 92", "SC2VIDEO START 2"):
            with self.assertRaises(ValueError):
                compare(pc, source, player.replace(key, key+"1"))

    def test_matching_invalid_chapter_still_fails(self):
        for key, bad in (("FMV_ILL_OPENING", "FMV_CYB_OPENING"), ("FINISH 92", "FINISH 91"),
                         ("FINISH 92", "FINISH 231")):
            with self.subTest(value=bad), self.assertRaises(ValueError):
                compare(*(s.replace(key, bad) for s in logs(True)))

    def test_finale_can_change_movies_on_the_same_tick(self):
        paths = ("CYB_C06_OPENING", "CYB_CLOSING", "CREDITS_END", "CYB_OUTRO")
        lines = []
        for i, (start, name) in enumerate(zip((364, 20468, 20500, 20532), paths), 1):
            path = "/movies/FMV_" + name
            lines.extend([f"SC2VIDEO START {start} {i} {path}",
                          f"SC2VIDEO FINISH {start + 32} {i}", f"Chapter playback {start} {path}"])
        trace = "\n".join(lines)

        def verify(log):
            return chapters(log, log, log, "SC2_CA_C06", 20612)

        self.assertEqual([r["path"] for r in verify(trace)], ["/movies/FMV_" + p for p in paths])
        for key, bad in (("FMV_CREDITS_END", "FMV_CREDITS"), ("FMV_CYB_OUTRO", "FMV_CYB_CLOSING"),
                         ("FINISH 20564 4", "FINISH 20563 4")):
            with self.subTest(value=bad), self.assertRaises(ValueError):
                verify(trace.replace(key, bad))
        with self.assertRaises(ValueError):
            verify(trace.replace("START 20500 ", "START 20499 ").replace("playback 20500 ", "playback 20499 "))
        with self.assertRaises(ValueError):
            verify("\n".join(lines[:-3]))

    def test_duplicate_loading_reply(self):
        pc, source, player = logs()
        with self.assertRaises(ValueError):
            compare(pc, source, "SC2ACCOUNT READY 1\n"+player)

    def test_offline_score_screen(self):
        pc, source, player = logs()
        row = "\nSC2STORY 400 ECON 50 226 0"
        source = source.replace("SC2RECORDED 231", "SC2RECORDED 401")
        player = player.replace("231", "401")
        with self.assertRaises(ValueError):
            compare(pc, source+row, player+row)
        pc += row
        self.assertEqual(compare(pc, source+row, player+row)["status"], "match")
        with self.assertRaises(ValueError):
            compare(pc, source+row, player+row.replace("226", "231"))


if __name__ == "__main__":
    unittest.main()
