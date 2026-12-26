"""Compare the supplied Seton's Clutch match via the PC game's Lua recorder.

Build tests/port_skirmishprobe.cpp with the same flags and libraries as
port_rulesdata.cpp, then run this script with --output build/private-probe.
Choose a new folder. Keep the recording and generated traces local.
"""
import argparse
from collections import Counter, defaultdict
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile

from check_skirmish import BUILD, stage
from check_skirmish_recording import compare, parse, stopped

ENGINE = Path(__file__).resolve().parents[2]
PROBE = ENGINE / "tools/probes/recorder.lua"
REFERENCE = ENGINE.parent / "recordings/live_mp001_ai2_dec02.log"
PROBE_HASH = "234f827cf5ab891c63322da0f81e0a4821347402386bd1d53aacdfaaa1c8666c"
REFERENCE_HASH = "51ba27a859f5deb3d18fc90c12adf8a6a3fc5b14836ce3a04727d6324d21da30"


def audit(text):
    """Validate the callback cadence, unit states and first-seen/gone markers."""
    if text.count("REC START") != 1 or "REC START every 10 ticks, tick 609\n" not in text:
        raise ValueError("Unexpected recorder start")
    economy, units = parse(text)
    # WaitTicks(10) yields observations nine ticks apart in the original.
    # This must come from the scheduler rather than a list of target ticks.
    ticks = range(609, (stopped(text) or 8880) + 1, 9)
    if list(economy) != [(tick, side) for tick in ticks for side in (1, 2)]:
        raise ValueError("Missing or out-of-order Lua sample")
    born, gone = defaultdict(dict), defaultdict(set)
    states = {1: Counter(), 2: Counter()}
    for line in text.splitlines():
        row = line.partition("REC ")[2].split()
        if not row or row[0] in ("START", "STOP", "E"):
            continue
        kind = row[0]
        if len(row) != {"N": 5, "D": 3, "U": 11}.get(kind) or int(row[1]) not in ticks:
            raise ValueError("Invalid Lua recorder row")
        tick = int(row[1])
        if kind == "D":
            uid = int(row[2])
            if uid in gone[tick]:
                raise ValueError("Duplicate disappearance")
            gone[tick].add(uid)
            continue
        side, uid = map(int, row[2:4])
        if side not in states:
            raise ValueError("Unknown recorder army")
        if kind == "N":
            if uid in born[tick]:
                raise ValueError("Duplicate appearance")
            born[tick][uid] = side, row[4]
        else:
            # Building and Busy both emit Bu. Preserve the literal tag.
            if not re.fullmatch(r"\.|(?:Mo|Bu|At|Up|Re|Gu|Pa|Id)+", row[-1]):
                raise ValueError("Invalid unit-state tag")
            states[side][row[-1]] += 1
    previous, seen, contacts = {}, set(), {}
    reused = 0
    for tick in ticks:
        current = {}
        for side in (1, 2):
            for uid, row in units.get((tick, side), {}).items():
                if uid in current:
                    raise ValueError("One entity in two armies")
                current[uid] = side, row[0]
                if side == 1 and uid in (0, 1, 2) and row[3] != row[4]:
                    contacts.setdefault(uid, dict(tick=tick, hp=row[3], max_hp=row[4]))
        new = current.keys() - previous.keys()
        if (born[tick] != {uid: current[uid] for uid in new}
                or gone[tick] != previous.keys() - current.keys()):
            raise ValueError(f"Unit appearance or disappearance inconsistent at {tick}")
        reused += len(new & seen)
        seen.update(current)
        previous = current
    return dict(samples=len(ticks), appearances=sum(map(len, born.values())),
                disappearances=sum(map(len, gone.values())), reused_ids=reused,
                state_tags=states, first_damage=contacts,
                commander_gone=next((t for t in ticks if 0 in gone[t]), None))


def run(exe, folder, active):
    env = os.environ.copy()
    for key in ("USERPROFILE", "HOME", "APPDATA", "LOCALAPPDATA", "TEMP", "TMP"):
        env[key] = str(folder)
    result = subprocess.run([exe, "--ai" if active else "--idle"], cwd=folder, env=env,
                            capture_output=True, timeout=900, creationflags=subprocess.CREATE_NO_WINDOW)
    data = result.stdout.decode("utf-8").replace("\r\n", "\n")
    if (result.returncode or result.stderr or
            not data.rstrip().endswith(f"finished {stopped(data) or 8880} callback_errors 0 fatal 0")):
        raise RuntimeError(f"Recorder failed ({result.returncode}): {result.stderr[-500:]!r} {data[-250:]}")
    return data


def check(exe, output):
    exe = exe.resolve()
    script = PROBE.read_bytes().replace(b"\r\n", b"\n")
    original = REFERENCE.read_bytes()
    if hashlib.sha256(script).hexdigest() != PROBE_HASH or hashlib.sha256(original).hexdigest() != REFERENCE_HASH:
        raise ValueError("Expected the supplied Lua recorder and unmodified PC reference log")
    pc = original.decode("utf-8").replace("\r\n", "\n")
    output.mkdir(parents=True)
    with tempfile.TemporaryDirectory(prefix="stage-", dir=output) as temp:
        folder = Path(temp)
        stage(folder)
        (folder / "recorder.lua").write_bytes(script)
        idle = run(exe, folder, False)
        active = run(exe, folder, True)
    report = compare(pc, idle, active)
    report["reference_sha256"] = REFERENCE_HASH
    report["probe_sha256"] = PROBE_HASH
    report["player_sha256"] = hashlib.sha256(exe.read_bytes()).hexdigest()
    report["lua"] = {name: audit(data) for name, data in (("pc", pc), ("idle", idle), ("ai", active))}
    for name, data in (("idle", idle), ("ai", active)):
        raw = data.encode("utf-8")
        (output / (name+".log")).write_bytes(raw)
        report["lua"][name]["trace_sha256"] = hashlib.sha256(raw).hexdigest()
    (output / "probe.json").write_text(json.dumps(report, indent=2, sort_keys=True)+"\n", encoding="utf-8")
    print("PC and x64 first damage", report["pc_damage"], report["x64_damage"])
    print("PC and x64 commander absent", report["pc_loss"], report["x64_loss"])
    print("AI observations only. PC seed, difficulty and command stream are unavailable.")
    if any(report[name]["first"] is not None for name in ("idle_roster", "idle_economy")):
        raise SystemExit("Passive PC control mismatch")
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", type=Path, default=BUILD / "port64_skirmishprobe.exe")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    check(args.runner, args.output)
