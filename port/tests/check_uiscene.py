"""Compare control layouts and input for the packaged UI across both builds."""
import ctypes
import itertools
import struct
import subprocess
import tempfile
import zipfile
import zlib
from pathlib import Path

from check_shaderbuild import BUILD, DATA


def unpack(scene):
    # Prepare the x86 control constructor's input independently. The x64
    # side reads the shipped compressed BDF through gpg::Bdf itself.
    magic, version, _, _, size, end, count, sections = struct.unpack_from("<4s7I", scene)
    if magic != b"MFDB" or version != 7 or sections != 1:
        raise ValueError("Expected a single-section UI file")
    start = struct.unpack_from("<I", scene, 32 + count * 4)[0]
    fixups = [x - start for x in struct.unpack_from(f"<{count}I", scene, 32)]
    offset = 32 + ((4 * (count + 1) + 31) & ~31)
    data = zlib.decompress(scene[offset:offset+size])
    if len(data) != end-start:
        raise ValueError("Incomplete scene")
    return struct.pack(f"<I{count}I", count, *fixups) + data


def check(root):
    with zipfile.ZipFile(DATA / "ui.scd") as archive:
        names = sorted(k for k in archive.namelist() if k.lower().endswith(".win.bdf"))
        if not names:
            raise SystemExit("No UI scenes")
        packed = [archive.read(key) for key in names]
    previous = None
    for mode in ("orig32", "port64"):
        with (root / "scenes.dat").open("wb") as stream:
            stream.write(struct.pack("<I", len(names)))
            for data in packed:
                scene = unpack(data) if mode == "orig32" else data
                stream.write(struct.pack("<I", len(scene)))
                stream.write(scene)
        exe = BUILD / f"{mode}_uiscene.exe"
        result = subprocess.run([exe, "--stock", DATA.parent / "bin" / "SupremeCommander2.exe"],
                                cwd=root, stdout=subprocess.PIPE, timeout=120)
        lines = result.stdout.splitlines()
        if result.returncode:
            index = next((int(l.split()[1]) for l in reversed(lines)
                          if l.startswith(b"Scene ") and l[6:].isdigit()), 0)
            raise SystemExit(f"{mode} failed near {names[index]} with 0x{result.returncode & 0xffffffff:08x}")
        if previous is not None and previous != lines:
            name = ""
            for expected, actual in itertools.zip_longest(previous, lines):
                if expected and expected.startswith(b"Scene "):
                    name = names[int(expected.split()[1])]
                if expected != actual:
                    raise SystemExit(f"{name}\n32-bit {expected!r}\n64-bit {actual!r}")
        previous = lines
    totals = [int(l.split()[2]) for l in lines if l.startswith(b"Pass 0 ")]
    if len(totals) != len(names) or sum(totals) < 1:
        raise SystemExit("Missing scene transcript")
    pcs = [n for k, n in zip(names, totals) if k.split("/")[-1].startswith("pc_")]
    print(f"Matched {len(names)} scenes, {sum(totals)} controls, {len(result.stdout)} bytes")
    print(f"PC subset {len(pcs)} scenes, {sum(pcs)} controls")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="uiscene-", dir=BUILD) as folder:
        check(Path(folder))
