"""Compare a full eight-army PC recording, its late save and x64 playback.

Run check_extended_probe.py PC.log replay.log restore.log [--report new.json].
The live match continues separately from the restored move.
"""
import math
import sys

from check_opening_probe import require, uint
from check_outcome_probe import difference, numbers
from check_trial import playback_counts, probe_report, probe_rows
from check_waypoint_probe import restored, route


SEATS = (3, 1, 5, 7, 4, 2, 6, 8)
SETUP = [["SEED", "73531"]] + [
    ["S", str(i+1), f"ARMY_{seat}", str(1+i%3), str(2+i//4), str(i+1),
     "true" if not i else "false", "Normal" if i else ""]
    for i, seat in enumerate(SEATS)
]
TICKS = [*range(1000, 18000, 1000), 17990]


def simulation(rows):
    require(len(rows) == 19, "Expected 18 population samples and one late move")
    for t, row in zip(TICKS, rows):
        require(len(row) == 7 and row[:3] == ["SAMPLE", str(t), "8"]
                and 0 < uint(row[4]) <= uint(row[3]), f"Incomplete activity at {t}")
        numbers(row[5:])
    order = rows[-1]
    require(len(order) == 5 and order[:3] == ["ORDER", "17991", "Move"], "Missing late order")
    numbers(order[3:])
    goal = tuple(map(float, order[3:]))
    require(goal == (float(rows[-2][5])+12, float(rows[-2][6])), "Unexpected destination")
    return dict(zip(TICKS + [17991], rows)), goal


def live_match(rows):
    require([r[0] for r in rows if r[0] != "VIEW"] == ["REQUEST", "SAVED", "END"],
            "Unexpected PC save events")
    request, saved, end = [r for r in rows if r[0] != "VIEW"]
    require(request == ["REQUEST", "18000"] and saved == ["SAVED", "true"]
            and end == ["END", "18125"], "Missing PC save at thirty minutes")
    views = [r for r in rows if r[0] == "VIEW"]
    require(len(views) == 136, "Missing late PC view frames")
    history = {}
    for t, row in enumerate(views, 17990):
        require(len(row) == 5 and row[1] == str(t) and row[4] in ("0", "1"), "Invalid view")
        numbers(row[2:4])
        history[t] = (tuple(map(float, row[2:4])), int(row[4]))
    return history


def compare(pc, replay, save):
    rows = list(probe_rows(pc, "SC2LONG", SETUP))
    ref, goal = simulation([r for r in rows if r[0] in ("SAMPLE", "ORDER")])
    game = live_match([r for r in rows if r[0] not in ("SAMPLE", "ORDER")])
    observed, _ = simulation([r.split()[1:] for r in replay.splitlines() if r.startswith("SC2LONG ")])
    commands, reports = playback_counts(replay, 18125)
    start, last, loaded = restored(save, 8)
    require(18000 <= start < 18125 and game[start][1] and not game[18125][1],
            "Need a late save during the move")
    require(math.dist(game[18125][0], goal) < 1, "Uninterrupted PC commander missed the goal")
    positions, _, done = route(loaded, start, last-1, (goal,))
    require(math.dist(positions[last-1], positions[start]) > 1, "No progress after loading")
    actual = difference(ref, observed)
    load = difference({"at_save": game[start][0]}, {"at_save": positions[start]})
    return dict(status="different" if actual["different"] or load["different"] else "match",
                observations=actual, save=load, reports=reports, commands=commands,
                roster=len(SEATS), late_units=uint(ref[17990][3]), late_busy=uint(ref[17990][4]),
                target=goal, loaded_tick=start, reached_after_load=done[0],
                reached_without_load=next(t for t in range(start, 18126) if not game[t][1]))


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "replay", "restore")))
