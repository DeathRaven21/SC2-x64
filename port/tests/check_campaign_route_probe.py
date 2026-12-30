"""Compare an original Windows campaign replay, its x64 command source and an x64 replay.

Use --branch lynch or --branch bridge to require the corresponding alternate victory.
"""
import argparse
import collections
import math
import re
import sys
from functools import partial
from itertools import zip_longest

from check_opening_probe import require
from check_trial import probe_report


# The PC logs the score table just before the operation result. The recording
# itself contains only player inputs. Read the score from the separate playback.
FIELDS = frozenset(("IsTutorial", "MedalType", "OverallMedals", "OverallPoints",
                    "CombatPoints", "ResearchPoints", "TimePoints", "ObjectivesPoints",
                    "CombatStars", "ResearchStars", "TimeStars", "ObjectivesStars"))
OPERATION = r"SC2_CA_(?:[UIC]0[1-6]|TUT_0[12])"
CAMPAIGN = dict(U="UEF", I="Illuminate", C="Cybran", T="Tutorial")
SAMPLE = 200
MOVIES = {
    "I01": ("ILL_OPENING",),
    "U06": ("UEF_CLOSING",),
    "C01": ("CYB_OPENING",),
    "C05": ("CYB_C05_REVEAL",),
    "C06": ("CYB_C06_OPENING", "CYB_CLOSING", "CREDITS_END", "CYB_OUTRO"),
}


def lines(text, prefix="SC2STORY "):
    return [s[len(prefix):].strip() for line in text.splitlines()
            if (s := line.removeprefix("info: ")).startswith(prefix)]


def points(pc, player, tick):
    require(pc.count("BEGIN SCORE SUMMARY:") == 1, "Expected one PC score summary")
    block = pc.split("BEGIN SCORE SUMMARY:", 1)[1]
    original = re.findall(r"(?m)^info:\s+(\w+)=([^\s,]+),?\s*$", block)
    observed = [q.split(" ", 2) for q in lines(player, "SC2ACCOUNT ") if q.startswith("SCORE ")]
    require(observed and all(len(r) == 3 and r[1] == str(tick) and r[2].count("=") == 1
                             for r in observed), "Bad native score tick or value")
    halves = [[(k, v) for k, v in original if k in FIELDS], [r[2].split("=") for r in observed]]
    for rows in halves:
        require(len(rows) == len(FIELDS) and set(dict(rows)) == FIELDS,
                "Missing, repeated or unexpected score fields")
        require(all(v in ("true", "false") if k == "IsTutorial" else math.isfinite(float(v))
                    for k, v in rows), "Invalid score value")
    a, b = map(dict, halves)
    return dict(pc=a, x64=b, changed=sorted(k for k in a if a[k] != b[k]))


def finished(values):
    # A player can leave the debrief open while the source keeps advancing.
    # Gameplay ends with the unique RESULT. No new orders or story effects
    # are allowed afterwards, only periodic samples from the two counters.
    terminal = [i for i, row in enumerate(values) if row.split()[1:2] == ["RESULT"]]
    require(len(terminal) == 1, "Expected exactly one campaign result")
    end = terminal[0]
    tail = [s.split() for s in values[end + 1:]]
    require(all(len(row) > 2 and row[0].isdigit() and int(row[0]) > int(values[end].split()[0])
                and int(row[0]) % SAMPLE == 0 and row[1] in ("CDR", "ECON") for row in tail),
            "Unexpected event after the campaign result")
    return values[:end + 1]


def chapters(pc, source, player, op, result_tick):
    rows = [lines(log, "SC2VIDEO ") for log in (pc, source, player)]
    require(rows[0] == rows[1] == rows[2], "Different chapter movie requests or completion ticks")
    published = lines(player, "Chapter playback ")
    expected = MOVIES.get(op[7:], ())
    delay = 32 if op[7] == "C" else 90
    require(len(published) == len(expected) and len(rows[0]) == 2 * len(expected), "Missing chapter movie")
    events = []
    for i, observed in enumerate(published):
        start, stop = [row.split() for row in rows[0][2*i:2*i+2]]
        require(len(start) == 4 and start[0] == "START" and start[1].isdigit()
                and start[2] == str(i+1) and start[3] == "/movies/FMV_"+expected[i]
                and len(stop) == 3 and stop[0] == "FINISH" and stop[1].isdigit()
                and stop[2] == start[2] and int(start[1]) + delay <= int(stop[1]) <= result_tick
                and int(start[1]) >= (events[-1]["end"] if events else 1), "Invalid chapter movie sequence")
        require(observed == start[1]+" "+start[3], "The x64 movie panel did not receive the expected movie")
        events.append(dict(path=start[3], start=int(start[1]), end=int(stop[1])))
    return events


