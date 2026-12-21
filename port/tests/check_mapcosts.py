"""Compare every supplied path cost and region layer to the source and x86."""
from contextlib import ExitStack
import struct
import subprocess
import zipfile
import zlib

from check_mapdata import BUILD, GAME, checked_data, checked_sizes


def inputs():
    # z_diff1 contains a costs-only override of SC2_MP_001 in maps.scd.
    # Keep all complete custom maps paired with their own terrain.
    with zipfile.ZipFile(GAME / "gamedata" / "maps.scd") as base:
        stock = {n.lower(): n for n in base.namelist()}
        for path in sorted((GAME / "gamedata").glob("*.scd")):
            if not zipfile.is_zipfile(path):
                continue
            with zipfile.ZipFile(path) as archive:
                local = {n.lower(): n for n in archive.namelist()}
                for name in sorted(local):
                    if not name.endswith(".costs.win.bdf"):
                        continue

                    def read(kind):
                        key = name[:-13] + kind + ".win.bdf"
                        source, names = (archive, local) if key in local else (base, stock)
                        item = source.getinfo(names[key])
                        if item.file_size > 64 << 20:
                            raise ValueError("oversized map data")
                        return source.read(item)

                    yield path.name, name, read("costs"), read("hfield"), read("info")


def checked(costs, field, info):
    _, cells, water, _, _ = checked_sizes(field, info)
    _, terrain = checked_data(field)
    _, params = checked_data(info)
    _, width, height, size, off = struct.unpack_from("<5I", terrain)
    w, h = width-1, height-1
    if not 4 <= w <= 4096 or not 4 <= h <= 4096:
        raise ValueError("terrain dimensions exceed comparison limits")
    elevation = struct.unpack_from("<f", params, 0xd8)[0]
    heights = memoryview(terrain)[off:off+2*size]
    slots, raw = checked_data(costs)
    version, count, start = struct.unpack_from("<3I", raw)
    if (version != 2 or not 1 <= count <= 256 or 8 not in slots
            or start + 28*count > len(raw)):
        raise ValueError("invalid path layer table")
    samples = heights.cast("H")
    wet = water and count != 3 and any(
        min(samples[z*width+1:z*width+w-1])/128 <= elevation for z in range(1, h-1))
    trace = [str(int(wet)), str(count)]
    for layer in range(count):
        pos = start + 28*layer
        _, n, a, m, b = struct.unpack_from("<5I", raw, pos)
        if (n != cells or m != cells or pos+8 not in slots or pos+16 not in slots
                or max(a, b) + cells > len(raw)):
            raise ValueError("invalid layer lengths or offsets")
        cost = bytearray(raw[a:a+cells])
        cost[:w] = cost[-w:] = b"\xff"*w
        cost[::w] = cost[w-1::w] = b"\xff"*h
        trace.append(f"{zlib.crc32(cost):08x}")
        trace.append(f"{zlib.crc32(raw[b:b+cells]):08x}")
    return (struct.pack("<IIIf", w, h, water, elevation), heights,
            struct.pack("<I", len(costs)), costs), " ".join(trace), count, cells*2*count, wet


def main():
    files = layers = size = water = 0
    with ExitStack() as stack:
        binaries = [stack.enter_context(subprocess.Popen(
            [str(BUILD / f"{arch}_mapcosts.exe"), "--maps"], cwd=BUILD,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)) for arch in ("port64", "orig32")]
        for archive, name, costs, field, info in inputs():
            msg, expected, n, length, wet = checked(costs, field, info)
            for proc in binaries:
                for part in msg:
                    proc.stdin.write(part)
                proc.stdin.flush()
                response = proc.stdout.readline().decode("ascii").strip()
                if response != expected:
                    raise ValueError((archive, name, proc.args[0], proc.poll(), response, expected))
            files += 1
            layers += n
            size += length
            water += wet
        for proc in binaries:
            proc.stdin.close()
            if proc.wait() or proc.stdout.read():
                raise RuntimeError("unexpected cost comparison output")
    if not files:
        raise ValueError("no map costs found")
    print(f"{files} cost files, {layers} layers, {size} cost and region bytes, "
          f"{water} active water checks match")


if __name__ == "__main__":
    main()
