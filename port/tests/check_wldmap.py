"""Compare complete map loading using the supplied base and expansion archives."""
from contextlib import ExitStack
import struct
import subprocess
import zipfile

from check_bdf_archives import BUILD, GAME, validate
from check_mapdata import checked_data, checked_sizes
from check_mapprops import records
from check_terrainview import layout


def trace(process, chunks):
    for data in chunks:
        process.stdin.write(struct.pack("<I", len(data)))
        process.stdin.write(data)
    process.stdin.flush()
    line = process.stdout.readline()
    if not line.endswith(b"\n") or len(line.split()) < 47:
        raise RuntimeError(f"{process.args[0]} failed, {process.poll()}, {line[-64:]!r}")
    return line


def compare():
    count = size = props = 0
    with ExitStack() as stack:
        processes = [stack.enter_context(subprocess.Popen(
            [str(BUILD / f"{arch}_wldmap.exe"), "--world"], cwd=BUILD,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)) for arch in ("orig32", "port64")]
        for archive in ("maps.scd", "z_dlc1.scd"):
            with zipfile.ZipFile(GAME / "gamedata" / archive) as scd:
                paths = {name.lower(): name for name in scd.namelist()}
                for path in sorted(paths):
                    if not path.endswith(".info.win.bdf"):
                        continue
                    prefix = path[:-len("info.win.bdf")]
                    chunks = [scd.read(paths[f"{prefix}{kind}.win.bdf"])
                              for kind in ("hfield", "info", "collision2", "mapobjs", "terrain", "decals")]
                    checked_sizes(chunks[0], chunks[1])
                    slots, raw = checked_data(chunks[1])
                    if len(raw) < 508 or struct.unpack_from("<I", raw)[0] != 17:
                        raise ValueError(f"unexpected map information for {path}")
                    for offset in range(0xf0, 0x104, 4):
                        address = struct.unpack_from("<I", raw, offset)[0]
                        if offset in slots:
                            raw.index(b"\0", address)
                        elif address != 0xffffffff or offset in (0xf4, 0xfc, 0x100):
                            raise ValueError(f"missing texture path at {offset:#x} in {path}")
                    validate(chunks[2])
                    props += sum(1 for _ in records(chunks[3]))
                    layout(chunks[4])
                    validate(chunks[5])
                    first, second = (trace(proc, chunks) for proc in processes)
                    if first != second:
                        raise RuntimeError(f"map load differed for {archive} {path}")
                    count += 1
                    size += len(first)
        for proc in processes:
            proc.stdin.close()
            if proc.wait():
                raise RuntimeError(proc.args)
    if not count:
        raise RuntimeError("No complete maps found")
    print(f"Matched {count} maps, {props:,} prop records, {size:,} transcript bytes")


if __name__ == "__main__":
    compare()
