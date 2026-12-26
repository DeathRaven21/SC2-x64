"""Compare a refused site, two concurrent builds and the first tank's rally."""
from math import dist
import sys

from check_opening_probe import require, uint
from check_outcome_probe import numbers, run_report
from check_trial import compare_trials, finish, probe_rows

LAST = 900
# Each subject contributes ID, progress, X, Y, Z, front command, building.
COMMANDER, ENGINEER, FACTORY, POWER, TANK = SUBJECTS = range(9, 44, 7)


def parse(text):
    rows = probe_rows(text, "SC2WORK")
    frames, ids, started, completed = {}, {}, {}, {}
    ordered = moving = arrived = None
    for t in range(1, LAST+1):
        if t == 10:
            require(next(rows, None) == ["BLOCKED", "false"], "Blocked site accepted")
        row = next(rows, [])
        require(len(row) == 44 and row[:2] == ["W", str(t)] and set(row[2:4]) <= {"0", "1"},
                f"Missing construction sample {t}")
        numbers(row[4:8])
        for i in SUBJECTS:
            if row[i] == "-1":
                require(i >= FACTORY and i not in ids and row[i+1:i+7] == ["0"]*4+["-", "0"],
                        "Missing subject or unexpected state")
                continue
            require(ids.setdefault(i, uint(row[i])) == uint(row[i]), "Unexpected replacement unit")
            numbers(row[i+1:i+5])
            progress = float(row[i+1])
            require(0 <= progress <= 1 and row[i+6] in ("0", "1"), "Invalid progress")
            if 0 < progress < 1:
                started.setdefault(i, t)
            if progress == 1:
                completed.setdefault(i, t)
        if uint(row[8]) and not ordered:
            ordered = t
            require(row[FACTORY+5] == "BuildFactory" and completed.get(FACTORY) == ordered,
                    "Unconfirmed tank production order")
        require(uint(row[8]) == (ordered or 0), "Factory order tick changed")
        if row[TANK+5] == "Move" and not moving:
            moving = t
        if moving and not arrived and row[TANK+5] == "-":
            arrived = t
        frames[t] = row
    finish(rows, LAST)
    require(len(set(ids.values())) == 5 and frames[19][2:4] == ["1", "1"]
            and frames[19][COMMANDER+5] == "-" and frames[LAST][2:4] == ["0", "0"],
            "Wrong site availability or unit count")
    for actor, subject in ((COMMANDER, FACTORY), (ENGINEER, POWER), (FACTORY, TANK)):
        require(subject in started and subject in completed and 20 < started[subject] < completed[subject]
                and any(frames[t][actor+6] == "1" for t in range(started[subject], completed[subject])),
                "Missing builder activity or progress")
    end = frames[LAST]
    require(ordered and moving and arrived and ordered < completed[TANK] <= moving < arrived
            and end[TANK+5] == "-" and dist((float(end[TANK+2]), float(end[TANK+4])), (718, 337)) < 1,
            "No completed tank and rally arrival")
    return dict(production=frames), dict(factory=ordered, generator=completed[POWER],
                tank=completed[TANK], movement=moving, arrival=arrived)


def compare(pc, x64):
    return compare_trials(pc, x64, parse)


if __name__ == "__main__":
    sys.exit(run_report(compare, __doc__))
