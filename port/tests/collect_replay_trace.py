"""Save completed PC /synclog entries before the original game rotates them."""
import argparse
from pathlib import Path
import re
import sys
import time

from check_opening_probe import require

FINAL = re.compile(rb"beat (\d+) final checksum: ([a-fA-F0-9]{32})(?:\s|$)")
ACTIVE = re.compile(rb"Sync start:\s+([a-fA-F0-9]{32})")


def completed(path):
    # Publication can log additional cleanup work between the two markers.
    try:
        with path.open("rb") as stream:
            offset = max(0, stream.seek(0, 2) - 16384)
            stream.seek(offset)
            text = stream.read()
            end = FINAL.search(text)
            if not end:
                return None
            active = ACTIVE.findall(text, 0, end.start())
            if not active and offset:
                stream.seek(0)
                active = ACTIVE.findall(stream.read(offset + end.start()))
    except (FileNotFoundError, PermissionError):
        return None
    require(active, f"No running sync in {path.name}")
    beat = int(end[1])
    require(int(path.stem[4:]) == beat, f"Beat number mismatch in {path.name}")
    return beat, active[-1].decode().lower(), end[2].decode().lower()


def collect(root, output, last, seconds):
    require(root.is_dir() and 1 <= last <= 10000000 and 0 < seconds <= 86400,
            "Provide a dedicated session directory, final beat and bounded timeout")
    seen = set()
    deadline = time.monotonic() + seconds
    with output.open("x", encoding="ascii") as out:
        while True:
            for path in root.rglob("beat*.log"):
                if path in seen or not re.fullmatch(r"beat[0-9]+", path.stem):
                    continue
                row = completed(path)
                if row is None:
                    continue
                seen.add(path)
                print(*row, file=out)
            out.flush()
            if any(p.stem == f"beat{last:05}" for p in seen):
                break
            require(time.monotonic() < deadline, "Timed out before final beat")
            time.sleep(0.75)
    from check_transcript_probe import reports
    with output.open(encoding="ascii") as data:
        values = reports(data)
    require(last in values, "No stopped frame")
    return len(values)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--last", type=int, default=7018)
    parser.add_argument("--timeout", type=float, default=2400)
    args = parser.parse_args()
    try:
        print(collect(args.directory, args.output, args.last, args.timeout), "completed beats")
        return 0
    except (OSError, ValueError) as error:
        print(error, file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
