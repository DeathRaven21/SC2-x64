"""Run stock simInit on x86 and through x64 SimBoot, then inspect the live map.

Run python -B tests/check_siminit.py after building rulesdata. The overlay
names select blueprint mod lists. Each includes a different stock terrain.
This checks startup before SetupSession, player connections or rendering.
"""
import argparse
from contextlib import ExitStack
from pathlib import Path
import struct
import subprocess
import tempfile
import zipfile

from check_mapcosts import checked
from check_mapdata import checked_data
from check_rulesdata import BUILD, GAME, records
from stock_scripts import RULE_FILES, stage_scripts, stock


SIM_FILES = (
    *RULE_FILES, "lua/siminit.lua", "lua/globalinit.lua", "lua/system/import.lua",
    "lua/system/class.lua", "lua/system/trashbag.lua", "lua/system/localization.lua",
    "lua/system/callback.lua", "lua/system/buffblueprints.lua",
    "lua/system/armybonusblueprints.lua", "lua/sim/buffs/buffdefinitions.lua",
    "lua/sim/buffs/armybonusdefinitions.lua", "lua/sim/buffs/adjacencybuffs.lua",
    "lua/sim/buffs/researchbuffdefinitions.lua", "lua/sim/buffs/cheatbuffs.lua",
    "lua/sim/buffs/campaignbuffs.lua", "lua/sim/adjacencybufffunctions.lua",
    "lua/system/globalplatoontemplate.lua", "lua/system/globalbuildertemplate.lua",
    "lua/system/globalbuildergroup.lua", "lua/system/globalbasetemplate.lua",
    "lua/simsync.lua", "lua/sim/buff.lua", "lua/sim/buffaffects.lua", "lua/sim/research.lua",
    "lua/sim/experience.lua", "lua/sim/effecttemplates.lua", "lua/sim/effectutilities.lua",
    "lua/system/utilities.lua", "lua/sim/entity.lua", "lua/system/saveload.lua",
    "lua/common/terraintypes.lua",
)
LEVELS = {
    "base": ("sc2_mp_001", 1099),
    "dlc1": ("sc2_mp_004", 1153),
    "campaign": ("sc2_ca_u02", 1098),
    "all": ("sc2_mp_304", 1151),
}


def stage_terrain(root, level):
    parts = {}
    prefix = f"maps/{level}/{level}"
    with zipfile.ZipFile(GAME / "gamedata" / "maps.scd") as archive:
        items = {entry.filename.lower(): entry for entry in archive.infolist()}
        for name in ("costs", "hfield", "info"):
            path = f"{prefix}.{name}.win.bdf"
            if items[path].file_size > 64 << 20:
                raise ValueError(f"Oversized map data in {path}")
            parts[name] = archive.read(items[path])
            target = root / path
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(parts[name])
    return "/" + prefix + ".scmap", parts


def terrain(costs, hfield, info):
    msg, _, count, _, wet = checked(costs, hfield, info)
    w, h, water, _ = struct.unpack("<IIIf", msg[0])
    # TerrainTypes.lua registers two entries. Regions keep their edge
    # values, while the cost of stepping off the map is always 255.
    yield "map properties", struct.pack("<6I", w, h, water, wet, 2, count)
    yield "height samples", msg[1]
    _, field = checked_data(hfield)
    if struct.unpack_from("<I", field)[0] == 2:
        n, start = struct.unpack_from("<2I", field, 20)
        yield "terrain cells", memoryview(field)[start:start+n]
    else:
        yield "terrain cells", bytes(w*h)
    _, raw = checked_data(costs)
    start, = struct.unpack_from("<I", raw, 8)
    for i in range(count):
        a, b = struct.unpack_from("<I4xI", raw, start + 28*i + 8)
        cost = bytearray(raw[a:a+w*h])
        cost[:w] = cost[-w:] = b"\xff"*w
        cost[::w] = cost[w-1::w] = b"\xff"*h
        yield f"cost {i}", cost
        yield f"regions {i}", memoryview(raw)[b:b+w*h]


def summary(categories):
    # bpdata's deterministic primitive table encoding uses sorted key bytes.
    counts = dict(categories=categories, Buffs=290, Modules=9, Experience=14,
                  ArmyBonuses=1, BuffAffects=48, EffectTemplates=113,
                  ResearchExperience=2, LocSubtitleChannels=8, ResearchDefinitions=296)
    pairs = [b"\1" + struct.pack("<I", len(k)) + k.encode() + b"\2" + struct.pack("<f", v)
             for k, v in counts.items()]
    return b"\5" + struct.pack("<I", len(pairs)) + b"".join(sorted(pairs))


def startup(stack, work, arch, overlay, path):
    output = stack.enter_context(tempfile.TemporaryFile(dir=work))
    exe = BUILD / f"{arch}_rulesdata.exe"
    subprocess.run([exe, "--siminit", GAME / "bin" / "SupremeCommander2.exe",
                    "bp.scd", overlay, path], cwd=work, stdin=subprocess.DEVNULL,
                   stdout=output, check=True, timeout=180, creationflags=subprocess.CREATE_NO_WINDOW)
    output.seek(0)
    return records(output)


def check(work, overlay, modes):
    level, categories = LEVELS[overlay]
    root = work / "data"
    path, parts = stage_terrain(root, level)
    previous = None
    for mode in modes:
        stage_scripts(root, SIM_FILES, source=mode == "source")
        with ExitStack() as stack:
            orig = startup(stack, work, "orig32", overlay, path)
            port = startup(stack, work, "port64", overlay, path)
            reference = list(orig)
            if len(reference) != 2 or reference[0] != summary(categories):
                raise ValueError(f"Unexpected x86 simInit summary for {overlay}: {next(iter(reference), b'')[:256]!r}")
            if reference != [next(port, None), next(port, None)]:
                raise ValueError(f"x86 and x64 simInit differ for {overlay} {mode}")
            if previous is not None and previous != reference:
                raise ValueError(f"Source and compiled simInit differ for {overlay}")
            previous = reference
            size = sum(4 + len(item) for item in reference)
            total = 0
            for name, expected in terrain(**parts):
                actual = next(port, None)
                if actual != expected:
                    raise ValueError(f"Mismatch in {level} {name}")
                total += len(expected)
            if next(port, None) is not None:
                raise ValueError(f"Extra terrain records for {level}")
            print(f"simInit {overlay} {mode} matched {size:,} Lua bytes, "
                  f"{level} matched {total:,} terrain and movement bytes", flush=True)


if __name__ == "__main__":
    modes = ("compiled", "source")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--overlay", choices=(*LEVELS, "each"), default="each")
    parser.add_argument("--scripts", choices=(*modes, "both"), default="both")
    options = parser.parse_args()
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="siminit-") as directory:
        folder = Path(directory)
        (folder / "bp.scd").write_bytes(stock("bp.scd"))
        (folder / "loc.scd").write_bytes(stock("loc_US.scd"))
        for overlay in LEVELS if options.overlay == "each" else [options.overlay]:
            check(folder, overlay, modes if options.scripts == "both" else [options.scripts])
