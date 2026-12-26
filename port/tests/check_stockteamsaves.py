"""Verify three in-game saves from an eight-army match in a hidden player."""
import argparse
import ctypes
from pathlib import Path
import re
import shutil
import tempfile

from check_stockframe import BUILD, launch


STAGES = ((2250, 1), (4180, 0), (5900, 0))
BEATS = 160
TIMELINE = [tick for start, _ in STAGES for tick in range(start, start + BEATS + 1)]


def states(log):
    """Require one complete ordered transcript, including each restored tick."""
    values = []
    for line in log.splitlines():
        if not line.startswith("Team state "):
            continue
        match = re.fullmatch(r"Team state (\d+) ([0-9a-fA-F]{32}) ([0-9a-fA-F]{32})", line)
        if not match:
            raise SystemExit("Malformed team frame")
        tick, core, drones = match.groups()
        values.append((int(tick), core, drones))
    if [tick for tick, _, _ in values] != TIMELINE:
        raise SystemExit("Missing or out-of-order team frame")
    return values


def compare(warm, first, second, *, strict_motion=False):
    """Separate fresh-process repeatability from full warm-load identity."""
    restores = {tick for tick, _ in STAGES}
    different = []
    if not len(warm) == len(first) == len(second) == len(TIMELINE):
        raise SystemExit("Incomplete team transcript")
    for original, cold, repeated in zip(warm, first, second):
        tick, other, drones = original
        if cold != repeated:
            raise SystemExit(f"Fresh processes disagree at tick {tick} ({cold} vs {repeated})")
        if cold[:2] != (tick, other) or (tick in restores and cold[2] != drones):
            raise SystemExit(f"Warm and fresh player disagree at tick {tick} ({original} vs {cold})")
        if cold[2] != drones:
            different.append(tick)
    print(f"Team saves before and after commander defeat matched {len(first)} frames in two fresh players")
    if different:
        message = (f"Warm vs fresh drone motion differs on {len(different)} frames "
                   f"starting at {different[0]} and ending at {different[-1]}")
        if strict_motion:
            raise SystemExit(message)
        print(message)
    else:
        print(f"Warm and fresh players matched all {len(first)} frames including drone motion")
    return different


def check(root, game=False, *, strict_motion=False):
    image = root / "stockplay-team-load.png"
    report = launch(root, "stockplay", ["--check-team-load", image], timeout=1900, game=game)
    saves = {}
    captures = []
    for tick, commander in STAGES:
        match = re.search(rf"Team save {tick} at (Team_\d+_{tick}\.sav)", report)
        if not match:
            raise SystemExit(f"Missing save at tick {tick}")
        slot = root / match[1]
        if not slot.is_file() or slot.stat().st_size < 100000:
            raise SystemExit(f"Incomplete save at tick {tick}")
        saves[slot] = tick
        if f"Team resumed {tick} to {tick+BEATS} commander {commander}" not in report:
            raise SystemExit(f"Missing resumed player at tick {tick}")
        frame = Path(f"{image}.team{tick}.png").read_bytes()
        if not frame.startswith(b"\x89PNG\r\n\x1a\n") or frame in captures:
            raise SystemExit(f"Missing or repeated capture at tick {tick}")
        captures.append(frame)
    if set(root.glob("*.sav")) != set(saves) or list(root.glob("*.sav.writing")):
        raise SystemExit("Unexpected team save slots")
    if "finished 5900 callback_errors 0 fatal 0" not in report:
        raise SystemExit("Unexpected simulation callback errors")

    def reopen():
        # Only the three files cross the process boundary.
        with tempfile.TemporaryDirectory(prefix="team-cold-", dir=BUILD) as folder:
            fresh = Path(folder)
            for slot, tick in saves.items():
                shutil.copyfile(slot, fresh / f"Team_copy_{tick}.sav")
            new = launch(fresh, "stockplay", ["--check-team-reopen", fresh / "again.png"],
                         timeout=900, game=game)
            if re.search(r"^callback |callback_errors [1-9]|fatal [1-9]|^Team save ", new, re.M):
                raise SystemExit("Unexpected events in reopened team match")
            for slot, tick in saves.items():
                if slot.read_bytes() != (fresh / f"Team_copy_{tick}.sav").read_bytes():
                    raise SystemExit(f"Opening a team game changed the slot at tick {tick}")
            return states(new)

    warm = states(report)
    first = reopen()
    second = reopen()
    return compare(warm, first, second, strict_motion=strict_motion)


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    parser.add_argument("--strict-motion", action="store_true",
                        help="fail on any warm vs fresh difference, including drone movement after loading")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="stockteamload-", dir=BUILD) as folder:
        check(Path(folder), game=args.game, strict_motion=args.strict_motion)
