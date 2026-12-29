"""Exercise faction selection, loading movies, play, restart and restore from the PC menu."""
import argparse
import ctypes
from pathlib import Path
import re
import struct
import tempfile

from check_stockframe import BUILD, launch


def loading(report, movie, count):
    expected = f"/movies/{movie}_load.sfd 1280x720 1600 frames 30.000 fps"
    movies = re.findall(r"^Loading movie (.+)$", report, re.M)
    tips = re.findall(r"^Loading tip 15\.0s (.+)$", report, re.M)
    draws = re.findall(r"^Loading complete (\d+) paints (\d+) movie draws$", report, re.M)
    if movies != [expected] * count or len(tips) != count or any("<LOC " in t for t in tips):
        raise SystemExit(f"Incorrect loading movies or tips for {movie}")
    if len(draws) != count or any(a != b or int(a) < 2 for a, b in draws):
        raise SystemExit(f"Missing loading scene draws for {movie}")


def capture(source, name, frames, size=(1280, 720)):
    data = source.read_bytes()
    if (data[:8] != b"\x89PNG\r\n\x1a\n"
            or data[16:24] != struct.pack(">II", *size) or data in frames):
        raise SystemExit(f"Bad or repeated menu capture {name}")
    frames.add(data)
    (BUILD / f"stockmenu-{name}.png").write_bytes(data)


def research(image, name, report, frames, size=(1280, 720)):
    expected = {
        "uef": [(23, 21), (16, 13), (25, 24), (25, 23)],
        "cybran": [(17, 16), (18, 17), (19, 18), (21, 19)],
        "illuminate": [(17, 15), (0, 0), (22, 20), (20, 18)],
    }
    for tab, (nodes, links) in zip(("air", "naval", "structures", "commander"), expected[name]):
        if f"Research {tab.upper()} nodes {nodes} links {links}\n" not in report:
            raise SystemExit(f"Unexpected {name} {tab} research")
        capture(Path(f"{image}.research-{tab}.png"), f"{name}-{tab}", frames, size)


def faction(root, name, slot, player, game=False):
    image = root / "menu.png"
    report = launch(root, "stockplay", ["--test-frontend-" + name, image], timeout=600, game=game)
    report = report.replace("\r", "")
    loading(report, name, 1)
    if (f"Menu click b_faction_dropdown_{slot}" not in report
            or f"Map player sc2_mp_105 {player} icons 3 tick 30" not in report
            or "AI active 1 land 1 amphibious 1 research 1" not in report):
        raise SystemExit(f"Incomplete menu launch for {name}")
    frames = set()
    capture(Path(f"{image}.loading.png"), name + "-loading", frames)
    capture(Path(f"{image}.loading_motion.png"), name + "-motion", frames)
    capture(image, name + "-game", frames)
    capture(Path(f"{image}.research.png"), name + "-land", frames)
    research(image, name, report, frames)


