"""Record complete local command streams and play each in a fresh process."""

import argparse
import ctypes
import math
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage


def launch(root, mode, name, *, game_root=None):
    exe = BUILD / "port64_stockreplay.exe"
    env = os.environ.copy()
    for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
        env[key] = str((root / "profile").resolve())
    source = ["--game", game_root] if game_root else [GAME / "gamedata"]
    process = subprocess.run([exe, *source, mode, name], cwd=root, env=env,
                             stderr=subprocess.STDOUT, stdout=subprocess.PIPE,
                             timeout=3600 if mode in ("teamgame", "teamwatch", "longsave", "longload") else 540)
    log = process.stdout.decode("utf-8", errors="replace")
    print("\n".join(line for line in log.splitlines() if not line.startswith("frame ")))
    if process.returncode or "released" not in log or re.search(r"(?m)^callback |callback_errors [1-9]", log):
        raise SystemExit(f"{mode} failed with 0x{process.returncode & 0xffffffff:08x}")
    if mode == "browse" and name:
        for marker in ("observer menu custom keys focus repeat and pause isolation passed",
                       "observer Tab remaps pause and speed with focus and repeat guards passed",
                       "observer pause speed focus commands and end passed"):
            if marker not in log:
                raise SystemExit(f"Observer playback missing {marker!r}")
    if mode in ("longsave", "longload"):
        action = "save" if mode == "longsave" else "restore"
        state = re.search(rf"Extended {action} 18000 state ([a-fA-F0-9]{{32}}) commander (\S+ \S+) goal (\S+ \S+)", log)
        arrival = re.search(r"Extended arrival 18160 at (\S+) (\S+)", log)
        if not state or not arrival:
            raise SystemExit("Missing late save, restored state or completed move")
        if mode == "longsave":
            samples = re.findall(r"Extended tick (\d+) living (\d+) busy (\d+)", log)
            if [int(t) for t, _, _ in samples] != list(range(1000, 18001, 1000)):
                raise SystemExit("Incomplete extended game")
            if max(int(units) for _, units, _ in samples) <= 24 or not int(samples[-1][2]):
                raise SystemExit("Extended match had no growth or no activity at thirty minutes")
        return state.groups(), tuple(float(f) for f in arrival.groups())
    frames = [line for line in log.splitlines() if line.startswith("frame ")]
    if mode in ("teamgame", "teamwatch"):
        return frames, team_result(log, frames)
    return frames


def team_result(log, frames):
    result = re.search(r"team result tick (\d+) victory (-?\d+) stopped ([01]) beats (\d+)", log)
    if not result:
        raise SystemExit("Missing team result")
    tick, victory, stopped, beats = map(int, result.groups())
    # Game end publishes one final simulation frame without advancing time.
    if (tick < 5900 or len(frames) != beats+1 or beats != tick + stopped
            or (stopped and not 0 < victory <= tick) or (not stopped and tick != 18000)):
        raise SystemExit("Unexpected team match duration or terminal frame")
    for beat, row in enumerate(frames):
        if not row.startswith(f"frame {min(beat, tick)} "):
            raise SystemExit(f"Unexpected simulation tick at beat {beat}")
    return tick, victory, stopped, beats


def check_team_game(root):
    stage(root)
    profile = root / "profile"
    profile.mkdir()
    before = set(root.iterdir())
    file = root / "Team.SC2Replay"
    baseline, result = launch(root, "teamgame", file.name)
    data = file.read_bytes()
    actual, replay = launch(root, "teamwatch", file.name)
    if result != replay or len(baseline) != len(actual):
        raise SystemExit(f"Team outcome changed from {result} to {replay}")
    for beat, (live, played) in enumerate(zip(baseline, actual)):
        if live != played:
            raise SystemExit(f"First team difference at beat {beat}\n{live}\n{played}")
    if file.read_bytes() != data or set(root.iterdir()) != before | {file} or list(profile.iterdir()):
        raise SystemExit("Team game or replay changed unexpected files")
    peak = max(int(row.split()[3]) for row in baseline)
    print(f"Eight-army replay matched all {len(baseline)} frames with up to {peak} units")


