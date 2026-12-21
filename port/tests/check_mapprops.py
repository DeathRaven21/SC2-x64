"""Compare v4 map prop records and the game's five density settings."""
from contextlib import ExitStack
import struct
import subprocess

from check_mapobjects import BUILD, checked_data, inputs


def omitted(index, setting):
    return (False, index % 4 == 0, index % 2 == 0, index % 4 != 0, True)[setting]


def records(data):
    slots, raw = checked_data(data)
    slots = set(slots)
    version, count, table = struct.unpack_from("<III", raw)
    if version != 4 or (count and (8 not in slots or table + 44 * count > len(raw))):
        raise ValueError("unexpected map prop table")
    for start in range(table, table + 44 * count, 44):
        if start + 32 not in slots:
            raise ValueError("missing prop name relocation")
        name = struct.unpack_from("<I", raw, start + 32)[0]
        label = raw[name:raw.index(b"\0", name)]
        yield label, raw[start:start+32], not raw[start + 40] & 1


def compare():
    maps = byte_count = 0
    labels = set()
    totals = [0] * 5
    with ExitStack() as stack:
        binaries = [stack.enter_context(subprocess.Popen(
            [str(BUILD / f"{arch}_mapprops.exe"), "--maps"], cwd=BUILD,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)) for arch in ("port64", "orig32")]
        for archive, item, data in inputs():
            props = list(records(data))
            trace = bytearray()
            for level in range(5):
                trace.extend(omitted(i, level) for i in range(8))
                keep = [p for i, p in enumerate(props) if not omitted(i, level)]
                totals[level] += len(keep)
                trace.extend(struct.pack("<I", len(keep)))
                for name, values, flag in keep:
                    trace.extend(name)
                    trace.append(0)
                    trace.extend(values)
                    trace.append(flag)
                    labels.add(name.lower())
            for proc in binaries:
                proc.stdin.write(struct.pack("<I", len(data)))
                proc.stdin.write(data)
                proc.stdin.flush()
                result = proc.stdout.read(len(trace))
                if result != trace:
                    raise ValueError(f"{proc.args[0]} differs on {archive} {item}")
            maps += 1
            byte_count += len(trace)
        for proc in binaries:
            proc.stdin.close()
            if proc.stdout.read(1) or proc.wait():
                raise RuntimeError(f"{proc.args[0]} failed")
    if not maps or not totals[0]:
        raise ValueError("no map prop records found")
    print(f"Matched {maps} maps, {len(labels)} distinct prop names, "
          f"{totals} records by density, {byte_count:,} bytes")


if __name__ == "__main__":
    compare()
