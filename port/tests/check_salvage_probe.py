"""Compare shield damage and radar salvage on both sides of a controlled run."""
import math
import sys

from check_opening_probe import require, uint
from check_outcome_probe import numbers, run_report
from check_trial import compare_trials, finish, probe_rows


def shield_events(rows):
    start, maximum = 40, 10000
    require(rows[start] == ["10000", "1500", "6000"], "Unexpected initial shield or buildings")
    hit = broken = damage = recovery = None
    for t, (shield, generator, station) in rows.items():
        hp = float(shield)
        require(0 <= hp <= maximum and 0 < float(station) <= 6000 and float(generator) > 0,
                "Invalid health or building destroyed")
        if hp < maximum and hit is None:
            hit = t
        if hp == 0 and broken is None:
            broken = t
        if broken and hp and recovery is None:
            recovery = t
        if float(station) < 6000 and damage is None:
            damage = t
    require(hit and broken and damage and recovery and hit < broken <= damage < recovery
            and recovery-broken == 400 and float(rows[recovery][0]) == maximum,
            "Missing shield break, protected damage or recharge")
    return dict(first_hit=hit, broken=broken, station_hit=damage, restored=recovery)


def reclaim_events(rows):
    require(rows[20][:3] == ["1", "1000", "-"] and rows[30][:3] == ["2", "500", "Reclaim"]
            and rows[380][:3] == ["3", "1000", "-"] and rows[390][0] == "4",
            "Expected a damaged radar and a second intact radar")
    mass, energy = map(float, rows[19][-2:])
    result = []
    for first, last in ((30, 379), (391, 550)):
        start = next((t for t in range(first, last) if rows[t][2] == "Reclaim"), None)
        require(start is not None, "No reclaim order")
        require(start == 30 if first == 30 else rows[start][:2] == ["5", "900"],
                "Wrong target for reclaim")
        end = next((t for t in range(start+1, last+1) if rows[t][2] == "-"), None)
        require(end and rows[end][1] == "-1" and all(rows[t][2] == "-" for t in range(end, last+1)),
                "Target remained or order never cleared")
        yield_mass = math.fsum(float(rows[t][-2])-mass for t in range(first, last+1))
        yield_energy = math.fsum(float(rows[t][-1])-energy for t in range(first, last+1))
        require(abs(yield_mass-18) < .001 and yield_energy == 0, "Wrong net reclaim income")
        result.append(dict(start=start, finish=end, mass=yield_mass, energy=yield_energy))
    return result


def parse(text):
    rows = probe_rows(text, "SC2SALVAGE")
    defense, reclaim = {}, {}
    for t in range(1, 851):
        if t >= 40:
            row = next(rows, [])
            require(len(row) == 5 and row[:2] == ["D", str(t)], f"Expected shield sample {t}")
            numbers(row[2:])
            defense[t] = row[2:]
        if t <= 550:
            row = next(rows, [])
            require(len(row) == 11 and row[:2] == ["R", str(t)] and uint(row[2]) <= 5
                    and row[4] in ("-", "Reclaim"), f"Expected radar sample {t}")
            numbers([row[3], *row[5:]])
            reclaim[t] = row[2:]
    finish(rows, 850)
    return dict(defense=defense, reclaim=reclaim), dict(shield=shield_events(defense), yields=reclaim_events(reclaim))


def compare(pc, x64):
    return compare_trials(pc, x64, parse)


if __name__ == "__main__":
    sys.exit(run_report(compare, __doc__))
