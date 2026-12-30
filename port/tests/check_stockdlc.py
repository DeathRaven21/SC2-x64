"""Check an installed player against its own Infinite War archives and private profiles."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import subprocess
import tempfile

from check_preview_package import release, release_folder

MAPS = ("001", "002", "003", "101", "101_1k", "102", "201", "201_1k", "202", "301")


def player_profile(exe):
    """Use the installed player's version for saves, replays and launch logs."""
    prefix = "SC2-x64-"
    if exe.stem[:len(prefix)].casefold() != prefix.casefold() or exe.suffix.casefold() != ".exe":
        raise ValueError("Use the installed player's original filename")
    build = exe.stem[len(prefix):]
    # Private players have their own profile. Keep the release packager's
    # allowlist separate from the builds we can exercise in the lab.
    dev = re.fullmatch(r"Dev-([1-9][0-9]*)", build, re.I)
    if dev:
        return "Dev-" + dev[1]
    return release_folder(release(build))


def play(exe, mode, *args, files=None):
    """Run one hidden game, with no recording or preferences in the player's folders."""
    with tempfile.TemporaryDirectory(prefix="sc2-content-") as temp:
        work = Path(temp).resolve()
        local = work / "local"
        profile = local / "SC2-x64" / player_profile(exe)
        profile.mkdir(parents=True)
        for name, data in (files or {}).items():
            (profile / name).write_bytes(data)
        env = os.environ.copy()
        for key in ("USERPROFILE", "LOCALAPPDATA", "APPDATA", "HOME", "TEMP", "TMP"):
            env[key] = str(local)
        cmd = [exe, "--test-" + mode, work / "frame.png", *args]
        status = subprocess.run(cmd, cwd=work, env=env, creationflags=subprocess.CREATE_NO_WINDOW,
                                timeout=720, capture_output=True)
        path = profile / "last-launch.log"
        log = path.read_text(encoding="utf-8", errors="replace") if path.is_file() else ""
        if status.returncode or "PC file index " not in log:
            raise RuntimeError(f"{mode} exited with {status.returncode}\n{log[-900:]}")
        for name, data in (files or {}).items():
            if (profile / name).read_bytes() != data:
                raise RuntimeError("A source recording changed")
        copies = {p.name: p.read_bytes() for p in profile.glob("*.SC2ReplayDLC")}
        return log, copies


def check_map(exe, map_id, faction, mode="dlc"):
    enabled = mode in ("dlc", "dlc-unlock")
    log, _ = play(exe, mode, str(faction), map_id)
    title = f"DLC lobby installed {int(mode != 'dlc-missing')} enabled {int(enabled)}"
    expected = [f"{title} maps {36 if enabled else 26} selected {map_id}", "Map player " + map_id,
                "DLC world 1 research 324 optional units 14" if enabled else
                "DLC world 0 research 296 optional units 0"]
    if mode == "dlc-unlock":
        expected.append("confirmed 1")
    if any(line not in log for line in expected):
        raise RuntimeError(f"Incomplete {mode} check on {map_id}")
    print(f"{map_id} faction {faction} {mode} passed", flush=True)


def check_files(exe):
    log, _ = play(exe, "profile")
    if "DLC profile reopened enabled" not in log or "DLC profile applied to a direct map" not in log:
        raise RuntimeError("DLC profile did not survive a fresh load")
    log, copies = play(exe, "dlc-files")
    if log.count("DLC world 1 research 324 optional units 14") != 3 or "Menu resumed tick 30 to 120" not in log:
        raise RuntimeError("Missing DLC save, restart or restored session")
    auto = copies.get("LastGame_1.SC2ReplayDLC")
    if not auto or "LastGame.SC2ReplayDLC" not in copies or not any(
            name.startswith("MenuCopy_") and data == auto for name, data in copies.items()):
        raise RuntimeError("DLC automatic and named recordings disagree")
    log, _ = play(exe, "dlc-replay", files={"Battle.SC2ReplayDLC": auto, "Other.SC2Replay": b"other mode"})
    if ("DLC observer sc2_d1_001 research 324" not in log or "Replay returned to title" not in log or
            not re.search(r"Replay end 486 of 486 tail [0-2] tick 485 published 1 stopped 1", log)):
        raise RuntimeError("Incomplete DLC observer session")
    print("DLC preferences, restart, save, restore and replay passed", hashlib.sha256(auto).hexdigest()[:16])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("player", type=Path, help="installed x64 player with its original filename")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--missing", action="store_true", help="expect an installation with an incomplete pack")
    group.add_argument("--files-only", action="store_true", help="check preferences, saves and replays")
    args = parser.parse_args()
    exe = args.player.resolve(strict=True)
    if exe.parent.name.lower() != "bin" or not (exe.parent / "SupremeCommander2.exe").is_file():
        parser.error("Pass the x64 player installed in the game's bin folder")
    try:
        player_profile(exe)
    except ValueError as error:
        parser.error(str(error))
    if args.missing:
        check_map(exe, "sc2_mp_002", 3, "dlc-missing")
    else:
        if not args.files_only:
            check_map(exe, "sc2_mp_001", 1, "dlc-off")
            check_map(exe, "sc2_mp_002", 2)
            for i, map_id in enumerate(MAPS):
                check_map(exe, "sc2_d1_" + map_id, i % 3 + 1, "dlc-unlock" if i < 3 else "dlc")
        check_files(exe)
