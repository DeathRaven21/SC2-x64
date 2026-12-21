"""Exercise stock skirmish saves with a hidden Direct3D 9 device.

The local commander is selected on the player side for every capture. The
camera and health bar settings are test inputs. All positions, poses, armies
and health values come from live player frames, without scripted placements.
"""
import argparse
import hashlib
import math
from pathlib import Path
import struct
import subprocess
import tempfile

from check_savefiles import inspect_file
from check_shaderbuild import BUILD, DATA, bundle
from check_skirmish import stage


CAPTURES = {
    0: (4000, 4001, 4100, 4101, 4200, 4300),
    4000: (4001, 4100, 4101, 4200, 4330),
    4100: (4101, 4200, 4360),
}


def session(executable, folder, start):
    """Run each side of the checkpoint in its own process."""
    if start:
        inspect_file(folder / f"test-view-{start}.sav")
    process = subprocess.run([executable, DATA, folder / "effects.scd", str(start)],
                             cwd=folder, capture_output=True, timeout=240)
    lines = process.stdout.decode(errors="replace").splitlines()
    errors = process.stderr.decode(errors="replace")
    if process.returncode or any(s.startswith("callback ") for s in errors.splitlines()):
        raise RuntimeError(f"Run from {start} failed ({process.returncode:#x})\n"
                           + "\n".join(lines[-10:]) + "\n" + errors)
    samples = {}
    sources = {}
    completed = []
    counts = {}
    for line in lines:
        parts = line.split()
        if line.startswith("visible "):
            _, tick, entity, *fields = parts
            key = int(tick), int(entity)
            if key in samples or len(fields) != 10:
                raise RuntimeError(f"Invalid mesh sample {line}")
            sample = tuple(map(float, fields))
            if not all(map(math.isfinite, sample)) or sample[-1] <= 0:
                raise RuntimeError(f"Missing pose or invalid transform {line}")
            samples[key] = sample
        elif line.startswith("source "):
            _, tick, entity, actor = parts
            sources[int(tick), int(entity)] = int(actor)
        elif line.startswith("live rendered "):
            if parts[3] != "units" or parts[5] != "models" or int(parts[6]) < int(parts[4]):
                raise RuntimeError(f"Incomplete render counts {line}")
            counts[int(parts[2])] = int(parts[4])
        elif line.startswith("game completed "):
            completed.append(tuple(map(int, parts[2:])))
    if len(completed) != 1 or completed[0][0] != start:
        raise RuntimeError(f"No final score from {start}")
    if tuple(counts) != CAPTURES[start] or samples.keys() != sources.keys():
        raise RuntimeError(f"Incomplete frame stream from {start}")
    frames = {}
    for tick, count in counts.items():
        actors = {sources[key]: value for key, value in samples.items() if key[0] == tick}
        if len(actors) != count or 0 not in actors:
            raise RuntimeError(f"Missing player or enemy units at {tick}")
        frames[tick] = actors
    print(f"Start {start} reached victory at {completed[0][2]}, "
          f"{sum(counts.values())} visible units in {len(frames)} frames")
    return completed[0], frames


def verify(executable, output):
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="savedview_") as private:
        root = Path(private)
        stage(root)
        bundle(root, False)
        runs = {start: session(executable, root, start) for start in CAPTURES}
        for previous, start in ((0, 4000), (4000, 4100)):
            tick = start + 1
            before = runs[previous][1][tick]
            after = runs[start][1][tick]
            if before.keys() != after.keys() or any(before[k][7:] != after[k][7:] for k in before):
                raise RuntimeError(f"Actor identity, health, LOD or bone count changed at {tick}")
            # The navigation agent is initialized afresh at load. Report
            # displacement at the first beat instead of assuming lockstep.
            shift = [math.dist(before[k][:3], after[k][:3]) for k in before]
            print(f"Tick {tick} matched {len(before)} actors, maximum position change {max(shift):.6f}")
        images = {}
        for start, ticks in CAPTURES.items():
            for tick in ticks:
                name = f"view-{start}-{tick}.png"
                data = (root / name).read_bytes()
                if data[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack_from(">II", data, 16) != (1280, 720):
                    raise RuntimeError(f"Invalid rendered frame {name}")
                images[name] = hashlib.sha256(data).hexdigest()
                if output:
                    with (output / name).open("xb") as target:
                        target.write(data)
        return runs, images


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, default=BUILD / "port64_savedview.exe")
    parser.add_argument("--output", type=Path, help="New directory for PNG captures from the first run")
    parser.add_argument("--repeat", type=int, default=1, help="Compare successive runs on this device")
    args = parser.parse_args()
    if args.repeat < 1:
        parser.error("repeat must be positive")
    if args.output:
        args.output.mkdir()
    first = verify(args.exe.resolve(), args.output)
    for _ in range(1, args.repeat):
        current = verify(args.exe.resolve(), None)
        if first[0] != current[0]:
            raise RuntimeError("Repeat changed model samples or completion ticks")
        if first[1] != current[1]:
            raise RuntimeError("Repeat changed frame pixels on the same device")
    print(f"Verified {len(first[1])} frames across {args.repeat} runs")


if __name__ == "__main__":
    main()
