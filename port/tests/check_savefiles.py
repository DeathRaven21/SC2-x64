"""Write complete game saves and resume them in fresh processes.

Run python -B tests/check_savefiles.py after building rulesdata. A private
temporary directory holds the supplied scenario, scripts, models and test
saves, including a second save made from a restored match. No player profile or installed save directory is used.
"""

import argparse
from pathlib import Path
import re
import struct
import subprocess
import tempfile

from check_skirmish import BUILD, stage
from check_world import POSITIONS, RESUME_TO, TICKS


HEADER = re.compile(r"game (saved|loaded) (\d+) (\d+) (\d+)")
RESUMED = re.compile(r"game resumed (\d+) (\d+)")
PRODUCT = bytes.fromhex("3ab442fa151f704fb08f3e7c025bbc68")


def run(root, executable, operation, *args):
    proc = subprocess.run([executable, "--skirmish-" + operation, *args], cwd=root,
                          capture_output=True, timeout=240)
    output = proc.stdout.decode("utf-8", errors="replace").splitlines()
    errors = proc.stderr.decode("utf-8", errors="replace")
    if proc.returncode or any(line.startswith("callback ") for line in errors.splitlines()):
        print(errors)
        raise RuntimeError(f"{operation} process exited with code {proc.returncode:#x}")
    return output


def inspect_file(path):
    size = path.stat().st_size
    with path.open("rb") as stream:
        block = stream.read(0x2028)
    if size <= len(block) or len(block) != 0x2028:
        raise RuntimeError(f"Empty game save {path}")
    signature, version, header, payload, preview, product = struct.unpack_from("<4sIIQI16s", block)
    if (signature, version, header, product) != (b"RGMH", 1, len(block), PRODUCT):
        raise RuntimeError(f"Incorrect save header {path}")
    if (preview and header + payload + preview != size) or (not preview and payload):
        raise RuntimeError(f"Invalid save lengths {path}")
    if path.with_suffix(".sav.NEW").exists():
        raise RuntimeError(f"Unpublished save {path}")
    return size


def exercise(root, repeats, executable):
    output = run(root, executable, "write")
    saved = [m.groups()[1:] for line in output if (m := HEADER.fullmatch(line)) and m[1] == "saved"]
    before = [line for line in output if POSITIONS.fullmatch(line)]
    if [int(item[0]) for item in saved] != TICKS or len(before) != len(TICKS):
        raise RuntimeError("Missing checkpoint from save process")
    total = sum(inspect_file(root / f"test-checkpoint-{tick}.sav") for tick in TICKS)
    print(f"Wrote {len(saved)} saves totaling {total:,} bytes")
    # The record-level fixture restores the same skirmish without passing
    # through the game header, client factory or user selection records.
    baseline = [line for line in run(root, executable, "world") if POSITIONS.fullmatch(line)]
    if len(baseline) != sum(stop - start for start, stop in RESUME_TO):
        raise RuntimeError("Missing simulation-only comparison samples")
    reference = None
    for index in range(repeats):
        # Each checkpoint must be able to initialize the registry on its own.
        output = []
        for tick in TICKS:
            output.extend(run(root, executable, "read", str(tick)))
        loaded = [m.groups()[1:] for line in output if (m := HEADER.fullmatch(line)) and m[1] == "loaded"]
        if loaded != saved:
            raise RuntimeError(f"Restored entity or command counts differ on run {index + 1}")
        steps = [(int(m[1]), int(m[2])) for line in output if (m := RESUMED.fullmatch(line))]
        if steps != RESUME_TO:
            raise RuntimeError(f"Missing resumed checkpoint on run {index + 1}")
        samples = [m for line in output if (m := POSITIONS.fullmatch(line))]
        expected = [t for start, stop in RESUME_TO for t in range(start, stop + 1)]
        if [int(m[1]) for m in samples] != expected:
            raise RuntimeError("Incomplete position trace")
        current = [m[0] for m in samples]
        if [m[0] for m in samples if int(m[1]) in TICKS] != before:
            raise RuntimeError("Restored positions, RNG or command state differ from the saved world")
        resumed = [m[0] for m in samples if int(m[1]) not in TICKS]
        if resumed != baseline:
            first = next(a.split()[2] for a, b in zip(resumed, baseline) if a != b)
            raise RuntimeError(f"File and simulation-only restores differ at tick {first}")
        if reference is not None and current != reference:
            first = next(t for t, a, b in zip(expected, reference, current) if a != b)
            raise RuntimeError(f"Reload {index + 1} diverged at tick {first}")
        reference = current
        print(f"Reload {index + 1} passed {len(samples)} samples through tick {steps[-1][1]}")


