"""Compare the original PC and native U03 Kraken death callbacks."""
import re
import sys

from check_opening_probe import require
from check_outcome_probe import difference
from check_trial import probe_report

PC_START = "SC2OP START /maps/SC2_CA_U03/SC2_CA_U03.scmap 73531 2 2 true uef true"
NATIVE_START = "new SC2_CA_U03 tick 0 armies 2 difficulty 2 skip 1"
END = "stockmissions Kraken passed"
EVENTS = (
    "START 50 Water",
    "MOVE 51 Cruise Stopped false table true",
    "RESULT 51 true nil",
    "AFTER 51 true table",
    "NEXT 52 true nil",
    "MOVE 52 Stopped Cruise true nil true",
    "RESULT 52 false UCX0113_script.lua:91",
    "END 57 true",
)


def observations(text, pc=False):
    lines = [line.removeprefix("info: ") for line in text.splitlines() if line]
    if pc:
        rows = [s for s in lines if s.startswith(("SC2OP ", "SC2SEA "))]
        require(rows[:1] == [PC_START] and rows[-1:] == ["SC2SEA EXIT"],
                "Expected one original U03 launch followed by a clean exit")
        rows = rows[1:-1]
        reason = "function expected instead of nil"
    else:
        require(not re.search(r"(?m)^callback |callback_errors [1-9]|fatal [1-9]|Sim stack tick ", text),
                "Uncaught callback error during the Kraken check")
        rows = [s for s in lines if s.startswith(("new ", "SC2SEA ", "stockmissions "))]
        require(rows[:1] == [NATIVE_START] and rows[-1:] == [END], "Incomplete U03 run")
        rows = rows[1:-1]
        reason = "attempt to call method 'WeaponHasTarget' (a nil value)"
    require(len(rows) == len(EVENTS), "Missing or extra Kraken observations")
    result = {}
    for i, (row, expected) in enumerate(zip(rows, EVENTS)):
        if i == 6:
            error = re.fullmatch(r"(SC2SEA RESULT \d+ false) .*[/\\]Units[/\\]Cybran[/\\]UCX0113[/\\]"
                                 r"(UCX0113_script\.lua:\d+): " + re.escape(reason), row)
            require(error, "Unexpected callback failure or wrong source line")
            row = f"{error[1]} {error[2]}"
        require(row == "SC2SEA " + expected, f"Unexpected Kraken event {i + 1}: {row}")
        result[str(i + 1)] = row.removeprefix("SC2SEA ")
    return result


def compare(pc, native):
    left = observations(pc, pc=True)
    right = observations(native)
    checks = difference(left, right)
    return dict(status="different" if checks["different"] else "match", operation="SC2_CA_U03", checks=checks,
                pc=left, x64=right, wording="PC and native Lua report the missing method differently")


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
