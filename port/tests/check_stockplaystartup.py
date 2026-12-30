"""Launch local games, saves and a replay through the PC startup dispatcher."""
import argparse
import ctypes
import math
from pathlib import Path
import re
import stat
import tempfile

from check_stockframe import BUILD, launch, run_packages
from check_stockmenu import capture, loading
from check_stockplayreplay import OBSERVER_STEPS, missing_map, seed


CASES = ("opening", "opening101", "menu-opening", "launcher", "fullscreen", "safe", "ffa", "teams", "campaign", "menu", "campaign-menu", "replay")


def run(root, image, args, game):
    log = launch(root, "stockplay", [args[0], image, *args[1:]], timeout=3600, game=game).replace("\r", "")
    if re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]|Sim stack tick ", log):
        raise RuntimeError("PC launch script error")
    if args[0] == "--test-startup" and ("Startup request " in log or "Title movie " in log):
        raise RuntimeError("Direct startup fell back to the title")
    return log


def require(log, *events):
    start = 0
    for event in events:
        pos = log.find(event, start)
        if pos < 0:
            raise RuntimeError(f"Missing or out of order {event}")
        start = pos + len(event)


def import_names(saved):
    """Exercise PC filenames with a known x64 archive, independently of PC save decoding."""
    data = saved.read_bytes()
    reports = []
    pc = "First match.sC2SkirmishSaveGame"
    # A valid sibling must never rescue an explicit missing or disabled name.
    cases = (
        (None, ["PC skirmish.SC2SkirmishSaveGame"], True),
        (pc, [pc], True),
        ("First match", [pc], True),
        ("Same.SC2SkirmishSaveGameDLC", ["Same.SC2SkirmishSaveGameDLC", "Same.sav"], False),
        ("Same.SC2SkirmishSaveGame", ["Same.sav"], False),
    )
    for request, names, valid in cases:
        with tempfile.TemporaryDirectory(prefix="pc-import-", dir=BUILD) as temp:
            root = Path(temp)
            copies = [root / name for name in names]
            for copy in copies:
                copy.write_bytes(data)
                copy.chmod(stat.S_IREAD)
            try:
                image = root / "loaded.png"
                args = (["--test-skirmish-import", image] if request is None else
                        ["--test-startup", image, "/loadskirmish", request])
                code, log = run_packages(root, "stockplay", args, 900)
                log = log.replace("\r", "")
                if valid:
                    if code or re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]|Sim stack tick ", log):
                        raise RuntimeError(f"Import of {request} failed\n{log[-700:]}")
                    if request is None:
                        require(log, "Frontend .load.png", "Frontend .opening_title_save.png",
                                "Title selected PC skirmish.SC2SkirmishSaveGame")
                        if not Path(f"{image}.opening_title_save.png").is_file():
                            raise RuntimeError("Missing load progress frame")
                    require(log, "Loading complete ", "PC restore sc2_mp_105 tick 30 manager 1",
                            "Loading complete ", "PC restart sc2_mp_105 tick 10 manager 1")
                    if not image.is_file() or not Path(f"{image}.restart.png").is_file():
                        raise RuntimeError("Import did not produce both game frames")
                elif (code != 1 or f"Unable to load saved game from {request}" not in log
                      or "Loading movie " in log or "PC restore " in log or image.exists()):
                    raise RuntimeError(f"Wrong import failure for {request}\n{log[-700:]}")
                inputs = {p for p in root.iterdir() if p.suffix.lower() in
                          (".sav", ".sc2skirmishsavegame", ".sc2skirmishsavegamedlc", ".writing")}
                if (inputs != set(copies) or any(p.read_bytes() != data or p.stat().st_mode & stat.S_IWRITE
                                                 for p in copies)):
                    raise RuntimeError("Startup changed a read-only input or created a new save")
                reports.append(log)
            finally:
                for copy in copies:
                    if copy.is_file():
                        copy.chmod(stat.S_IWRITE | stat.S_IREAD)
    print("Read-only PC filenames, spaces, disabled DLC and exact name selection passed")
    return "".join(reports)


def restore(saved, case, operation, tick, managed, game):
    # Only the file crosses into the second process. In particular the
    # previous title, Lua profile, roster and restart data are gone.
    data = saved.read_bytes()
    if len(data) < 100000:
        raise RuntimeError("Incomplete PC save")
    campaign = operation.startswith("SC2_CA_")
    flag = "/loadcampaign" if campaign else "/loadskirmish"
    with tempfile.TemporaryDirectory(prefix="pc-load-", dir=BUILD) as temp:
        root = Path(temp)
        copy = root / "Restored.sav"
        copy.write_bytes(data)
        image = root / "loaded.png"
        report = run(root, image, ["--test-startup", flag, copy.name if managed else copy.stem], game)
        require(report, "Loading complete ", f"PC restore {operation} tick {tick} manager {int(managed)}",
                "Loading complete ", f"PC restart {operation} tick 10 manager {int(managed)}")
        if case == "launcher":
            final = re.search(r"PC final frame tick (\d+) beats (\d+)", report)
            if not final or int(final[2]) != int(final[1]) + 1:
                raise RuntimeError("Missing stopped player frame after direct skirmish restart")
        if campaign and not managed:
            require(report, f"PC operation {operation} difficulty 2 skip 1 nofmv 1 tick {tick}\n",
                    f"PC restore {operation} ", f"PC operation {operation} difficulty 2 skip 1 nofmv 1 tick 0\n",
                    f"PC restart {operation} ")
        if list(root.glob("*.sav*")) != [copy] or copy.read_bytes() != data:
            raise RuntimeError("Loading or restarting changed the input save")
        frames = set()
        capture(image, f"pc-{case}-load", frames)
        capture(Path(f"{image}.restart.png"), f"pc-{case}-restart", frames)
        return report


