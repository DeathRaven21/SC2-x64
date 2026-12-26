"""Compare PC tactical pings with recorded x64 playback and the hidden player.

Run check_ping_probe.py PC.log replay.log player.log [--report new.json].
Use the same ping.lua on both sides and ping_ui.lua only on the PC.
"""
import re
import sys

from check_opening_probe import require, uint
from check_outcome_probe import difference, numbers
from check_trial import playback_counts, probe_report, probe_rows, player_world


PINGS = (("alert", "yellow", "alert_marker"), ("move", "blue", "move"),
         ("attack", "red", "attack_marker"))


def read_sim(rows):
    require(all(r and r[0] in ("DATA", "T", "MESH", "GONE", "END") for r in rows),
            "Unknown ping event")
    require(rows[-1:] == [["END", "170", "3"]] and len(rows) == 176, "Incomplete ping trace")
    samples = [r for r in rows if r[0] == "T"]
    require(len(samples) == 166 and all(len(r) == 3 and uint(r[1]) == t
            for t, r in enumerate(samples, 5)), "Incomplete ping ticks")
    data = [r for r in rows if r[0] == "DATA"]
    meshes = [r for r in rows if r[0] == "MESH"]
    removed = [r for r in rows if r[0] == "GONE"]
    require(len(data) == len(meshes) == len(removed) == 3, "Missing tactical ping")
    start = []
    for i, (d, m, g) in enumerate(zip(data, meshes, removed), 1):
        require(len(d) == 11 and len(m) == 3 and len(g) == 4 and uint(m[2]) > 0,
                "Malformed ping")
        numbers(d[7:10])
        require(d[5] == "0" and uint(d[6]) > 0 and uint(m[1]) == uint(d[1])+1
                and g[2] == m[2] and uint(g[1]) == uint(m[1])+uint(g[3]), "Invalid mesh lifetime")
        # The PC log prints some distinct IDs identically as single precision
        # numbers. Associate each mesh with its creation tick and age.
        if start:
            require(start[-1] < uint(m[1]), "Pings out of order")
        start.append(uint(m[1]))
    for _, tick, count in samples:
        live = sum(born < int(tick) < uint(r[1]) for born, r in zip(start, removed))
        require(uint(count) == live, f"Wrong live count at tick {tick}")
    return dict(enumerate(rows)), data


def compare(pc, x64, player):
    rows = list(probe_rows(pc, "SC2PING"))
    ui = [r for r in rows if r[0] in ("KEY", "DISPLAY", "EXIT")]
    sim = [r for r in rows if r[0] not in ("KEY", "DISPLAY", "EXIT")]
    reference, data = read_sim(sim)
    observed, _ = read_sim([line.split()[1:] for line in x64.splitlines()
                            if line.startswith("SC2PING ")])
    require(len(ui) == 7 and ui[-1][0] == "EXIT" and len(ui[-1]) == 2
            and uint(ui[-1][1]) >= 170, "Missing PC display events")
    for i, (d, spec) in enumerate(zip(data, PINGS), 1):
        key, display = ui[2*i-2:2*i]
        require(len(key) == 3 and key[0] == "KEY" and key[2] == f"F{i+4}"
                and len(display) == 5 and display[0] == "DISPLAY"
                and uint(key[1]) <= uint(d[1]) <= uint(display[1]), "Bad PC ping sequence")
        require(tuple(d[2:5]) == tuple(display[2:]) == spec
                and list(map(float, d[7:10])) == [660+i*5, 22, 349+i*4]
                and d[6] == "6" and uint(d[1])+61 < 170
                and ["GONE", str(uint(d[1])+61)] in [r[:2] for r in sim],
                "Unexpected PC ping style, coordinates or expiry")
    commands, reports = playback_counts(x64, 170)
    player_world(player)
    require(re.search(r"^HUD F5 alert yellow, F6 move blue, F7 attack red cleared at tick [1-9]\d*\s*$",
                      player, re.M), "Missing player ping placement or expiry")
    delta = difference(reference, observed)
    return dict(status="different" if delta["different"] else "match", events=delta,
                commands=commands, reports=reports, ticks=166, pings=[r[1:] for r in data])


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__))
