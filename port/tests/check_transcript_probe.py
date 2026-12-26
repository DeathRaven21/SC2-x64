"""Compare a local PC replay trace, x64 --trace output and recorded sync packets."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import re
import struct
import sys

from check_opening_probe import require, uint

ZERO = "0" * 32


def digest(value):
    require(re.fullmatch(r"[0-9a-f]{32}", value), "Invalid sync field")
    return value


def reports(lines):
    # File rotation can put completed PC logs in a different order.
    result = {}
    for line in lines:
        fields = line.split()
        require(len(fields) == 3, "Incomplete PC beat")
        beat = uint(fields[0])
        require(beat not in result, f"Duplicate PC beat {beat}")
        result[beat] = digest(fields[1]), digest(fields[2])
    require(result and len(result) == max(result) + 1, "Missing PC beat")
    return result


def recorded(pc, native, reference, last):
    """Allow only the newly corrected CheckSync values to vary between captures."""
    require(len(pc) == len(native), "Different replay lengths")
    changed = 0
    previous = 0
    for beat in range(0, last + 1, 50):
        # CheckSync packets contain type, length, 16 report bytes and beat.
        packet = b"\x03\x17\x00" + bytes.fromhex(reference[beat][1]) + struct.pack("<I", beat)
        at = native.find(packet, previous)
        require(at >= 0 and native.count(packet) == 1, f"Missing or repeated sync packet {beat}")
        start = at + 3
        require(pc[previous:start] == native[previous:start], "Replay header or commands changed")
        changed += pc[start:start+16] != native[start:start+16]
        previous = start + 16
    require(pc[previous:] == native[previous:], "Replay commands changed at the end")
    return changed


def numbers(values):
    require(all(math.isfinite(float(v)) for v in values), "Non-finite observation")


def snapshots(lines, armies, ticks, metadata):
    # 'U' and 'X' are changes. Reconstitute the complete live population
    # before comparing, retaining only one tick from each file at a time.
    units, economy, touched = {}, {}, set()
    tick = 1
    for raw in lines:
        if raw.startswith(b"SC2BEAT "):
            fields = raw.decode("ascii").split()
            require(len(fields) == 6, "Incomplete x64 beat")
            _, index, time, stopped, running, final = fields
            require(uint(index) == len(metadata["beats"]), "Unexpected x64 beat")
            require(uint(time) == tick - 1, "Inconsistent x64 simulation clock")
            metadata["beats"].append((uint(time), uint(stopped), digest(running), digest(final)))
            continue
        if b"SC2REVERSE " in raw:
            metadata["playback"].append(raw.split(b"SC2REVERSE ", 1)[1].decode("ascii").strip())
        if raw.startswith((b"PC terminal ", b"PC sync ", b"PC replay steps ")):
            metadata["summary"].append(raw.decode("ascii").strip())
        if b"SC2WATCH " not in raw:
            continue
        fields = raw.split(b"SC2WATCH ", 1)[1].decode("ascii").strip().split()
        require(len(fields) >= 3 and uint(fields[1]) == tick <= ticks, f"Expected tick {tick}")
        tag, key = fields[0], uint(fields[2])
        if tag in ("U", "X"):
            require(key not in touched, f"Duplicate unit {key} at tick {tick}")
            touched.add(key)
            if tag == "U":
                require(len(fields) == 11 and 1 <= uint(fields[3]) <= armies, "Invalid unit")
                numbers(fields[5:10])
                uint(fields[10])
                units[key] = tuple(fields[3:])
            else:
                require(len(fields) == 3 and key in units, "Unknown unit removal")
                del units[key]
        elif tag == "E":
            require(len(fields) == 7 and 1 <= key <= armies and key not in economy
                    and fields[3] in ("0", "1"), f"Invalid army at tick {tick}")
            numbers(fields[4:])
            economy[key] = tuple(fields[3:])
        elif tag == "T":
            require(len(fields) == 3 and key == len(units), f"Invalid unit count at tick {tick}")
            require(len(economy) == armies, f"Missing army at tick {tick}")
            if tick == 1:
                require({int(v[0]) for v in units.values()} == set(economy),
                        "Opening population does not cover all armies")
            yield units, economy
            economy, touched = {}, set()
            tick += 1
        else:
            raise ValueError("Unknown simulation observation")
    require(tick == ticks + 1 and not economy and not touched, "Truncated unit transcript")


def metadata():
    return dict(beats=[], playback=[], summary=[])


def compare(pc_log, x64_log, reference, ticks, armies, finish, pc_file, x64_file):
    require(1 <= ticks <= 9999999 and 1 <= armies <= 8, "Invalid scenario length or seats")
    last = ticks + 1
    require(len(reference) > last, "Missing PC stop beat")
    left, right = metadata(), metadata()
    pc = snapshots(pc_log, armies, ticks, left)
    native = snapshots(x64_log, armies, ticks, right)
    differences = {"units": 0, "economy": 0, "beats": 0}
    first = {}
    count = 0
    for tick in range(1, ticks + 1):
        a, b = next(pc, None), next(native, None)
        require(a is not None and b is not None, "Missing simulation tick")
        count += len(a[0])
        for label, x, y in (("units", a[0], b[0]), ("economy", a[1], b[1])):
            if x != y:
                differences[label] += 1
                if label not in first:
                    key = min(k for k in x.keys() | y.keys() if x.get(k) != y.get(k))
                    first[label] = dict(tick=tick, id=key, pc=x.get(key), x64=y.get(key))
    require(next(pc, None) is None and next(native, None) is None, "Trailing observations")
    require(left["playback"] == ["playback", f"finishing {ticks} 0", f"done {ticks}"],
            "Incomplete PC replay session")
    require(not left["beats"] and len(right["beats"]) == last + 1, "Missing x64 stop beat")
    for i, (t, stopped, running, final) in enumerate(right["beats"]):
        require(t == min(i, ticks) and stopped == int(i == last), f"Wrong frame state at {i}")
        before, after = reference[i]
        require(before != ZERO and (after != ZERO) == (i % 50 == 0), f"Bad PC report at {i}")
        if (before, after) != (running, final):
            differences["beats"] += 1
            first.setdefault("beats", dict(beat=i, pc=[before, after], x64=[running, final]))
    # The PC UI can wait another few beats at the same stopped state.
    for i in range(last + 1, len(reference)):
        require(reference[i] == (reference[last][0], ZERO), "PC activity after stop")
    tail = 0 if finish == "victory" else 2
    stored = last - tail
    published = stored // 50 + 1
    summary = right["summary"]
    require(len(summary) == 3 and summary[0] == f"PC terminal frames {tail} tick {ticks} stopped 1",
            "Missing x64 terminal confirmation")
    require(summary[1].startswith(f"PC replay steps {stored}/{stored} ticks {ticks - tail//2} "
                                  f"opening 1 paused 0 stopped {int(not tail)} "),
            "Unexpected recorded frame count")
    require(summary[2] == f"PC sync matched {published} different 0 total {published} first -1 notices 0",
            "Recorded sync checks did not all pass")
    changed = recorded(pc_file, x64_file, reference, stored)
    return dict(status="different" if first else "match", ticks=ticks, armies=armies,
                frames=last+1, stopped=last, pc_idle=len(reference)-last-1, terminal_frames=tail,
                reports=published, corrected_reports=changed, unit_samples=count,
                army_samples=armies*ticks, differences=differences, first=first,
                pc_recording=hashlib.sha256(pc_file).hexdigest(),
                x64_recording=hashlib.sha256(x64_file).hexdigest())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("pc_log", "pc_beats", "x64_log", "pc_replay", "x64_replay"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--ticks", type=int, default=7017)
    parser.add_argument("--armies", type=int, default=8)
    parser.add_argument("--finish", choices=("victory", "cutoff"), default="victory")
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    try:
        with args.pc_beats.open(encoding="ascii") as file:
            reference = reports(file)
        with args.pc_log.open("rb") as pc, args.x64_log.open("rb") as native:
            result = compare(pc, native, reference, args.ticks, args.armies, args.finish,
                             args.pc_replay.read_bytes(), args.x64_replay.read_bytes())
        text = json.dumps(result, sort_keys=True, indent=2)
        if args.report:
            with args.report.open("x", encoding="utf-8") as file:
                file.write(text + "\n")
        print(text)
        return int(result["status"] != "match")
    except (OSError, ValueError) as error:
        print(error, file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