OPENINGS = {
    "opening": ("001", 1239.04004, 669.5, 344.67621, 30),
    "opening101": ("101", 726.0, 349.5, 555.16034, 30),
    "menu-opening": ("105", 968.0, 512.435, 712.48145, 37),
}


def check_opening_samples(log, case):
    """Compare the commander entrance on the fixed 100 ms display clock."""
    op, distance, x, z, tick = OPENINGS[case]
    require(log, "HUD map camera sc2_mp_" + op, "Skirmish camera 0 ")
    data = [tuple(map(float, row.split()[2:])) for row in log.splitlines() if row.startswith("Skirmish camera ")]
    if len(data) != 31 or any(len(row) != 6 for row in data):
        raise RuntimeError("Missing opening samples")
    require(log, "Skirmish pivot release, threshold 400.0, smooth return and scripted view passed")
    # The first user frame publishes the terrain-aligned avatar. The
    # two-second zoom starts on the next frame. Selection uses the
    # simulation clock, which runs faster in the menu fixture.
    begin, end = data[0], data[-1]
    for frame, row in enumerate(data):
        t = min(1.0, max(0.0, (frame - 1) / 20.0))
        zoom = distance + (40.0 - distance) * t * t * (3.0 - 2.0 * t)
        target = distance if frame < 2 else 40.0
        if (not all(map(math.isfinite, row)) or abs(row[3] - zoom) > .001
                or abs(row[4] - target) > .001 or row[5] != int(row[0] >= 12)):
            raise RuntimeError(f"Wrong opening frame {frame} on {op}: {row}")
    if (begin[0] != 0
            or end[0] != tick or abs(end[1] - x) > .01 or abs(end[2] - z) > .01
            or any(b[0] <= a[0] or b[3] > a[3] + .001 for a, b in zip(data, data[1:]))):
        raise RuntimeError(f"Wrong skirmish camera, zoom or selection on {op}")


def opening(root, image, case, game, frames):
    """Use the live tick-zero entrance. Input fixtures start at tick ten."""
    op = OPENINGS[case][0]
    args = ["--test-skirmish-opening"]
    if case != "menu-opening":
        args += ["/nofmv", "/map", "SC2_MP_" + op, "/seed", "73531", "/faction", "1", "/playerlimit", "2"]
    log = run(root, image, args, game)
    check_opening_samples(log, case)
    for name in ("overview", "zoom", "commander"):
        frame = image if name == "commander" else Path(f"{image}.{name}.png")
        capture(frame, f"pc-{case}-{name}", frames)
    return log


