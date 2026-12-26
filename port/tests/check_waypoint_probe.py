"""Compare the contents and progression of an original PC move queue after loading.

The PC reference continues uninterrupted after the save. A timing difference
is reported separately from whether both original orders survived.
"""
import math
import re
import sys

from check_opening_probe import require, uint
from check_outcome_probe import difference, numbers
from check_trial import probe_report, probe_rows


GOALS = ((701.5, 345.5), (701.5, 377.5))


def route(rows, first, last, goals):
    positions = {}
    pending = {}
    transitions = []
    previous = len(goals)
    require(len(rows) == last-first+1, "Missing ticks during order observation")
    for t, row in enumerate(rows, first):
        require(len(row) == 11 and row[1] == str(t), f"Missing move sample {t}")
        numbers(row[2:4] + row[6:8] + row[9:11])
        count = uint(row[4])
        require(count <= len(goals) and count in (previous, previous-1)
                and (t > first or count == len(goals)), f"Unexpected movement queue at {t}")
        pos = tuple(map(float, row[2:4]))
        if count < previous:
            require(math.dist(pos, goals[-previous]) < 2, f"Move removed away from its goal at {t}")
            transitions.append(t)
        previous = count
        orders = []
        for i in range(2):
            name, x, z = row[5+3*i:8+3*i]
            if i < count:
                require(name == "Move", "Unexpected command in movement queue")
                orders.append((float(x), float(z)))
            else:
                require((name, x, z) == ("-", "0", "0"), "Unexpected extra command")
        require(tuple(orders) == goals[len(goals)-count:], f"Wrong waypoint at {t}")
        positions[t], pending[t] = pos, orders
    require(len(transitions) == len(goals) and math.dist(positions[last], goals[-1]) < 1,
            "Incomplete move sequence")
    return positions, pending, transitions


def restored(text, armies):
    header = re.findall(r"^map SC2_MP_001 seed \d+ seats (\d+)\s*$", text, re.M)
    starts = re.findall(r"^restored tick (\d+) armies (\d+) view [1-9]\d* "
                        r"local uul0001 at ([\d.]+) ([\d.]+)\s*$", text, re.M)
    require(header == [str(armies)] and len(starts) == 1 and starts[0][1] == str(armies),
            "Wrong saved map, army count or local commander")
    initial = int(starts[0][0])
    last = initial+100 if armies == 8 else 490
    rows = [r.split()[1:] for r in text.splitlines() if r.startswith("SC2MOVE ")]
    require(rows[-1:] == [["END", str(last)]] and rows[:-1] and
            all(r and r[0] == "RESTORE" for r in rows[:-1]), "Invalid restore trace")
    require(len(rows[0]) == 11 and math.dist(tuple(map(float, rows[0][2:4])),
            tuple(map(float, starts[0][2:4]))) < .00001, "Inconsistent saved position")
    return initial, last, rows[:-1]


def compare(pc, x64):
    rows = list(probe_rows(pc, "SC2MOVE"))
    expected = [["ORDERS", "42", "Move", "701.5", "345.5", "Move", "701.5", "377.5"],
                ["REQUEST", "80"], ["SAVED", "true"], ["END", "490"]]
    require([r for r in rows if r[0] != "VIEW"] == expected, "Missing PC move orders or save")
    ref, orders, done = route([r for r in rows if r[0] == "VIEW"], 40, 490, GOALS)
    first, last, trace = restored(x64, 2)
    require(80 <= first < done[0] and math.dist(ref[first], ref[first-1]) > 0,
            "The PC commander was not moving at save time")
    pos, queue, arrived = route(trace, first, last-1, GOALS)
    initial = difference({"position": ref[first], "orders": orders[first]},
                         {"position": pos[first], "orders": queue[first]})
    continuous = difference({k: ref[k] for k in pos}, pos)
    return dict(status="different" if initial["different"] or continuous["different"] else "match",
                at_restore=initial, restored_tick=first, goals=GOALS, continuous=continuous,
                transitions=dict(pc_live=done, x64_loaded=arrived), completed=True)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
