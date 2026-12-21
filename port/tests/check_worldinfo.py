"""Compare rendering environment constants on every readable map info BDF."""
from contextlib import ExitStack
import struct
import subprocess
import zipfile

from check_bdf_archives import BUILD, GAME
from check_mapdata import checked_data


def compare(proc, data):
    proc.stdin.write(struct.pack("<I", len(data)))
    proc.stdin.write(data)
    proc.stdin.flush()
    line = proc.stdout.readline()
    if not line.endswith(b"\n") or len(line.split()) != 86:
        raise RuntimeError(f"Incomplete environment trace from {proc.args[0]} ({len(line.split())} fields)")
    return line


def main():
    count = size = wet = 0
    with ExitStack() as stack:
        processes = [stack.enter_context(subprocess.Popen(
            [BUILD / f"{arch}_worldinfo.exe", "--maps"], cwd=BUILD,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)) for arch in ("port64", "orig32")]
        for path in sorted((GAME / "gamedata").glob("*.scd")):
            if not zipfile.is_zipfile(path):
                continue
            with zipfile.ZipFile(path) as archive:
                for name in sorted(archive.namelist()):
                    if not name.lower().startswith("maps/") or not name.lower().endswith(".info.win.bdf"):
                        continue
                    data = archive.read(name)
                    slots, raw = checked_data(data)
                    if len(raw) < 508 or struct.unpack_from("<I", raw)[0] != 17 or \
                            slots != (240, 244, 248, 252, 256):
                        raise ValueError(f"Unsupported map info layout in {path.name} {name}")
                    a, b = (compare(p, data) for p in processes)
                    if a != b:
                        raise ValueError(f"Environment mismatch in {path.name} {name}")
                    count += 1
                    wet += int(a.split()[6], 16)
                    size += len(a)
        for proc in processes:
            proc.stdin.close()
            if proc.wait():
                raise RuntimeError(proc.args)
    if not count:
        raise ValueError("No map info records")
    print(f"Matched {count} map environments ({wet} wet), {size:,} transcript bytes")


if __name__ == "__main__":
    main()
