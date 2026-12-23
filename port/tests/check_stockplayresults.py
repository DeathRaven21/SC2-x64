"""Verify the rendered local skirmish result flow with two controlled outcomes."""
import argparse
import ctypes
import re
import tempfile
from pathlib import Path

from check_stockframe import BUILD, launch
from check_stockmenu import capture


def check(work, outcome, game=False):
    path = work / "outcome.png"
    report = launch(work, "stockplay", [f"--test-skirmish-{outcome}", path], timeout=2100, game=game)
    report = report.replace("\r", "")
    cue = "Win" if outcome == "victory" else "Lose"
    match = re.search(r"Skirmish notices (\d+) end (\d+) cue SC2/MUSIC/MP/(\w+)", report)
    if not match or match[3] != cue or int(match[2]) - int(match[1]) < 150:
        raise RuntimeError(f"Missing {outcome} cue or wrong delay")
    if outcome == "defeat":
        cancelled = re.search(r"HUD Ctrl-K countdown 5 tick (\d+) then 4 and Cancelled tick (\d+)", report)
        completed = re.search(r"Commander Ctrl-K start (\d+) armed (\d+) destroyed (\d+) elapsed (\d+)", report)
        if not cancelled or not completed:
            raise RuntimeError("Missing keyboard self-destruct or cancellation")
        start, armed, dead, elapsed = map(int, completed.groups())
        if not (int(cancelled[1]) < int(cancelled[2]) == start < armed < dead <= int(match[1])
                and dead - start == elapsed and 50 <= elapsed <= 55):
            raise RuntimeError("Unexpected self-destruct timing")
    labels = re.findall(r"(?m)^Result label (.+)$", report)
    expected = "Victory!" if outcome == "victory" else "You have been defeated!"
    if len(labels) != 2 or expected not in labels:
        raise RuntimeError(f"Unexpected {outcome} messages {labels}")
    if any(work.glob("*.SC2Replay*")) or any(work.glob("*.sav")):
        raise RuntimeError("Controlled session must not publish a replay or save")
    if re.search(r"(?m)^callback |^Player audio .* (missing [1-9]|errors [1-9])", report):
        raise RuntimeError("Unexpected callback or mixer error")
    frames = set()
    for name in ("notice", "summary", "statistics"):
        capture(Path(f"{path}.{name}.png"), f"skirmish-{outcome}-{name}", frames)
    print(f"Skirmish {outcome} cue, notices, final beat and results tabs passed")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--outcome", choices=("victory", "defeat"))
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    args = parser.parse_args()
    for item in ([args.outcome] if args.outcome else ["victory", "defeat"]):
        with tempfile.TemporaryDirectory(prefix="skirmish-end-", dir=BUILD) as folder:
            check(Path(folder), item, game=args.game)