def check(root, case="ffa", game=False):
    image = root / "pc.png"
    args = ["--test-startup"]
    frames = set()
    later = ""
    if case in ("opening", "opening101", "menu-opening"):
        log = opening(root, image, case, game, frames)
    elif case == "replay":
        with tempfile.TemporaryDirectory(prefix="pc-record-", dir=BUILD) as temp:
            data = seed(Path(temp), game=game)
        if game:
            with tempfile.TemporaryDirectory(prefix="unavailable-map-", dir=BUILD) as work:
                folder = Path(work)
                invalid = missing_map(data)
                source = folder / "MissingMap.SC2Replay"
                source.write_bytes(invalid)
                code, log = run_packages(folder, "stockplay",
                                         [*args, folder / "pc.png", "/replay", source.name], 360)
                if (code != 1 or "Unable to load game replay from " + source.name not in log
                        or "Loading movie " in log or "missing replay map" in log
                        or source.read_bytes() != invalid):
                    raise RuntimeError("Direct replay left the menu with a missing map")
        file = root / "Battle.SC2Replay"
        file.write_bytes(data)
        log = run(root, image, [*args, "/replay", file.name], game)
        require(log, "Loading complete ", *OBSERVER_STEPS)
        if file.read_bytes() != data or list(root.glob("*.SC2Replay*")) != [file] or list(root.glob("*.sav*")):
            raise RuntimeError("The startup observer changed the match files")
        for suffix in ("observer", "held", "fast", "followed", "finished"):
            capture(Path(f"{image}.{suffix}.png"), f"pc-{case}-{suffix}", frames)
    elif case in ("launcher", "fullscreen", "safe"):
        # Preserve the PC launcher's window request. A valid fullscreen
        # request takes precedence over it. Safe mode takes precedence
        # over both. The actual device must remain hidden and windowed.
        display = ["/position", "96", "64", "/window", "1280", "768"]
        size = (1280, 768)
        if case != "launcher":
            display.extend(["/fullscreen", "1360", "700"])
            size = (1360, 768)
        if case == "safe":
            display.append("/safemode")
            size = (1024, 768)
        # SinglePlayerLaunch defaults to sandbox. Only this restart check
        # needs the commander victory condition to drive the final frame.
        victory = ["/victory", "demoralization"] if case == "launcher" else []
        log = run(root, image, [*args, *display,
                                "/nofmv", "/map", "SC2_MP_001", "/faction", "1", "/playerlimit", "2",
                                "/aidiff", "Easy", *victory], game)
        dimensions = f"{size[0]}x{size[1]}"
        kind = "windowed" if case == "launcher" else "fullscreen"
        position = ["Player position 96 64"] if case == "launcher" else []
        if not position and "Player position " in log:
            raise RuntimeError("PC fullscreen mode used the window position")
        require(log, f"Player window {dimensions}", *position,
                f"PC display {kind} {dimensions} refresh 60 adapter 0 exclusive 0",
                "PC launch /maps/SC2_MP_001/SC2_MP_001.scmap armies 2 seed ",
                "Seat 1 ARMY_1 team 0 color 2 Human", "Seat 2 ARMY_2 team 0 color 3 Normal",
                "PC speed 0 to 1", "Map player sc2_mp_001 ", "AI active 1 ",
                "PC saved sc2_mp_001 tick 30")
        capture(image, f"pc-{case}", frames, size)
        later = restore(root / "Command.sav", case, "sc2_mp_001", 30, False, game)
    elif case in ("menu", "campaign-menu"):
        campaign = case == "campaign-menu"
        mode = "--test-campaign-files" if campaign else "--test-frontend-files"
        log = run(root, image, [mode], game)
        file, = root.glob("Later_*.sav" if campaign else "Menu_*.sav")
        later = restore(file, case, "SC2_CA_U01" if campaign else "sc2_mp_105",
                        240 if campaign else 30, True, game)
        if not campaign and game:
            later += import_names(file)
    else:
        campaign = case == "campaign"
        if campaign:
            args.extend(["/scenario", "SC2_CA_U01", "/diff", "2", "/nonis", "/nofmv"])
        else:
            args.extend(["/map", "SC2_MP_001", "/seed", "73531", "/factionall", "3" if case == "teams" else "1"])
            if case == "teams":
                args.extend(["/playerlimit", "3", "/useteams", "/nofog"])
        log = run(root, image, args, game)
        # gamemain_pc.LoadDialog reads profile.LoadingFaction, whereas
        # SinglePlayerLaunch sets the current subprofile. The PC fallback
        # on a fresh direct launch is the Cybran clip for all factions.
        loading(log, "cybran", 1)
        operation = "SC2_CA_U01" if campaign else "sc2_mp_001"
        if campaign:
            require(log, "PC launch /maps/SC2_CA_U01/SC2_CA_U01.scmap armies 4 seed ",
                    "PC operation SC2_CA_U01 difficulty 2 skip 1 nofmv 1 tick 0\n",
                    "Campaign ready tick 1", "Campaign player SC2_CA_U01", "Campaign move ")
            capture(Path(f"{image}.objective.png"), "pc-campaign-objective", frames)
        else:
            teams = [2, 1, 2] if case == "teams" else [0] * 8
            require(log, f"PC launch /maps/SC2_MP_001/SC2_MP_001.scmap armies {len(teams)} seed 73531 record 0",
                    "PC speed 0 to 1", "Map player sc2_mp_001 ", "AI active 1 ")
            seats = [f"Seat {i} ARMY_{i} team {team} color {i+1} " + ("Normal" if i > 1 else "Human")
                     for i, team in enumerate(teams, 1)]
            if re.findall(r"^Seat .*", log, re.M) != seats:
                raise RuntimeError("Wrong PC seat assignment")
            producers = re.findall(r"^Computer (\d+) orders 1 completed [1-9]\d* tick 600$", log, re.M)
            if list(map(int, producers)) != list(range(2, len(teams) + 1)):
                raise RuntimeError("Missing computer player production")
            capture(Path(f"{image}.team.png"), f"pc-{case}-teams", frames)
        capture(image, f"pc-{case}", frames)
        saved = re.search(rf"^PC saved {operation} tick (\d+)$", log, re.M)
        if not saved or list(root.glob("*.SC2Replay*")):
            raise RuntimeError("Direct launch save or replay setting failed")
        later = restore(root / "Command.sav", case, operation, int(saved[1]), False, game)
    (BUILD / f"stockplaystartup-{case}.txt").write_text(log + later, encoding="utf-8")
    print(f"PC startup {case} passed")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--case", choices=CASES)
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    options = parser.parse_args()
    for name in [options.case] if options.case else CASES:
        with tempfile.TemporaryDirectory(prefix="pc-start-", dir=BUILD) as folder:
            check(Path(folder), name, options.game)