def observations(text):
    values = finished(lines(text))
    require(len(values) >= 8, "Missing campaign events")
    rows = [v.split() for v in values]
    require(all(len(r) >= 2 and r[0].isdigit() for r in rows), "Malformed campaign event")
    require(all(int(a[0]) <= int(b[0]) for a, b in zip(rows, rows[1:])), "Simulation tick went backwards")
    groups = collections.defaultdict(list)
    for r in rows:
        groups[r[1]].append(r)
    require(set(groups) <= {"MAP", "READY", "UI", "FILM", "DONE", "GOAL", "UPDATE", "CDR", "ECON", "RESULT"},
            "Unknown campaign event")
    require(len(groups["RESULT"]) == len(groups["MAP"]) == 1, "Missing or repeated entry or result")
    end = rows[-1]
    require(len(end) == 8 and end[1] == "RESULT" and re.fullmatch(OPERATION, end[2]) and
            end[3] == CAMPAIGN[end[2][7]] and end[4:7] == ["2", "true", "true"] and
            end[7] in ("false", "true"), "Expected a normal campaign victory")
    tick, op = int(end[0]), end[2]
    require(tick > 170 and rows[0] == ["1", "MAP", f"/maps/{op}/{op}.scmap", "2", "false"] and
            len(groups["READY"]) == 1 and len(groups["READY"][0]) == 2,
            "Missing handoff or wrong map, difficulty or intro")
    require(groups["FILM"] and groups["GOAL"] and groups["CDR"], "Incomplete mission coverage")
    require(len(groups["UI"]) == 1 and groups["UI"][0][2:] == ["false"], "Missing campaign controls")
    sent = groups["FILM"]
    done = groups["DONE"]
    require(all(len(r) >= 5 and re.fullmatch(r"DIALOG_ID_\d+", r[2]) and
                math.isfinite(float(r[3])) and float(r[3]) >= 0 for r in sent), "Invalid portrait request")
    acknowledgements = {r[2]: int(r[0]) for r in done if len(r) == 3}
    require(len(sent) == len({r[2] for r in sent}) == len(done) == len(acknowledgements)
            and all(acknowledgements.get(r[2], -1) >= int(r[0]) for r in sent),
            "Missing, repeated or early portrait completion")
    objectives = {r[2] for r in groups["GOAL"] if len(r) >= 5}
    require(len(objectives) == len(groups["GOAL"]) and groups["UPDATE"] and
            all(len(r) >= 5 and r[2] in objectives and r[3] in ("progress","complete") for r in groups["UPDATE"]),
            "Incomplete or unknown campaign objective")
    required = sorted({1, 10, 170, *range(SAMPLE, tick, SAMPLE), tick})
    require([int(r[0]) for r in groups["ECON"]] == required, "Missing or repeated economy sample")
    require(all(len(r) == 5 and all(math.isfinite(float(v)) for v in r[2:]) for r in groups["ECON"])
            and all(len(r) == 8 and r[2].isdigit() and all(math.isfinite(float(v)) for v in r[4:])
                    for r in groups["CDR"]), "Malformed economy or commander sample")
    # Delta Force starts with a cinematic. Its commander first appears
    # after the first two samples and before control is returned.
    expected = required[2:] if op == "SC2_CA_I01" else required
    require([int(r[0]) for r in groups["CDR"]] == expected, "Missing or repeated commander sample")
    return op, tick, values, {k: len(rows) for k, rows in groups.items()}


