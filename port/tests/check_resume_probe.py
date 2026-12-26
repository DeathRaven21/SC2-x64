"""Compare a loaded PC save or a fresh x64 control with the live PC skirmish.

The uninterrupted original is a baseline for detecting changes, not evidence
that the original would preserve every transient field across a reload.
"""

import re
import sys

from check_opening_probe import require, uint
from check_outcome_probe import difference, numbers, run_report
from check_trial import finish, probe_rows

FIRST = 125
LAST = 1780


def parse(text, loaded):
    if loaded:
        require(re.search(r"^map SC2_MP_001 seed \d+ seats 2\s*$", text, re.M)
                and re.search(r"^restored tick 124 armies 2 view [1-9]\d* local uul0001 at 669\.500000 345\.500000",
                              text, re.M), "Unexpected restored view")
        rows = iter(line.split()[1:] for line in text.splitlines() if line.startswith("SC2RESUME "))
    else:
        rows = probe_rows(text, "SC2RESUME")
    return battle_rows(rows)


def battle_rows(rows):
    require(next(rows, None) == ["ORDER", str(FIRST), "354.5", "19.375", "678.5"],
            "Wrong attack move origin or goal")
    commander, economy, hits, counts = {}, {}, {}, {}
    for t in range(FIRST, LAST+1):
        row = next(rows, [])
        while row[:1] == ["HIT"]:
            require(len(row) == 5 and row[1] == str(t), "Malformed health event")
            numbers(row[2:])
            require(float(row[3]) > float(row[4]), "Non-decreasing health event")
            key = f"{t:04}.{uint(row[2])}"
            require(key not in hits, "Duplicate health event")
            hits[key] = row[3:]
            row = next(rows, [])
        require(len(row) == 11 and row[:2] == ["T", str(t)], f"Missing tick {t}")
        numbers(row[2:5] + row[6:])
        commander[t] = row[2:6] + [row[7]]
        counts[t] = uint(row[6])
        economy[t] = row[8:]
    finish(rows, LAST)
    require(commander[FIRST][:4] == ["669.5", "19.3359375", "345.5", "AggressiveMove"]
            and float(commander[LAST][0]) < 400, "Missing attack move or travel")
    # A unit being built can lose most of its health on initialization.
    # Track damage to the completed enemy structure, not the first drop.
    damage = [int(k.split(".")[0]) for k, v in hits.items() if k.endswith(".1048579")
              and v == ["4000", "3600"]]
    require(len(damage) == 1 and damage[0] + 30 <= LAST, "Missing combat or post-combat ticks")
    return dict(commander=commander, enemies=counts, health=hits, economy=economy), damage[0]


def compare(pc, x64):
    loaded = bool(re.search(r"^restored tick ", x64, re.M))
    a, left = parse(pc, False)
    b, right = parse(x64, loaded)
    checks = {key: difference(a[key], b[key]) for key in a}
    return dict(status="different" if any(v["different"] for v in checks.values()) else "match",
                checks=checks, loaded=loaded, first_hit=dict(pc=left, x64=right),
                first_tick=FIRST, last_tick=LAST)


if __name__ == "__main__":
    sys.exit(run_report(compare, __doc__))
