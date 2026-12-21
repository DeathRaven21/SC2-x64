"""Feed supplied inert table records through a shared catalog on each ABI.

Run python -B tests/check_rulesdata.py from engine/port after building rulesdata.
No user script is evaluated. The fixture compares the native registrations,
including references, category membership and Lua tables, in RuleInit order.
The overlay switch defines test data precedence only. It does not emulate VFS
mount selection, mod hooks, or the original game's bootstrap environment.
"""
import argparse
import collections
import copy
import re
import struct
import subprocess
import tempfile

from blueprint_data import BUILD, GAME, MAX_BYTES, blueprints, pack_record
from check_anim import raw_records
from check_rulefoot import footprint_records
from mesh_manifest import mesh_manifest
from unit_records import units


ORDER = (
    "AnimTree", "Ability", "Weapon", "Mesh", "Unit", "Prop", "Projectile",
    "TrailEmitter", "Emitter", "Beam", "RawAnim", "PostInitWeapons",
    "SkirmishEngineer", "SkirmishFactory", "SkirmishForm", "Platoon",
    "SkirmishResponse", "SkirmishBase", "SkirmishArchetype",
)
SHORT = re.compile(r"^.*/([^/]+)_[a-z]+\.bp$")
DEFAULT_MACROS = ("ambient_lighting, glow, diffuse_lighting, specular_lighting, "
                  "ambient_occlusion, environment_mapping")


def layer(source):
    parts = source.lower().lstrip("/").split("/")
    if parts[0] != "mods":
        return "base"
    if parts[1] == "dlc1":
        return "dlc1"
    if parts[1] == "campaignbranch":
        return "campaign"
    raise ValueError(f"Unknown overlay {source}")


def wreckage(values, meshes):
    wreck = values.get("Wreckage")
    if wreck is None or wreck.get("UseCustomMesh"):
        return
    display = values["Display"]
    name = display.get("MeshBlueprint")
    if name not in meshes:
        return
    mesh = copy.deepcopy(meshes[name])
    mesh["BlueprintId"] = display["MeshBlueprintWrecked"] = name + "_wreck"
    for lod in mesh["LODs"].values():
        for group in lod.get("MaterialSets", {}).values():
            materials = group.get("Materials")
            if materials is None:
                group["Materials"] = {
                    "ShaderMacros": DEFAULT_MACROS + ", wreckage, wreckage_edge_highlight",
                    "Effectname": "/textures/Units/Shared/Wreckage.dds",
                }
                continue
            for mat in materials.values():
                if mat.get("ShaderState") not in ("PortalCutoutState", "PortalDepthState"):
                    mat["ShaderMacros"] = (mat.get("ShaderMacros") or DEFAULT_MACROS) + ", wreckage, wreckage_edge_highlight"
                    mat["EffectName"] = "/textures/Units/Shared/Wreckage.dds"
    return mesh


