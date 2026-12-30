"""Compare every retail map launch and its two starting seats.

Pass a directory of <map>/original.log files, then the x64 stockmaps
directory produced by check_stockmaps.py --game --paired. The exit code
is 0 for a match, 1 for a difference and 2 for incomplete evidence.
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import sys

from check_opening_probe import require
from check_outcome_probe import difference
from check_trial import probe_rows
from stock_research_pages import research_groups

NAMES = [f"sc2_mp_{i:03}" for group in (range(1, 8), range(101, 107), range(201, 207),
                                         range(301, 307)) for i in group]
NAMES = sorted(NAMES + ["sc2_mp_304_1k"])
FACTIONS = ("UEF", "CYBRAN", "ILLUMINATE")
PREFIX = ("uu", "uc", "ui")


def one(text, pattern):
    rows = re.findall(pattern, text, re.M)
    require(len(rows) == 1, f"Missing or duplicate {pattern.split()[0]}")
    return rows[0]


def parse_pc(name, text, side):
    army = side + 1
    enemy = (side + 1) % 3 + 1
    header = [["SEED", "73531"], ["S", "1", "ARMY_1", str(army), "1", "1", "true", ""],
              ["S", "2", "ARMY_2", str(enemy), "1", "2", "false", "Normal"]]
    path = f"/maps/{name}/{name}.scmap"
    rows = list(probe_rows(text, "SC2MAP", header, path))
    # UI publications can lag behind simulation ticks. Check order inside
    # each stream without requiring any specific interleaving of both.
    sim = [r for r in rows if r[0] in ("WORLD", "SPAWN", "END")]
    ui = [r for r in rows if r[0] not in ("WORLD", "SPAWN", "END")]
    require([r[0] for r in sim] == ["WORLD", "SPAWN", "SPAWN", "END"]
            and [r[0] for r in ui] == ["BASIC", "CATALOG", "BUILD", "MODE", "RESEARCH", "EXIT"],
            f"Missing or reordered samples for {name}")
    world, first, second, end = sim
    basic, all_items, build, mode, research, stop = ui
    require(len(world) == 8 and world[1] == path, f"Wrong PC world for {name}")
    size = list(map(int, world[2:4]))
    x, y, right, bottom = bounds = list(map(int, world[4:]))
    require(0 <= x < right <= size[0] and 0 <= y < bottom <= size[1], "Invalid playable area")
    spawns = []
    for i, row in enumerate((first, second)):
        require(len(row) == 7 and row[1] == str(i+1) and row[2] == PREFIX[(side+i) % 3] + "l0001",
                "Unexpected commander")
        mx, mz, ux, uz = map(float, row[3:])
        require(x <= ux <= right and y <= uz <= bottom and (ux-mx)**2 + (uz-mz)**2 < 4,
                "Commander outside spawn")
        spawns.append([i+1, row[2], ux, uz])
    require(len(build) == 5 and build[3:] == ["1", "1"] and mode == ["MODE", "true"]
            and build[1] == PREFIX[side] + "b0702" and build[1] in basic[1:]
            and len(set(all_items[1:])) == int(build[2]) == len(all_items)-1
            and set(basic[1:]) <= set(all_items[1:]) and len(set(basic[1:])) == len(basic)-1,
            "Missing PC construction selection")
    require(len(research) == 5 and research[1] == FACTIONS[side] and research[4] == "ToggleResearchMenu"
            and int(research[2]) == (4 if side == 2 else 5) and int(research[3]) > 0,
            "Missing PC research panel")
    require(end == ["END", "30"] and len(stop) == 3 and int(stop[1]) >= 35 and stop[2] == "5",
            "Incomplete PC session")
    return dict(size=size, bounds=bounds, starts=spawns, generator=build[1],
                builds=len(basic)-1, land=int(research[3]), groups=int(research[2]))


def parse_player(name, text, side):
    w, h = one(text, rf"^Skirmish {name} (\d+) x (\d+) \d+ slots ")
    bounds = one(text, r"^Playable (\d+) (\d+) (\d+) (\d+)\s*$")
    spawns = []
    for i in (1, 2):
        faction = (side+i-1) % 3 + 1
        bp, x, z = one(text, rf"^Start {i} ARMY_{i} faction {faction} (\w+) at ([\d.]+) ([\d.]+)\s*$")
        if "Map spawn " in text:
            x, z = one(text, rf"^Map spawn {i} ([\d.]+) ([\d.]+)\s*$")
        spawns.append([i, bp, float(x), float(z)])
    gen, count, land, tabs = one(text, rf"^Map player {name} (\w+) builds (\d+) land (\d+) tabs (\d+) icons 3 tick 30")
    require("AI active 1 " in text and "finished 30 callback_errors 0 fatal 0" in text,
            "Incomplete player session")
    # maps_ui.lua counts layout tables. Illuminate has no NAVAL table but
    # the original research window still lets the player open the empty tab.
    require(int(tabs) == 5, "Missing research tab")
    groups = research_groups(text, FACTIONS[side].lower())
    return dict(size=[int(w), int(h)], bounds=list(map(int, bounds)), starts=spawns,
                generator=gen, builds=int(count), land=int(land), groups=groups)


def compare(pc, player):
    reference, observed, files = {}, {}, {}
    for i, name in enumerate(NAMES):
        a = (pc / name / "original.log").read_bytes()
        b = (player / (name + ".txt")).read_bytes()
        try:
            reference[name] = parse_pc(name, a.decode("utf-8-sig", "replace"), i % 3)
            observed[name] = parse_player(name, b.decode("utf-8-sig", "replace"), i % 3)
        except ValueError as exc:
            raise ValueError(f"{name} failed with {exc}") from exc
        files[name] = dict(pc=hashlib.sha256(a).hexdigest(), x64=hashlib.sha256(b).hexdigest())
    result = difference(reference, observed)
    return dict(status="different" if result["different"] else "match", maps=result, sha256=files,
                factions=Counter(FACTIONS[i % 3] for i in range(len(NAMES))),
                starts=sum(len(r["starts"]) for r in reference.values()))


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pc", type=Path)
    parser.add_argument("player", type=Path)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args(argv)
    try:
        result = compare(args.pc, args.player)
        if args.report:
            with args.report.open("x", encoding="utf-8") as out:
                json.dump(result, out, indent=2, sort_keys=True)
                out.write("\n")
        print(result["status"], result["maps"])
        return int(result["status"] != "match")
    except (OSError, ValueError) as exc:
        print(str(exc), file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
