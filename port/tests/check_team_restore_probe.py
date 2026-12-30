"""Compare every living unit and queued order after a fixed eight-army load."""
import math
import re
import sys

from check_opening_probe import require
from check_reload_probe import events
from check_trial import MAP, probe_report


CHECKPOINTS = (2250, 4180, 5900)
# The 30-minute slot comes from a separate match. Its serialized launch
# seed differs from the UI seed chosen when the original match started.
EXTENDED = 18010
DURATION = 160
FIELDS = ("army", "blueprint", "position", "velocity", "health", "queue")


def numbers(values):
    result = tuple(float(v) for v in values)
    require(all(math.isfinite(v) for v in result), "Non-finite observation")
    return result


def command(fields):
    kind, *pos = fields
    # Both players emit this exact triple for factory production without
    # a world target and for Reclaim after the target is gone. Preserve
    # the order and fail if only one player reports a real position.
    if kind in ("Reclaim", "BuildFactory") and pos == ["1.#QNAN"] * 3:
        return kind, None
    return kind, *numbers(pos)


def records(log):
    for line in log.splitlines():
        if "SC2TEAMBATCH " in line:
            size, _, payload = line.split("SC2TEAMBATCH ", 1)[1].partition(" ")
            batch = payload.split("|")
            require(size == str(len(batch)) and all(s.startswith("SC2TEAMS U ") for s in batch),
                    "Truncated or malformed unit batch")
            yield from batch
        elif "SC2TEAMS " in line:
            yield line


def frames(log, start, armies=8):
    tick = start
    units = {}
    ended = False
    for line in records(log):
        row = line.split("SC2TEAMS ", 1)[1].split()
        require(not ended and len(row) >= 2 and row[1] == str(tick), "Missing or unordered tick")
        if row[0] == "END":
            require(len(row) == 2 and not units and tick == start + DURATION + 1, "Incomplete trace")
            ended = True
            continue
        require(tick <= start + DURATION, "Unexpected observations after the last frame")
        if row[0] == "T":
            require(units and row[2:] == [str(armies), str(len(units))], "Unexpected army or unit count")
            yield tick, units
            tick += 1
            units = {}
            continue
        require(row[0] == "U" and len(row) >= 13, "Incomplete unit")
        army, unit = int(row[2]), int(row[3])
        require(1 <= army <= armies and (unit >> 20) + 1 == army and unit not in units,
                "Wrong or duplicate unit ID")
        require(re.fullmatch(r"[a-z0-9_]+", row[4], re.I), "Missing unit blueprint")
        require(len(row) == 13 + 4 * int(row[12]), "Wrong command count")
        orders = tuple(command(row[j:j+4]) for j in range(13, len(row), 4))
        units[unit] = (army, row[4], numbers(row[5:8]), numbers(row[8:11]),
                       numbers(row[11:12])[0], orders)
    require(ended, "Missing completion")


def compare(pc, x64):
    header = re.findall(r"^restored tick (\d+) armies 8 view [1-9]\d* team\s*$", x64, re.M)
    require(len(header) == 1 and int(header[0]) in (*CHECKPOINTS, EXTENDED),
            "Expected one eight-army native checkpoint")
    start = int(header[0])
    seed = 123869704 if start == EXTENDED else 73531
    require([s for s in x64.splitlines() if s.startswith("map ")] ==
            [f"map SC2_MP_001 seed {seed} seats 8"], "Unexpected checkpoint launch header")
    require("OnPostLoad" in pc and "CloseConnector" in pc
            and {s.lower() for s in re.findall(r"Map loader (\S+?\.scmap)\b", pc, re.I)} == {MAP}
            and events(pc, "SC2LAB") == [["LOAD", str(start)], ["UI", str(start)],
                                         ["FINISH", str(start + DURATION + 11)]],
            "Missing original load or mismatched scenario")
    return compare_frames(pc, x64, start, 8)


def compare_frames(pc, x64, start, armies):
    counts = {"pc": 0, "x64": 0}
    changes = {}
    differences = 0
    first = None
    for (tick, left), (_, right) in zip(
            frames(pc, start, armies), frames(x64, start, armies), strict=True):
        counts["pc"] += len(left)
        counts["x64"] += len(right)
        if left == right:
            continue
        differences += 1
        if first is None:
            first = tick
        for unit in sorted(left.keys() | right.keys()):
            a, b = left.get(unit), right.get(unit)
            if a == b:
                continue
            if a is None or b is None:
                fields = [("only_x64" if a is None else "only_pc",
                           a and a[1], b and b[1])]
            else:
                fields = [(name, x, y) for name, x, y in zip(FIELDS, a, b) if x != y]
            for name, x, y in fields:
                if name not in changes:
                    changes[name] = {"count": 0, "first": {"tick": tick, "unit": unit,
                                                           "pc": x, "x64": y}}
                changes[name]["count"] += 1
    return {"status": "different" if changes else "match", "start": start, "ticks": DURATION + 1,
            "unit_samples": counts, "different_ticks": differences, "first_difference": first,
            "changes": changes}


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
