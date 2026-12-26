"""Compare Prime Target's normal-difficulty defeat with the original PC.

The PC trace ends at the result dialog. The player must also demonstrate
a locked next operation and a playable retry. Those checks are x64 only.
"""
import re
import sys

from check_opening_probe import require, uint
from check_outcome_probe import difference
from check_trial import probe_report


LEVEL = "SC2_CA_U01"
MAP = f"/maps/{LEVEL}/{LEVEL}.scmap"
PC_START = f"SC2OP START {MAP} 73531 4 2 true uef true"
LAUNCH = f"Campaign launch {MAP} armies 4 sources 1 teams 4 difficulty 2 skip 1"
RETRY = "Campaign loss kept the next operation locked and requested a retry"


def events(rows):
    require(len(rows) == 3, "Expected kill, operation end and result")
    kill = re.fullmatch(r"KILL (\d+) (\d+)", rows[0])
    end = re.fullmatch(r"ENDED (\d+) (false|true)", rows[1])
    flags = r" (false|true)" * 3
    result = re.fullmatch(r"RESULT (\d+) SC2_CA_U01 UEF 2" + flags, rows[2])
    require(kill and end and result and uint(kill[1]) == 80 and uint(kill[2]) == 0,
            "Incorrect commander, trigger, result or event order")
    require(uint(kill[1]) <= uint(end[1]) <= uint(result[1]), "End tick outside defeat sequence")
    return dict(ended=uint(end[1]), victorious=end[2] == "true", result=uint(result[1]),
                success=result[2] == "true", primary=result[3] == "true", secondary=result[4] == "true")


def original(text):
    rows = [v.strip() for v in re.findall(r"(?m)(?<!\S)(SC2(?:OP|LOSS) [^\r\n]+)", text)]
    launch = [r for r in rows if r.startswith(("SC2OP START ", "SC2OP READY ",
                                               "SC2OP CONTINUE_BEAT ", "SC2OP INACTIVE "))]
    require(launch == [PC_START, "SC2OP READY 1", "SC2OP CONTINUE_BEAT 2", "SC2OP INACTIVE 32 false"],
            "Unexpected PC operation or handoff")
    loss = [r[8:] for r in rows if r.startswith("SC2LOSS ")]
    require(len(loss) == 7 and rows.index(launch[-1]) < rows.index("SC2LOSS " + loss[0])
            and loss[-2:] == ["FINISHED", "EXIT"], "Incomplete PC session")
    data = events(loss[:3])
    require(not any(data[k] for k in ("victorious", "success", "primary", "secondary")),
            "PC run did not lose the operation")
    require(re.fullmatch(r"NOTICE \d+(?:\.\d+)? SC2_CA_U01", loss[3]), "Missing PC UI delivery")
    dialog = re.fullmatch(r"DIALOG <LOC CAMPMGR_0001>(.+) CampaignSummary", loss[4])
    require(dialog, "Missing PC operation failure dialog")
    return dict(data, notice=dialog[1])


def native(text):
    rows = text.splitlines()
    require(not re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]|Sim stack tick ", text),
            "Script error during retry")
    marks = ("Campaign launch ", "Campaign defeat ", "Campaign ready ", "SC2LOSS ",
             "Campaign input tick ", "Campaign loss ", "Result action ")
    steps = [r for r in rows if r.startswith(marks)]
    start = [LAUNCH, "Campaign defeat seed 73531", "Campaign ready tick 1",
             "Campaign input tick 40 loaded 1 active 1 locked 0 movie 0 paused 0 stopped 0 dialog 0"]
    require(steps[:4] == start and steps[11:] == start + ["Campaign defeat retry SC2_CA_U01 tick 40"],
            "Missing or unexpected launch, input or retry")
    data = events([r[8:] for r in steps[4:7] if r.startswith("SC2LOSS ")])
    notice = re.fullmatch(r"Campaign loss result tick (\d+) notice (.+)", steps[7])
    require(notice and uint(notice[1]) == data["result"], "Wrong dialog tick")
    require(steps[8:11] == ["Result action b_1_1 hit b_1_1",
                             "Result action btn_replayop hit btn_replayop", RETRY],
            "Missing summary action or progression check")
    return dict(data, notice=notice[2])


def compare(pc, player):
    left, right = original(pc), native(player)
    checks = difference(left, right)
    return dict(status="different" if checks["different"] else "match", level=LEVEL, trigger=80,
                checks=checks, pc=left, x64=right, nativeOnly=["locked next operation", "retry"])


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "player")))