def check_long_game(root):
    stage(root)
    profile = root / "profile"
    profile.mkdir()
    before = set(root.iterdir())
    file = root / "Endurance.sav"
    baseline, endpoint = launch(root, "longsave", file.name)
    saved = file.read_bytes()
    if len(saved) < 100000:
        raise SystemExit("Incomplete extended save")
    observed, reloaded = launch(root, "longload", file.name)
    if baseline != observed:
        raise SystemExit(f"Extended restore changed the saved snapshot\n{baseline}\n{observed}")
    if file.read_bytes() != saved or set(root.iterdir()) != before | {file} or list(profile.iterdir()):
        raise SystemExit("Extended match changed the save or wrote unexpected files")
    print("Eight-army save agreed at 30 minutes and the pending order finished after loading")
    # Restoring movement controllers can change the final approach to a
    # target. Always report the distance, even when both commands completed.
    print(f"Distance between the two arrival positions {math.dist(endpoint, reloaded):.6f}")


def verify_wire(data, armies, map_id="SC2_MP_001"):
    title = f"/maps/{map_id}/{map_id}.scmap".encode("ascii")
    prefix = b"Supreme Commander v1.26\0\r\n\0Replay v1.9\r\n"+title+b"\0\r\n\x1a\0"
    if not data.startswith(prefix):
        raise SystemExit("Unexpected product, format or game name")
    at = len(prefix)

    def blob():
        nonlocal at
        length, = struct.unpack_from("<I", data, at)
        at += 4 + length
        return data[at-length:at]

    if blob() or not blob():
        raise SystemExit("Unexpected scenario fields")
    source = b"\x01Player 1\0" + struct.pack("<IBB", 0, 0, armies)
    if data[at:at+len(source)] != source:
        raise SystemExit("Missing player source")
    at += len(source)
    for team in range(armies):
        ids = b"\0\xff" if not team else b"\xff"
        if not blob() or data[at:at+len(ids)] != ids:
            raise SystemExit(f"Invalid command sources for army {team}")
        at += len(ids)
    if struct.unpack_from("<I", data, at) != (73531,):
        raise SystemExit("Missing launch seed")
    at += 4
    header = data[:at]
    orders, reports = [], []
    beats = 0
    while at < len(data):
        kind, length = struct.unpack_from("<BH", data, at)
        if length < 3 or length > len(data)-at:
            raise SystemExit("Bad frame length")
        payload = data[at+3:at+length]
        if kind == 0:
            if payload != struct.pack("<I", 1):
                raise SystemExit("Unexpected advance")
            beats += 1
        elif kind == 3:
            if len(payload) != 20 or struct.unpack_from("<I", payload, 16)[0] != beats:
                raise SystemExit("Invalid replay sync report")
            reports.append(beats)
        else:
            orders.append((beats, kind, payload))
        at += length
    if reports != list(range(0, beats, 50)):
        raise SystemExit(f"Wrong replay sync beats {reports}")
    types = [(0, 1), (10, 15)] + [(278, 15)] * 5 + [(278, 18), (290, 15), (290, 18), (305, 15)]
    if beats != 485 or [(b, t) for b, t, _ in orders] != types or orders[0][2] != b"\0":
        raise SystemExit("Wrong order kinds or beat boundaries")
    if (b"uub0001\0" not in orders[1][2] or
            any(b"uul0101\0" not in p for _, _, p in orders[2:7]) or
            b"uul0002\0" not in orders[8][2]):
        raise SystemExit("Wrong factory or queue")
    return header


def compare(wanted, actual):
    if len(actual) != len(wanted):
        raise SystemExit(f"Expected {len(wanted)} ticks, got {len(actual)}")
    for index, (a, b) in enumerate(zip(wanted, actual)):
        if a != b or not a.startswith(f"frame {index} "):
            raise SystemExit(f"First mismatch at tick {index}\n{a}\n{b}")


def fixture(path, value):
    with path.open("xb") as stream:
        stream.write(value)


