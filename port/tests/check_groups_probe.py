"""Compare selection, focus, command modes and queued targets on the PC and x64 player.

Run groups.lua and groups_ui.lua in a private PC skirmish and --exercise-ai on x64.
PC uses the projected starting set and stock category filters, x64 drags
the window selection and clicks its category controls. Compare their
results and group double taps and activation of queued orders without moving the user's mouse.
"""
import math
import re
import sys

from check_opening_probe import require
from check_outcome_probe import difference
from check_trial import player_world, probe_report, probe_rows


ACTIONS = ("box", "include", "assign", "exclude", "append", "recall", "focus", "commander")


END = (["END", "12"], ["END", "15"])  # Group capture or extended camera exercise


def selections(rows):
    require([row[0] for row in rows] == list(ACTIONS), "Missing or reordered selection")
    result = {}
    for row in rows:
        require(len(row) == 5 and set(row[2:]) <= {"0", "1"}
                and str(row[2:].count("1")) == row[1], "Invalid selected unit mask")
        result[row[0]] = list(map(int, row[2:]))
    return result


def units(rows):
    require([row[0] for row in rows] == ["0", "1", "2"], "Missing starting positions")
    return {row[0]: point(row[1:], 3) for row in rows}


def point(fields, n):
    require(len(fields) == n, "Wrong number of coordinates")
    values = list(map(float, fields))
    require(all(math.isfinite(v) for v in values), "Invalid coordinate")
    return values


def pc_result(text):
    rows = list(probe_rows(text, "SC2GROUP"))

    def take(tag):
        return [r[1:] for r in rows if r[0] == tag]

    require(rows and rows[-1] in END and len(take("END")) == 1 and
            not take("ERROR"), "Incomplete PC capture")
    selected = selections(take("SELECT"))
    objects = units(take("WORLD"))
    screen = take("PROJECT")
    require([r[0] for r in screen] == list(objects), "Missing projected units")
    view = take("VIEW")
    require(len(view) == 1, "Missing PC viewport")
    width, height, _, _, _, _ = point(view[0], 6)
    for r in screen:
        x, y = point(r[1:], 2)
        require(0 <= x < width and 0 <= y < height, "Starting unit outside viewport")
    cams = [r for r in take("CAMERA") if r[0] in ("initial", "single", "target")]
    require([r[0] for r in cams] == ["initial", "single", "target"], "Missing focus event")
    before, single, target = [point(r[1:], 4) for r in cams]
    require(before == single, "Expired tap moved PC camera")
    return selected, objects, target[:3], before[:2]


def player_result(text):
    player_world(text)
    require("Player window 1280x720" in text, "Unexpected player resolution")

    def take(label):
        return [r.split() for r in re.findall("^HUD " + label + r" (.+)$", text, re.M)]

    selected = selections(take("selection"))
    objects = units(take("group unit"))
    single = take("single")
    camera = take("group 1 focus")
    require(len(camera) == len(single) == 1 and len(camera[0]) == 8 and camera[0][2] == "range"
            and camera[0][4] == "expected", "Missing x64 focus event")
    x, z, a, b = point(single[0], 4)
    require(x == a and z == b, "Expired tap moved x64 camera")
    row = camera[0]
    target = point(row[:2] + row[3:4], 3)
    require(target == point(row[5:], 3), "Player missed internal camera bounds")
    return selected, objects, target, [x, z]


KEYS = ("A", "Shift-P", "R", "C", "E", "M", "Shift-M")


def orders(pc, player):
    rows = list(probe_rows(pc, "SC2GROUP"))
    modes = [r[1:] for r in rows if r[0] == "MODE"]
    require(len(modes) == len(KEYS) and all(len(r) == 3 and r[:2] == [key, "order"]
            for r, key in zip(modes, KEYS)), "Missing PC command mode")
    names = [r[2] for r in modes]
    require([r[1:] for r in rows if r[0] == "START"] == [["order", n] for n in names]
            and [r[1:] for r in rows if r[0] == "BIND"] ==
            [[k, "StartCommandMode", "order", n] for k, n in zip(KEYS, names)],
            "PC key binding and game callback differ")
    actual = re.findall(r"^HUD mode (\w+)\s*$", player, re.M)
    require(len(actual) == len(KEYS), "Missing mode in player")
    route = [r[1:] for r in rows if r[0] == "ROUTE"]
    require([r[:2] for r in route] == [[str(i), str(n)] for i in (1, 2) for n in (1, 2, 3)]
            and [r[1:] for r in route[:3]] == [r[1:] for r in route[3:]],
            "Incomplete PC formation queue")
    targets = [r[1:] for r in route[:3]]
    issued = [r.split() for r in re.findall(r"^HUD waypoint (.+)$", player, re.M)]
    require([r[0] for r in issued] == ["1", "2", "3"] and
            "HUD Alt right click, Shift-Alt append and Shift move at tick 10" in player,
            "Missing live player queue")
    # PC gives the simulation exact targets. The player issues the corresponding
    # orders through integer window coordinates at 1280 x 720. Keep raw errors.
    errors = [max(abs(a-b) for a, b in zip(point(t[2:], 2), point(q[2:], 2)))
              for t, q in zip(targets, issued)]
    checks = dict(modes=difference(dict(zip(KEYS, names)), dict(zip(KEYS, actual))),
                  queue=difference({r[0]: r[1] for r in targets}, {r[0]: r[1] for r in issued}))
    raw = dict(max_per_axis=errors, limit=0.025, pc=targets, player=issued)
    return checks, raw


def compare(pc, player):
    a, pos, focus, initial = pc_result(pc)
    b, other, target, start = player_result(player)
    checks = dict(start=difference(dict(enumerate(initial)), dict(enumerate(start))),
                  selections=difference(a, b), units=difference(pos, other),
                  focus=difference(dict(enumerate(focus)), dict(enumerate(target))))
    extra, errors = orders(pc, player)
    checks.update(extra)
    failed = any(r["different"] for r in checks.values()) or max(errors["max_per_axis"]) > errors["limit"]
    return dict(status="different" if failed else "match",
                checks=checks, pc_focus=focus, player_focus=target, targets=errors, actions=ACTIONS)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "player")))
