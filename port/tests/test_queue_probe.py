"""Generated factory and replay markers for the cross-engine comparison."""
import unittest

from check_queue_probe import LAST, compare
from check_trial import MAP
from test_field_probe import header


def log(playback):
    lines = ([f"Map loader {MAP}", "SC2REVERSE step 1 replay true"] if playback else header())
    for t in range(1, LAST+1):
        count = sum(delta for start, delta in ((311, 5), (321, -2), (436, -2), (451, 1), (529, -1),
                                                (660, -1)) if start <= t)
        paused = int(301 <= t <= 340 or 371 <= t <= 390)
        repeat = int(331 <= t <= 420)
        order = "BuildFactory" if count else "-"
        active = (t-341)/160 if 341 <= t < 501 else 0
        lines.append(f"SC2QUEUE Q {t} 3 1 {count} {paused} {repeat} {order} {2+int(t>=341)} "
                     f"{2+int(t>=501)} {active} {int(t>=529)} {int(t>=659)} 1000 1000")
    lines.append("SC2QUEUE END 1200")
    if playback:
        lines.append("SC2REVERSE done 1210")
    return "\n".join(lines)


class QueueComparison(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.pc, cls.native = log(True), log(False)

    def test_match(self):
        self.assertEqual(compare(self.pc, self.native)["status"], "match")

    def test_failed_actions(self):
        for old, new in (("replay true", "replay false"), ("Q 311 3 1 5", "Q 311 3 1 1"),
                         ("Q 321 3 1 3", "Q 321 3 1 5"), ("1 1 BuildFactory", "1 0 BuildFactory"),
                         ("Q 371 3 1 3 1", "Q 371 3 1 3 0"), ("1 1 1000 1000", "1 0 1000 1000"),
                         ("END 1200", "")):
            with self.subTest(old=old):
                with self.assertRaises(ValueError):
                    compare(self.pc.replace(old, new), self.native)