def check_recording_end(root, header, frames):
    # Use a generated launch and the first idle beat. The PC writes its
    # closing packet before dropping the recording stream. The observer
    # must not turn that packet or the client's EOF into an extra frame.
    def packet(kind, payload=b""):
        return struct.pack("<BH", kind, 3 + len(payload)) + payload

    source = packet(1, b"\0")
    beat = packet(0, struct.pack("<I", 1))
    sync = packet(3, struct.pack("<16sI", bytes(16), 1))
    stop, eject = packet(0x1d), packet(0x1e)
    first = source + beat
    # The PC issues the initial sync before its first advance. The menu
    # receives one complete tick-zero frame even with duplicate reports.
    zero = packet(3, struct.pack("<16sI", bytes(16), 0))
    legacy = None
    for idx, (packets, opening) in enumerate(((zero, True), (zero + zero, True), (sync, False))):
        file = root / f"Opening{idx}.SC2ReplayDLC"
        data = header + source + packets + beat + stop
        fixture(file, data)
        observed = launch(root, "play", file.name)
        if opening:
            compare(frames[:2], observed)
        else:
            # Earlier previews began immediately at tick one. Their first
            # checksum period resets there, and their independent world
            # transcript must still match the current recording at tick one.
            if len(observed) != 1:
                raise SystemExit("Unexpected frame in a legacy replay")
            start, step, old = (row.split() for row in (*frames[:2], observed[0]))
            if (old[5] != start[5] or old[5] == step[5] or
                    old[:5] != step[:5] or old[6:] != step[6:]):
                raise SystemExit("Wrong legacy first tick or checksum period")
            legacy = observed
        if file.read_bytes() != data:
            raise SystemExit("Playback modified the input recording")
    for idx, tail in enumerate((stop, source + stop, sync + stop, eject, zero + stop)):
        file = root / f"Complete{idx}.SC2ReplayDLC"
        data = header + first + tail
        fixture(file, data)
        if launch(root, "play", file.name) != legacy:
            raise SystemExit("Closing packet changed legacy playback")
        if file.read_bytes() != data:
            raise SystemExit("Playback modified the input recording")

    # A control marker cannot salvage an incomplete beat or a damaged stream.
    bad = (source + stop, beat + stop, first + stop[:-1], first + stop + beat,
           first + packet(0x1d, b"\0"), first + packet(0x1e, b"\0"),
           first + packet(1, b"\xff") + stop, first + packet(3, bytes(19)) + stop,
           first + packet(4) + stop, first + source, first + sync, source + zero + stop)
    for idx, stream in enumerate(bad):
        file = root / f"Incomplete{idx}.SC2Replay"
        fixture(file, header + stream)
        launch(root, "reject-ending", file.name)
    print("PC recording close and eject packets stop at the last complete beat")


def check_rule_selection(root):
    name = "Rules.SC2Replay"
    fresh = launch(root, "rules", name)
    data = (root / name).read_bytes()
    if len(fresh) != 101 or (root / "RulesCopy.SC2Replay").read_bytes() != data:
        raise SystemExit("Incomplete rule selection recording")
    compare(fresh, launch(root, "playrules", name))
    print("Recorded rule selection reached both simulations and all 100 ticks matched")


def check_menu(root):
    marker = root / "Taken.SC2Replay"
    before = set(root.iterdir())
    name = "Menu.SC2Replay"
    fresh = launch(root, "menu", name)
    if len(fresh) != 101:
        raise SystemExit("Incomplete menu recording")
    data = (root / name).read_bytes()
    if (root / "MenuCopy.SC2Replay").read_bytes() != data:
        raise SystemExit("Save Replay changed the menu stream")
    compare(fresh, launch(root, "play", name))
    compare(fresh, launch(root, "menufail", marker.name))
    if marker.read_bytes() != b"unrelated" or (root / name).read_bytes() != data:
        raise SystemExit("Existing replay replaced")
    memory = launch(root, "menu", "")
    compare(fresh, memory)
    compare(memory, launch(root, "play", "Manual.SC2Replay"))
    early_source = (root / "Manual.SC2Replay").read_bytes()
    dlc_names = ("Manual DLC.SC2ReplayDLC", "LastGame.SC2ReplayDLC", "LastGame_1.SC2ReplayDLC")
    if any((root / path).read_bytes() != early_source for path in dlc_names):
        raise SystemExit("DLC copies do not match the recorded skirmish")
    compare(memory, launch(root, "play", dlc_names[0]))
    extras = {"First.SC2Replay": 1, "Ninth.SC2Replay": 9}
    for copy, beats in extras.items():
        prefix = (root / copy).read_bytes()
        if not early_source.startswith(prefix) or not prefix.endswith(struct.pack("<BHI", 0, 7, 1) * beats):
            raise SystemExit("Save Replay did not end on a complete beat")
        compare(memory[:beats+1], launch(root, "play", copy))
    # The wire format allows a single advance to cover several beats.
    grouped = "Grouped.SC2Replay"
    first = (root / "First.SC2Replay").read_bytes()
    fixture(root / grouped, first[:-7] + struct.pack("<BHI", 0, 7, 9))
    compare(memory[:10], launch(root, "play", grouped))
    no_team = "NoTeam.SC2Replay"
    unassigned = launch(root, "noteam", no_team)
    if len(unassigned) != 101 or (root / no_team).read_bytes() != (root / "NoTeamCopy.SC2Replay").read_bytes():
        raise SystemExit("Incomplete unassigned team recording")
    compare(unassigned, launch(root, "play", no_team))
    print("Controller unassigned team matched all 100 ticks")
    expected = before | {root / entry for entry in (name, "MenuCopy.SC2Replay", "Manual.SC2Replay",
                                                     *extras, *dlc_names, grouped, no_team, "NoTeamCopy.SC2Replay")}
    if set(root.iterdir()) != expected:
        raise SystemExit("Unexpected replay or profile output")
    print("Menu skirmish, collision and memory-only recording matched all 100 ticks")
    print("Early 1-beat and 9-beat recordings and grouped advance ended at their exact limits")


