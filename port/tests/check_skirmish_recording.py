"""Compare the supplied Seton's Clutch REC samples with two x64 simulations."""
import argparse
from collections import Counter
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile

from check_skirmish import BUILD, stage


def parse(text):
    economics, units = {}, {}
    # Compare the displayed precision of the original records. The final
    # letters on PC unit rows describe orders, outside this measurement.
    for line in text.split("REC START")[-1].splitlines():
        match = re.search(r"\bREC ([EU]) (.+)$", line)
        if not match:
            continue
        parts = match[2].split()
        if len(parts) < 3:
            raise ValueError(f"Incomplete REC {match[1]} sample")
        key = int(parts[0]), int(parts[1])
        if match[1] == "E":
            if key in economics or len(parts) != 7:
                raise ValueError(f"Duplicate or incomplete economy sample at {key}")
            economics[key] = tuple(parts[2:])
        else:
            unit = int(parts[2])
            group = units.setdefault(key, {})
            if unit in group or len(parts) < 9:
                raise ValueError(f"Duplicate or incomplete unit {unit} at {key}")
            group[unit] = tuple(parts[3:9])
    return economics, units


def reference(text):
    economy, units = parse(text)
    ticks = [t for t, side in economy if side == 1]
    # Changes to the recorded interval or endpoints need a new comparison
    # scope. A missing row must never improve the score.
    if ticks != list(range(609, 8881, 9)) or set(economy) != {(t, i) for t in ticks for i in (1, 2)}:
        raise ValueError("Expected the complete two-army December Seton's Clutch recording")
    for t in ticks:
        if (t, 2) not in units or ((0 in units.get((t, 1), {})) != (t <= 8862)):
            raise ValueError(f"Missing army or unexpected commander lifetime at {t}")
    for t in ticks:
        if t < 3156 and set(units[t, 1]) != {0, 1, 2}:
            raise ValueError(f"Incomplete original starting roster at {t}")
    return ticks, economy, units


def events(ticks, units):
    def damaged(t):
        return any(row[3] != row[4] for row in units.get((t, 1), {}).values())
    return (next((t for t in ticks if damaged(t)), None),
            next((t for t in ticks if 0 not in units.get((t, 1), {})), None))


def stopped(text):
    # Only the harness emits this terminal row, after checking the result
    # and the two Lua brains. Truncated output alone is never a defeat.
    marks = [s for s in text.splitlines() if s.startswith("REC STOP")]
    if not marks:
        return None
    result = re.fullmatch(r"REC STOP (\d+) defeat", marks[0])
    if len(marks) != 1 or result is None:
        raise ValueError("Invalid x64 terminal event")
    return int(result[1])


def compare(original, passive, active):
    ticks, pc, roster = reference(original)
    idle, idle_units = parse(passive)
    ai, ai_units = parse(active)
    stop = stopped(active)
    if stopped(passive) is not None or (stop is not None and not ticks[0] < stop <= ticks[-1]):
        raise ValueError("Unexpected x64 terminal tick")
    active_ticks = [t for t in ticks if stop is None or t <= stop]
    for scope, values, source in ((ticks, idle, idle_units), (active_ticks, ai, ai_units)):
        if set(values) != {(t, seat) for t in scope for seat in (1, 2)}:
            raise ValueError("Missing or extra x64 economy sample")
        if not source.keys() <= values.keys():
            raise ValueError("Unexpected x64 unit sample")
        if 0 not in source.get((ticks[0], 1), {}) or any((t, 2) not in source for t in scope):
            raise ValueError("Missing x64 starting commander or opponent roster")
    hit, lost = events(ticks, roster)
    if (hit, lost) != (3156, 8871):
        raise ValueError("The reference contact or defeat boundary changed")
    opening = [t for t in ticks if t < hit]
    alive = [t for t in ticks if t < lost]

    def differences(scope, left, right):
        # No U row is emitted after the army has lost its last unit.
        # Mandatory economy samples have already been checked above.
        bad = [t for t in scope if left.get((t, 1), {}) != right.get((t, 1), {})]
        return dict(total=len(scope), equal=len(scope)-len(bad), first=bad[0] if bad else None)

    def army(table):
        return dict(sorted(Counter(row[0] for row in table[ticks[0], 2].values()).items()))

    first = ticks[0], 2
    other_hit, other_loss = events(active_ticks, ai_units)
    if stop is not None and other_loss is None:
        raise ValueError("Reported defeat without a sampled commander loss")
    if other_loss and any(0 in ai_units.get((t, 1), {}) for t in active_ticks if t > other_loss):
        raise ValueError("Commander reappeared after recorded loss")
    return dict(samples=len(ticks), first=ticks[0], last=ticks[-1],
                active_samples=len(active_ticks), active_stop=stop, after_stop=len(ticks)-len(active_ticks),
                idle_economy=differences(alive, pc, idle),
                idle_roster=differences(opening, roster, idle_units),
                opening_tick=ticks[0], pc_army=army(roster), x64_army=army(ai_units),
                pc_ai_resources=pc[first], x64_ai_resources=ai[first],
                pc_damage=hit, x64_damage=other_hit, pc_loss=lost, x64_loss=other_loss,
                active_economy=differences(active_ticks, pc, ai),
                active_roster=differences(active_ticks, roster, ai_units),
                seed=73531, reference_seed=None)


