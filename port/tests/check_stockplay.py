"""Exercise the x64 skirmish through Windows messages on an unshown window.

Run python -B tests/check_stockplay.py after building. See the README for
the separate interactive mode. This test never sends desktop input.
"""
import argparse
import ctypes
from pathlib import Path
import re
import tempfile

from check_stockframe import BUILD, launch, publish_capture


def check(root, ai, game=False):
    image = root / "player.png"
    mode = "--exercise-ai" if ai else "--exercise"
    report = launch(root, "stockplay", [mode, image], game=game)
    for pattern in (
        r"Maui key modifiers, translation and focus loss passed",
        r"Stock hotkeys for attack, patrol, repair, capture, reclaim, move and zoom passed",
        r"Stock Ctrl-1, Shift-1, 1 and Comma passed",
        r"HUD group 1 focus [\d.]+ [\d.]+ range [\d.]+ expected ",
        r"HUD wide view [\d.]+ restored [\d.]+",
        r"HUD tank camera tracked [\d.]+ focus [\d.]+ [\d.]+ tick \d+",
        r"HUD tracking indicator followed T and cleared",
        r"HUD Escape cancelled order then cleared selection and stayed in game",
        r"Shift order \d+ dragged .* and released",
        r"HUD Alt right click, Shift-Alt append and Shift move at tick 10",
        r"HUD patrol prompts and timed confirmation tick 10 moves 1 patrols 2",
        r"HUD research remap Ctrl-J opened and closed at tick [1-9]\d*",
        r"Queued building [1-9]\d* model draws, [1-9]\d* footprints",
        r"Queued building restored after display reset",
        r"Player shadows [1-9]\d* casters [1-9]\d* draws 2048 texture",
        r"Video shadows 0 size 4 draws 0 water 1 tick 10",
        r"Video shadows 1 size 1024 draws [1-9]\d* water 2 tick 10",
        r"Video shadows 2 size 2048 draws [1-9]\d* water 3 tick 10",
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
        r"HUD fire options Hold Fire, Ground Fire, Return Fire passed",
        r"Commander research UCB_HEALTH id 185 cost 3 balance 3 to 0",
        r"Commander research UCB_REGENERATION id 87 cost 2 balance 2 to 0",
        r"Commander research UCA_HUNKER id 246 cost 2 balance 2 to 0",
        r"HUD K activated Hunker from the ability keymap",
        r"Hunker retained hover and press across disabled input",
        r"HUD Hunker slot 8 active \d+ cooldown \d+ ready \d+",
        r"HUD Ctrl-K countdown 5 tick \d+ then 4 and Cancelled tick \d+",
        r"HUD strategic rings yellow, blue and red from left to right",
        r"HUD F5 alert yellow, F6 move blue, F7 attack red cleared at tick \d+",
        r"HUD tooltips research and commander after 0\.75 seconds",
        r"Player fog enabled at tick 10",
        r"HUD projected ranges red [1-9]\d+ gap -?[0-4] blue [1-9]\d+",
        r"HUD Ctrl-U hidden then restored (?:[4-9]|[1-9]\d+) range layers tick 10",
        r"HUD Ctrl-W layers 2 Ctrl-I combined (?:[4-9]|[1-9]\d+) cleared 0 Ctrl-O restored tick 10",
        r"HUD Alt-L bars 3 to 0 to 3, Ctrl-Y close icons (\d+) to [1-9]\d* to \1",
        r"HUD map camera SC2_MP_001 1\.5 0\.5 1\.777\d+ 2304",
        r"HUD overview 512 512 2304 2304",
        r"HUD clock 00:00:01 mass 1600 energy 4004 units 2/500 minimap 3 ACU 1 engineers 2",
        r"HUD menu, confirmation, pause, minimap drag, builders and orders passed at tick 10",
        r"PC construction tabs basic 8 advanced 2 experimental 0",
        r"Build mode B, 2, 1, E power generator, Escape and Shift-B passed",
        r"Factory add-ons available 4",
        r"Factory add-on cost hidden until pointer re-entry",
        r"Factory add-on uum0111 queue 0 available 0 tick \d+",
        r"PC queue click and L updated before redraw at tick \d+",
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
        r"Building preview restored after display reset",
        r"Placement at 662 351 status 1 tiles 36 draws 2",
        r"Construction effects [1-9]\d* particles [1-9]\d* beams [1-9]\d* draws",
        r"Window build completed at 662 351 tick 180",
        r"Window move to [\d.]+ [\d.]+ tick 300 frames [1-9]\d+",
        r"Factory ready tick \d+ at 688.00 330.00 unit \d+",
        r"Tank ready tick \d+ at [\d.]+ [\d.]+ unit \d+",
        r"UEF factory rally shown and released on tank selection at tick \d+",
        r"Tank moved to [\d.]+ [\d.]+ distance [\d.]+ tick \d+",
        r"Programs [1-9]\d* additional permutations 0",
        r"Timed window loop 32 frames [1-9]\d* ticks",
        r"finished \d+ callback_errors 0 fatal 0",
    ):
        if not re.search(pattern, report):
            raise SystemExit("Missing window check " + pattern)
    images = sorted((root / "screenshots").glob("SCFrame_*.bmp"))
    if (len(images) != 2 or sorted(p.name[-10:] for p in images) != ["_00000.bmp", "_00001.bmp"] or
            report.count("HUD Ctrl-F screenshot ") != 2 or report.count("pixels 921600 differences 0") != 2):
        raise SystemExit("Expected two single-frame screenshots matching the displayed RGB pixels")
    ticks = [int(re.search(tag + r".*?tick (\d+)", report)[1])
             for tag in ("Factory ready", "Tank ready", "Tank moved")]
    if not 300 < ticks[0] < ticks[1] < ticks[2]:
        raise SystemExit(f"Unexpected production timing {ticks}")
    for name in ("factory", "commander", "menu", "confirm", "queue", "modules",
                 "selection", "mixed", "research", "research-menu", "research-tip", "researched",
                 "hunker", "hunkered", "cooldown", "countdown", "cancelled",
                 "weapon-range", "intel-range", "interface-off", "interface-on", "ranges-off",
                 "close-icons", "ping-move", "pings", "ping-rings", "hud-tip", "route", "order",
                 "patrol-right", "patrol-left", "patrol", "tracked"):
        source = image if name == "factory" else Path(f"{image}.{name}.png")
        with source.open("rb") as stream:
            header = stream.read(24)
        if (header[:8] != b"\x89PNG\r\n\x1a\n" or header[12:16] != b"IHDR"
                or int.from_bytes(header[16:20], "big") != 1280
                or int.from_bytes(header[20:24], "big") != 720):
            raise SystemExit(f"Invalid {name} window image")
        output = BUILD / f"stockplay-{name}{'-ai' if ai else ''}.png"
        publish_capture(source, output)
        print(f"Window back buffer saved to {output}")


