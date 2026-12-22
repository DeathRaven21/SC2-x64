"""Drive the stock main menu through a played, restarted and restored game."""
import ctypes
from pathlib import Path
import re
import tempfile

from check_stockframe import BUILD, launch


def check(root):
    image = root / "menu.png"
    report = launch(root, "stockplay", ["--test-frontend-files", image], timeout=600)
    report = report.replace("\r", "")
    for expected in (
        "Title movie 1280x720 1600 frames 30.000 fps",
        "main 66 skirmish 480",
        "Menu click b_2_2",
        "Menu wheel, drag and page passed 6 of 26 visible",
        "Menu launch /maps/SC2_MP_105/SC2_MP_105.scmap armies 2 sources 1 teams 2 seed 1234",
        "Menu settings normal random demoralization Off explored",
        "Seat 1 ARMY_1 team 1 color 1 Human",
        "Seat 2 ARMY_2 team 2 color 2 Normal",
        "Opening speed 1 expected 1",
        "Map player sc2_mp_105 uub0702 builds 8 land 24 tabs 5 icons 3 tick 30",
        "AI active 1 land 1 amphibious 1 research 1",
        "Menu restarted tick 20",
        "Menu resumed tick 30 to 120 move",
    ):
        if expected not in report:
            raise SystemExit("Missing menu result " + expected)
    saved = re.search(r"Menu saved (Menu_\d+\.sav) tick 30", report)
    if not saved or list(root.glob("*.sav")) != [root / saved[1]] or list(root.glob("*.sav.writing")):
        raise SystemExit("Menu save was not finalized")
    captures = set()
    for name in ("main", "exit", "create", "last", "map", "players", "ready", "countdown",
                 "match", "cost", "research", "resumed"):
        source = image if name == "match" else Path(f"{image}.{name}.png")
        data = source.read_bytes()
        if (data[:8] != b"\x89PNG\r\n\x1a\n"
                or data[16:24] != bytes.fromhex("00000500000002d0") or data in captures):
            raise SystemExit(f"Bad or repeated menu capture {name}")
        captures.add(data)
        (BUILD / f"stockmenu-{name}.png").write_bytes(data)
    (BUILD / "stockmenu.txt").write_text(report, encoding="utf-8")
    print("Main menu, skirmish choices, restart and save restoration passed")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockmenu-", dir=BUILD) as work:
        check(Path(work))
