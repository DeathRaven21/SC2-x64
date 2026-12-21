"""Check all supplied map decal files and render selected maps offscreen."""
import ctypes
from pathlib import Path
import re
import subprocess
import tempfile
import zipfile

from check_shaderbuild import BUILD, DATA, bundle


def run(root, mode, maps):
    result = subprocess.run(
        [BUILD / "port64_atlasframe.exe", DATA, root / "effects.scd", mode, *maps],
        cwd=root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=180 + 15 * len(maps))
    report = result.stdout.decode("utf-8", errors="replace")
    print(report, end="")
    result.check_returncode()
    return report


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    maps = []
    endings = []
    for archive in ("maps.scd", "z_dlc1.scd"):
        with zipfile.ZipFile(DATA / archive) as files:
            maps.extend(sorted(n.split("/")[1] for n in files.namelist()
                               if n.lower().endswith(".decals.win.bdf")))
        endings.append(len(maps))
    if endings != [47, 57] or len(set(maps)) != 57:
        raise SystemExit("Expected 47 base and 10 DLC decal files")
    with tempfile.TemporaryDirectory(prefix="atlasframe_", dir=BUILD) as tmp:
        root = Path(tmp)
        bundle(root, False)
        report = run(root, "--assets", maps)
        records = re.findall(
            r"Atlas (\w+) vertices (\d+) indices (\d+) preload 2 textures (\d+) missing 0", report)
        if [r[0] for r in records] != maps:
            raise SystemExit("Missing map data, texture or preload")
        # Aggregate counts were read independently from the packed sections.
        for subset, expected in ((records[:47], (18, 407166, 890268, 36)),
                                 (records[47:], (8, 173375, 279207, 15))):
            sums = tuple(sum(int(row[i]) for row in subset) for i in (1, 2, 3))
            count = sum(int(row[1]) != 0 for row in subset)
            if (count, *sums) != expected:
                raise SystemExit(f"Unexpected atlas totals {count} {sums}")
        views = ["SC2_MP_001", "SC2_MP_205", "SC2_CA_I06", "SC2_D1_101", "SC2_D1_202"]
        report = run(root, root, views)
        frames = re.findall(
            r"View (\w+) ranges (\d+) draws (\d+) indices (\d+) changed (\d+) repeat 0", report)
        if [r[0] for r in frames] != views or report.count("additional permutations 0") != len(views):
            raise SystemExit("Missing a repeatable view or cached shader")
        for name, ranges, draws, indices, changed in frames:
            active = name != "SC2_MP_001"
            counts = tuple(map(int, (ranges, draws, indices, changed)))
            if draws != ranges or any(bool(n) != active for n in counts):
                raise SystemExit(f"Unexpected draw for {name} {counts}")
            image = root / (name + ".png")
            with image.open("rb") as stream:
                if stream.read(8) != b"\x89PNG\r\n\x1a\n":
                    raise SystemExit("Invalid atlas frame")
            image.replace(BUILD / ("atlasframe-" + name + ".png"))
        print(f"Verified {len(maps)} decal files and {len(views)} repeated offscreen views")