def branch_steps(branch, events):
    """Require a specific victory path even if all three log files agree."""
    require(branch in ("lynch", "bridge"), "Unknown campaign branch")
    op = "SC2_CA_U05" if branch == "lynch" else "SC2_CA_U06"
    require(events and events[-1].endswith(" RESULT " + op + " UEF 2 true true true"),
            "Expected all secondary objectives in " + op)
    goals, added, done, silos = {}, {}, {}, []
    for line in events:
        event = line.split(maxsplit=2)[1]
        if event == "GOAL":
            goal = re.fullmatch(r"(\d+) GOAL (\S+) (primary|secondary) <LOC SCENARIO_(\d+)>.*", line)
            require(goal and goal[2] not in goals and goal[4] not in added, "Missing or repeated objective ID")
            secondary = goal[4] in ("0475", "0490", "0494")
            require((goal[3] == "secondary") == secondary, "Wrong objective category")
            goals[goal[2]] = goal[4]
            added[goal[4]] = int(goal[1])
        elif event == "UPDATE":
            tick, _, tag, kind, value = line.split(maxsplit=4)
            require(tag in goals, "Objective changed before it started")
            code = goals[tag]
            if kind == "complete" and value == "complete":
                require(code not in done, "Repeated completion")
                done[code] = int(tick)
            if code == "0477" and kind == "progress":
                silos.append((value, int(tick)))

    if branch == "lynch":
        require(set(added) == set(done) == {"0471", "0473", "0475", "0477"} and
                [value for value, _ in silos] == ["(0/2)", "(1/2)", "(2/2)"] and
                silos[0][1] < done["0473"] < silos[1][1] < silos[2][1] == done["0477"],
                "Expected Lynch before both silos")
        return dict(lynch=done["0473"], firstSilo=silos[1][1], secondSilo=silos[2][1])

    # The bridge objective is already complete when published. A win can
    # award it too. Require the interception before the reactor even opens.
    require(set(done) == {"0484", "0486", "0488", "0490"} and set(added) == set(done) | {"0494"} and
            added["0494"] < added["0488"] < done["0488"], "Expected an early bridge interception")
    return dict(interception=added["0494"], reactorGoal=added["0488"], reactor=done["0488"])


def compare(pc, source, player, *, branch=None):
    op, tick, reference, counts = observations(pc)
    target, last, commands, _ = observations(source)
    viewed, stop, replay, _ = observations(player)
    require(op == target == viewed, "Different operations")
    ui = lines(pc, "SC2STORY_UI ")
    require(len(ui) == 4 and ui[0].startswith("REPLAY ") and ui[1] == "POV 1" and
            ui[2:] == [f"RESULT {tick}", f"EXIT {tick}"] and "CloseConnector" in pc,
            "Missing original player view, result or exit")
    require(not re.search(r"\b(?:desync|out of sync|sync error)\b", pc, re.I), "PC sync diagnostic")
    require(re.search(r"(?m)^stock\w+ passed " + op + r"\s*$", source), "Missing native victory")
    recording = lines(source, "SC2RECORDED ")
    require(len(recording) == 1 and recording[0].isdigit() and int(recording[0]) >= last,
            "Missing or truncated order recording")
    match = re.findall(r"(?m)^Score playback " + op + r" tick (\d+) beats (\d+) commands (\d+)\s*$", player)
    require(len(match) == 1 and int(match[0][0]) == int(match[0][1]) == int(recording[0]) and
            int(match[0][0]) >= stop and int(match[0][2]) > 0,
            "Missing x64 replay or incomplete playback")
    ready = next(row.split()[0] for row in replay if row.split()[1] == "READY")
    account = lines(player, "SC2ACCOUNT ")
    require([row for row in account if not row.startswith("SCORE ")] == ["READY "+ready],
            "Missing, repeated or late x64 loading acknowledgement")
    videos = chapters(pc, source, player, op, stop)
    after = lines(pc)[len(reference):]
    require(after == lines(source)[len(commands):] == lines(player)[len(replay):],
            "Different samples while the result is displayed")
    summary = points(pc, player, stop)
    require(summary["pc"]["IsTutorial"] == ("true" if op[7:].startswith("TUT_") else "false"),
            "Wrong PC score category")
    first = next((dict(index=i, pc=a, source=b, replay=c)
                  for i, (a, b, c) in enumerate(zip_longest(reference, commands, replay))
                  if a != b or b != c), None)
    report = dict(status="different" if first or summary["changed"] else "match",
                  operation=op, finalTick=tick, commands=int(match[0][2]), observations=len(reference),
                  events=counts, chapters=videos, afterResult=after, first=first, score=summary)
    if branch is not None and report["status"] == "match":
        # The streams are identical at this point, including every objective.
        report.update(branch=branch, steps=branch_steps(branch, reference))
    return report


def main(argv=None):
    parser = argparse.ArgumentParser(add_help=False, allow_abbrev=False)
    parser.add_argument("--branch", choices=("lynch", "bridge"))
    options, rest = parser.parse_known_args(argv)
    return probe_report(partial(compare, branch=options.branch), __doc__, argv=rest,
                        names=("pc", "source", "player"))


if __name__ == "__main__":
    sys.exit(main())
