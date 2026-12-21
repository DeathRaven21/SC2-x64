"""Run the native terrain reader against the user's supplied archive set."""
import argparse
import re
import subprocess
import tempfile
import zipfile
from pathlib import Path

from check_shaderbuild import BUILD, DATA, bundle


# Missing names stored in the base and DLC material records. The original
# loads its fallback DDS for these, including the one-space environment map.
FALLBACKS = {
    ("SC2_CA_C01", "/maps/SC2_MP_001/SC2_CA_C01.waterDepth.dds"),
    ("SC2_CA_C02", "/Textures/Terrain/CA_C02/mud_001_m.dds"),
    ("SC2_CA_U01", "/textures/Terrain/CA_U01/CA_U01_Scaffold_001a_n.dds.dds"),
    ("SC2_CA_U01", "/textures/Terrain/CA_U01/CA_U01_Scaffold_001a_sdds.dds"),
    ("SC2_CA_U05", "/Textures/Terrain/CA_U05/CA_U05_Ill_base_001a_n.dds"),
    ("SC2_MP_101", "/textures/Terrain/CA_U01/U01_forest_03_m.dds"),
    ("SC2_MP_106", "/maps/SC2_MP_106/SC2_MP_106.waterDepth.dds"),
    ("SC2_MP_302", " "),
    ("SC2_D1_102", "/textures/Terrain/D1_102/d1_102_snow03_m.dds"),
    ("SC2_D1_102", "/textures/Terrain/D1_102/d1_102_snow02_m.dds"),
    ("SC2_D1_102", "/textures/Terrain/MP_006/sc2_mp_006_snow04_m.dds"),
    ("SC2_D1_102", "/textures/Terrain/MP_006/sc2_mp_006_snow02_m.dds"),
    ("SC2_D1_102", "/textures/Terrain/MP_006/sc2_mp_006_hill02_m.dds"),
    ("SC2_D1_301", "/Textures/Terrain/CA_C03/CA_co3_window02_m.dds"),
    ("SC2_D1_301", "/Textures/Terrain/CA_C03/sc_ca_c03_floor01_m.dds"),
}


def validate(log, maps, render):
    fallbacks = set()
    stages = []
    current = None
    for line in log.splitlines():
        if line.startswith("SC2_"):
            current = line.split()[0].upper()
            stages.append(current)
        elif line.startswith("Fallback '"):
            fallbacks.add((current, line[10:-1]))
    expected = [name.upper() for name in maps]
    if stages != expected:
        raise ValueError(f"Unexpected map order {stages}")
    difference = fallbacks ^ {pair for pair in FALLBACKS if pair[0] in expected}
    if difference:
        raise ValueError(f"Changed fallback textures {sorted(difference)}")
    if render:
        if log.count("additional permutations 0\n") != len(maps):
            raise ValueError("One or more maps requested an unexpected shader variant")
        if len(maps) == 1:
            changes = re.search(r"Changed RGB pixels repeat 0 time (\d+) pan (\d+)", log)
            if not changes:
                raise ValueError("Missing repeated frame or pan")
            if expected == ["SC2_MP_001"] and not int(changes[1]):
                raise ValueError("Water did not advance on SC2_MP_001")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    selection = parser.add_mutually_exclusive_group()
    selection.add_argument("--map", default="SC2_MP_001")
    selection.add_argument("--all", action="store_true", help="check all base game and DLC maps")
    parser.add_argument("--render", action="store_true", help="draw offscreen using Direct3D 9")
    args = parser.parse_args()
    maps = [args.map]
    if args.all:
        maps.clear()
        for archive in ("maps.scd", "z_dlc1.scd"):
            with zipfile.ZipFile(DATA / archive) as files:
                maps.extend(sorted(n.split("/")[1] for n in files.namelist()
                                   if n.lower().endswith(".terrain.win.bdf")))
        if len(set(maps)) != 57:
            raise ValueError("Expected 47 base maps and 10 DLC maps")
    output = "--assets"
    if args.render:
        output = "--check" if args.all else BUILD / "terrainframe.png"
    with tempfile.TemporaryDirectory(prefix="terrainframe_", dir=BUILD) as tmp:
        root = Path(tmp)
        bundle(root, False)
        result = subprocess.run(
            [BUILD / "port64_terrainframe.exe", DATA, root / "effects.scd", output, *maps],
            cwd=root, stdout=subprocess.PIPE, text=True, timeout=180 + 15 * len(maps))
        print(result.stdout, end="")
        result.check_returncode()
        validate(result.stdout, maps, args.render)
    print(f"Checked {len(maps)} terrain file" + ("s" if len(maps) != 1 else ""))
    if args.render and not args.all:
        print(output)


if __name__ == "__main__":
    main()
