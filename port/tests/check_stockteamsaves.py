"""Verify three in-game saves from an eight-army match in a hidden player."""
import argparse
import ctypes
from pathlib import Path
import re
import tempfile

from check_stockframe import BUILD, launch


def check(root, game=False):
    image = BUILD / "stockplay-team-load.png"
    report = launch(root, "stockplay", ["--check-team-load", image], timeout=1900, game=game)
    saves = set()
    captures = []
    for tick, commander in [(2250, 1), (4180, 0), (5900, 0)]:
        match = re.search(rf"Team save {tick} at (Team_\d+_{tick}\.sav)", report)
        if not match:
            raise SystemExit(f"Missing save at tick {tick}")
        slot = root / match[1]
        if not slot.is_file() or slot.stat().st_size < 100000:
            raise SystemExit(f"Incomplete save at tick {tick}")
        saves.add(slot)
        if f"Team resumed {tick} to {tick+160} commander {commander}" not in report:
            raise SystemExit(f"Missing resumed player at tick {tick}")
        frame = Path(f"{image}.team{tick}.png").read_bytes()
        if not frame.startswith(b"\x89PNG\r\n\x1a\n") or frame in captures:
            raise SystemExit(f"Missing or repeated capture at tick {tick}")
        captures.append(frame)
    if set(root.glob("*.sav")) != saves or list(root.glob("*.sav.writing")):
        raise SystemExit("Unexpected team save slots")
    if "finished 5900 callback_errors 0 fatal 0" not in report:
        raise SystemExit("Unexpected simulation callback errors")
    print("Team games loaded before and after local commander defeat")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="stockteamload-", dir=BUILD) as folder:
        check(Path(folder), game=args.game)
