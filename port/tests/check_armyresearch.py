"""Check supplied research tables and queue execution using inert data only."""
import ctypes
import struct
import subprocess
import zipfile

from blueprint_data import MAX_BYTES, decode, pack_record
from check_dds_archives import BUILD, GAME, open_member


MEMBERS = {
    "lua/sim/research.lua": "base",
    "mods/campaignbranch/shadow/lua/sim/research.lua": "campaign",
    "mods/dlc1/shadow/lua/sim/research.lua": "dlc1",
}


def definitions():
    # Never mount an .old file. These optional local copies are independent
    # sources of test cases when the current .scd is missing or truncated.
    seen = set()
    for filename in ("lua.scd", "z_lua_dlc1.scd", "lua.old"):
        path = GAME / "gamedata" / filename
        if not path.is_file() or not zipfile.is_zipfile(path):
            continue
        with zipfile.ZipFile(path) as archive:
            for entry in archive.infolist():
                name = entry.filename.replace("\\", "/").lstrip("/").lower()
                if name not in MEMBERS:
                    continue
                if entry.file_size > MAX_BYTES:
                    raise ValueError("oversize research data")
                with open_member(archive, entry) as stream:
                    raw = stream.read(MAX_BYTES + 1)
                # The decoder only accepts literal table operations. Do not
                # pass raw game bytecode to either VM.
                ((key, records),) = decode(raw, global_name="ResearchDefinitions")
                if key != "ResearchDefinitions" or not isinstance(records, dict):
                    raise ValueError("unexpected research data")
                # Preserve original key traversal order for technology IDs.
                encoded = pack_record(name, key, records)
                if encoded in seen:
                    continue
                seen.add(encoded)
                yield f"{filename}/{MEMBERS[name]}", key, records


def order(records):
    # The original input includes absent, blank and comma-separated parents.
    remaining = {
        k: {v.strip() for v in rec.get("PREREQUISITES", "").split(",") if v.strip()}
        for k, rec in records.items()
    }
    complete = set()
    while remaining:
        layer = sorted(k for k, deps in remaining.items() if deps <= complete)
        if not layer:
            raise ValueError("missing or cyclic research prerequisite")
        for k in layer:
            del remaining[k]
            yield k
        complete.update(layer)


def plan(records):
    out = bytearray(struct.pack("<I", len(records)))
    for name in order(records):
        key = name.encode("ascii")
        item = records[name]
        cost = int(item["COST"])
        # All three supplied technology catalogs use whole research points.
        if (cost != item["COST"] or any(item.get(k) for k in ("MASS", "ENERGY", "TIME", "WIP"))
                or not 0 <= cost <= 4096 or not 0 < len(key) <= 256):
            raise ValueError(f"unsupported research payment for {name}")
        out.extend(struct.pack("<I", len(key)))
        out.extend(key)
        out.extend(struct.pack("<II", cost, "BuildRestrictionRemoval" in item))
    return out


def run(name, data):
    (BUILD / f"{name}.bpdat").write_bytes(data)
    output = [subprocess.check_output(
        [str(BUILD / f"{target}_{name}.exe"), "0"], cwd=BUILD, timeout=20,
    ) for target in ("orig32", "port64")]
    if output[0] != output[1]:
        raise RuntimeError(f"research mismatch in {name}")
    return output[0]


def main():
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    total = 0
    for filename, key, records in definitions():
        data = pack_record(filename, key, records)
        output = run("armyresearch", data)
        count = len(records)
        if f"definitions {count}\n".encode() not in output.replace(b"\r", b""):
            raise RuntimeError(f"wrong definition count in {filename}")
        tasks = run("researchtask", data + plan(records))
        cost = int(sum(x["COST"] for x in records.values()))
        unlocks = sum("BuildRestrictionRemoval" in x for x in records.values())
        passes = [list(map(int, s.split()[1:])) for s in tasks.splitlines() if s.startswith(b"catalog ")]
        if len(passes) != 2:
            raise RuntimeError(f"missing task run in {filename}")
        for mode, (quick, paid, unlocked, ticks, balance) in enumerate(passes):
            if (mode, count, unlocks, 0 if mode else 4096 - cost) != (quick, paid, unlocked, balance):
                raise RuntimeError(f"research totals mismatch in {filename}")
        total += count
        print(filename, count, "definitions,", cost, "points,", unlocks, "unlocks,",
              sum(row[3] for row in passes), "ticks,", len(output), "+", len(tasks), "bytes matched")
    if not total:
        raise RuntimeError("no readable research tables")


if __name__ == "__main__":
    main()
