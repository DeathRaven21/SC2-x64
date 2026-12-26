"""Compare the move and stop, obstacle formation and two-engineer airlift."""
from itertools import combinations
from math import dist
import sys

from check_opening_probe import require, uint
from check_outcome_probe import numbers, run_report
from check_trial import compare_trials, finish, probe_rows

GROUP = tuple(f"f{i}" for i in range(1, 7))
RIDERS = ("r1", "r2")
ROLES = {"tank": "uul0101", "base": "uub0001", **dict.fromkeys(GROUP, "uul0101"),
         "plane": "uua0901", **dict.fromkeys(RIDERS, "uul0002")}
LAST = 420


def parse(text):
    rows = probe_rows(text, "SC2FIELD")
    observed = {name: {} for name in ("motion", "formation", "transport")}
    ids, positions, orders, arrivals, phases = {}, {}, {}, {}, {}
    nearest = closest = float("inf")
    water = 0
    for t in range(1, LAST + 1):
        frame = next(rows, [])
        require(len(frame) == 4 and frame[:2] == ["T", str(t)], f"Missing frame {t}")
        numbers(frame[3:])
        phase = uint(frame[2])
        require(phase in (len(phases)-1, len(phases)) and phase <= 3, "Wrong airlift stage")
        phases.setdefault(phase, t)
        observed["transport"][t, "depth"] = frame[2:]
        positions[t], orders[t] = {}, {}
        for role, bp in ROLES.items():
            row = next(rows, [])
            require(len(row) == 12 and row[:3] == ["U", str(t), role] and row[4] == bp,
                    f"Expected {role} at tick {t}")
            entity = uint(row[3])
            require(ids.setdefault(role, entity) == entity, "Entity ID changed")
            numbers(row[5:8])
            pos = float(row[5]), float(row[7])
            order = row[9]
            require(uint(row[8]) == int(order != "-") and set(row[10:]) <= {"0", "1"},
                    "Invalid queue or flags")
            positions[t][role], orders[t][role] = pos, order
            check = "motion" if role == "tank" else "formation" if role in GROUP or role == "base" else "transport"
            observed[check][t, role] = row[3:]
            if role in GROUP and t > 20 and order == "-":
                arrivals.setdefault(role, t)
            if role in RIDERS:
                if float(frame[3]) > 2:
                    require(phase == 2 and row[11] == "1" and dist(pos, positions[t]["plane"]) < 3,
                            "Passenger detached over water")
                if phase == 3:
                    require(row[11] == "0", "Passenger still aboard")
        if float(frame[3]) > 2:
            water += 1
        p = positions[t]
        nearest = min(nearest, *(dist(p[r], p["base"]) for r in GROUP))
        closest = min(closest, *(dist(p[i], p[j]) for i, j in combinations(GROUP, 2)))
    finish(rows, LAST)
    require(len(set(ids.values())) == len(ROLES), "Repeated unit ID")
    start, end = positions[1], positions[LAST]
    require(orders[20]["tank"] == "Move" and orders[65]["tank"] == "Stop"
            and dist(end["tank"], start["tank"]) > 5 and end["tank"][0] < 750
            and all(orders[t]["tank"] == "-" and positions[t]["tank"] == end["tank"]
                    for t in range(LAST-29, LAST+1)), "Tank did not move and stop")
    require(start["base"] == end["base"] == (848, 340) and nearest > 5 and closest > 1
            and len(arrivals) == len(GROUP) and all(orders[20][r] == "FormMove"
            and start[r][0] < 848 < end[r][0] and dist(end[r], (871, 340)) < 10
            and orders[LAST][r] == "-" for r in GROUP), "Formation did not clear the obstacle")
    require(water and len(phases) == 4 and orders[11]["plane"] == "TransportLoadUnits"
            and orders[phases[2]]["plane"] == "TransportUnloadUnits" and orders[phases[3]]["plane"] == "-",
            "Incomplete transport orders")
    drop = phases[3]
    for r in RIDERS:
        require(dist(positions[drop][r], (846, 426)) < 6 and orders[drop][r] == "Move"
                and dist(end[r], positions[drop][r]) > 7 and orders[LAST][r] == "-",
                "Missing passenger movement after unload")
    return observed, dict(ticks=LAST, stopped=end["tank"], arrivals=arrivals, closest_pair=closest,
                          obstacle_distance=nearest, water_ticks=water, pickup=phases[2], unload=drop,
                          passengers=[end[r] for r in RIDERS])


def compare(pc, x64):
    return compare_trials(pc, x64, parse)


if __name__ == "__main__":
    sys.exit(run_report(compare, __doc__))