def check(root, multi):
    stage(root)
    (root / "profile").mkdir()
    (root / "Folder.SC2Replay").mkdir()
    fixture(root / "Invalid.name.SC2Replay", b"period")
    fixture(root / "Empty.SC2Replay", b"")
    fixture(root / "profile" / "Private.SC2Replay", b"nested")
    launch(root, "browse", "")
    name = "Teams.SC2ReplayDLC" if multi else "Battle.SC2Replay"
    marker = root / "Taken.SC2Replay"
    fixture(marker, b"unrelated")
    baseline = launch(root, "multi" if multi else "record", name)
    data = (root / name).read_bytes()
    header = verify_wire(data, 3 if multi else 2)
    if marker.read_bytes() != b"unrelated" or len(baseline) != 486:
        raise SystemExit("Reserved file changed or incomplete recording")
    compare(baseline, launch(root, "play", name))
    # The browser selects the active suffix even with an identical stem.
    duplicate = root / ("Teams.SC2Replay" if multi else "Battle.SC2ReplayDLC")
    fixture(duplicate, b"unrelated")
    before = set(root.iterdir())
    compare(baseline, launch(root, "browse", name))
    if set(root.iterdir()) != before or duplicate.read_bytes() != b"unrelated" or marker.read_bytes() != b"unrelated":
        raise SystemExit("Replay browser changed the local files")
    if list((root / "profile").iterdir()) != [root / "profile" / "Private.SC2Replay"]:
        raise SystemExit("Replay browser accessed a profile")
    if (root / name).read_bytes() != data:
        raise SystemExit("Replay changed on read")
    partial = "Midpoint.SC2Replay"
    if not data.startswith((root / partial).read_bytes()):
        raise SystemExit("The in-progress copy differs from the recorded prefix")
    if not multi:
        compare(baseline[:291], launch(root, "play", partial))
        fixture(root / "Short.SC2Replay", data[:-1])
        fixture(root / "Foreign.SC2Replay", b"?" + data[1:])
        fixture(root / "BadFrame.SC2Replay", data[:-7] + b"\x00\x02\x00")
        launch(root, "reject", name)
        check_recording_end(root, header, baseline)
        check_menu(root)
        check_rule_selection(root)
        launch(root, "manage", name)
        pair = root / "Recycled Example.SC2ReplayDLC"
        moved = pair.with_suffix(".SC2Replay")
        if (moved.exists() or any(f.read_bytes() != data for f in
                                   (pair, Path(f"{moved}.stale"), Path(f"{moved}.recycled")))):
            raise SystemExit("The replay picker changed the wrong recording")
    print(f"{name} matched all {len(baseline)} frames")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    parser = argparse.ArgumentParser(description=__doc__)
    long_modes = parser.add_mutually_exclusive_group()
    long_modes.add_argument("--team-game", action="store_true", help="run a full replay with seven AI armies")
    long_modes.add_argument("--long-game", action="store_true", help="save and reopen at thirty simulated minutes")
    args = parser.parse_args()
    if args.long_game:
        with tempfile.TemporaryDirectory(prefix="extended-game-", dir=BUILD) as folder:
            check_long_game(Path(folder))
    elif args.team_game:
        with tempfile.TemporaryDirectory(prefix="team-replay-", dir=BUILD) as folder:
            check_team_game(Path(folder))
    else:
        for teams in (False, True):
            with tempfile.TemporaryDirectory(prefix="replay-", dir=BUILD) as folder:
                check(Path(folder), teams)