def gantry(root, game=False):
    image = root / "gantry"
    report = launch(root, "stockplay", ["--test-gantry", image], game=game)
    markers = [
        r"Gantry locked key F mass .* tick (\d+)",
        r"Gantry unlocked at tick (\d+) after 13 research",
        r"Gantry accepted tick (\d+) mass 600\.00\d energy 2350\.00\d",
        r"Gantry deployed [1-9]\d* at tick (\d+)",
        r"Gantry cancel tick (\d+) mass .* energy ",
    ]
    ticks = []
    for pattern in markers:
        matches = re.findall(pattern, report)
        if len(matches) != 1:
            raise SystemExit("Missing or duplicate gantry observation " + pattern)
        ticks.append(int(matches[0]))
    if ticks != sorted(set(ticks)) or f"finished {ticks[-1]} callback_errors 0 fatal 0" not in report:
        raise SystemExit(f"Incomplete gantry run at {ticks}")
    images = set()
    for stage in ("locked", "unlocked", "deployed", "queue"):
        source = Path(f"{image}.{stage}.png")
        data = source.read_bytes()
        if data in images or not data.startswith(b"\x89PNG\r\n\x1a\n"):
            raise SystemExit(f"Invalid or repeated gantry capture at {stage}")
        images.add(data)
        publish_capture(source, BUILD / f"stockplay-gantry-{stage}.png")
    print("Gantry unlock, deployment, second charge and full refund passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--ai", action="store_true", help="start the normal AI opponent")
    mode.add_argument("--gantry", action="store_true", help="exercise the Fatboy II research gate and queue")
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    args = parser.parse_args()
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockplay-", dir=BUILD) as folder:
        if args.gantry:
            gantry(Path(folder), args.game)
        else:
            check(Path(folder), args.ai, args.game)
