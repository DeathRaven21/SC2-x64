"""Exercise the supplied factory options with isolated, synthetic budgets."""

import re
import subprocess

from blueprint_data import BUILD, blueprints


BUCKETS = ("Defense", "LandUnits", "AirUnits", "NavalUnits", "Expansion",
           "Artillery", "Experimentals", "Misc", "Slush", "All")


def read_factories():
    units = {}
    factories = []
    for path, kind, record in blueprints():
        if kind == "UnitBlueprint":
            name = record.get("BlueprintId", path.split("/")[-1].lower().removesuffix("_unit.bp"))
            units[name] = record.get("Economy", {})
        elif kind == "SkirmishFactoryBlueprint":
            factories.append((path, record))
    if not factories:
        raise ValueError("No factory blueprints")
    rows = []
    names = set()
    choices = 0
    for path, spec in factories:
        plans = spec["Platoons"]
        if len(plans) not in range(1, 6):
            raise ValueError(f"Unsupported number of options in {path}")
        bucket = BUCKETS.index(spec.get("SkirmishResourceType", "Slush"))
        row = [str(len(plans)), str(bucket)]
        used = set()
        for j in range(1, len(plans) + 1):
            if len(plans[j]) != 1:
                raise ValueError(f"Unsupported multi-entry option in {path}")
            entry = plans[j][1]
            name = entry["UnitId"]
            count = int(entry["NumToBuild"])
            if not re.fullmatch(r"[A-Za-z0-9_]{1,47}", name) or name in used or count != entry["NumToBuild"]:
                raise ValueError(f"Invalid or duplicate order in {path}")
            used.add(name)
            names.add(name)
            economy = units[name]
            row.extend((name, str(count), str(economy["MassValue"]), str(economy["EnergyValue"])))
            choices += 1
        rows.append((" ".join(row), path, spec["BlueprintId"]))
    return rows, choices, names


def compare():
    rows, choices, names = read_factories()
    cases = [row for row in rows for _ in range(4)]
    payload = (str(len(cases)) + "\n" + "".join(r[0] + "\n" for r in cases)).encode("ascii")
    traces = []
    raw = []
    for prefix in ("orig32", "port64"):
        process = subprocess.run([BUILD / f"{prefix}_skirmfactory.exe", "--input"],
                                 cwd=BUILD, input=payload, stdout=subprocess.PIPE, check=True,
                                 timeout=60, creationflags=subprocess.CREATE_NO_WINDOW)
        raw.append(process.stdout)
        lines = process.stdout.replace(b"*AI DEBUG: Could not build a unit from a factory\r\n", b"")
        lines = lines.replace(b"*AI DEBUG: Could not build a unit from a factory\n", b"").splitlines()
        if len(lines) != len(cases):
            raise ValueError(f"Unexpected {prefix} trace size {len(lines)}")
        traces.append(lines)
    orders = 0
    for i, (a, b) in enumerate(zip(*traces)):
        _, path, name = cases[i]
        if a != b:
            raise ValueError(f"Factory mismatch for {name} in {path} at input {i}\n{a}\n{b}")
        counts = a.rsplit(b"]", 1)[1].split()
        issued = int(counts[3], 16)
        if i % 4 == 0 and not issued:
            raise ValueError(f"No order with full budget for {name} in {path}")
        orders += issued
    if raw[0] != raw[1]:
        raise ValueError("Differences in factory diagnostics")
    print(f"Matched {len(rows)} factories, {choices} choices, {len(names)} unit types, "
          f"{len(cases)} budget scenarios, {orders} commands")


if __name__ == "__main__":
    compare()
