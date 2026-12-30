"""Play a campaign operation from the catalog through the victory summary."""
import argparse
import os
import re
from pathlib import Path
import subprocess
import tempfile

from check_dds_archives import BUILD, GAME
from stock_scripts import stock


ROUTES = {
    "I02": ("I03", 4, (
        "lethal repelled 45 attackers, six factories marked",
        "lethal Urchinow destroyed and Bodaboom researched",
        "lethal both airfields and all four land factories down",
    )),
    "I03": ("I04", 4, (
        "prison teleport researched",
        "prison both shield outposts down",
        "prison both gate controls down",
        "prison commander landed",
        "prison captured by player",
    )),
    "I04": ("I05", 3, (
        "steamed research and Experimental Fanatic tick",
        "steamed attack uul0001 at",
        "steamed east defeated, north alive tick",
        "steamed attack uul0001 at",
    )),
    "I05": ("I06", 4, (
        "cliff temple captured and Airnomo researched tick",
        "cliff all four mesa extractors tick",
        "cliff attack scb2501 at",
    )),
    "C01": ("C02", 4, (
        "fact shield active tick",
        "fact Megalith II researched tick",
        "fact download complete, gate assigned tick",
        "fact move ucl0001",
    )),
    "C02": ("C03", 2, (
        "server research CCA_JUMPJETS",
        "server research CCB_JUMPJETDISTANCE",
        "server jump 413 482 queued 0",
        "server jump 461 512 queued 1",
        "server jump 507 460 queued 0",
        "server jump 503 486 queued 1",
        "server jump 550 446 queued 1",
        "server jump 590 410 queued 1",
        "server core captured, optional research unfinished",
    )),
    "I06": ("C01", 4, (
        "prime Darkenoid completed",
        "prime Cybran commander defeated",
        "prime UEF commander defeated",
        "prime intercepted Colossus",
        "prime group uia0103 88 selected",
        "prime attack uil0001 at",
    )),
    "C03": ("C04", 5, (
        "great attack uix0101 at",
        "great research CAU_GIANTTRANSPORT",
        "great detachment uca0103 43/43",
        "great attack uil0001 at",
        "great group uca0103 65 selected",
        "great attack scl3301 at",
        "great group uca0104 10 selected",
        "great attack scl3301 at",
        "great station defended through dinosaur attack",
    )),
    "C04": ("C05", 3, (
        "gate attack uix0101 at",
        "gate detachment uca0103 31/31",
        "gate attack uil0001 at",
        "gate research CAU_SOULRIPPERII",
        "gate detachment uca0103 37/37",
        "gate attack uil0001 at",
        "gate group uca0103 56 selected",
        "gate attack uil0001 at",
        "gate both allies survived and all three commanders fell",
    )),
    "C05": ("C06", 3, (
        "surface attack ucs0103 at",
        "surface research CSP_LANDWALKING",
        "surface detachment uca0103 12/12",
        "surface attack ucs0901 at",
        "surface attack ucs0901 at",
        "surface move uca0103 651 407 tick ",
        "surface wing move selected ",
        "surface attack uil0001 at",
        "surface all carriers and Stockwell defeated",
    )),
    "C06": (None, 4, (
        "final attack scb3601 at 227.0",
        "final attack scb3601 at 259.0",
        "final move ucl0001 201 833",
        "final attack scb3601 at 510.3",
        "final attack scb3601 at 677.2",
        "final research CLU_CREX",
        "final attack ucl0001 at",
        "unavailable enemy escape pod",
        "final Gauge defeated, Master of Pawns earned",
    )),
}


def check(executable, level="I02"):
    executable = executable.resolve()
    mission = "SC2_CA_" + level
    with tempfile.TemporaryDirectory(prefix=f"campaign-{level}-", dir=executable.parent) as folder:
        root = Path(folder)
        (root / "data").mkdir()
        for name in ("bp.scd", "lua.old", "loc_US.scd"):
            (root / name).write_bytes(stock(name))
        profile = root / "profile"
        profile.mkdir()
        env = os.environ.copy()
        for name in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
            env[name] = str(profile)
        env["PATH"] = str(BUILD) + os.pathsep + env["PATH"]
        result = subprocess.run(
            [executable, GAME / "gamedata", mission], cwd=root, timeout=1800,
            stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0), env=env)
    log = result.stdout.decode("utf-8", errors="replace")
    print(log, end="", flush=True)
    if result.returncode:
        raise SystemExit(f"{level} exited with 0x{result.returncode & 0xffffffff:08x}")
    verify_route(level, log)


def verify_surface_orders(log):
    # Count the units the player actually selected. Casualties can change the
    # size of a formation between the coast and each order against Stockwell.
    groups = re.findall(r"^surface group uca0103 (\d+) selected tick \d+\s*$", log, re.M)
    attacks = re.findall(r"^surface attack uil0001 at ", log, re.M)
    records = [v for v in log.splitlines() if v.startswith("surface wing ")]
    if not groups or not attacks or len(records) != len(attacks)+1:
        raise RuntimeError("Missing final gunship group or queue sample")
    available = int(groups[-1])
    for i, row in enumerate(records):
        m = re.fullmatch(r"surface wing (move|attack) selected (\d+) live (\d+) orders (\d+)", row)
        if not m or m[1] != ("attack" if i else "move"):
            raise RuntimeError("Unexpected gunship order sequence")
        selected, live, received = map(int, m.groups()[1:])
        if not 0 < received == live <= selected <= available or (i == 0 and selected != available):
            raise RuntimeError("Unexpected gunship selection or lost order")
        available = live


def verify_route(level, log):
    following, count, steps = ROUTES[level]
    end = f"next SC2_CA_{following}" if following else "campaign complete"
    mission = "SC2_CA_" + level
    offset = 0
    for marker in (f"campaign viewport {mission} seed 73531", f"starting {mission}", *steps,
                   f"victory {mission} tick ", f"goals {count} {end}",
                   f"stockoperations passed {mission}"):
        offset = log.find(marker, offset)
        if offset < 0:
            raise RuntimeError(f"Missing or out of order in {level}: {marker}")
        offset += len(marker)
    if level == "C05":
        verify_surface_orders(log)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, default=BUILD / "port64_stockoperations.exe")
    parser.add_argument("--mission", choices=ROUTES, default="I02")
    args = parser.parse_args()
    check(args.executable, args.mission)
