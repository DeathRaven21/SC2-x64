"""Compare the sequence of SC2 final simulation checksums for two single-match logs."""
import argparse
import itertools
import re
import sys

PREFIX = b"final checksum:"
FINAL = re.compile(rb"\bbeat\s+(-?\d+)\s+final checksum:\s+([a-fA-F0-9]{32})(?!\w)")


def checksums(lines, name):
    previous = None
    for line_no, line in enumerate(lines, 1):
        if PREFIX not in line:
            continue
        match = FINAL.search(line)
        if not match:
            raise ValueError(f"{name} line {line_no} has a malformed checksum")
        beat = int(match[1])
        if previous is not None and beat <= previous:
            raise ValueError(f"{name} line {line_no} repeats or reverses beat order at {beat}")
        previous = beat
        yield beat, match[2].decode("ascii").lower()


def compare(original, port):
    count = 0
    for pair in itertools.zip_longest(checksums(original, "original"), checksums(port, "port")):
        if pair[0] != pair[1]:
            raise ValueError(f"after {count} matches, original {pair[0]}, port {pair[1]}")
        count += 1
    if count == 0:
        raise ValueError("no final simulation checksums in either log")
    return count


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original")
    parser.add_argument("port")
    args = parser.parse_args()
    try:
        with open(args.original, "rb") as original, open(args.port, "rb") as port:
            print(f"Matched {compare(original, port)} recorded simulation checksums")
    except (OSError, ValueError) as exc:
        print(exc, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