def gather(overlay):
    # Keep the virtual source paths intact, including any shadow directory.
    # Named duplicates are replaced in the selected order before dispatch.
    layers = ["base"]
    if overlay in ("dlc1", "all"):
        layers.append("dlc1")
    if overlay in ("campaign", "all"):
        layers.append("campaign")
    groups = {name: {} for name in ORDER}
    layers_data = {name: [] for name in layers}

    def add(source, group, fields):
        target = layers_data.get(layer(source))
        if target is not None:
            target.append((group, fields))

    for member, constructor, fields in blueprints():
        group = constructor.removesuffix("Blueprint")
        if group in ("Unit", "RawAnim"):
            continue
        source = "/" + member
        if group in ("AnimTree", "Ability"):
            fields.setdefault("Source", source)
            fields.setdefault("BlueprintId", SHORT.sub(r"\1", source.lower()))
        elif group == "Mesh":
            fields.setdefault("Source", source)
            fields.setdefault("BlueprintId", source.lower().removesuffix(".bp"))
        elif group in ("TrailEmitter", "Emitter", "Beam", "Prop", "Projectile"):
            fields.setdefault("Source", source)
            fields["BlueprintId"] = fields["Source"].lower()
        if fields.get("Merge"):
            raise ValueError(f"Unexpected merged blueprint in {member}")
        add(member, group, fields)

    weapon_index = {}
    for member, _, fields in units(weapon_index):
        # The supplied records have no Display.IconName overrides.
        if fields["Display"].get("IconName"):
            raise ValueError(f"Unexpected icon override in {member}")
        fields["RuntimeData"] = {}
        add(member, "Unit", fields)
    for member, _, _, fields in raw_records():
        fields["Source"] = "/" + member
        add(member, "RawAnim", fields)

    for rows in layers_data.values():
        for group, fields in rows:
            groups[group][fields["BlueprintId"]] = fields
    # ExtractWeaponBlueprint visits only the surviving definitions in the
    # unit table. An overlay can replace a unit and all of its weapon IDs.
    for unit in groups["Unit"].values():
        for name in unit.get("Weapons", {}).values():
            weapon = weapon_index[name.lower()]
            groups["Weapon"][name] = weapon
    meshes = groups["Mesh"]
    for group in ("Unit", "Prop", "Projectile"):
        for fields in groups[group].values():
            display = fields.setdefault("Display", {})
            if "MeshBlueprintVarieties" in display:
                raise ValueError("Unexpected mesh varieties")
            if "Mesh" in display:
                # unit_records has already calculated the inline mesh name.
                name, count = re.subn(r"_[a-z]+\.bp$", "_mesh", fields["Source"])
                mesh = display["Mesh"]
                source = mesh.setdefault("Source", fields["Source"])
                if count:
                    if display.get("MeshBlueprint", name) != name:
                        raise ValueError(f"Unexpected inline mesh in {fields['Source']}")
                    display["MeshBlueprint"] = name
                else:
                    # Without a recognized suffix MeshBlueprint falls back to SetLongId.
                    name = source.lower().removesuffix(".bp")
                mesh["BlueprintId"] = name
                meshes[name] = mesh
            elif display.get("MeshBlueprint"):
                display["MeshBlueprint"] = display["MeshBlueprint"].lower().removesuffix(".bp")
            if group != "Projectile":
                wreck = wreckage(fields, meshes)
                if wreck:
                    meshes[wreck["BlueprintId"]] = wreck
    return groups


def prepare(file, overlay):
    file.write(mesh_manifest())
    name = "lua/common/footprints.lua"
    with (GAME / "gamedata" / "lua.scd" / name).open("rb") as handle:
        table = footprint_records(handle.read(MAX_BYTES + 1))
    file.write(pack_record(name, "SpecFootprints", table))
    groups = gather(overlay)
    for group in ORDER:
        if group == "PostInitWeapons":
            file.write(pack_record("", group, {}))
            continue
        for key, fields in sorted(groups[group].items()):
            file.write(pack_record(key, group + "Blueprint", fields))
    return groups


def records(data):
    while header := data.read(4):
        size, = struct.unpack("<I", header)
        if not 8 <= size <= 32 << 20:
            raise ValueError(f"Invalid catalog output record size {size}")
        record = data.read(size)
        if len(record) != size:
            raise ValueError("Truncated catalog output")
        yield record


def run(prefix, payload, dest):
    payload.seek(0)
    exe = BUILD / f"{prefix}_rulesdata.exe"
    subprocess.run([exe, "--input"], cwd=BUILD, stdin=payload, stdout=dest,
                   check=True, creationflags=subprocess.CREATE_NO_WINDOW)
    dest.seek(0)


def members(record, start):
    first, count = struct.unpack_from("<II", record, start)
    words = struct.unpack_from(f"<{count}I", record, start + 8)
    return {(first + i) * 32 + bit for i, word in enumerate(words)
            for bit in range(32) if word & (1 << bit)}


