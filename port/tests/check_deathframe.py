"""Check a natural AI attack and commander death with the supplied player assets."""
import ctypes
import re
import tempfile
from pathlib import Path

from check_stockframe import BUILD, launch


def check(root):
    report = launch(root, "deathframe", [root], timeout=680)
    for pattern in (
        r"Visible wreckage engineers [1-9]\d* tanks [1-9]\d*",
        r"Programs \d+ additional permutations 0",
        r"finished \d+ callback_errors 0 fatal 0",
    ):
        if not re.search(pattern, report):
            raise SystemExit("Missing death-frame result " + pattern)
    outcome = re.search(r"Commander lost (\d+) final (\d+)", report)
    if not outcome or int(outcome[2]) < int(outcome[1]) + 145:
        raise SystemExit("Incomplete explosion sequence")
    death = int(outcome[1])
    phases = {"combat": 4260, "blast": death + 9, "fireball": death + 37, "smoke": death + 145}
    for phase, tick in phases.items():
        if not re.search(rf"Combat {phase} tick {tick} changed [1-9]\d* quads [1-9]\d*", report):
            raise SystemExit(f"No rendered effect for {phase}")
        path = root / (phase + ".png")
        with path.open("rb") as stream:
            if stream.read(8) != b"\x89PNG\r\n\x1a\n":
                raise SystemExit(f"Invalid capture for {phase}")
        path.replace(BUILD / ("deathframe-" + phase + ".png"))


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="deathframe-", dir=BUILD) as folder:
        check(Path(folder))
