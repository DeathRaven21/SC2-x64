"""Verify the rendered local skirmish result flow with two controlled outcomes."""
import argparse
import ctypes
import re
import tempfile
from pathlib import Path

from check_stockframe import BUILD, launch
from check_stockmenu import capture
from check_results_probe import player_result


def check(work, outcome, game=False):
    path = work / "outcome.png"
    report = launch(work, "stockplay", [f"--test-skirmish-{outcome}", path], timeout=2100, game=game)
    report = report.replace("\r", "")
    if outcome == "clock":
        if report.splitlines().count("Local clock pause tick 16 resumed 17 lead 6") != 1:
            raise RuntimeError("Missing delayed pause and resume")
        pictures = ("paused", "resumed")
    else:
        won = outcome == "victory"
        observed = player_result(report, won, complete=False)
        timing = tuple(observed[key] for key in ("armed", "dead", "notice", "end"))
        expected = ([], 10, 11, 162) if won else ([27, 41, 55], 105, 105, 256)
        if timing != expected:
            raise RuntimeError(f"Unexpected {outcome} timing {timing}, expected {expected}")
        pictures = ("notice", "summary", "statistics")
    if any(work.glob("*.SC2Replay*")) or any(work.glob("*.sav")):
        raise RuntimeError("Controlled session must not publish a replay or save")
    if re.search(r"(?m)^callback |^Player audio .* (missing [1-9]|errors [1-9])", report):
        raise RuntimeError("Unexpected callback or mixer error")
    frames = set()
    for name in pictures:
        capture(Path(f"{path}.{name}.png"), f"skirmish-{outcome}-{name}", frames)
    if outcome == "clock":
        print("Skirmish command lead, pause and resume passed")
    else:
        print(f"Skirmish {outcome} cue, notices, final beat and results tabs passed")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--outcome", choices=("victory", "defeat", "clock"))
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    args = parser.parse_args()
    for item in ([args.outcome] if args.outcome else ["victory", "defeat", "clock"]):
        with tempfile.TemporaryDirectory(prefix="skirmish-end-", dir=BUILD) as folder:
            check(Path(folder), item, game=args.game)
