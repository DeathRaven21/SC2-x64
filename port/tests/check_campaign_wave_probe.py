"""Replay original UI movie acknowledgements and compare the U01 simulation.

First extract --controls from a local original log. Give only that text file
and the common simulation probe to stockmissions --wave. Compare the two
logs after stockmissions finishes. Acknowledgement ticks are input, never
evidence of matching real-time media playback.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys

from check_opening_probe import require
from check_campaign_probe import only


LAUNCH = "SC2OP START /maps/SC2_CA_U01/SC2_CA_U01.scmap 1234 4 2 true uef true"
TRIGGER = "ORDER 41 0 538.477783 110.03125 507.495361"
MOVIE = re.compile(r"PLAY (\d+) DIALOG_ID_(\d+) (\d+\.\d{5}) (/movies/\S+)")
REPLY = re.compile(r"FINISHED (\d+) DIALOG_ID_(\d+)")
END = re.compile(r"RESULT (\d+) SC2_CA_U01 UEF 2 (true|false) (true|false) (true|false)")


def records(text):
    return [s.strip() for s in re.findall(r"(?m)(?<!\S)SC2WAVE ([^\r\n]+)", text)]


def trace(rows):
    events = []
    replies = []
    pending = {}
    played = set()
    last = 0
    for line in rows:
        movie, reply = MOVIE.fullmatch(line), REPLY.fullmatch(line)
        if movie:
            tick, number = int(movie[1]), int(movie[2])
            require(0 < number <= 512 and number not in played and tick > 0, "Duplicate or invalid movie")
            pending[number] = tick
            played.add(number)
        if reply:
            tick, number = int(reply[1]), int(reply[2])
            require(number in pending and pending.pop(number) < tick and last < tick <= 10000,
                    "Unexpected movie acknowledgement")
            last = tick
            replies.append((tick, number))
            continue
        require(movie or not line.startswith(("PLAY ", "FINISHED ")), "Malformed movie event")
        events.append(line)
    require(replies and len(pending) <= 1, "Incomplete dialogue sequence")
    return events, replies


def original(text):
    require(re.findall(r"(?m)(?<!\S)SC2OP START [^\r\n]+", text) == [LAUNCH], "Wrong original launch")
    rows = records(text)
    require(len(rows) >= 4 and rows[-2:] == ["FINISHED", "EXIT"], "Incomplete PC wave")
    dialog = re.fullmatch(r"DIALOG <LOC \w+>(.+) CampaignSummary", rows[-3])
    require(dialog and re.fullmatch(r"NOTICE \d+(?:\.\d+)? SC2_CA_U01", rows[-4]), "Missing result UI")
    events, replies = trace(rows[:-4])
    validate(events)
    return events, replies, dialog[1]


def validate(events):
    require(events.count(TRIGGER) == 1, "Wrong opening order")
    data = "\n".join(events)
    coords = re.findall(r"^POS (\d+) \S+ \S+ \S+ [01]$", data, re.M)
    require(coords == ["40", "41", "42", "50", "83"], "Incomplete movement samples")
    kills = re.findall(r"^UPDATE \d+ Objective0 progress \((\d+)/25\)$", data, re.M)
    require(list(map(int, kills)) == list(range(26)), "Missing courtyard progress")
    cleared = int(only(r"^UPDATE (\d+) Objective0 complete complete$", data, "courtyard completion")[1])
    # A later casualty can flip the same flag after Survivor was awarded.
    losses = [s for s in events if s.startswith("LOSS ")]
    require(not losses or (len(losses) == 1 and int(losses[0][5:]) > cleared + 20),
            "Initial group lost before the Survivor award")
    available = int(only(r"^RESEARCH_OPEN (\d+)$", data, "research assignment")[1])
    buy = only(r"^BUY (\d+) (\d+(?:\.\d+)?)$", data, "research purchase")
    confirm = only(r"^RESEARCH (\d+) true true$", data, "range and artillery")
    require(int(buy[1]) == available + 40 and int(confirm[1]) == available + 75,
            "Research controls out of order")
    invasion = int(only(r"^INVASION (\d+)$", data, "second attack")[1])
    first = int(only(r"^UPDATE (\d+) Objective4 progress \(1/2\)$", data, "first experimental")[1])
    commands = re.findall(r"^SEND (\d+) (\d+) (\S+ \S+ \S+)$", data, re.M)
    require(len(commands) == 2 and commands[0] == (str(invasion+45), "40", "572.974731 110.023438 477.940582")
            and commands[1][0] == str(first+1) and commands[1][2] == "600.038574 114.427925 478.107971",
            "Incorrect land order")
    groups = []
    for tick, count, _ in commands:
        units = re.findall(rf"^UNIT {tick} (\d+) \w+$", data, re.M)
        require("0" not in units and len(set(units)) == len(units) == int(count) > 0, "Invalid land selection")
        groups.append(set(units))
    require(groups[1] <= groups[0], "Intercept includes new units")
    results = [END.fullmatch(s) for s in events if s.startswith("RESULT ")]
    require(len(results) == 1 and results[0] and int(results[0][1]) > first, "Missing operation result")
    if results[0][2] == "true":
        only(r"^UPDATE \d+ Objective4 complete complete$", data, "second experimental")
    return int(results[0][1])


def compare(pc, player):
    reference, controls, pc_dialog = original(pc)
    player = player.replace("\r", "")
    require("stockmissions wave passed" in player and "Wave briefing UEF SC2_CA_U02 2" in player
            and "new SC2_CA_U01 tick 0 armies 4 difficulty 2 skip 1" in player
            and not re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]", player),
            "Incomplete x64 session")
    replayed = [(int(t), int(n)) for t, n in re.findall(r"^PC movie input (\d+) (\d+)$", player, re.M)]
    actual, acknowledgements = trace(records(player))
    require(controls == replayed == acknowledgements, "Movie inputs differ")
    notice = only(r"^Wave dialog (\d+) (.+)$", player, "native result")
    require(int(notice[1]) == validate(actual), "Unexpected result dialog time")
    left, right = reference + [pc_dialog], actual + [notice[2]]
    first = next((dict(index=i, pc=a, x64=b) for i, (a, b) in enumerate(zip(left, right)) if a != b), None)
    if first is None and len(left) != len(right):
        first = dict(index=min(len(left), len(right)), pc=len(left), x64=len(right))
    return dict(status="different" if first else "match", first=first, movieInputs=len(controls),
                pcEvents=len(reference), x64Events=len(actual), pcDialog=pc_dialog, x64Dialog=notice[2],
                pcResult=next(line for line in reference if line.startswith("RESULT ")),
                x64Result=next(line for line in actual if line.startswith("RESULT ")))


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pc", type=Path)
    parser.add_argument("player", nargs="?", type=Path)
    output = parser.add_mutually_exclusive_group()
    output.add_argument("--controls", type=Path)
    output.add_argument("--report", type=Path)
    args = parser.parse_args(argv)
    if bool(args.player) == bool(args.controls):
        parser.error("use a second log for comparison or --controls to export the movie inputs")
    try:
        raw = args.pc.read_bytes()
        text = raw.decode("utf-8-sig", "replace")
        if args.controls:
            _, inputs, _ = original(text)
            with args.controls.open("x", encoding="ascii") as f:
                for tick, number in inputs:
                    print(tick, number, file=f)
            print(f"Exported {len(inputs)} UI acknowledgements")
            return 0
        other = args.player.read_bytes()
        require(raw != other, "Need two logs")
        result = compare(text, other.decode("utf-8-sig", "replace"))
        result["sha256"] = dict(pc=hashlib.sha256(raw).hexdigest(), player=hashlib.sha256(other).hexdigest())
        report = json.dumps(result, indent=2, sort_keys=True)
        if args.report:
            with args.report.open("x", encoding="utf-8") as f:
                print(report, file=f)
        print(report)
        return int(result["status"] != "match")
    except (OSError, ValueError) as exc:
        print(str(exc), file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
