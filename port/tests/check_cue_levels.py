"""Compare the timed cue measurements from two private game sessions.

Each directory contains meter.csv and timing.tsv. Times in the latter are
milliseconds since the meter's ready marker, then a tab and a cue message.
Report audibility, level and timing separately. Evaluate the overall mix
by listening on the target device.
"""
from pathlib import Path
import argparse
import csv
import hashlib
import json
import math

CUES = {"menu": (20, 9), "select": (35, 9), "move": (50, 9),
        "halt": (65, 9), "weapon": (80, 10), "explosion": (96, 11),
        "voice": (114, 21), "result": (143, 22), "lose": (173, 22)}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def db(value):
    return round(20 * math.log10(max(value, 1e-9)), 3)


def read_trace(folder):
    timing, meter = folder / "timing.tsv", folder / "meter.csv"
    events = []
    for line in timing.read_text(encoding="ascii").splitlines():
        ms, tag = line.split("\t")
        events.append((float(ms), tag.split()))
    require(len(events) == 2 * len(CUES) + 2 and events[0][1][:2] == ["READY", "8"]
            and events[-1][1] == ["END", "203"], "Incomplete cue run")
    require(all(math.isfinite(t) for t, _ in events)
            and all(0 <= a[0] < b[0] for a, b in zip(events, events[1:])), "Unordered cue times")
    ready = events[0][1]
    require(len(ready) == 3 and abs(float(ready[2]) - .05) < 1e-6,
            "Unexpected master volume")
    with meter.open(encoding="ascii", newline="") as stream:
        rows = list(csv.DictReader(stream))
    require(rows, "Empty meter file")
    levels = []
    for i, row in enumerate(rows):
        t, peak, rms = (float(row[k]) for k in ("packet_ms", "peak", "rms"))
        require(math.isfinite(t) and t >= 0 and (not i or t > levels[-1][0]),
                "Missing or invalid packet timestamp")
        require(int(row["first_frame"]) == i*480 and int(row["frames"]) == 480,
                "Missing or incomplete 10 ms bin")
        require(0 <= rms <= peak + 1e-8 and math.isfinite(peak), "Invalid level")
        # WASAPI marks a discontinuity with bit 0 and a timestamp error with bit 2.
        # A device can set the discontinuity flag on its first packet.
        require(not (int(row["flags"]) & (5 if i else 4)), "Invalid device packet")
        levels.append((t, peak, rms))
    # Include the device tail after StopSound. The PC queue can hold sound
    # for more than 140 ms. Leave a wide gap before the next cue.
    tail = 250
    result = {}
    for i, (name, (tick, length)) in enumerate(CUES.items()):
        start, play = events[1+2*i]
        stop, end = events[2+2*i]
        require(play[:4] == ["PLAY", name, str(tick), "true"] and end == ["STOP", str(tick+length)],
                "Unexpected playback sequence for " + name)
        gain = 10 ** (-10/20) if name in ("result", "lose") else 1.
        require(len(play) == 5 and abs(float(play[4]) - gain) < 1e-6,
                "Unexpected category volume for " + name)
        require(abs(stop - start - 100*length) <= 100, "Unexpected duration for " + name)
        require(levels[0][0] <= start-70 and levels[-1][0] >= stop+tail, "Incomplete coverage for " + name)
        segment = [(t-start, peak, rms) for t, peak, rms in levels if start-70 <= t < stop+tail]
        require(segment and segment[0][0] <= -50 and segment[-1][0] >= stop-start+tail-20
                and all(b[0] - a[0] <= 25 for a, b in zip(segment, segment[1:])),
                "Discontinuous output for " + name)
        window = [sample for sample in segment if sample[0] >= 0]
        peak = max(p for _, p, _ in window)
        background = max(p for t, p, _ in segment if t < 0)
        rms = math.sqrt(sum(r*r for _, _, r in window) / len(window))
        # Ignore tails below -90 dBFS and flag an onset obscured by a previous cue.
        gate = max(10 ** (-90/20), peak*.01)
        onset = next((round(t, 1) for t, p, _ in window if p >= gate), None)
        result[name] = dict(audible=onset is not None, peak_db=db(peak), rms_db=db(rms),
                            onset_ms=onset if background < gate else None,
                            prior_db=db(background), length_ms=round(stop-start, 1))
    return dict(cues=result, frames=480*len(rows),
                hashes={f.name: hashlib.sha256(f.read_bytes()).hexdigest() for f in (meter, timing)})


def compare(first, second):
    pc, player = read_trace(first), read_trace(second)
    deltas = {}
    for name in CUES:
        a, b = pc["cues"][name], player["cues"][name]
        times = (a["onset_ms"], b["onset_ms"])
        both = a["audible"] and b["audible"]
        deltas[name] = dict(audibility_agrees=a["audible"] == b["audible"],
                            rms_db=round(b["rms_db"]-a["rms_db"], 3) if both else None,
                            onset_ms=round(times[1]-times[0], 1) if None not in times else None)
    return dict(reference=pc, player=player, player_minus_reference=deltas,
                matching_audibility=sum(d["audibility_agrees"] for d in deltas.values()))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("player", type=Path)
    args = parser.parse_args()
    print(json.dumps(compare(args.reference, args.player), indent=2))