def check(root, window=None, game=False):
    size = window or (1280, 720)
    image = root / "menu.png"
    previous = root / "LastGame.SC2Replay"
    with previous.open("xb") as f:
        f.write(b"existing recording")
    args = ["--test-frontend-files", image]
    if window:
        args.extend(["/windowed", *map(str, window)])
    report = launch(root, "stockplay", args, timeout=900, game=game)
    if f"Player window {size[0]}x{size[1]}" not in report:
        raise SystemExit("Incorrect player display mode")
    report = report.replace("\r", "")
    loading(report, "UEF", 3)
    names = re.findall(r"(?m)^Recorded (LastGame_\d+\.SC2Replay) beats (\d+)$", report)
    if names != [("LastGame_1.SC2Replay", "30"), ("LastGame_2.SC2Replay", "21")]:
        raise SystemExit(f"Unexpected fresh and restart recordings {names}")
    manual = re.search(r"Menu results players 2 saved (MenuCopy_\d+\.SC2Replay) beats 21", report)
    if not manual or (root / manual[1]).read_bytes() != (root / names[1][0]).read_bytes():
        raise SystemExit("Manual result replay differs from the restart recording")
    if (previous.read_bytes() != b"existing recording"
            or set(root.glob("*.SC2Replay*")) != {previous, root / manual[1], *(root / n for n, _ in names)}
            or any(b"/maps/SC2_MP_105/SC2_MP_105.scmap\0" not in (root / n).read_bytes()
                   for n, _ in names)):
        raise SystemExit("Unexpected replay publication or map")
    for expected in (
        "Lobby retained on Escape, backdrop and Back buttons passed",
        "Menu click b_faction_dropdown_1",
        "Title movie 1280x720 1600 frames 30.000 fps",
        "main 66 skirmish 480",
        "Campaign mission SC2_CA_U01 title Prime Target difficulty 2 skip 0",
        "Campaign preview /movies/UEF_Campaign 1024x256 1420 frames 29.970 fps",
        "Credits movie /movies/FMV_CREDITS 1280x720 7200 frames",
        "Title options 51 values 113 key bindings and all tabs passed",
        "Menu movie frames, credits, return and load cancel passed",
        "Menu click rb_loadsavedgame",
        "Bad save kept title save list",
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
        "F1 focus loss cleared held world keys at tick 20",
        "F1 cancel cleared held world keys at tick 120",
        "Scoreboard restart tick 20 Assassination",
        "Scoreboard loaded tick 120 Assassination",
        "Advanced accepted shadows 2048 water 3 texture skip 2 filter ",
        "Advanced retained shadows 2048 water 3 texture skip 2 filter ",
        "Paused options accepted tick 20 wheel 40 to 45",
        "Paused options cancelled tick 120 wheel 45 to 45",
        "Menu resumed tick 30 to 120 move",
        "Replay overwrite cancelled then confirmed",
        "Loaded results players 2 tick 120 replay disabled",
    ):
        if expected not in report:
            raise SystemExit("Missing menu result " + expected)
    rows = re.findall(r"^Scoreboard army (\d+) (.+)$", report, re.M)
    if len(rows) != 4 or any(dict(pair) != {"0": "Player", "1": "Arnold"}
                             for pair in (rows[:2], rows[2:])):
        raise SystemExit(f"Unexpected local scoreboard rows {rows}")
    saved = re.search(r"Menu saved (Menu_\d+\.sav) tick 30", report)
    if (not saved or set(root.glob("*.sav")) != {root / saved[1], root / "MissingLaunch.sav"}
            or list(root.glob("*.sav.writing"))):
        raise SystemExit("Menu save was not finalized")
    if f"Title selected {saved[1]}" not in report or report.count("Title movie ") != 2:
        raise SystemExit("Did not return to the title and select the original save")
    if Path(f"{image}.main.png").read_bytes() != Path(f"{image}.return.png").read_bytes():
        raise SystemExit("Title did not return to the same first movie frame")
    captures = set()
    research(image, "uef", report, captures, size)
    for name in ("main", "motion", "campaign", "campaign_motion", "controls", "choices", "bindings",
                 "interface", "sound", "video", "advanced", "credits", "exit", "create", "setup", "last", "map", "exclusions",
                 "custom_ai", "players", "ready", "countdown", "match", "cost", "research", "summary", "statistics", "savereplay", "replace_replay",
                 "hotkeys", "scores", "loaded.scores", "pause_bindings", "pause_advanced", "pause_sound",
                 "saving", "load", "opening_title_save", "resumed", "loaded.summary", "loaded.statistics"):
        source = image if name == "match" else Path(f"{image}.{name}.png")
        capture(source, name, captures, size)
    # Each phase must advance, even if the opening frame and tip repeat.
    for prefix in ("", "restart.", "resume."):
        frames = set()
        for suffix in ("loading", "loading_motion"):
            name = prefix + suffix
            capture(Path(f"{image}.{name}.png"), name, frames, size)
    (BUILD / "stockmenu.txt").write_text(report, encoding="utf-8")
    print("Menu movies, skirmish setup, restart, end, return to title and loaded summary passed")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    options = parser.parse_args()
    for size in (None, (1280, 768)):
        with tempfile.TemporaryDirectory(prefix="stockmenu-", dir=BUILD) as work:
            check(Path(work), size, options.game)
    for args in (("cybran", 2, "ucb0702 builds 8 land 23 tabs 5"),
                 ("illuminate", 3, "uib0702 builds 7 land 26 tabs 5")):
        with tempfile.TemporaryDirectory(prefix="faction-", dir=BUILD) as work:
            faction(Path(work), *args, game=options.game)
    print("All three faction loading movies and player scenes passed")