def run(root, ticks, ai):
    mode = "--skirmish-samples" + ("-ai" if ai else "")
    env = os.environ.copy()
    for name in ("USERPROFILE", "HOME", "APPDATA", "LOCALAPPDATA", "TEMP", "TMP"):
        env[name] = str(root)
    result = subprocess.run([BUILD / "port64_rulesdata.exe", mode], cwd=root, env=env,
                            input=" ".join(map(str, ticks)).encode("ascii"), timeout=900,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            creationflags=subprocess.CREATE_NO_WINDOW)
    output = result.stdout.decode("utf-8", "replace")
    stop = stopped(output)
    if (result.returncode or re.search(r"(?m)^callback ", output)
            or (stop is not None and (not ai or not ticks[0] < stop <= ticks[-1]))
            or not output.rstrip().endswith(f"finished {stop or ticks[-1]} callback_errors 0 fatal 0")):
        raise RuntimeError(f"Incomplete {mode} run with code {result.returncode}\n{output[-800:]}")
    return output


def check(recording, report):
    if recording.resolve() == report.resolve():
        raise ValueError("The report must have its own path")
    data = recording.read_bytes()
    text = data.decode("utf-8", "replace")
    ticks, _, _ = reference(text)
    with tempfile.TemporaryDirectory(prefix="recording-", dir=BUILD) as temp:
        folder = Path(temp)
        stage(folder)
        passive = run(folder, ticks, False)
        active = run(folder, ticks, True)
    result = compare(text, passive, active)
    result["reference_sha256"] = hashlib.sha256(data).hexdigest()
    result["player_sha256"] = hashlib.sha256((BUILD / "port64_rulesdata.exe").read_bytes()).hexdigest()
    report.write_text(json.dumps(result, indent=2, sort_keys=True)+"\n", encoding="utf-8")
    for field in ("idle_economy", "idle_roster", "active_economy", "active_roster"):
        row = result[field]
        print(field, row["equal"], "of", row["total"], "first difference", row["first"])
    if result["active_stop"] is not None:
        print("x64 defeat at", result["active_stop"], "remaining PC samples excluded", result["after_stop"])
    print("First damage PC and x64", result["pc_damage"], result["x64_damage"])
    print("Commander absent PC and x64", result["pc_loss"], result["x64_loss"])
    print("AI comparison is observational. The recording has no seed or original command stream.")
    if any(result[field]["first"] is not None for field in ("idle_economy", "idle_roster")):
        raise SystemExit("Idle player fields differ from the original recording")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("recording", type=Path, help="live_mp001_ai2_dec02.log")
    parser.add_argument("--report", type=Path, default=BUILD / "skirmish-recording.json")
    args = parser.parse_args()
    check(args.recording, args.report)
