"""Exercise the x64 skirmish through Windows messages on an unshown window.

Run python -B tests/check_stockplay.py after building. See the README for
the separate interactive mode. This test never sends desktop input.
"""
import argparse
import ctypes
from pathlib import Path
import re
import tempfile

from check_stockframe import BUILD, launch


def check(root, ai):
    image = root / "player.png"
    mode = "--exercise-ai" if ai else "--exercise"
    report = launch(root, "stockplay", [mode, image])
    for pattern in (
        r"Maui key modifiers, translation and focus loss passed",
        r"Stock hotkeys for attack, patrol, repair, capture, reclaim, move and zoom passed",
        r"Stock Ctrl-1, Shift-1, 1 and Comma passed",
        r"Shift order \d+ dragged .* and released",
        r"Queued building [1-9]\d* model draws, [1-9]\d* footprints",
        r"Player shadows [1-9]\d* casters [1-9]\d* draws 2048 texture",
        r"Box selection 3 units 2 groups, selected 2 engineers then excluded them",
        r"Order blocked by selectbar_bg at \d+ \d+",
        r"Research tree 24 land nodes 22 links 6 points",
        r"Tab AIR 23 nodes",
        r"Tab NAVAL 16 nodes",
        r"Tab STRUCTURES 25 nodes",
        r"Tab COMMANDER 25 nodes",
        r"Tab LAND 24 nodes",
        r"Research balance 6 to 3, HUD caught up after [1-9]\d* ticks",
        r"HUD research confirmed regeneration and radar at tick \d+",
        r"HUD extra orders Reclaim, Capture, Repair passed",
        r"HUD K activated Hunker from the ability keymap",
        r"HUD Hunker slot 8 active \d+ cooldown \d+ ready \d+",
        r"Player fog enabled at tick 10",
        r"HUD clock 00:00:01 mass 1600 energy 4004 units 2/500 minimap 3 ACU 1 engineers 2",
        r"HUD menu, confirmation, pause, minimap drag, builders and orders passed at tick 10",
        r"PC construction tabs basic 8 advanced 2 experimental 0",
        r"Build mode B, 2, 1, E power generator, Escape and Shift-B passed",
        r"Factory add-ons available 4",
        r"Factory add-on uum0111 queue 0 available 0 tick \d+",
        r"Queue paused 1 repeat 1",
        r"Engineer queue requested 5 increased 6 reduced 1 engineers 2 to 3 tick \d+" if ai
        else r"Engineer queue requested 1 increased 2 reduced 1 engineers 2 to 3 tick \d+",
        r"HUD fire mode \d requested (\d) received \1",
        r"HUD LeftBracket cycled the commander and tank independently",
        r"HUD mixed commander and tank switched to Hold Ground",
        r"HUD tank moved [\d.]+ and stopped, factory \d+ selected tick \d+",
        r"Terrain decals 72 groups 1 draws 1 indices 834",
        r"Window hidden, selection, pause, wheel, pan and home passed",
        r"Strategic icons 3 resources [1-9]\d* at distance 330",
        r"Placement at 662 351 status 0 tiles 36 draws 2",
        r"Placement at 662 351 status 1 tiles 36 draws 2",
        r"Construction effects [1-9]\d* particles [1-9]\d* beams [1-9]\d* draws",
        r"Window build completed at 662 351 tick 180",
        r"Window move to [\d.]+ [\d.]+ tick 300 frames [1-9]\d+",
        r"Factory ready tick \d+ at 688.00 330.00 unit \d+",
        r"Tank ready tick \d+ at [\d.]+ [\d.]+ unit \d+",
        r"Tank moved to [\d.]+ [\d.]+ distance [\d.]+ tick \d+",
        r"Programs [1-9]\d* additional permutations 0",
        r"Timed window loop 32 frames [1-9]\d* ticks",
        r"finished \d+ callback_errors 0 fatal 0",
    ):
        if not re.search(pattern, report):
            raise SystemExit("Missing window check " + pattern)
    ticks = [int(re.search(tag + r".*?tick (\d+)", report)[1])
             for tag in ("Factory ready", "Tank ready", "Tank moved")]
    if not 300 < ticks[0] < ticks[1] < ticks[2]:
        raise SystemExit(f"Unexpected production timing {ticks}")
    for name in ("factory", "commander", "menu", "confirm", "queue", "modules",
                 "selection", "mixed", "research", "research-tip", "researched",
                 "hunker", "hunkered", "cooldown", "route", "order"):
        source = image if name == "factory" else Path(f"{image}.{name}.png")
        with source.open("rb") as stream:
            header = stream.read(24)
        if (header[:8] != b"\x89PNG\r\n\x1a\n" or header[12:16] != b"IHDR"
                or int.from_bytes(header[16:20], "big") != 1280
                or int.from_bytes(header[20:24], "big") != 720):
            raise SystemExit(f"Invalid {name} window image")
        output = BUILD / f"stockplay-{name}{'-ai' if ai else ''}.png"
        source.replace(output)
        print(f"Window back buffer saved to {output}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ai", action="store_true", help="start the normal AI opponent")
    args = parser.parse_args()
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockplay-", dir=BUILD) as folder:
        check(Path(folder), args.ai)
