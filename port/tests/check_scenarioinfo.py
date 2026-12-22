"""Run the supplied map scripts against their original and x64 data environments."""
from pathlib import Path
import subprocess
import tempfile
import zipfile

from check_bdf_archives import GAME, BUILD


def compare(compiled):
    source = GAME / "gamedata"
    scripts = source / ("lua.scd" if compiled else "uncompiled_lua.scd/uncompiled")
    maps = [(p.name, p.read_bytes()) for p in sorted((scripts / "maps").glob("*/*_scenario.lua"))]
    archive = source / ("z_lua_dlc1.scd" if compiled else "z_uncompiled_lua_dlc1.scd")
    with zipfile.ZipFile(archive) as dlc:
        for name in sorted(dlc.namelist()):
            if name.lower().endswith("_scenario.lua"):
                maps.append((Path(name).name, dlc.read(name)))
    if not maps:
        raise RuntimeError("No scenarios found")

    with tempfile.TemporaryDirectory(prefix="worldinfo_", dir=BUILD) as temp:
        target = Path(temp)
        (target / "dataInit.lua").write_bytes((scripts / "lua/dataInit.lua").read_bytes())
        for i, (_, script) in enumerate(maps):
            (target / f"level{i}.lua").write_bytes(script)

        def run(arch):
            result = subprocess.run([str(BUILD / f"{arch}_scenarioinfo.exe"), "--stock",
                                     target.name, str(len(maps))], cwd=BUILD, check=True,
                                    stdout=subprocess.PIPE, timeout=60)
            if result.stdout.count(b"map:{") != len(maps):
                raise RuntimeError(f"missing scenario records from {arch}")
            return result.stdout

        first, second = run("orig32"), run("port64")
        if first != second:
            for i, (a, b) in enumerate(zip(first.split(b"map:{")[1:], second.split(b"map:{")[1:])):
                if a != b:
                    raise RuntimeError(f"scenario differs for {maps[i][0]}")
            raise RuntimeError("scenario transcript differs")
        print(f"Matched {len(maps)} scenarios, {len(first):,} bytes, compiled={compiled}")


if __name__ == "__main__":
    compare(False)
    compare(True)
