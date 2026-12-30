"""Compare the original muted battle audio log with --test-combat-audio."""
import hashlib
import re
import sys

from check_opening_probe import require
from check_trial import probe_report


REQUESTS = ("select", "move", "step", "halt", "commander", "track", "tank", "blast", "destroy")


def records(text):
    rows = [s.split("SC2MIX ", 1)[1].strip() for s in text.splitlines() if "SC2MIX " in s]
    require(len(rows) == 13 and rows[:2] == ["TICK 10", "MUTE 0"]
            and rows[-2:] == ["STOP track", "END"], "Incomplete or unexpected combat events")
    names = []
    for key, row in zip(REQUESTS, rows[2:-2]):
        prefix = f"PLAY {key} true "
        require(row.startswith(prefix) and row[len(prefix):].startswith("SC2/"),
                f"Expected a valid {key} event handle")
        names.append(row[len(prefix):])
    return names


def native(text):
    text = text.replace("\r", "")
    require(text.splitlines().count("Player audio opened offline events 2730 banks 9") == 1
            and "Player audio opened XAudio" not in text and "Audio unavailable" not in text,
            "Expected the private offline mixer")
    require("SC2_MP_001 1024 x 1024 " in text and "Combat audio starts 9" in text.splitlines()
            and "finished 10 callback_errors 0 fatal 0" in text.splitlines(), "Incomplete x64 match")
    # The installed player also reports which embedded helper was loaded
    # and the device layout. Neither line describes an output buffer.
    rows = []
    metadata = set()
    for line in text.splitlines():
        if not line.startswith("Player audio ") or line.startswith(("Player audio opened ", "Player audio source ")):
            continue
        info = re.fullmatch(r"Player audio (helper profile Audio-[0-9a-f]{16}/SC2-StockAudio32\.exe"
                            r"|layout [1-9]\d* speakers)", line)
        if info:
            field = info[1].split()[0]
            require(field not in metadata, f"Duplicate player audio {field}")
            metadata.add(field)
        else:
            rows.append(line)
    require(len(rows) == 2, "Unexpected mixer report count")
    counts = []
    for row, stage, frames in zip(rows, ("muted", "audible"), (4800, 48000)):
        sample = re.fullmatch(rf"Player audio {stage} frames {frames} signal (\d+) active (\d+) "
                              r"starts (\d+) missing 0 errors 0", row)
        require(sample, f"Missing event, read error or incomplete {stage} buffer")
        signal, active, starts = map(int, sample.groups())
        require(0 <= signal <= frames and (signal == 0) == (stage == "muted"),
                f"Wrong {stage} output")
        require(starts >= 9, "Some combat requests did not start")
        counts.append(dict(frames=frames, signal=signal, active=active, starts=starts))
    return counts


def compare(pc, x64):
    require("Audio: Verbose logging enabled" in pc and "Audio: Initialization complete" in pc
            and "FMOD version:" in pc and "FMOD::LoadFEV: Loaded file" in pc
            and "/maps/SC2_MP_001/" in pc and "CloseConnector" in pc,
            "Expected verbose audio from a complete original skirmish")
    require(not re.search(r"(?im)^.*(?:audio|fmod).*(?:error|failed|missing)|^.*(?:error|failed).*fmod", pc),
            "Original audio log contains errors")
    names = records(pc)
    require(records(x64) == names, "Different events resolved from the unit or weapon definitions")
    return {"status": "match", "tick": 10, "events": list(REQUESTS), "stopped": "track",
            "event_names_sha256": hashlib.sha256("\n".join(names).encode()).hexdigest(),
            "offline_buffers": native(x64)}


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
