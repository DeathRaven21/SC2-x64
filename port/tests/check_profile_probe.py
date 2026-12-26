"""Compare a private title edit, its control and both restarts to the native device."""
import re
import sys

from check_opening_probe import require
from check_reload_probe import events
from check_trial import probe_report


BASE = ["1024,768,100", "0", "64", "4"]
EDIT = ["1024,768,100", "1", "0", "4"]


def original(text, reopen):
    rows = events(text, "SC2PREF")
    expected = ["OPEN", "EXIT"] if reopen else ["OPEN", "EDITING", "PENDING", "AFTER", "EXIT"]
    require("CloseConnector" in text and [r[:1] for r in rows] == [[k] for k in expected],
            "Missing private title stages")
    observations = {}
    for row in rows:
        if row[0] in ("EDITING", "EXIT"):
            require(len(row) == 1, "Malformed title stage")
            continue
        require(len(row) == 6 and row[1] == "true", "Need private profile and four settings")
        observations[row[0]] = row[2:]
    return observations


def device(log, settings):
    adapter, sync, sample, _ = settings
    width, height, rate = map(int, adapter.split(","))
    packed = int(sample)
    aa = f"samples {packed >> 5} quality {packed & 31}"
    interval = 1 if sync == "1" else 2147483648
    lines = log.splitlines()
    modes = [r for r in lines if r.startswith("PC display fullscreen ")]
    pattern = rf"PC display fullscreen {width}x{height} refresh {rate} adapter \d+ exclusive [01]"
    return (len(modes) == 1 and re.fullmatch(pattern, modes[0]) is not None
            and lines.count(f"PC display sync {sync} {aa}") == 1
            and lines.count(f"Physical swap interval {interval} {aa}") == 1)


def compare(accept, cancel, read_accept, read_cancel, player, device_accept, device_cancel):
    results = {}
    for name, changed, reopened, physical, final in (
            ("accept", accept, read_accept, device_accept, EDIT),
            ("cancel", cancel, read_cancel, device_cancel, BASE)):
        first = original(changed, False)
        second = original(reopened, True)
        results[name + "_same_input"] = first["OPEN"] == first["PENDING"] == BASE
        results[name + "_stored"] = first["AFTER"] == second["OPEN"] == final
        results[name + "_applied"] = device(physical, final)
    lines = player.splitlines()
    results["native_title"] = all(lines.count("Local profile " + stage) == count for stage, count in (
        ("retained primary adapter 1024,768,100", 2), ("retained VSync 0 sampling 64", 2),
        ("accepted wheel 45", 1), ("reopened and cancelled wheel 45", 1)))
    results["native_name"] = lines.count("Reopened the named profile without changing its identity") == 1
    results["native_device"] = lines.count("Physical swap interval 2147483648 samples 2 quality 0") == 1
    return {"status": "match" if all(results.values()) else "different", "checks": results,
            "reference": {"adapter": BASE[0], "vsync": 0, "aa": 2, "preset": "Custom"},
            "edit": {"vsync": 1, "aa": 0}}


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("accept", "cancel", "read_accept", "read_cancel",
                                                  "player", "device_accept", "device_cancel")))
