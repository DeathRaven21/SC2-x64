"""Compare inline weapon records extracted from the supplied bp.scd tables."""
import re

from check_anim import blueprints, compare


def extract_weapons(source, unit):
    """Replace inline weapon records with IDs and return the extracted records."""
    # Follow the inline case of ExtractWeaponBlueprint. All supplied units use
    # dense integer keys. Source is inherited, and the label's case is kept.
    if "Weapons" not in unit:
        return []
    records = []
    for key, weapon in unit["Weapons"].items():
        if not isinstance(weapon, dict):
            raise ValueError(f"Unexpected weapon reference in {source}")
        if isinstance(key, str):
            weapon["Label"] = key
        if not weapon.get("BlueprintId"):
            name, matches = re.subn(r"_[a-z]+\.bp$", lambda _: "_weapon_" + weapon["Label"], source)
            if matches != 1:
                raise ValueError(f"Unexpected unit path {source}")
            weapon["BlueprintId"] = name
        weapon.setdefault("Source", source)
        records.append(weapon)
    unit["Weapons"] = {i: w["BlueprintId"] for i, w in enumerate(records, 1)}
    return records


def weapons():
    for source, kind, unit in blueprints():
        if kind == "UnitBlueprint":
            for weapon in extract_weapons(source, unit):
                yield source, weapon["BlueprintId"], "WeaponBlueprint", weapon


if __name__ == "__main__":
    compare("weaponbp", weapons())
