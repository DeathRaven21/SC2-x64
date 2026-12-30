"""Compare a skipped briefing on the original PC with stockmissions.

Use a fresh mission on each side. Default difficulty is Normal. Pass
--difficulty 1 for Easy or --difficulty 3 for Hard. The samples must come
from uninterrupted play. Reload records never supply missing data.
"""
import argparse
import math
import re
import sys

from check_opening_probe import require, uint
from check_outcome_probe import difference
from check_trial import probe_report


LEVEL = r"SC2_CA_([UIC])0[1-6]"
FACTION = {"U": "uef", "I": "illuminate", "C": "cybran"}
CONTROL = r"Objective\d+ (?:primary|secondary) <LOC SCENARIO_\d+>"
BEATS = (170, 240)


def only(pattern, text, label):
    matches = list(re.finditer(pattern, text, re.M))
    require(len(matches) == 1, "Expected one " + label)
    return matches[0]


def point(values):
    result = [float(n) for n in values]
    require(len(values) == 3 and all(math.isfinite(n) for n in result), "Invalid commander's position")
    return result


def settings(path, armies):
    sections = path.split("/")
    require(len(sections) == 4, "Malformed map path")
    level = sections[2].upper()
    match = re.fullmatch(LEVEL, level)
    require(match and path.lower() == f"/maps/{level}/{level}.scmap".lower(), "Unknown campaign map")
    return dict(level=level, armies=uint(armies))


def original(text, difficulty=2):
    rows = [v.strip() for v in re.findall(r"(?m)(?<!\S)SC2OP ([^\r\n]+)", text)]
    require(rows and rows[0].startswith("START ") and rows[-1].startswith("EXIT "),
            "Incomplete PC session")
    log = "\n".join(rows)
    first = only(rf"^START (\S+) 73531 (\d+) {difficulty} true (\w+) true$", log, "PC campaign launch")
    require(sum(r.startswith("START ") for r in rows) == 1, "Multiple PC sessions")
    data = settings(first[1], first[2])
    require(first[3] == FACTION[data["level"][-3]], "Wrong PC faction")
    ready = uint(only(r"^READY (\d+)$", log, "ready signal")[1])
    trigger = uint(only(r"^CONTINUE_BEAT (\d+)$", log, "Continue signal")[1])
    require(ready > 0 and trigger == ready + 1, "Continue timing has changed")
    require(len(re.findall(r"^UIREADY ", log, re.M)) == 1 and re.search(r"(?m)^ACTIVE ", log),
            "No confirmation from the PC UI")
    active = uint(only(r"^INACTIVE (\d+) false$", log, "control handoff")[1])
    goals = re.findall(r"^GOAL (\d+) (" + CONTROL + r")", log, re.M)
    panels = re.findall(r"^PANEL \S+ (" + CONTROL + r")", log, re.M)
    require(len(goals) == sum(r.startswith("GOAL ") for r in rows) and
            sorted(c for _, c in goals) == sorted(panels), "Objective delivery to the PC UI differed")
    primary = [uint(t) for t, name in goals if name.startswith("Objective0 primary ")]
    require(len(primary) == 1 and trigger <= primary[0] <= BEATS[0] and trigger <= active <= BEATS[0],
            "Missing initial primary objective or handoff")
    data.update(ready=ready, active=active, objective=primary[0],
                goals=sorted(name for t, name in goals if uint(t) <= BEATS[0]))
    units = [r.split() for r in rows if r.startswith("UNIT ")]
    require(len(units) == 2 and float(only(r"^EXIT (\S+)$", log, "PC exit")[1]) >= 24,
            "Incomplete checkpoint samples")
    for tick, unit in zip(BEATS, units):
        require(len(unit) == 7 and uint(unit[1]) == tick, "Wrong PC sample tick")
        data[str(tick)] = [uint(unit[2]), unit[3].lower(), *point(unit[4:])]
    return data


def native(text, difficulty=2):
    text = text.replace("\r", "")
    require("stockmissions passed" in text, "Missing x64 completion")
    first = only(r"^queued (\S+) (\d+) armies 1 sources (\d+) teams$", text, "x64 launch")
    data = settings(first[1], first[2])
    require(first[2] == first[3] and re.findall(r"^new (.+)$", text, re.M) == [
        f"{data['level']} tick 0 armies {data['armies']} difficulty {difficulty} skip 1"],
        "Wrong native launch settings")
    # Never use a restored commander or objective to complete the first run.
    live = text.partition("\nloaded ")[0]
    timing = only(r"^startup ready (\d+) objective (\d+) active (\d+)$", live, "startup report")
    data.update(ready=uint(timing[1]), objective=uint(timing[2]), active=uint(timing[3]))
    leaders = re.findall(r"^commander (\w+) entity (\d+) bones \d+$", live, re.M)
    require(len(leaders) == 2, "Expected two commander reports")
    for index, (phase, tick) in enumerate(zip(("save", "continuous"), BEATS)):
        record = only(r"^" + phase + r" tick (\d+) units \d+ commander (\d+) "
                      r"position (\S+) (\S+) (\S+) objectives (\d+)$", live, phase + " sample")
        kind, unit = leaders[index]
        require(uint(record[1]) == tick and record[2] == unit, "Mismatched checkpoint")
        data[str(tick)] = [uint(unit), kind.lower(), *point(record.groups()[2:5])]
        if not index:
            lines = live[record.end():].lstrip("\n").splitlines()[:uint(record[6])]
            goals = [re.match(r"objective (" + CONTROL + r")", line) for line in lines]
            require(goals and all(goals) and len(goals) == uint(record[6]), "Incomplete objective list")
            data["goals"] = sorted(g[1] for g in goals)
    return data


def compare(pc, player, difficulty=2):
    require(difficulty in (1, 2, 3), "Unsupported campaign difficulty")
    left = original(pc, difficulty)
    right = native(player, difficulty)
    require(left["level"] == right["level"], "Different operations")
    checks = difference(left, right)
    return dict(status="different" if checks["different"] else "match", level=left["level"],
                checks=checks, pc=left, x64=right)


if __name__ == "__main__":
    options = argparse.ArgumentParser(add_help=False, allow_abbrev=False)
    options.add_argument("--difficulty", type=int, choices=(1, 2, 3), default=2)
    args, remaining = options.parse_known_args()
    sys.exit(probe_report(lambda pc, player: compare(pc, player, args.difficulty),
                          __doc__, argv=remaining, names=("pc", "player")))
