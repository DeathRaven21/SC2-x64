"""Round trip through the x64 player's real pause, file and restart menus."""
from pathlib import Path
import argparse
import ctypes
import re
import tempfile

from check_stockframe import BUILD, launch


def check(root, game=False):
    keep = root / "Reserved.sav"
    keep.write_bytes(b"unrelated")
    image = BUILD / "stockplay-files.png"
    report = launch(root, "stockplay", ["--check-load", image], game=game)
    saved = re.search(r"Saved (Resume_\d+\.sav) tick 45", report)
    if not saved or not (root / saved[1]).is_file() or (root / saved[1]).stat().st_size < 100000:
        raise SystemExit("Missing player save")
    expected = {keep, root / saved[1], root / "MissingLaunch.sav", root / "MissingMap.sav"}
    if keep.read_bytes() != b"unrelated" or set(root.glob("*.sav")) != expected:
        raise SystemExit("Unexpected save slots")
    if list(root.glob("*.sav.writing")):
        raise SystemExit("Incomplete save publication")
    for event in ("Save name released Ctrl and Shift while holding the mouse",
                  "Re-entered filename after empty Save warning",
                  "Open Palms saving tick 45 queued 2", "Overwrite accepted and returned to skirmish",
                  "MissingLaunch kept pause menu at tick 65",
                  "MissingMap kept pause menu at tick 65",
                  "Load requested tick 65", "Open Palms restored tick 45 queued 2",
                  "Resumed tick 135 move waypoints", "Resumed tick 225 move", "Restarted sc2_mp_002 tick 30"):
        if event not in report:
            raise SystemExit(f"Missing {event}")
    if len(re.findall(r"finished \d+ callback_errors 0 fatal 0", report)) != 2:
        raise SystemExit("Unexpected script callbacks")
    captures = []
    for suffix in ("save", "saving", "duplicate", "invalid", "absent", "load",
                   "opening_save", "loaded", "restart", "restarted"):
        data = Path(f"{image}.{suffix}.png").read_bytes()
        if not data.startswith(b"\x89PNG\r\n\x1a\n") or data in captures:
            raise SystemExit(f"Missing or repeated frame {suffix}")
        captures.append(data)
    print("Save, queued movement, new orders and restart verified on Open Palms")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="stockfiles-", dir=BUILD) as folder:
        check(Path(folder), game=args.game)