def compare(orig, port, groups, *, search_trace):
    """Compare two complete registrations and check independent catalog counts."""
    units_by_id = {name.lower(): data for name, data in groups["Unit"].items()}
    counts = collections.Counter()
    links = total = ordinal = 0
    expected_members = {"ALLUNITS": set(), "ALLPROJECTILES": set()}
    membership = {}
    weapon_slots = {}
    for a, b in zip(records(orig), records(port), strict=True):
        n, = struct.unpack_from("<I", a)
        kind = a[4:4+n].decode("ascii")
        m, = struct.unpack_from("<I", a, 4+n)
        key = a[8+n:8+n+m].decode("utf-8")
        if a != b:
            pos = next((i for i, pair in enumerate(zip(a, b)) if pair[0] != pair[1]), min(len(a), len(b)))
            span = slice(max(0, pos - 48), pos + 32)
            raise ValueError(f"Mismatch {kind} {key} at {pos}: {a[span]!r} vs {b[span]!r}")
        counts[kind] += 1
        total += len(a)
        if kind not in ("RBeamBlueprint", "REmitterBlueprint", "RTrailBlueprint", "category", "search"):
            actual, = struct.unpack_from("<I", a, 8+n+m)
            if actual != ordinal:
                raise ValueError(f"Unexpected ordinal {actual} for {kind} {key}")
            ordinal += 1
        if kind == "RWeaponBlueprint":
            weapon_slots[key.lower()] = actual
        elif kind == "RUnitBlueprint":
            expected_members["ALLUNITS"].add(actual)
            refs, = struct.unpack_from("<I", a, 12+n+m)
            slots = struct.unpack_from(f"<{refs}I", a, 16+n+m)
            names = units_by_id[key.lower()].get("Weapons", {})
            expected_slots = tuple(weapon_slots[names[i].lower()] for i in range(1, len(names) + 1))
            if slots != expected_slots:
                raise ValueError(f"Weapon link mismatch on unit {key}")
            links += refs
        elif kind == "RProjectileBlueprint":
            expected_members["ALLPROJECTILES"].add(actual)
        elif kind == "category" and key in expected_members:
            membership[key] = members(a, 8+n+m)
    if membership != expected_members:
        raise ValueError("Incorrect ALLUNITS or ALLPROJECTILES membership")
    for group, table in groups.items():
        if group == "PostInitWeapons":
            continue
        label = {"TrailEmitter": "Trail"}.get(group, group)
        if group.startswith("Skirmish"):
            label = "Ai" + group
        slots = len({name.lower() for name in table})
        if counts["R" + label + "Blueprint"] != slots:
            raise ValueError(f"Incomplete {group} catalog, expected {slots} slots")
    expected = sum(len(unit.get("Weapons", {})) for unit in groups["Unit"].values())
    if links != expected or not counts["category"] or counts["search"] != int(search_trace):
        raise ValueError(f"Incomplete links or categories ({links} links, expected {expected})")
    return counts, ordinal, links, total


def main(overlay):
    with (tempfile.TemporaryFile(dir=BUILD) as payload,
          tempfile.TemporaryFile(dir=BUILD) as orig,
          tempfile.TemporaryFile(dir=BUILD) as port):
        groups = prepare(payload, overlay)
        print("Catalog inputs", {k: len(v) for k, v in groups.items() if v}, flush=True)
        run("orig32", payload, orig)
        run("port64", payload, port)
        counts, ordinal, links, total = compare(orig, port, groups, search_trace=True)
    print(f"rulesdata {overlay} matched {sum(counts.values()):,} records, {ordinal:,} ordinals, "
          f"{links:,} weapon links, {counts['category']:,} categories and {total:,} bytes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--overlay", choices=("base", "dlc1", "campaign", "all"), default="all")
    main(parser.parse_args().overlay)
