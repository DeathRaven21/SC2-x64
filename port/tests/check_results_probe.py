"""Compare controlled PC loss or victory with the matching skirmish player log.

Use a private MP_105 match with seed 1234, a local UEF, and normal Cybran
AI. Install results.lua and results_ui.lua on PC only. Capture the player
log with check_stockplayresults.py. Run each case in its own fresh session.
"""
import re
import sys

from check_opening_probe import require, uint
from check_outcome_probe import difference
from check_trial import EXPECTED, probe_report, probe_rows


MAP = "/maps/sc2_mp_105/sc2_mp_105.scmap"
SETUP = [["SEED", "1234"], *EXPECTED[1:]]
LABELS = {True: "Victory!", False: "You have been defeated!"}
MUSIC = {True: "SC2/MUSIC/MP/Win", False: "SC2/MUSIC/MP/Lose"}


def pc_result(text):
    groups = {}
    for kind, *row in probe_rows(text, "SC2RESULT", SETUP, MAP):
        require(kind in ("READY", "ELIMINATE", "CTRLK", "SPEED", "ARMED", "DEAD",
                         "RECEIVED", "ARMY", "MESSAGE", "CUE", "VICTORY", "SIMSTOP", "END"),
                "Unexpected result or script error on PC")
        groups.setdefault(kind, []).append(row)

    def single(key, n=2):
        rows = groups.get(key, [])
        require(len(rows) == 1 and len(rows[0]) == n, "Missing or repeated PC " + key)
        return rows[0]

    ready = single("READY")
    require(ready in (["8", "true"], ["8", "false"]), "Unexpected PC setup")
    won = ready[-1] == "true"
    notice, focus = single("RECEIVED")
    death, army = single("DEAD")
    require(focus == "1" and army == ("2" if won else "1"), "Wrong defeated army or focus")
    require(single("VICTORY") == [notice, ready[-1]], "Wrong PC result value")
    require(groups.get("ARMY") == [[notice, army, "defeat"], [notice, str(3-int(army)), "victory"]],
            "Unexpected PC army reports")
    messages = groups.get("MESSAGE", [])
    require(len(messages) == 2 and all(row[:4] == [notice, "24", "15", "center"] for row in messages),
            "Missing or invalid PC result messages")
    names = [" ".join(row[4:]) for row in messages]
    require(names == (["other", LABELS[True]] if won else [LABELS[False], "other"]),
            "Unexpected PC message text or order")
    require(single("CUE") == [notice, MUSIC[won]], "Invalid PC result music")
    stop = single("SIMSTOP", 1)
    require(single("END") == [*stop, "true"], "PC stopped frame not delivered")
    armed = groups.get("ARMED", [])
    if won:
        require(single("ELIMINATE") == ["10", "2"] and not armed and "CTRLK" not in groups,
                "Unexpected command during PC victory")
    else:
        require("ELIMINATE" not in groups and groups.get("CTRLK") == [[t, "1"] for t in ("20", "34", "48")],
                "Unexpected PC defeat input")
        require(groups.get("SPEED") == [["8", "0"], ["20", "1"], ["34", "1"], ["48", "1"]],
                "PC input speed must match the normal skirmish lobby")
        require(len(armed) == 3 and all(len(row) == 2 for row in armed)
                and [row[1] for row in armed] == ["true", "false", "true"], "Missing PC arm or cancel")
    return won, dict(armed=[uint(row[0]) for row in armed], dead=uint(death), notice=uint(notice),
                     labels=names, cue=MUSIC[won], end=uint(stop[0]))


def player_result(text, won, complete=True):
    lines = text.replace("\r", "").splitlines()

    def values(prefix):
        return [line[len(prefix):] for line in lines if line.startswith(prefix)]

    setup = values("Menu launch ")
    require(len(setup) == 1 and setup[0].lower() == MAP + " armies 2 sources 1 teams 2 seed 1234",
            "Wrong player map, seed or army count")
    require(values("Outcome speed ") == ["1 lag 500 lead 6"], "Wrong local input queue")
    # Side team identifiers have been resolved to separate teams. The
    # player's palette indices are zero-based, unlike the PC session table.
    require(values("Outcome seat ") == ["ARMY_1 1 1 0 local", "ARMY_2 2 2 1 Normal"],
            "Wrong local player or AI")
    require(values("Outcome Ctrl-K ") == ([] if won else ["20", "34", "48"]), "Wrong Ctrl-K inputs")
    changes = [line.split() for line in values("Outcome armed ")]
    require(all(len(row) == 2 for row in changes)
            and [row[1] for row in changes] == ([] if won else ["1", "0", "1"]), "Missing arm or cancel")
    death = values("Outcome dead ")
    require(len(death) == 1 and death[0].split()[1:] == ["army", "2" if won else "1"],
            "Invalid player death report")
    notices = values("Skirmish notices ")
    require(len(notices) == 1, "Missing result notice")
    event = re.fullmatch(r"(\d+) end (\d+) cue (\S+)", notices[0])
    require(event and event[3] == MUSIC[won], "Missing or wrong result music")
    labels = values("Result label ")
    require(len(labels) == 2 and all(labels) and labels[int(won)] == LABELS[won]
            and labels[int(not won)] not in LABELS.values(), "Unexpected result labels")
    labels[int(not won)] = "other"
    if complete:
        outcome = "victory" if won else "defeat"
        require(lines.count(f"Skirmish {outcome} cue, notices, final beat and results tabs passed") == 1,
                "Incomplete rendered outcome check")
    return dict(armed=[uint(row[0]) for row in changes], dead=uint(death[0].split()[0]),
                notice=uint(event[1]), labels=labels, cue=event[3], end=uint(event[2]))


def compare(pc, player):
    won, expected = pc_result(pc)
    observed = player_result(player, won)
    check = difference(expected, observed)
    return dict(status="different" if check["different"] else "match",
                outcome="victory" if won else "defeat", map=MAP, seed=1234,
                checks=check, pc=expected, player=observed)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "player")))
