"""Resume eight whole-world checkpoints inside the shipped AI scenario.

Run python -B tests/check_world.py after building rulesdata. Each run starts
a new process. Each checkpoint loads a separate VM and a new effect manager.
The C++ test checks ring order, attachment identity and texture sharing.
All eight compare clocks, commands and the random stream with uninterrupted
play for twenty beats. Early restores match its poses as well. Late restores
advance a hundred beats. A reload can change movement, so compare restored
positions bit for bit across independent processes.
"""

import argparse
import itertools
from pathlib import Path
import re
import subprocess
import tempfile

from check_skirmish import BUILD, stage


TICKS = [1, 25, 100, 500, 1000, 1500, 2000, 4000]
RESUME_TO = [(tick, tick + (20 if tick <= 100 else 100)) for tick in TICKS]
POSITIONS = re.compile(r"world positions (\d+) \d+ \d+ \d+(?: [0-9a-f]+(?:/[0-9a-f]+){3})*")
EFFECTS = re.compile(r"world effects (\d+) emitters (\d+) trails (\d+) beams (\d+) textures (\d+)")
CHECKPOINT = re.compile(r"world restored tick (\d+) entities (\d+) commands (\d+)")
RESUMED = re.compile(r"world resumed ticks (\d+) (\d+)")


def exercise(root, repeats, executable):
    reference = None
    for i in range(repeats):
        run = subprocess.run([executable, "--skirmish-world"], cwd=root,
                             capture_output=True, timeout=180)
        output = run.stdout.decode("utf-8", errors="replace").splitlines()
        errors = run.stderr.decode("utf-8", errors="replace").splitlines()
        if run.returncode or any(line.startswith("callback ") for line in errors):
            print(*errors, sep="\n")
            raise RuntimeError(f"World run {i + 1} failed, exit {run.returncode:#x}")
        restored = [match for line in output if (match := CHECKPOINT.fullmatch(line))]
        if [int(m[1]) for m in restored] != TICKS or not all(int(m[2]) for m in restored):
            raise RuntimeError("Missing or empty world checkpoint")
        effects = [m for line in output if (m := EFFECTS.fullmatch(line))]
        if [int(m[1]) for m in effects] != TICKS:
            raise RuntimeError("Missing world effect checkpoint")
        if not all(any(int(m[field]) for m in effects) for field in (2, 4, 5)):
            raise RuntimeError("World did not exercise emitters, beams and textures")
        resumed = [match for line in output if (match := RESUMED.fullmatch(line))]
        if [(int(m[1]), int(m[2])) for m in resumed] != RESUME_TO:
            raise RuntimeError("Restored game did not advance the expected beats")
        positions = [int(m[1]) for line in output if (m := POSITIONS.fullmatch(line))]
        if positions != [t for start, stop in RESUME_TO for t in range(start + 1, stop + 1)]:
            raise RuntimeError("Missing or malformed restored movement sample")
        if not output or output[-1] != f"finished {RESUME_TO[-1][1]} callback_errors 0 fatal 0":
            raise RuntimeError("Original simulation did not finish after the last restore")
        if reference is None:
            for checkpoint, result, ring in zip(restored, resumed, effects):
                print(checkpoint[0], "effects", sum(int(ring[n]) for n in (2, 3, 4)),
                      "advanced to", result[2])
            print(output[-1])
            reference = run.stdout
        elif run.stdout != reference:
            for expected, actual in itertools.zip_longest(
                    reference.splitlines(), run.stdout.splitlines(), fillvalue=b""):
                if expected == actual:
                    continue
                print("First difference on", expected[:24])
                for a, b in itertools.zip_longest(expected.split(), actual.split()):
                    if a != b:
                        print("Expected", a, "received", b)
                        break
                break
            raise RuntimeError(f"World run {i + 1} diverged")
    print(f"World continuations passed in {repeats} run(s)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repeat", type=int, default=2)
    args = parser.parse_args()
    if args.repeat < 1:
        parser.error("--repeat must be positive")
    with tempfile.TemporaryDirectory(dir=BUILD) as folder:
        root = Path(folder)
        stage(root)
        exercise(root, args.repeat, BUILD / "port64_rulesdata.exe")


if __name__ == "__main__":
    main()
