"""Read literal resource markers without executing scenario or mod scripts."""
from collections import Counter
import math
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import zipfile

from check_bdf_archives import BUILD, GAME


def markers(source):
    # Leaf table records from the map editor. Check that no resource flag
    # was lost to a nested table, missing position or unfamiliar spelling.
    enabled = rb"""['"]resource['"]\]\s*=\s*BOOLEAN\(\s*true\s*\)"""
    found = 0
    for data in re.findall(rb"\{([^{}]*)\}", source):
        if not re.search(enabled, data):
            continue
        fields = dict(re.findall(rb"""['"](\w+)['"]\]\s*=\s*\w+\(\s*([^)]+)\)""", data))
        name = fields[b"type"].strip().strip(b"'\"")
        kind = {b"Mass": 1, b"Hydrocarbon": 2}[name]
        x, y, z = (float(v) for v in fields[b"position"].split(b","))
        size = float(fields[b"size"])
        if not size.is_integer() or not 0 < size <= 65536 or not all(
                math.isfinite(v) and abs(v) < 1e6 for v in (x, y, z)):
            raise ValueError("malformed resource marker")
        # ScenarioUtilities.CreateResources snaps even-sized footprints
        # before the binding. Height is immaterial to the flat rectangle.
        if size % 2 == 0:
            x, z = math.floor(x), math.floor(z)
        found += 1
        yield struct.pack("<i3f2i", kind, x, y, z, int(size), int(size))
    if found != len(re.findall(enabled, source)):
        raise ValueError("incomplete resource marker table")


def inputs():
    for path in sorted((GAME / "gamedata").iterdir()):
        if path.name not in ("uncompiled_lua.old", "z_uncompiled_lua_dlc1.scd") and not (
                path.name.startswith("_") and path.suffix.lower() == ".scd"):
            continue
        if not zipfile.is_zipfile(path):
            continue
        with zipfile.ZipFile(path) as archive:
            for name in sorted(archive.namelist()):
                if name.lower().endswith("_save.lua"):
                    data = archive.read(name)
                    if not data.startswith(b"\x1bLua"):
                        yield path.name.startswith("_"), path.name + "/" + name, list(markers(data))


def main():
    counts, names = Counter(), []
    with tempfile.TemporaryDirectory(dir=BUILD) as directory:
        data = Path(directory) / "markers.bin"
        with data.open("wb") as f:
            for mod, name, records in inputs():
                names.append(name)
                counts[mod, "maps"] += 1
                counts[mod, "markers"] += len(records)
                f.write(struct.pack("<I", len(records)))
                f.writelines(records)
        if not counts[False, "markers"]:
            raise RuntimeError("no base-game resource markers found")
        args = [str(len(names)), str(GAME / "bin/SupremeCommander2.exe"), str(data)]
        results = [subprocess.check_output([BUILD / (arch + "_deposits.exe"), *args], cwd=BUILD)
                   for arch in ("port64", "orig32")]
        for output in results:
            if len(output.splitlines()) != 7 + len(names):
                raise RuntimeError("incomplete deposit output")
        if results[0] != results[1]:
            for i, (a, b) in enumerate(zip(*(r.splitlines() for r in results))):
                if a != b:
                    raise RuntimeError("mismatch in " + (names[i - 7] if i >= 7 else "type metadata"))
            raise RuntimeError("deposit stream length mismatch")
        for mod, title in ((False, "Base game and DLC"), (True, "Mod archives")):
            print(title, counts[mod, "maps"], "save scripts,", counts[mod, "markers"], "deposits")
        print(len(results[0]), "matching bytes")


if __name__ == "__main__":
    main()
