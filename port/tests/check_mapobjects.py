"""Compare v4 map marker records and both directions of every graph edge."""
from contextlib import ExitStack
import struct
import subprocess
import zipfile

from check_mapdata import BUILD, GAME, checked_data


def expected(data):
    pointers, raw = checked_data(data)
    pointers = set(pointers)

    def word(pos):
        return struct.unpack_from("<I", raw, pos)[0]

    def array(offset, count, stride):
        start = word(offset)
        if count and (offset not in pointers or start + count * stride > len(raw)):
            raise ValueError("map record array outside section")
        return range(start, start + count * stride, stride)

    def name(offset):
        if offset not in pointers:
            raise ValueError("unrelocated label")
        start = word(offset)
        return raw[start:raw.index(b"\0", start)]

    if len(raw) < 28 or word(0) != 4:
        raise ValueError("expected map objects version 4")
    markers = [(name(p), raw[p+20:p+32]) for p in array(16, word(12), 36)]
    endpoints = []
    trees = {}
    for graph in array(24, word(20), 12):
        count = word(graph + 4)
        if not count:
            continue
        tree = trees.setdefault(name(graph), {})
        for pair in array(graph + 8, count, 8):
            a, b = struct.unpack_from("<II", raw, pair)
            if a >= len(markers) or b >= len(markers):
                raise ValueError("edge outside marker table")
            endpoints.extend((markers[a], markers[b]))
            for origin, target in ((a, b), (b, a)):
                key, coords = markers[origin]
                tree.setdefault(key, (coords, []))[1].append(markers[target][0])

    # Use the byte order observed in the x86 typed fields and the native
    # traces. Sorted dictionary keys match the original ordered maps.
    trace = bytearray(struct.pack("<f", 10.0))
    labels = 0

    def append_name(key):
        nonlocal labels
        trace.extend(key)
        trace.append(0)
        labels += 1

    for kind in range(11):
        items = {8: endpoints, 10: markers}.get(kind, ())
        trace.extend(struct.pack("<II", kind, len(items)))
        for key, coords in items:
            trace.extend(coords)
            append_name(key)
    nodes = edges = 0
    for graph, tree in sorted(trees.items()):
        append_name(graph)
        append_name(graph)
        for key, (coords, adjacent) in sorted(tree.items()):
            nodes += 1
            append_name(key)
            append_name(key)
            trace.extend(coords)
            trace.extend(bytes(20))
            trace.extend(struct.pack("<I", len(adjacent)))
            for other in adjacent:
                edges += 1
                append_name(other)
    digest = 14695981039346656037
    for byte in trace:
        digest = ((digest ^ byte) * 1099511628211) & 0xffffffffffffffff
    counts = (len(markers), len(endpoints), len(trees), nodes, edges, labels)
    return counts, " ".join(map(str, counts)) + f" {digest:016x}"


def inputs():
    for path in sorted((GAME / "gamedata").glob("*.scd")):
        if not zipfile.is_zipfile(path):
            continue
        with zipfile.ZipFile(path) as archive:
            for entry in archive.infolist():
                if not entry.filename.lower().endswith(".mapobjs.win.bdf"):
                    continue
                if entry.file_size > 64 << 20:
                    raise ValueError("map object container exceeds test limit")
                yield path.name, entry.filename, archive.read(entry)


def main():
    total = [0] * 6
    count = 0
    with ExitStack() as stack:
        binaries = [stack.enter_context(subprocess.Popen(
            [str(BUILD / f"{arch}_mapmarkers.exe"), "--maps"], cwd=BUILD,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)) for arch in ("port64", "orig32")]
        for archive, item, data in inputs():
            counts, trace = expected(data)
            for proc in binaries:
                proc.stdin.write(struct.pack("<I", len(data)))
                proc.stdin.write(data)
                proc.stdin.flush()
                result = proc.stdout.readline().decode("ascii").strip()
                if result != trace:
                    raise ValueError((archive, item, proc.args[0], result, trace))
            count += 1
            total = [a+b for a, b in zip(total, counts)]
        for proc in binaries:
            proc.stdin.close()
            if proc.wait() or proc.stdout.read():
                raise RuntimeError("unexpected marker comparison output")
    if not count:
        raise ValueError("no map objects found")
    print(f"{count} map files, {total[0]} markers, {total[2]} graphs, "
          f"{total[3]} nodes, {total[4]} directed edges, {total[5]} labels match")


if __name__ == "__main__":
    main()
