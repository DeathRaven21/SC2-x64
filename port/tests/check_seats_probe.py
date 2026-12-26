"""Check the controlled three-army teams or eight-army FFA run through tick 600.

Run python -B tests/check_seats_probe.py PC.log x64.log [--report new.json].
The original launch observer and seats.lua supply the expected markers.
"""
import re
import sys

from check_opening_probe import markers, require, uint
from check_outcome_probe import difference, numbers, run_report

TICKS = (1, *range(30, 601, 30))


def parse(text):
    launch = [row for _, row in markers(text)]
    require(launch and launch[0] == ["SEED", "73531"], "Wrong or missing seed")
    count = len(launch)-1
    require(count in (3, 8), "Expected three or eight seats")
    teams = count == 3
    assignment = (3, 2, 3) if teams else (1,)*8
    faction = "3" if teams else "1"
    prefix = "ui" if teams else "uu"
    for index, team in enumerate(assignment, 1):
        role = ["true", ""] if index == 1 else ["false", "Normal"]
        require(launch[index] == ["S", str(index), f"ARMY_{index}", faction, str(team), str(index), *role],
                f"Incorrect seat {index}")
    rows = iter(match[1].split() for line in text.splitlines()
                if (match := re.search(r"(?<!\S)SC2SEATS(?:\s|$)(.*)", line)))
    scene = ["SCENE", "/maps/sc2_mp_001/sc2_mp_001.scmap", "sandbox", "nil",
             "none" if teams else "explored", "500", "Off"]
    require(next(rows, None) == scene, "Unexpected scene or options")
    units, economies, production = {}, {}, {}
    for t in TICKS:
        seen = set()
        for side in range(1, count+1):
            row = next(rows, None)
            roster = {}
            while row and row[0] == "U":
                require(len(row) == 11 and (uint(row[1]), uint(row[2])) == (t, side),
                        f"Invalid unit row at {t}")
                uid, bp = uint(row[3]), row[4]
                require(uid not in seen and re.fullmatch(r"[a-z0-9_]+", bp), "Duplicate or invalid unit")
                seen.add(uid)
                numbers(row[5:])
                require(0 <= float(row[-1]) <= 1, "Invalid progress")
                roster[uid] = bp
                units[t, side, uid] = row[4:]
                if t == 600 and side > 1 and bp.startswith(prefix+"b") and float(row[-1]) == 1:
                    production[side] = production.get(side, 0)+1
                row = next(rows, None)
            require(row and len(row) == 9 and row[0] == "E"
                    and tuple(map(uint, row[1:4])) == (t, side, len(roster)) and roster,
                    f"Missing or incomplete army {side} at {t}")
            numbers(row[4:])
            economies[t, side] = row[3:]
            if t == 1:
                require(sorted(roster.values()) == [prefix+"l0001", prefix+"l0002", prefix+"l0002"],
                        f"Incorrect starting units at seat {side}")
        require(next(rows, None) == ["T", str(t)], f"Missing tick {t}")
    require(next(rows, None) == ["END", "600"] and next(rows, None) is None,
            "Missing or duplicate termination")
    require(len(production) == count-1, "An AI did not complete a building by tick 600")
    return dict(scenario="teams" if teams else "ffa", launch=launch, scene=scene,
                units=units, economies=economies, buildings=production)


def compare(pc, x64):
    a, b = parse(pc), parse(x64)
    require(a["scenario"] == b["scenario"], "Incompatible setups")
    result = dict(scenario=a["scenario"], launch=a["launch"], scene=a["scene"], samples=len(TICKS),
                  buildings=dict(pc=a["buildings"], x64=b["buildings"]))
    for key in ("units", "economies"):
        result[key] = difference(a[key], b[key])
    result["status"] = "different" if result["units"]["different"] or result["economies"]["different"] else "match"
    return result


if __name__ == "__main__":
    sys.exit(run_report(compare, __doc__))
