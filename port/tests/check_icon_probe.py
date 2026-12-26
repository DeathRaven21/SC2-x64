"""Check stock PC renderer flags and range preferences against x64 --exercise-ai.

Use icons_ui.lua on the PC. Supply the PC and x64 player logs, in that order.
This test covers toggles and retained filter settings, not image similarity.
"""
import re
import sys

from check_opening_probe import require
from check_outcome_probe import difference
from check_trial import player_world, probe_report, probe_rows


KEYS = ("Alt-L", "Alt-L", "Ctrl-Y", "Ctrl-Y", "Ctrl-W", "Ctrl-I",
        "Ctrl-U", "Ctrl-U", "Ctrl-W", "Ctrl-I", "Ctrl-O", "Ctrl-O")
FLAGS = ("ui_renderunitbars", "ui_alwaysrenderstrategicicons", "ren_ui")


def pc_states(text):
    rows = list(probe_rows(text, "SC2ICON"))
    require(rows[-1:] == [["END", "12"]] and all(r[0] in ("RANGES", "KEY", "RENDER")
            for r in rows[:-1]), "Incomplete PC indicator trace")
    ui = [r for r in rows if r[0] != "RENDER"]
    renderer = iter(r for r in rows if r[0] == "RENDER")
    require(len(ui) == 26, "Missing control events")
    states = {}
    for i in range(13):
        if i:
            key = ui[2*i-1]
            require(len(key) >= 4 and key[:3] == ["KEY", str(i), KEYS[i-1]],
                    f"Incorrect binding at step {i}")
        options = ui[2*i]
        require(len(options) == 5 and options[:2] == ["RANGES", str(i)] and
                set(options[2:]) <= {"0", "1"}, f"Missing range filters at step {i}")
        if i in (1, 2, 3, 4, 7, 8):
            toggled = next(renderer, [])
            target = FLAGS[0 if i <= 2 else 1 if i <= 4 else 2]
            require(len(toggled) == 7 and toggled[:3] == ["RENDER", str(i), "toggled"]
                    and toggled[3].lower() == target and toggled[4:6] == ["is", "now"],
                    f"Missing switch at step {i}")
        flags = []
        for name in FLAGS:
            row = next(renderer, [])
            require(len(row) == 6 and row[:3] == ["RENDER", str(i), "bool"]
                    and row[3].lower() == name and row[4] == "is" and row[5] in ("on", "off"),
                    f"Missing {name} at step {i}")
            if i in (1, 2, 3, 4, 7, 8) and name == target:
                require(row[5] == toggled[6], "Renderer state did not follow its console output")
            flags.append(int(row[5] == "on"))
        states[i] = flags + list(map(int, options[2:]))
    require(next(renderer, None) is None, "Unexpected renderer output")
    return states


def player_states(text):
    player_world(text)
    bars = re.findall(r"^HUD Alt-L bars (\d+) to 0 to (\d+), Ctrl-Y close icons (\d+) to (\d+) to (\d+)\s*$",
                      text, re.M)
    ranges = re.findall(r"^HUD Ctrl-W layers (\d+) Ctrl-I combined (\d+) cleared 0 Ctrl-O restored tick (\d+)\s*$",
                        text, re.M)
    hidden = re.findall(r"^HUD Ctrl-U hidden then restored (\d+) range layers tick (\d+)\s*$", text, re.M)
    require(len(bars) == len(ranges) == len(hidden) == 1, "Incomplete x64 indicator exercise")
    start, end, icons, close, restored = map(int, bars[0])
    weapon, both, tick = map(int, ranges[0])
    require(start == end > 0 and icons == restored < close and 0 < weapon < both
            and tuple(map(int, hidden[0])) == (both, tick), "Failed indicator restoration")
    trace = re.findall(r"^HUD indicators (\d+) ([01] [01] [01] [01] [01] [01])\s*$", text, re.M)
    require([s for s, _ in trace] == list(map(str, range(13))), "Missing live indicator states")
    return {int(i): list(map(int, flags.split())) for i, flags in trace}


def compare(pc, player):
    checks = difference(pc_states(pc), player_states(player))
    return dict(status="different" if checks["different"] else "match", states=checks, keys=KEYS)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "player")))
