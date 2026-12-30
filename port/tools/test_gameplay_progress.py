"""Offline tests for gameplay evidence, invalidation and the dashboard."""
from pathlib import Path
import tempfile
import unittest

import gameplay_progress as tracker


class GameplayTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        self.plan, self.log = root / "plan.tsv", root / "log.tsv"
        self.header = "id\tarea\tlabel\tcriterion\n"
        self.row = "arm\tBattle\tCount down\tObserve the countdown\n"
        self.plan.write_text(self.header + self.row, encoding="utf-8")
        a, b = root / "test one.txt", root / "original.txt"
        a.write_bytes(b"observed")
        b.write_bytes(b"original")
        self.native = tracker.evidence(a)
        self.pc = tracker.evidence(b)
        self.time = "2026-01-01T01:01:01Z"

    def read(self):
        return tracker.measure(self.plan, self.log)

    def record(self, track="native", result="pass", **kwargs):
        event = dict(when=self.time, track=track, check="arm", build="unit",
                     result=result, proof=self.native, note="unit test",
                     ref=self.pc if track == "pc" else "-")
        event.update(kwargs)
        tracker.write_log([event], self.plan, self.log)

    def test_unique_checks(self):
        self.assertEqual(self.read()["scores"]["native"]["passed"], 0)
        self.record()
        self.record()
        self.record(build="retest")
        self.assertEqual(len(list(tracker.rows(self.log, tracker.FIELDS))), 2)
        self.assertEqual(self.read()["scores"]["native"]["passed"], 1)
        self.assertEqual(self.read()["scores"]["pc"]["passed"], 0)
        self.assertEqual(self.read()["native_only"], 1)
        self.record("pc")
        self.assertEqual(self.read()["native_only"], 0)
        self.assertEqual(self.read()["scores"]["pc"]["percent"], 100.0)
        self.record("pc", "different")
        self.assertEqual(self.read()["scores"]["pc"]["passed"], 0)

    def test_failures_require_recomparison(self):
        self.record()
        self.record("pc")
        self.record("native", "failed")
        self.record("native", "pass")
        self.assertEqual(self.read()["checks"][0]["pc"]["status"], "stale")
        self.record("pc", build="retest")
        self.assertEqual(self.read()["scores"]["pc"]["passed"], 1)
        self.plan.write_text(self.header + self.row.replace("Observe", "Cancel"), encoding="utf-8")
        for key in tracker.TRACKS:
            self.assertEqual(self.read()["checks"][0][key]["status"], "stale")

    def test_linked_difference_keeps_both_scores(self):
        self.record("native", "different")
        self.record("pc", build="another")
        self.assertFalse(self.read()["checks"][0]["paired_difference"])
        before = self.read()["x64_review"]
        self.assertTrue(self.read()["checks"][0]["needs_x64_review"])
        self.record("pc", proof="other.json " + "a" * 64)
        self.assertFalse(self.read()["checks"][0]["paired_difference"])
        self.record("pc")
        data = self.read()
        self.assertTrue(data["checks"][0]["paired_difference"])
        self.assertFalse(data["checks"][0]["needs_x64_review"])
        self.assertEqual(data["x64_review"], before - 1)
        self.assertEqual(data["scores"]["native"]["passed"], 0)
        self.assertEqual(data["scores"]["pc"]["passed"], 1)
        self.assertIn("differences reproduced on PC", tracker.summary(data))
        self.record("native", "different", note="new observation")
        self.assertFalse(self.read()["checks"][0]["paired_difference"])
        self.assertEqual(self.read()["x64_review"], before)
        self.assertEqual(self.read()["checks"][0]["pc"]["status"], "stale")

    def test_bad_result_preserves_ledger(self):
        self.record()
        original = self.log.read_bytes()
        for attrs in (dict(track="pc", ref="-"), dict(track="pc", ref=self.native.replace("one", "two")),
                      dict(ref=self.pc), dict(proof="missing"), dict(check="no"),
                      dict(result="unreviewed"), dict(note="one\ntwo"), dict(when="2025-01-01T01:01:01Z")):
            with self.subTest(attrs=attrs), self.assertRaises(ValueError):
                self.record(**attrs)
            self.assertEqual(self.log.read_bytes(), original)
        self.log.write_bytes(original + b"truncated")
        with self.assertRaises(ValueError):
            self.read()
        with self.assertRaises(ValueError):
            self.record()
        self.assertEqual(self.log.read_bytes(), original + b"truncated")

    def test_invalid_plan(self):
        for broken in (self.header, self.header + self.row * 2, self.header + "invalid\n"):
            self.plan.write_text(broken, encoding="utf-8")
            with self.assertRaises(ValueError):
                self.read()

    def test_standalone_report(self):
        self.record(note="</script><script>test()</script>")
        report = tracker.render(self.read())
        self.assertNotIn(b"<script>test()", report)
        self.assertIn(b"\\u003c/script>", report)
        self.assertNotIn(b"@@RESULTS@@", report)
        self.assertNotIn(str(self.log.parent).encode(), report)
        page = self.log.with_suffix(".html")
        tracker.replace_file(page, report)
        self.record(result="partial")
        tracker.replace_file(page, tracker.render(self.read()))
        self.assertIn("0/1 (0.0%)", tracker.summary(self.read(), short=True))
        page.write_bytes(b"other page")
        with self.assertRaises(ValueError):
            tracker.replace_file(page, report)
        self.assertEqual(page.read_bytes(), b"other page")

    def test_offline_checklist(self):
        data = tracker.measure()
        self.assertEqual(data["total"], 48)
        for key in tracker.TRACKS:
            self.assertEqual(sum(data["scores"][key]["counts"].values()), data["total"])


if __name__ == "__main__":
    unittest.main()
