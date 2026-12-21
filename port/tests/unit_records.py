"""Prepare the supplied unit definitions for the two local reflection runners."""
import collections
import re
import zipfile

from blueprint_data import GAME, MAX_BYTES, blueprints, decode, open_member
from check_weapon import extract_weapons


def cost_stamps():
    stamps = {}
    with zipfile.ZipFile(GAME / "gamedata" / "lua.old") as archive:
        for entry in archive.infolist():
            key = "/" + entry.filename.lower()
            if not key.startswith("/coststamps/") or not key.endswith("_coststamp.lua"):
                continue
            if entry.file_size > MAX_BYTES or key in stamps:
                raise ValueError(f"Invalid cost stamp {key}")
            with open_member(archive, entry) as handle:
                (_, values), = decode(handle.read(MAX_BYTES + 1), global_name="CostStamp")
            if set(values) != set(range(1, len(values) + 1)):
                raise ValueError(f"Sparse stamp {key}")
            if any(int(x) != x or not 0 <= x <= 255 for x in values.values()):
                raise ValueError(f"Unexpected stamp cell {key}")
            stamps[key] = values
    return stamps


def units(weapon_index=None, replaced=None):
    """Use only literal tables, preserving path and label case for generated IDs."""
    stamps = cost_stamps()
    trees = {}
    records = []
    count = collections.Counter()
    for member, kind, data in blueprints():
        if kind not in ("AnimTreeBlueprint", "UnitBlueprint"):
            continue
        source = data.setdefault("Source", "/" + member)
        data.setdefault("BlueprintId", re.sub(r"^.*/([^/]+)_[a-z]+\.bp$", r"\1", source.lower()))
        if kind == "AnimTreeBlueprint":
            trees[source.lower()] = data
        else:
            records.append((member, kind, data))

    for member, kind, data in records:
        source = data["Source"]
        display = data.setdefault("Display", {})
        if display.get("MeshBlueprint"):
            display["MeshBlueprint"] = re.sub(r"\.bp$", "", display["MeshBlueprint"].lower())
        elif "Mesh" in display:
            name, n = re.subn(r"_[a-z]+\.bp$", "_mesh", source)
            if n != 1:
                raise ValueError(f"Unexpected mesh name in {member}")
            display["MeshBlueprint"] = name
            count["inline meshes"] += 1
        weapons = extract_weapons(source, data)
        count["weapons"] += len(weapons)
        if weapon_index is not None:
            for weapon in weapons:
                key = weapon["BlueprintId"].lower()
                if key in weapon_index:
                    if weapon["BlueprintId"] != weapon_index[key]["BlueprintId"] or weapon.get("Merge"):
                        raise ValueError(f"Unexpected merge or case-only collision in {member}")
                    if replaced is not None:
                        replaced[key] += 1
                # StoreBlueprint overwrites a duplicate ID unless Merge is set.
                weapon_index[key] = weapon
        if "AnimTree" in data:
            data["AnimTree"] = trees[data["AnimTree"].lower()]
            count["tree references"] += 1
        nav = data.get("Navigation", {})
        if isinstance(nav.get("CostStamp"), str):
            nav["CostStamp"] = stamps[nav["CostStamp"].lower()]
            count["cost stamp references"] += 1
        yield member, kind, data
    print(", ".join(f"{n} {key}" for key, n in sorted(count.items())))
