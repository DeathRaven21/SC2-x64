"""Small generated command traces, with no game installation required."""
import unittest

from check_field_probe import GROUP, LAST, RIDERS, ROLES, compare, parse
from check_trial import EXPECTED, MAP


def header():
    return [f'info: Map loader {MAP}', *["SC2PAIR " + " ".join(row) for row in EXPECTED]]


def fixture():
    log = header()
    for t in range(1, LAST + 1):
        phase = int(t >= 11) + int(t >= 25) + int(t >= 280)
        log.append(f"SC2FIELD T {t} {phase} {3 if t == 90 else 0}")
        for i, (role, bp) in enumerate(ROLES.items()):
            x, z, order, attached = 848, 340, "-", 0
            if role == "tank":
                x, z = (680 if t < 20 else 692), 325
                order = "Move" if 20 <= t < 65 else "Stop" if t == 65 else "-"
            elif role in GROUP:
                n = GROUP.index(role)
                x, z = (823 if t < 210 else 870), 335+2*n
                order = "FormMove" if 20 <= t < 210 else "-"
            elif role == "plane" or role in RIDERS:
                x, z = (663, 344) if phase < 3 else (846, 426)
                if role == "plane":
                    order = ("-", "TransportLoadUnits", "TransportUnloadUnits", "-")[phase]
                else:
                    attached = int(phase == 2)
                    if t == 280:
                        order = "Move"
                    if t > 280:
                        z += 9 if role == "r2" else -9
            log.append(f"SC2FIELD U {t} {role} {i} {bp} {x} 1 {z} {int(order != '-')} {order} 0 {attached}")
    return "\n".join([*log, f"SC2FIELD END {LAST}"])


class FieldComparison(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.log = fixture()

    def test_match(self):
        self.assertEqual(compare(self.log, "other\n"+self.log)["status"], "match")

    def test_single_position(self):
        changed = self.log.replace("uul0101 692 1 325", "uul0101 692.0001 1 325", 1)
        diff = compare(self.log, changed)
        self.assertEqual(diff["status"], "different")
        self.assertEqual(diff["checks"]["motion"]["different"], 1)

    def test_incomplete_or_invalid(self):
        for old, new in (("73531", "73530"), (MAP, "other.scmap"), ("END 420", "END 419"),
                         ("T 90 2 3", "T 90 2 0"), (" Stop ", " Move "),
                         ("U 90 r1", "U 90 r2"), ("- 0 1", "- 0 0"),
                         (" 663 1 344 0 - 0 1", " 881 1 344 0 - 0 1"),
                         (" 870 1 ", " nan 1 "), (" FormMove ", " Move ")):
            with self.subTest(old=old):
                with self.assertRaises(ValueError):
                    parse(self.log.replace(old, new))
