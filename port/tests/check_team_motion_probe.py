"""Compare completed drone motion after fresh and same-process PC and native loads.

Preserve the warm-vs-fresh difference. Require the native player to reproduce
each individual PC frame under the corresponding process history.
"""
import hashlib
import math
import re
import struct
import sys

from check_opening_probe import require
from check_reload_probe import events
from check_stockteamsaves import BEATS, STAGES, states
from check_trial import MAP, probe_report


FIRST = STAGES[-1][0]
LAST = FIRST + BEATS


def check_history(pc, warm):
    require("OnPostLoad" in pc and "CloseConnector" in pc
            and {s.lower() for s in re.findall(r"Map loader (\S+?\.scmap)\b", pc, re.I)} == {MAP}
            and events(pc, "SC2LAB") == [["LOAD", "5900"], ["UI", "5900"], ["FINISH", "6071"]],
            "Expected the late eight-army load")
    prep, transition = events(pc, "SC2PRE"), events(pc, "SC2WARM")
    if not warm:
        require(not prep and not transition, "Unexpected preceding session")
        return
    require(transition == [["ENTER", "1", "action", "function"], ["ASK", "5900"],
                           ["RESULT", "true", "true"], ["ENTER", "5900", "action", "function"]],
            "Missing same-process transition")
    starts = (1, 6, 5, 8, 3, 4, 2, 7)
    for index, army in enumerate(starts):
        row = ["S", str(index+1), f"ARMY_{army}", str(index % 3 + 1), str(index // 4 + 2),
               str(index), "false" if index else "true"]
        if index:
            row.append("Cheat" if index == 7 else "Normal")
        require(prep[index:index+1] == [row], "Wrong prior army or personality")
    require(prep[8:10] == [["SEED", "73531"], ["START", "0"]], "Wrong prior match")
    samples = prep[10:]
    expected = sorted([*range(250, FIRST, 250), 4180, 5899, FIRST])
    require([row[:2] for row in samples] == [["T", str(t)] for t in expected]
            and all(len(row) == 3 and int(row[2]) > 0 for row in samples), "Missing prior match samples")
    for tick, count in ((2250, 172), (4180, 270), (5900, 338)):
        require(["T", str(tick), str(count)] in samples, "Prior unit count differs")


def motion_hash(tick, units):
    # Match TeamSaveCheck::Snapshot's packed uint32 words. The PC emits
    # nine significant digits, enough to round-trip the six float32 values.
    raw = bytearray(struct.pack("<I", tick))
    for unit, motion in sorted(units.items()):
        raw.extend(struct.pack("<I6f", unit, *motion))
    return hashlib.md5(raw, usedforsecurity=False).hexdigest()


def motion(pc):
    result, units = {}, {}
    tick = FIRST
    rows = events(pc, "SC2MOTION")
    require(rows[-1:] == [["END", str(LAST+1)]], "Incomplete end-of-frame capture")
    for row in rows[:-1]:
        # Lua first observes a completed physics update during the next tick.
        require(len(row) >= 3 and tick <= LAST and row[1] == str(tick+1), "Missing or wrong tick")
        if row[0] == "T":
            require(units and row[2:] == [str(len(units))], "Wrong drone count")
            result[tick] = motion_hash(tick, units), units
            tick += 1
            units = {}
        else:
            require(row[0] == "U" and len(row) == 9, "Malformed drone sample")
            unit = int(row[2])
            require(0 <= unit < (8 << 20) and unit not in units, "Wrong or duplicate drone")
            vector = tuple(map(float, row[3:]))
            require(all(math.isfinite(x) for x in vector),
                    "Non-finite position or velocity")
            try:
                units[unit] = struct.unpack("<6f", struct.pack("<6f", *vector))
            except OverflowError as e:
                raise ValueError("Invalid float32 observation") from e
    require(tick == LAST+1 and not units, "Incomplete PC trace")
    return result


def compare(pc_fresh, pc_warm, native_fresh, native_warm):
    check_history(pc_fresh, False)
    check_history(pc_warm, True)
    fresh, warm = motion(pc_fresh), motion(pc_warm)
    try:
        cold_state, warm_state = states(native_fresh), states(native_warm)
    except SystemExit as e:
        raise ValueError(str(e)) from e
    mismatches = {"core": [], "early_motion": [], "fresh": [], "warm": []}
    changed_ticks, changed_units = [], set()
    changes = 0
    max_distance = 0.0
    for (tick, a, b), (_, x, y) in zip(cold_state, warm_state, strict=True):
        if a != x:
            mismatches["core"].append(tick)
        if tick < FIRST:
            if b != y:
                mismatches["early_motion"].append(tick)
            continue
        if fresh[tick][0] != b.lower():
            mismatches["fresh"].append(tick)
        if warm[tick][0] != y.lower():
            mismatches["warm"].append(tick)
        left, right = fresh[tick][1], warm[tick][1]
        require(left.keys() == right.keys(), "Prior match changed the set of drones")
        if fresh[tick][0] != warm[tick][0]:
            changed_ticks.append(tick)
        for unit, v in left.items():
            other = right[unit]
            if v != other:
                changes += 1
                changed_units.add(unit)
                max_distance = max(max_distance, math.dist(v[:3], other[:3]))
    require(changed_ticks and changed_ticks[0] > FIRST, "Expected a common start and later PC variation")
    return {"status": "different" if any(mismatches.values()) else "match",
            "native_frames": len(cold_state), "pc_frames_each": len(fresh),
            "samples_each": sum(len(pair[1]) for pair in fresh.values()), "mismatches": mismatches,
            "pc_variation": {"first": changed_ticks[0], "last": changed_ticks[-1],
                             "frames": len(changed_ticks), "samples": changes,
                             "drone_ids": sorted(changed_units), "max_distance": max_distance}}


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc_fresh", "pc_warm", "native_fresh", "native_warm")))