# A match publishing frames throughout follows a different path from
# the eight checkpoints without a player. Compare independently restarted
# copies at each position. Victory timing can change after a reload.
COMPLETED = re.compile(r"game completed (\d+) (\d+) (\d+) (\d+)")
FRAME = re.compile(r"live frame (\d+) (\d+) (\d+) ([01])")


def outcome(lines, start):
    result = [tuple(map(int, m.groups())) for line in lines if (m := COMPLETED.fullmatch(line))]
    if len(result) != 1:
        raise RuntimeError(f"Missing victory after tick {start}")
    initial, defeated, victory, stopped = result[0]
    if initial != start or not start < defeated <= victory < stopped:
        raise RuntimeError(f"Out-of-order game result {result}")
    return result[0]


MOTION = re.compile(r"motion (\d+)(?: [0-9a-f]+(?:/[0-9a-f]{8}){6})+")
NAVIGATORS = re.compile(r"navigators (\d+) (\d+) moving (\d+)")


def checkpoint(lines, tick, action):
    counts = [m.groups()[2:] for line in lines if (m := HEADER.fullmatch(line))
              and m[1] == action and int(m[2]) == tick]
    trace = [m[0] for line in lines if (m := POSITIONS.fullmatch(line)) and int(m[1]) == tick]
    motion = [m[0] for line in lines if (m := MOTION.fullmatch(line)) and int(m[1]) == tick]
    agents = [m for line in lines if (m := NAVIGATORS.fullmatch(line)) and int(m[1]) == tick]
    if len(counts) != 1 or len(trace) != 1 or len(motion) != 1 or len(agents) != 1:
        raise RuntimeError(f"Incomplete {action} checkpoint at tick {tick}")
    total, moving = map(int, agents[0].groups()[1:])
    if not total or moving > total or (action == "loaded" and moving) or (action == "saved" and not moving):
        raise RuntimeError(f"Unexpected steering state at {action} tick {tick}")
    print(f"{action} tick {tick} with {moving} of {total} navigators moving")
    return counts[0], trace[0], motion[0], total


def play_to_victory(root, repeats, executable):
    original = run(root, executable, "write-live")
    source = outcome(original, 0)
    print(f"Live match reached victory at {source[2]} and stopped at {source[3]}")
    first = checkpoint(original, 4000, "saved")
    inspect_file(root / "test-view-4000.sav")
    reference = {}
    for index in range(repeats):
        previous = first
        for tick in (4000, 4100):
            lines = run(root, executable, "read-live", str(tick))
            if checkpoint(lines, tick, "loaded") != previous:
                raise RuntimeError(f"Live save state changed at tick {tick}")
            result = outcome(lines, tick)
            frames = [tuple(map(int, m.groups())) for line in lines if (m := FRAME.fullmatch(line))]
            expected = list(range(tick + 1, result[-1] + 1)) + [result[-1]]
            if ([f[0] for f in frames] != expected or any(f[3] for f in frames[:-1])
                    or not frames[-1][3] or any(f[2] <= 0 for f in frames)):
                raise RuntimeError(f"Incomplete frame sequence from tick {tick}")
            if reference.setdefault(tick, (result, frames)) != (result, frames):
                raise RuntimeError(f"Frame counts or victory changed after reload from tick {tick}")
            print(f"Live reload {index + 1} from {tick} reached victory at {result[2]} "
                  f"and stopped at {result[3]}")
            if tick == 4000:
                previous = checkpoint(lines, 4100, "saved")
                inspect_file(root / "test-view-4100.sav")
        # Each new 4000 run must produce the next file itself.
        (root / "test-view-4100.sav").rename(root / f"test-view-4100-run-{index + 1}.sav")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repeat", type=int, default=2)
    args = parser.parse_args()
    if args.repeat < 1:
        parser.error("--repeat must be positive")
    with tempfile.TemporaryDirectory(dir=BUILD) as folder:
        root = Path(folder)
        stage(root)
        executable = BUILD / "port64_rulesdata.exe"
        exercise(root, args.repeat, executable)
        play_to_victory(root, args.repeat, executable)


if __name__ == "__main__":
    main()
