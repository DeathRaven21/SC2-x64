"""Compare formation, dispatch and controller startup for supplied base and DLC skirmish plans."""

import re
import subprocess

from blueprint_data import BUILD, blueprints


# Plan numbers in the simulation. Neural bombers use the air attack factory.
TASKS = {
    "LandAttack": 2, "LandGuardExpansion": 3, "Artillery": 12, "ShieldMelter": 13,
    "TML": 14, "Nuke": 15, "AntiNuke": 16, "AirScout": 19, "LandScout": 20,
    "NeuralLandAttack": 21, "NeuralAirAttack": 22, "NeuralBomberAttack": 23,
    "NeuralNavalAttack": 24, "NUCAttack": 25, "LandGuardBase": 26,
    "AirGuardBase": 27, "NavalGuardBase": 28, "RogueNanite": 29,
    "UnitMagnet": 30, "MassFab": 33, "Aegis": 34, "Illuminator": 35,
}


def read_plans():
    templates = {}
    forms = []
    for path, kind, data in blueprints():
        if kind not in ("PlatoonBlueprint", "SkirmishFormBlueprint"):
            continue
        if path.startswith("mods/") and not path.startswith("mods/DLC1/shadow/"):
            raise ValueError(f"Unexpected plan catalog in {path}")
        dlc = path.startswith("mods/")
        if kind == "PlatoonBlueprint":
            key = dlc, data["BlueprintId"]
            if key in templates:
                raise ValueError(f"Duplicate template {key}")
            templates[key] = data["GlobalSquads"]
        else:
            forms.append((dlc, path, data))
    if not forms:
        raise ValueError("No skirmish form blueprints")
    lines = [str(len(forms))]
    checks = []
    names = set()
    for dlc, path, spec in forms:
        name = spec["PlatoonTemplate"]
        names.add(name)
        # DLC shadow records can also refer to templates inherited from the base game.
        squads = templates[(dlc, name)] if (dlc, name) in templates else templates[False, name]
        if len(squads) not in (1, 2):
            raise ValueError(f"Unexpected number of squads in {name}")
        primary = spec["PlatoonBehavior"]
        alternate = spec.get("AlternatePlatoonBehavior")
        fields = [spec["BlueprintId"], name, primary, alternate or "-", str(len(squads))]
        categories = set()
        count = 0
        required = False
        for j in range(1, len(squads) + 1):
            group = squads[j]
            category = group["Category"]
            lo, hi = int(group["UnitMin"]), int(group["UnitMax"])
            if (lo != group["UnitMin"] or hi != group["UnitMax"] or not 0 <= lo <= hi <= 10000
                    or hi < 1 or group["Squad"] != "Attack" or category in categories):
                raise ValueError(f"Unsupported squad in {name}")
            categories.add(category)
            required |= lo > 0
            count += max(1, lo)
            fields.extend((str(lo), str(hi), category, group["Squad"], group["FormationName"]))
        if not required or count > 24 or not all(re.fullmatch(r"[-A-Za-z0-9_', ]{1,200}", s) for s in fields):
            raise ValueError(f"Unexpected data in {name} from {path}")
        lines.extend(fields)
        checks.append((path, name, count, TASKS[primary], TASKS[alternate] if alternate else None))
    return ("\n".join(lines) + "\n").encode("ascii"), checks, len(names)


def check_mode(payload, checks, launch):
    arg = "--launch" if launch else "--input"
    # One native class implements the three base guards, and one covers artillery and TML.
    classes = {i: name for name, i in TASKS.items()}
    classes.update({12: "Bombardment", 14: "Bombardment", 23: "NeuralAirAttack",
                    25: "NUC", 26: "GuardBase", 27: "GuardBase", 28: "GuardBase", 30: "Magnet"})
    traces = []
    for prefix in ("orig32", "port64"):
        p = subprocess.run([BUILD / f"{prefix}_skirmplans.exe", arg], cwd=BUILD,
                           input=payload, stdout=subprocess.PIPE, check=True, timeout=30)
        traces.append(p.stdout)
    if traces[0] != traces[1]:
        raise ValueError(f"Different skirmish plan traces using {arg}")
    text = traces[0].decode("ascii").replace("\r\n", "\n")
    alternate_log = "*AI LOG: Brain 1: Current Tick 5007: Using alternate behavior for form task\n"
    rows = text.replace(alternate_log, "ALT").splitlines()
    if len(rows) != 3 * len(checks):
        raise ValueError(f"Expected three trials for every plan, got {len(rows)} lines")
    for idx, line in enumerate(rows):
        path, name, count, primary, alternate = checks[idx // 3]
        mode = idx % 3
        if not line.startswith(f"{idx} [{name.lower()}]"):
            raise ValueError(f"Unexpected lookup in {path} for {name}")
        if mode == 2:
            expected = " denied"
        else:
            switched = mode == 1 and alternate is not None
            plan = alternate if switched else primary
            prefix = ("ALT" if switched else "") + f" {count} {plan} "
            if launch:
                # Constructors can resolve additional target priorities through the category catalog.
                flag = int(plan not in (3, 26, 27, 28, 29, 30, 33, 34))
                ending = f" {classes[plan]} 0 1 {flag}"
                if not re.search(re.escape(prefix) + r"(?:\{[^{}]*\})*" + re.escape(ending) + "$", line):
                    raise ValueError(f"Incorrect controller in {path} for {name}: {line}")
                continue
            expected = prefix + f"P{22 if plan == 23 else plan} "
        if not line.endswith(expected):
            raise ValueError(f"Incorrect dispatch in {path} for {name}: {line}")
    return len(rows)


def compare():
    payload, checks, templates = read_plans()
    trials = check_mode(payload, checks, False) + check_mode(payload, checks, True)
    dlc = sum(path.startswith("mods/") for path, *_ in checks)
    alternates = sum(entry[-1] is not None for entry in checks)
    print(f"Matched {len(checks)} skirmish forms ({len(checks) - dlc} base, {dlc} DLC), "
          f"{templates} templates, {alternates} alternate behaviors, {trials} trials, "
          f"{2 * len(checks)} child launches")


if __name__ == "__main__":
    compare()
