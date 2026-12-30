"""Check a paid Fatboy II build, three main turret volleys and target damage."""
from collections import Counter
import sys

from check_opening_probe import require, uint
from check_outcome_probe import numbers, run_report
from check_trial import compare_trials, finish, probe_rows

LAST = 1660


def parse(text):
    rows = probe_rows(text, "SC2GANTRY")
    frames, shots, research = {}, {}, {}
    last_level, release, hit, entity = 0, 0, 0, None
    partial = False
    for t in range(1, LAST+1):
        row = next(rows, [])
        while row and row[0] == "F":
            require(row == ["F", str(t-1), "MainTurret01", "300"] and release,
                    "Unexpected shot or weapon")
            shots[len(shots)+1] = t-1
            row = next(rows, [])
        require(len(row) == 15 and row[:2] == ["G", str(t)], f"Expected gantry sample {t}")
        numbers(row[3:6] + row[8:12] + row[14:])
        level = uint(row[2])
        if level != last_level:
            require(level in (1, 3, 7) and level == 2*last_level+1 and t <= 90,
                    "Research prerequisites out of order")
            research[level] = t
            last_level = level
        require(uint(row[13]) == len(shots), "Inconsistent count of main turret shots")
        progress = float(row[8])
        if row[7] != "-1":
            if entity is None:
                entity = uint(row[7])
            require(uint(row[7]) == entity and t > 91 and 0 <= progress <= 1, "Invalid vehicle")
            partial |= 0 < progress < 1
        else:
            require(entity is None and progress == 0, "Vehicle disappeared")
        if uint(row[12]) and not release:
            require(uint(row[12]) == t and partial, "Deployment without construction")
            release = t
        hp = float(row[14])
        if release:
            require(row[6] == "-" and progress == 1 and uint(row[12]) == release and 0 < hp <= 6000,
                    "Gantry did not release the vehicle or the target was lost")
            if hp < 6000 and not hit:
                require(shots and t > shots[1] and hp <= 5700, "Target hit before main weapon impact")
                hit = t
        else:
            require(hp == -1 and row[6] == ("BuildFactory" if t >= 91 else "-"), "Missing build order")
        frames[t] = row[2:]
    finish(rows, LAST)
    volleys = Counter(shots.values())
    require(last_level == 7 and release and hit and list(volleys.values()) == [3, 3, 3],
            "Missing research, deployment, shots or impact")
    mass, energy = (float(frames[91][i])-float(frames[92][i])+income for i, income in ((1, .1), (2, .5)))
    require(abs(mass-600) < .001 and abs(energy-2350) < .001, "Unexpected Fatboy II build cost")
    return dict(gantry=frames, shots=shots), dict(tech_ticks=list(research.values()), release=release,
                first_fire=shots[1], impact=hit, target_hp=float(frames[hit][-1]), shots=len(shots),
                volley_ticks=list(volleys), final_hp=float(frames[LAST][-1]))


def compare(pc, x64):
    return compare_trials(pc, x64, parse)


if __name__ == "__main__":
    sys.exit(run_report(compare, __doc__))
