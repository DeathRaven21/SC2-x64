"""Compare a PC title-to-world handoff with the first x64 menu launch.

Use the private title hooks on the original. Capture the player with
check_stockmenu.py --game or --test-frontend-files. Only the first local
match counts. PC uses the Lua session entry after the title initializes.
"""
import re
import sys

from check_opening_probe import require
from check_outcome_probe import difference
from check_trial import EXPECTED, probe_report, probe_rows


MAP = "/maps/sc2_mp_105/sc2_mp_105.scmap"
SETUP = [["SEED", "1234"], EXPECTED[1], [*EXPECTED[2][:4], "2", *EXPECTED[2][5:]]]


def pc_launch(text):
    rows = list(probe_rows(text, "SC2TITLE", SETUP, MAP))
    require(rows[:2] == [["FRONT", "true", "false"], ["READY", "1"]],
            "Expected the PC title with one root frame and no active session")
    if rows[2:3] == [["GAME", "false"]]:
        del rows[2]
    require(len(rows) == 7 and rows[2] == ["GAME", "true"] and rows[-1] == ["EXIT"],
            "Incomplete transition into the PC session")
    world, one, two = rows[3:6]
    require(len(world) == 5 and world[0] == "WORLD" and world[1].lower() == MAP
            and world[2:4] == ["2", "1"] and 3 <= float(world[4]) < 4,
            "Missing playable world or invalid observation time")
    require(one == ["ARMY", "1", "ARMY_1", "true", "1", "false"]
            and two == ["ARMY", "2", "ARMY_2", "false", "2", "false"],
            "Expected two active PC armies")
    return dict(map=world[1].lower(), armies=int(world[2]),
                sources=sum(row[6] == "true" for row in SETUP[1:]),
                teams=len({row[4] for row in SETUP[1:]}),
                seed=int(SETUP[0][1]), seats=[
                    [row[2], int(row[4]), int(row[5]), row[7] or "Human"] for row in SETUP[1:]])


def player_launch(text):
    text = text.replace("\r", "")
    first = re.search(r"(?m)^Menu launch (\S+) armies (\d+) sources (\d+) teams (\d+) seed (\d+)$", text)
    require(first and text.find("Menu launch ") == first.start(), "Missing initial player launch")
    before = text[:first.start()]
    require(re.search(r"(?m)^Title movie \d+x\d+ .* frames ", before), "Missing title")
    clicks = re.findall(r"(?m)^Menu click (\w+) \(\d+,\d+\) hit \1$", before)
    require("btn_launch" in clicks and clicks.count("btn_launch") == 1
            and "rb_creategame" in clicks and "rb_skirmish" in clicks
            and clicks.index("rb_skirmish") < clicks.index("rb_creategame") < clicks.index("btn_launch"),
            "Missing skirmish setup or launch input")
    after = text[first.end():].partition("Menu launch ")[0]
    playable = re.search(r"(?m)^Map player (\w+) .+ tick (\d+)$", after)
    require(playable and playable[1].lower() == "sc2_mp_105" and int(playable[2]) == 30,
            "Missing initial playable world at tick 30")
    pre = after[:playable.start()]
    require("Loading complete " in pre, "Missing completed loading screen")
    seats = re.findall(r"(?m)^Seat (\d+) (\w+) team (\d+) color (\d+) ([^\n]+)$", pre)
    require([s[0] for s in seats] == ["1", "2"], "Missing or duplicate seats")
    return dict(map=first[1].lower(), armies=int(first[2]), sources=int(first[3]),
                teams=int(first[4]), seed=int(first[5]),
                seats=[[army, int(team), int(color), owner] for _, army, team, color, owner in seats])


def compare(pc, player):
    left, right = pc_launch(pc), player_launch(player)
    checks = difference(left, right)
    return dict(status="different" if checks["different"] else "match",
                checks=checks, pc=left, player=right)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "player")))
