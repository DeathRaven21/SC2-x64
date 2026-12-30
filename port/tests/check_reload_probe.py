"""Check both engines after loading one private original save. Keep both logs local."""
import re
import sys

import check_resume_probe as battle
import check_waypoint_probe as movement
from check_opening_probe import require
from check_outcome_probe import difference
from check_trial import MAP, probe_report


def events(text, tag):
    return [s.split(tag + " ", 1)[1].split() for s in text.splitlines() if tag + " " in s]


def restored_match(pc, x64):
    left, pc_hit = battle.battle_rows(iter(events(pc, "SC2RESUME")))
    right, native_hit = battle.parse(x64, True)
    return {"checks": {name: difference(left[name], right[name]) for name in left},
            "first_hit": {"pc": pc_hit, "x64": native_hit},
            "first_tick": battle.FIRST, "last_tick": battle.LAST}


def restored_moves(pc, x64, *, late=False):
    first, end, trace = movement.restored(x64, 8 if late else 2)
    expected = (18010, 18110) if late else (85, 490)
    goals = ((879.5, 338.5),) if late else movement.GOALS
    rows = events(pc, "SC2MOVE")
    require((first, end) == expected and rows[-1:] == [["END", str(end)]]
            and all(row[:1] == ["RESTORE"] for row in rows[:-1]), "Incomplete move replay")
    left = movement.route(rows[:-1], first, end - 1, goals)
    right = movement.route(trace, first, end - 1, goals)
    return {"checks": {"positions": difference(left[0], right[0]), "orders": difference(left[1], right[1])},
            "arrivals": {"pc": left[2], "x64": right[2]}, "first_tick": first, "last_tick": end - 1}


def restarted(pc, x64):
    rows = events(pc, "SC2RESTART")
    require(len(rows) == 10 and rows[4] == ["REQUEST", "144"] and rows[9] == ["EXIT", "30"],
            "Missing or duplicate restart")
    player = [line.split()[1:] for line in x64.splitlines()
              if line.startswith(("Restart world ", "Restart army "))]
    require(len(player) == 6, "Expected two active worlds and four armies")
    states = {}
    for i, (name, tick) in enumerate((("loaded", "124"), ("fresh", "10"))):
        actors, world, one, two = rows[5*i:5*i+4]
        require(len(world) == 7 and world[:3] == ["WORLD", name, tick] and world[3].lower() == MAP
                and world[4:] == ["2", "1", "true"], "Wrong PC map, tick, focus or seats")
        require(actors == ["ACTORS", name, tick, "uul0001", "ucl0001"]
                and one == ["ARMY", name, "1", "ARMY_1", "true", "1", "false"]
                and two == ["ARMY", name, "2", "ARMY_2", "false", "2", "false"],
                "Wrong PC roster or commanders")
        # Compare the actual simulation's starting unit IDs. The enemy need
        # not be visible to the player's UI under fog of war.
        ref = [["world", name, tick, world[3].lower().split("/")[2], *world[4:6]]]
        for entry, commander in zip((one, two), actors[3:]):
            ref.append(["army", name, *entry[2:4], "human" if entry[4] == "true" else "ai",
                        entry[5], commander])
        states[name] = difference(dict(enumerate(ref)), dict(enumerate(player[3*i:3*i+3])))
    return {"checks": states, "loaded": 124, "restart_request": 144, "fresh": 10}


def compare(pc, x64):
    cases = [("old_save", "SC2RESUME", 124, restored_match),
             ("move_save", "SC2MOVE", 85, restored_moves),
             ("restart", "SC2RESTART", 124, restarted)]
    present = [case for case in cases if events(pc, case[1])]
    require(len(present) == 1, "Expected one original save comparison")
    name, _, start, parse = present[0]
    require("CloseConnector" in pc and "OnPostLoad" in pc
            and {s.lower() for s in re.findall(r"Map loader (\S+?\.scmap)\b", pc, re.I)} == {MAP},
            "Missing original world load and close")
    lab = events(pc, "SC2LAB")
    if name == "move_save" and lab[:1] == [["LOAD", "18010"]]:
        # The first capture ended after the command observer. The shared UI
        # hook also accommodates the longer, all-armies capture at this slot.
        require(lab[:2] == [["LOAD", "18010"], ["UI", "18010"]]
                and lab[2:] in ([["FINISH", "18120"]], [["FINISH", "18181"]]),
                "Missing late load or completion")
        name = "long"
        data = restored_moves(pc, x64, late=True)
    else:
        require([r for r in lab if r[:1] == ["LOAD"]] == [["LOAD", str(start)]], "Wrong original load tick")
        if name != "restart":
            require(lab == [["LOAD", str(start)], ["UI", str(start)],
                            ["FINISH", "1790" if name == "old_save" else "505"]],
                    "Missing UI load or completion")
        data = parse(pc, x64)
    different = any(c["different"] for c in data["checks"].values())
    return dict(status="different" if different else "match", check=name, **data)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
