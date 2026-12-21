"""Compare terrain views or geometry uploads against x86 on the shipped maps."""
import argparse
from contextlib import ExitStack
import struct
import subprocess
import zipfile
import zlib

from check_bdf_archives import BUILD, GAME, validate


def layout(data):
    total, count, sections, special = validate(data)
    if sections != 2 or special:
        raise ValueError("Unsupported section layout")
    gpu = struct.unpack_from("<I", data, 32 + 4 * (count + 1))[0]
    start = 32 + ((4 * (count + sections) + 31) & ~31)
    raw = zlib.decompress(data[start:])
    if not 20 <= gpu <= total - 20:
        raise ValueError("Missing terrain sections")
    version, n, records, m, materials = struct.unpack_from("<5I", raw)
    fmt, nv, vb, ni, ib = struct.unpack_from("<5I", raw, gpu)
    if version != 6 or fmt != 3 or not 0 < n == m < 4096 or \
            records + 108*n > gpu or materials + 84*n > gpu or \
            vb + 32*nv > total - gpu or ib + 4*ni > total - gpu:
        raise ValueError("Invalid terrain header")
    return n, nv, ni


def trace(proc, data, expected):
    proc.stdin.write(struct.pack("<I", len(data)))
    proc.stdin.write(data)
    proc.stdin.flush()
    result = proc.stdout.readline()
    fields = result.split(None, 3)
    if not result.endswith(b"\n") or len(fields) != 4 or \
            tuple(int(x, 16) for x in fields[:3]) != expected:
        raise RuntimeError(f"Incomplete terrain trace from {proc.args[0]} ({proc.poll()})")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--upload", action="store_true", help="compare buffer uploads, shader bindings and terrain draws")
    upload = parser.parse_args().upload
    program = "terrainupload" if upload else "terrainview"
    count = chunks = vertices = indices = size = 0
    draws = triangles = 0
    with ExitStack() as stack:
        processes = [stack.enter_context(subprocess.Popen(
            [BUILD / f"{arch}_{program}.exe", "--maps"], cwd=BUILD,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)) for arch in ("port64", "orig32")]
        for path in sorted((GAME / "gamedata").glob("*.scd")):
            if not zipfile.is_zipfile(path):
                continue
            with zipfile.ZipFile(path) as archive:
                for name in sorted(archive.namelist()):
                    if not name.lower().endswith(".terrain.win.bdf"):
                        continue
                    try:
                        data = archive.read(name)
                        expected = layout(data)
                        # Decode and bound the relocated trees in the native reader
                        # before passing the same stock section to the x86 traversal.
                        a, b = (trace(p, data, expected) for p in processes)
                        if a != b:
                            pos = next((i for i, pair in enumerate(zip(a, b)) if pair[0] != pair[1]),
                                       min(len(a), len(b)))
                            raise ValueError(f"Mismatch at byte {pos}, {a[pos:pos+72]!r} vs {b[pos:pos+72]!r}")
                    except Exception as exc:
                        raise RuntimeError(f"{path.name} {name}") from exc
                    count += 1
                    chunks += expected[0]
                    vertices += expected[1]
                    indices += expected[2]
                    size += len(a)
                    if upload:
                        d, t = a.rsplit(b" D", 1)[1].split(None, 1)[0].split(b"/")
                        draws += int(d)
                        triangles += int(t)
        for proc in processes:
            proc.stdin.close()
            if proc.wait():
                raise RuntimeError(proc.args)
    if not count:
        raise ValueError("No map terrain records")
    detail = (f"{44*vertices + 4*indices:,} upload bytes, {draws:,} indexed draws, "
              f"{triangles:,} submitted triangles") if upload else f"{6*count:,} view updates"
    print(f"Matched {count} terrain files, {chunks:,} chunks, {vertices:,} vertices, "
          f"{indices:,} indices, {detail}, {size:,} transcript bytes")


if __name__ == "__main__":
    main()
