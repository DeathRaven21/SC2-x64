"""Compare the four power coils and Gauge's defeat on C06."""
import math
import re
import sys

from campaign_trial import CampaignTrial
from check_opening_probe import require
from check_trial import probe_report

TRIAL = CampaignTrial("C06", 3, "cybran", "coil", "SC2COIL")
MOVIES = (15, 22, 30, 38, 45, 52, 60, 67, 74, 81, 220, 227, 251, 279, 328, 476,
          483, 676, 684, 876, 886, 913, 920, 948, 955, 963, 970)
CLOSING = (1316, 1409, 1416, 1425, 1432, 1499, 1507, 1514, 1522, 1529, 1537, 1544, 1551, 1559, 1566)
# Victory started, Gauge dead, primary complete, hidden complete, ended, won.
ENDING = (("000000", (1315,)), ("100000", (1316, 1325, 1350, 1375, 1400)),
          ("111000", (1410, 1425, 1450, 1475, 1500, 1525, 1550, 1575, 1600)))
STATES = {190: "000001", 252: "100001", 476: "110001", 676: "111001", 877: "111111", 949: "111110"}
TIMES = sorted(set(range(190, 1311, 10)) | STATES.keys())
REWARDS = (320, 510, 710, 960)
FILMS = ("FMV_CYB_CLOSING", "FMV_CREDITS_END", "FMV_CYB_OUTRO")


def finish_ticks(text):
    """Collect only the three integer movie inputs from the recorded session."""
    rows = [line.removeprefix("info: ") for line in text.splitlines()]
    observed = [line for line in rows if line.startswith((TRIAL.marker+"FILM", TRIAL.marker+"FINISH"))]
    require(len(observed) == 6, "Expected three closing movie requests and completions")
    ticks = []
    start = 1603
    for n, name in enumerate(FILMS, 1):
        request, reply = observed[2*n-2:2*n]
        require(request == f"SC2COIL FILM {start} {n} /movies/{name}", "Unexpected closing movie")
        match = re.fullmatch(rf"SC2COIL FINISH ([0-9]{{4}}) {n}", reply)
        require(match and start+2 <= int(match[1]) < 2200, "Invalid movie completion")
        start = int(match[1])
        ticks.append(start)
    return ticks


def ending(victory):
    states = list(ENDING) + [("111000", range(1625, victory, 25)), ("111111", (victory,))]
    return [f"ENDING {tick} {state} 0" for state, times in states for tick in times]


def normalize_pods(text, pc):
    # The PC sim publishes both requests. Its UI cannot see either pod and
    # does not return normally from the corresponding UserSync calls.
    rows = [s.removeprefix("info: ") for s in text.splitlines()]
    pods = [s for s in rows if s.startswith("SC2POD ")]
    if pc:
        require(pods == ["SC2POD SIM 4 1048818 2", "SC2POD BEGIN 1048818 missing",
                         "SC2POD SIM 1397 1048622 2", "SC2POD BEGIN 1048622 missing",
                         "SC2POD RESULT SC2_CA_C06 2 true"], "Unexpected PC escape pods or result")
        require(rows.index(TRIAL.pc) < rows.index(pods[0]) < rows.index(pods[-1]) <
                rows.index(TRIAL.marker+"EXIT"), "PC selection outside the operation")
        return text

    # Only remove the two known callback pairs. The common trial reader
    # rejects any other callback failure, including one in a cinematic.
    warning = (r"(?m)^callback OnSync [^\r\n]*UserSync\.lua:351: "
               r"attempt to call method 'GetArmy' \(a nil value\)\r?\n"
               r"unavailable enemy escape pod (\d+) tick (\d+)\r?$")
    matches = list(re.finditer(warning, text))
    require(not pods and [m.groups() for m in matches] == [("1048818", "4"), ("1048622", "1397")]
            and sum(s.startswith("unavailable enemy escape pod ") for s in rows) == 2,
            "Unexpected C06 escape pod callback")
    require(text.find(TRIAL.native) < matches[0].start() < text.find(TRIAL.marker)
            and text.find(TRIAL.marker+"ENDING 1375 ") < matches[1].start() <
            text.find(TRIAL.marker+"ENDING 1400 "), "Misplaced C06 escape pod callback")
    return re.sub(warning, "", text)


def observations(text, pc=False):
    victory = finish_ticks(text)[-1]+1
    result = victory+47
    final = ending(victory)
    events = TRIAL.events(normalize_pods(text, pc), pc, 185+len(final))
    # The observed victory sequence starts with message 29.
    dialogue = [f"MOVIE {t} DIALOG_ID_{i}" for i, t in enumerate(MOVIES, 1)]
    dialogue += [f"MOVIE {t} DIALOG_ID_{i}" for i, t in enumerate(CLOSING, 29)]
    require([s for s in events if s.startswith("MOVIE ")] == dialogue, "Unexpected dialogue")
    require([s for s in events if s.startswith("ENDING ")] == final,
        "Unexpected victory, commander or objective state")
    require([s for s in events if not s.startswith(("MOVIE ", "STEP ", "ENDING ", "FILM ", "FINISH "))] == [
        "GOAL 16 Objective0 (0/1)", "GOAL 16 Objective1 (0/4)", "GAUGE 220 55000 55000",
        "HIT 250 1 2097152 scb3601", "GOAL 252 Objective1 (1/4)", "GOAL 265 Objective2 (0/1)",
        "HIT 475 2 2097153 scb3601", "GOAL 476 Objective1 (2/4)", "HIT 675 3 2097154 scb3601",
        "GOAL 676 Objective1 (3/4)", "GAUGE 790 55000 55000", "HIT 875 4 2097155 scb3601",
        "GOAL 877 Objective1 (4/4)", "GAUGE 1210 55000 54750", "END 1311 111110",
        "STRIKE 1315 1048612 ucl0001", "GOAL 1410 Objective0 (1/1)",
        f"SCORE {result} 94 900 5000 5000 10994 2 0 0 5 5",
        f"RESULT {result} SC2_CA_C06 2 true true true"],
        "Unexpected damage, objective progress or protection")
    samples = [s.split() for s in events if s.startswith("STEP ")]
    require(len(samples) == len(TIMES), "Incomplete coil samples")
    state, previous = None, None
    for tick, f in zip(TIMES, samples):
        state = STATES.get(tick, state)
        require(len(f) == 5 and int(f[1]) == tick and f[2] == state, "Coils, goal or field changed")
        hp, points = map(float, f[3:])
        expected = {1210: 54750, 1220: 54833.9844, 1230: 54917.9688}
        require(hp == expected.get(tick, 55000), "Unexpected damage or regeneration")
        require(math.isfinite(points) and 25 < points < 48, "Invalid research balance")
        if previous is not None:
            bonus = 5 if tick in REWARDS else 0
            require(bonus < points-previous < bonus+1, "Incorrect research award or income")
        previous = points
    return {f"event{i:03}": value for i, value in enumerate(events)}


def compare(pc, native):
    return TRIAL.compare(observations, pc, native)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "x64")))
