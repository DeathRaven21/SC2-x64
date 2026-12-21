"""Check strategic icons projected onto a supplied terrain through Direct3D."""
import argparse
import subprocess
import tempfile
import zipfile
from pathlib import Path

from blueprint_data import decode, pack_record
from check_shaderbuild import BUILD, DATA, bundle
from stock_scripts import stage_scripts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--map", default="SC2_MP_001")
    args = parser.parse_args()
    output = BUILD / "iconframe.png"
    with tempfile.TemporaryDirectory(prefix="iconframe_", dir=BUILD) as tmp:
        root = Path(tmp)
        bundle(root, False)
        stage_scripts(root, ("lua/common/gamecolors.lua", "lua/ui/game/strategicicons.lua"), True)
        source = root / "unit.bpdat"
        member = "Units/UEF/UUL0001/UUL0001_unit.bp"
        with zipfile.ZipFile(DATA / "bp.scd") as archive:
            [(kind, fields)] = decode(archive.read(member))
        # Keep the display and selection inputs used here. Weapon and economy data
        # require the simulation-side rules and command script environment.
        values = {k:v for k,v in fields.items() if k.startswith(("Selection","LifeBar","StrategicIcon","Size"))}
        values["Display"] = {"UniformScale": fields["Display"]["UniformScale"]}
        values["Physics"] = {"MotionType": fields["Physics"]["MotionType"]}
        tower = "Units/UEF/UUB0101/UUB0101_unit.bp"
        with zipfile.ZipFile(DATA / "bp.scd") as archive:
            [(building_kind, building)] = decode(archive.read(tower))
        footprint = {"Footprint": building["Footprint"]}
        footprint["Physics"] = {k: v for k, v in building.get("Physics", {}).items()
                                if k.startswith("Skirt") or k == "MaxGroundVariation"}
        source.write_bytes(pack_record(member, kind, values) +
                           pack_record(tower, building_kind, footprint) +
                           pack_record(member.replace("_unit.bp", "_mesh.bp"), "MeshBlueprint",
                                       fields["Display"]["Mesh"]))
        subprocess.run(
            [BUILD / "port64_iconframe.exe", DATA, root / "effects.scd", output, args.map, source],
            cwd=root, check=True, timeout=150)
    print(output)


if __name__ == "__main__":
    main()
