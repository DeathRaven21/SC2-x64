"""Compare unit lookups against a shared weapon index and supplied footprints.

This fixture consumes inert tables. A mod's unit with the same short ID as a
base unit is checked separately, without choosing a mod precedence.
"""
import collections
import struct
import subprocess

from blueprint_data import BUILD, GAME, MAX_BYTES, pack_record
from check_rulefoot import footprint_records
from unit_records import units


def u32(n):
    return struct.pack("<I", n)


def main():
    name = "lua/common/footprints.lua"
    with (GAME / "gamedata" / "lua.scd" / name).open("rb") as handle:
        footprints = footprint_records(handle.read(MAX_BYTES + 1))
    payload = bytearray(pack_record(name, "SpecFootprints", footprints))
    index = {}
    replaced = collections.Counter()
    records = list(units(index, replaced))
    expected = {}
    rejected = []
    for ordinal, (key, weapon) in enumerate(sorted(index.items())):
        payload += pack_record(key, "WeaponBlueprint", weapon)
        # Two empty names take eight bytes following the record size.
        literal = pack_record("", "", weapon, canonical=True)[12:]
        # The CampaignBranch UIX0111 launchers supply 0.1 for an integer.
        # Reflection reports failure, but the original table stays accessible.
        shots = weapon.get("ProjectilesPerOnFire", 1)
        converted = int(shots) == shots
        if not converted:
            rejected.append(key)
        expected[key] = u32(ordinal) + u32(converted) + u32(len(literal)) + literal
    links = []
    refs = 0
    for member, kind, unit in records:
        payload += pack_record(unit["BlueprintId"], kind, unit)
        names = unit.get("Weapons", {})
        refs += len(names)
        links.append((member, u32(len(names)) + b"".join(
            expected[names[i].lower()] for i in range(1, len(names) + 1))))
    if not records or not expected or refs != len(index) + sum(replaced.values()):
        raise ValueError("Incomplete weapon catalog")

    def run(arch):
        exe = BUILD / f"{arch}_unitcatalog.exe"
        return subprocess.run([exe, "--input"], cwd=BUILD, input=payload, stdout=subprocess.PIPE,
                              check=True, creationflags=subprocess.CREATE_NO_WINDOW).stdout

    orig = run("orig32")
    native = run("port64")
    pos = 0
    for member, wanted in links:
        size, = struct.unpack_from("<I", orig, pos)
        end = pos + 4 + size
        if end > len(orig) or size < len(wanted) + 32:
            raise ValueError(f"Invalid record length for {member}")
        if not orig.startswith(wanted, pos + 4):
            raise ValueError(f"Unexpected original weapon or Lua record for {member}")
        if orig[pos:end] != native[pos:end]:
            raise ValueError(f"Unit catalog or footprint mismatch for {member}")
        pos = end
    if pos != len(orig) or pos != len(native):
        raise ValueError("Trailing unit data")
    print(f"Matched {len(records)} units, {len(footprints)} footprints, {refs} weapon references, "
          f"{len(index)} weapon records, {sum(replaced.values())} replaced IDs, "
          f"{len(rejected)} fractional projectile counts, {pos:,} bytes")


if __name__ == "__main__":
    main()
