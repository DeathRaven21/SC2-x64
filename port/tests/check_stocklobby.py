"""Select and launch three local skirmishes with hidden Windows messages."""
import argparse
import ctypes
from pathlib import Path
import re
import tempfile

from check_stockmaps import BUILD, bundle, run_player, stage


def scenario(root, name, options, players, icons, *, game=False):
    image = root / f"{name}.png"
    rc, report = run_player(root, [f"--test-{name}", image], game=game)
    report = report.replace("\r", "")
    result = BUILD / f"stocklobby-{name}"
    result.with_suffix(".txt").write_text(report, encoding="utf-8")
    ticks = 600 if players > 1 else 30
    for line in report.splitlines():
        if line.startswith(("Lobby ", "Seat ", "Computer ", "Map player ", "finished ")):
            print(line, flush=True)
    if rc or "callback " in report or f"finished {ticks} callback_errors 0 fatal 0" not in report:
        raise SystemExit(f"Session {name} failed ({rc})\n{report[-1500:]}")
    if f"Lobby {options}\n" not in report or f"icons {icons} tick 30" not in report:
        raise SystemExit(f"Unexpected configuration in {name}")
    if len(re.findall(r"^Programs [1-9]\d* additional permutations 0$", report, re.M)) != 2:
        raise SystemExit("Unexpected frontend or scene shader permutations")
    seats = re.findall(r"^Seat (\d+) ARMY_(\d+) team (\d+) color (\d+) (\w+)$", report, re.M)
    if len(seats) != players or len({row[1] for row in seats}) != players:
        raise SystemExit(f"Missing or overlapping starting armies {seats}")
    if len({row[3] for row in seats}) != players or seats[0][4] != "Human":
        raise SystemExit(f"Player colors or owner {seats}")
    if name == "lobby" and seats != [
        ("1", "4", "1", "1", "Human"), ("2", "6", "2", "8", "Hard"), ("3", "3", "2", "3", "Easy")
    ]:
        raise SystemExit(f"Open Palms teams {seats}")
    if name == "team" and (
        [row[2] for row in seats] != ["1"] * 4 + ["2"] * 4 or seats[7][4] != "Cheat"
    ):
        raise SystemExit(f"4v4 teams {seats}")
    for i in range(2, players + 1):
        if not re.search(rf"^Computer {i} orders 1 completed [1-9]\d* tick 600$", report, re.M):
            raise SystemExit(f"Missing AI orders or production on seat {i}")
    captures = ["", ".lobby", ".ready", ".cost", ".research"]
    if players > 1:
        captures.append(".team")
    if name == "lobby":
        captures.extend([".ai", ".factions", ".options"])
    seen = set()
    for suffix in captures:
        data = (Path(f"{image}{suffix}.png") if suffix else image).read_bytes()
        if data[:8] != b"\x89PNG\r\n\x1a\n" or data[16:24] != bytes.fromhex("00000500000002d0"):
            raise SystemExit(f"Missing or invalid capture {name}{suffix}")
        if data in seen:
            raise SystemExit(f"Duplicate capture {name}{suffix}")
        seen.add(data)
        Path(f"{result}{suffix}.png").write_bytes(data)


def check(root, *, game=False):
    if not game:
        stage(root)
        bundle(root, False)
    scenario(root, "solo", "sc2_mp_001 armies 1 victory sandbox spawn fixed rush Off "
             "fog explored speed normal", 1, 3, game=game)
    scenario(root, "lobby", "sc2_mp_002 armies 3 victory domination spawn fixed rush 5 "
             "fog explored speed adjustable", 3, 3, game=game)
    scenario(root, "team", "sc2_mp_001 armies 8 victory demoralization spawn random rush Off "
             "fog none speed fast", 8, 24, game=game)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    args = parser.parse_args()
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stocklobby-", dir=BUILD) as work:
        check(Path(work), game=args.game)
