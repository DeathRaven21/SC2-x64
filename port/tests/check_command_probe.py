"""Compare an original PC skirmish, x64 playback and the x64 launcher exercise.

Use command.lua in both simulations, command_ui.lua only on the original PC.
Supply the complete output of stockplay --exercise-ai as the third log.
The original attempt to reselect while the research panel closes can be lost.
Only the simulation confirms the timing of queued actions at accelerated speed.
"""

import re
import sys

from check_opening_probe import require, uint
from check_outcome_probe import difference, numbers
from check_trial import finish, playback_counts, probe_report, probe_rows


LAST = 2450
TECH = ("UCB_HEALTH", "UCB_REGENERATION", "UCA_HUNKER")
TABS = ("LAND", "AIR", "NAVAL", "STRUCTURES", "COMMANDER")


def read_frames(rows):
    rows = iter(rows)
    frames = {}
    for tick in range(1, LAST + 1):
        if tick in (20, 340):
            require(next(rows, None) == ["SITE", str(tick), str(int(tick == 20))],
                    f"Wrong generator build check at {tick}")
        row = next(rows, [])
        require(len(row) == 19 and row[:2] == ["T", str(tick)], f"Missing sample at {tick}")
        numbers(row[2:])
        frames[tick] = row[2:]
    finish(rows, LAST)
    return frames


def events(frames):
    # Columns after the tick are balance, three flags, health, four ability
    # fields, three fire/ID fields and five construction fields.
    def changes(start, stop):
        result = []
        for t, row in frames.items():
            value = tuple(row[start:stop])
            if not result or result[-1][1] != value:
                result.append((t, value))
        return result

    fire = changes(9, 12)
    require([x[1] for x in fire] == [
        ("0", "-1", "-1"), ("0", "3", "0"), ("0", "3", "1"),
        ("1", "3", "2"), ("2", "3", "2")], "Missing independent fire changes or Hold Ground")
    levels = changes(1, 5)
    require([x[1] for x in levels] == [
        ("0", "0", "0", "20000"), ("1", "0", "0", "25000"),
        ("1", "1", "0", "25000"), ("1", "1", "1", "25000")],
        "Incomplete commander upgrades")
    charges = [(t, round(delta)) for t in range(2, LAST + 1)
               if (delta := float(frames[t-1][0]) - float(frames[t][0])) > 0.5]
    require([x[1] for x in charges] == [3, 2, 2]
            and all(buy <= complete for (buy, _), (complete, _) in zip(charges, levels[1:])),
            "Unexpected or missing research debit")
    ability = changes(5, 9)
    ready = ("0", "1", "0", "0")
    require(len(ability) >= 4 and [x[1] for x in ability[:4]] == [
        ready, ("1", "0", "1", "0"), ("1", "0", "0", "1"), ready]
        and levels[-1][0] < ability[1][0], "Missing Hunker activation, cooldown or recovery")
    require(all(row[12:14] == (["0", "-1"] if t < 30 else ["1", "4"])
                and row[15] == str(int(30 <= t < 271))
                and row[16] == ("0" if t < 31 else "6") for t, row in frames.items()),
            "Unexpected builder, generator count or build beam change")
    require(0 < float(frames[100][14]) < float(frames[200][14]) < 1
            and all((row[14] == "1") == (t >= 271) for t, row in frames.items()),
            "Generator progress or completion changed")
    return dict(fire=[t for t, _ in fire[2:]], completed=[t for t, _ in levels[1:]],
                charges=charges, hunker=[t for t, _ in ability[1:4]], beams=6, generator=271)


def controls(pc, player, timing):
    entries = list(probe_rows(pc, "SC2ORDERS"))
    def of_kind(name):
        return [row[1:] for row in entries if row[0] == name]

    require(len(entries) > 1 and entries[-1][0] == "STOP" and len(entries[-1]) == 3
            and uint(entries[-1][1]) >= LAST and entries[-1][2] == "13" and not of_kind("ERROR"),
            "Incomplete PC controls")
    keys = of_kind("KEY")
    require([r[1:] for r in keys] == [
        ["LeftBracket", "UI_Lua", "UISetNextSelectionFireMode()"]] * 2 +
        [["Tab", "ToggleResearchMenu"]] * 2 + [["K", "UICommandSpecAbil", "acu_hunker"]] * 3,
        "Wrong PC bindings")
    require(uint(keys[0][0]) < timing["fire"][0] and uint(keys[1][0]) < timing["fire"][1]
            and uint(keys[4][0]) < timing["hunker"][0], "Commands preceded their keys")
    for label, expected in (("MIXED", ["-1", "0", "1"]), ("CYCLED", ["-1", "1", "2"]),
                            ("GROUND", ["2", "2", "2"])):
        require([row[1:] for row in of_kind(label)] == [expected], f"Missing {label} selection")
    tabs = of_kind("TAB")
    require(all(len(row) == 5 for row in tabs)
            and [r[1] for r in tabs] == ["UEF_" + name for name in TABS], "Missing PC research tab")
    counts = {r[1][4:]: uint(r[3]) for r in tabs}
    visible = re.findall(r"^Tab (\w+) (\d+) nodes\s*$", player, re.M)
    require(len(visible) == len(counts) and {k: int(n) for k, n in visible} == counts,
            "Launcher research tabs differ from the PC tech lists")
    buys = of_kind("BUY")
    require(all(len(r) == 5 for r in buys) and [r[1] for r in buys] == list(TECH)
            and [r[1:] for r in of_kind("PREDICT")] == [[r[1], r[3], "1"] for r in buys],
            "Missing PC purchases or predicted costs")
    charged = re.findall(r"^Commander research (\w+) id (\d+) cost (\d+) balance (\d+) to (\d+) at tick \d+",
                         player, re.M)
    require(len(charged) == len(TECH), "Missing launcher research debits")
    for row, actual, (t, cost) in zip(buys, charged, timing["charges"]):
        require(row[1:4] == list(actual[:3]) and uint(row[3]) == cost and uint(row[0]) < t
                and int(actual[3])-int(actual[4]) == cost, "Inconsistent purchase or balance")
    for pattern in (r"HUD LeftBracket cycled the commander and tank independently",
                    r"HUD mixed commander and tank switched to Hold Ground",
                    r"HUD K activated Hunker from the ability keymap",
                    r"HUD Hunker slot 8 active \d+ cooldown \d+ ready \d+",
                    r"Placement at 662 351 status 0 tiles 36 draws 2",
                    r"Placement at 662 351 status 1 tiles 36 draws 2",
                    r"Construction effects \d+ particles [1-9]\d* beams",
                    r"finished \d+ callback_errors 0 fatal 0"):
        require(re.search(pattern, player), "Incomplete launcher controls")
    return counts


def compare(pc, x64, player):
    reference = read_frames(probe_rows(pc, "SC2COMMAND"))
    replay = read_frames(line.split()[1:] for line in x64.splitlines() if line.startswith("SC2COMMAND "))
    timing = events(reference)
    counts = controls(pc, player, timing)
    commands, reports = playback_counts(x64, LAST)
    result = difference(reference, replay)
    return dict(status="different" if result["different"] else "match", frames=result,
                commands=commands, reports=reports, events=timing, tabs=counts)


def main(argv=None):
    return probe_report(compare, __doc__, argv)


if __name__ == "__main__":
    sys.exit(main())
