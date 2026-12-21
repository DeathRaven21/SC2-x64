"""Compare the map height and type grids and sample both water and terrain."""
from contextlib import ExitStack
import struct
import subprocess
import zipfile
import zlib

from check_bdf_archives import BUILD, GAME, validate


def checked_data(b):
    # Bound every access used in the original x86 transfer before the call.
    size, slots, sections, special = validate(b)
    if special or sections != 1:
        raise ValueError("unexpected section layout")
    table = struct.unpack_from(f"<{slots}I", b, 32)
    offset = 32 + ((4 * (slots + sections) + 31) & ~31)
    raw = zlib.decompress(b[offset:])
    if len(raw) != size:
        raise ValueError("truncated payload")
    return table, raw


def checked_sizes(field, info):
    _, meta = checked_data(info)
    if len(meta) < 236:
        raise ValueError("truncated water settings")
    slots, raw = checked_data(field)
    version, w, h, count, off = struct.unpack_from("<5I", raw)
    if (version not in (1, 2) or w < 2 or h < 2 or count != w * h
            or 16 not in slots or off + 2 * count > len(raw)):
        raise ValueError("invalid height samples")
    cells = (w - 1) * (h - 1)
    if version == 2:
        n, start = struct.unpack_from("<2I", raw, 20)
        if 24 not in slots or n != cells or start + n > len(raw):
            raise ValueError("invalid terrain type grid")
    water = bool(struct.unpack_from("<I", meta, 48)[0])
    elevation = struct.unpack_from("<f", meta, 0xd8)[0] if water else -10000.0
    wet = total = 0
    for z in range(1, (h-1)//8 - 1):
        for x in range(1, (w-1)//8 - 1):
            sample = struct.unpack_from("<H", raw, off + 16*(z*w + x))[0]
            wet += sample / 128.0 < elevation
            total += 1
    ratio = struct.pack(">f", wet / total).hex() if total else "ffc00000"
    return count, cells, water, ratio, total


def compare(proc, field, info):
    for data in (field, info):
        proc.stdin.write(struct.pack("<I", len(data)))
        proc.stdin.write(data)
    proc.stdin.flush()
    line = proc.stdout.readline()
    # Check the header and every probe even if both test programs truncate.
    if not line.endswith(b"\n") or len(line.split()) != 14 + 512 * 10:
        raise RuntimeError(f"{proc.args[0]} failed, {proc.poll()}, {line[-128:]!r}")
    return line


def main():
    maps = samples = cells = wet = size = water_samples = 0
    with ExitStack() as stack:
        processes = [stack.enter_context(subprocess.Popen(
            [str(BUILD / f"{arch}_mapdata.exe"), "--maps"], cwd=BUILD,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)) for arch in ("port64", "orig32")]
        for path in sorted((GAME / "gamedata").glob("*.scd")):
            if not zipfile.is_zipfile(path):
                continue
            with zipfile.ZipFile(path) as archive:
                files = {n.lower(): n for n in archive.namelist()}
                for name in sorted(files):
                    if not name.endswith(".hfield.win.bdf"):
                        continue
                    try:
                        field = archive.read(files[name])
                        info = archive.read(files[name[:-14] + "info.win.bdf"])
                        n, area, water, ratio, probes = checked_sizes(field, info)
                        a, b = (compare(p, field, info) for p in processes)
                        if a.split()[5].decode() != ratio:
                            raise ValueError(f"incorrect sampled water ratio, expected {ratio}")
                        if a != b:
                            index = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y),
                                         min(len(a), len(b)))
                            raise ValueError(f"mismatch at {index}, {a[index:index+80]!r}, {b[index:index+80]!r}")
                    except Exception as e:
                        raise RuntimeError(f"{path.name} {name}") from e
                    samples += n
                    cells += area
                    maps += 1
                    wet += water
                    water_samples += probes
                    size += len(a)
        for p in processes:
            p.stdin.close()
            if p.wait():
                raise RuntimeError(p.args)
    if not maps:
        raise ValueError("No map records")
    print(f"Matched {maps} height fields ({wet} wet), {samples:,} samples, {cells:,} cells, "
          f"{maps*512:,} probes, {water_samples:,} water samples, {size:,} transcript bytes")


if __name__ == "__main__":
    main()
