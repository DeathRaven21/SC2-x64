"""Check Factions or Family Plan with the stock campaign scripts and native input.

This native-only regression uses an isolated local profile and runs the supplied
scenario and UI scripts. It does not open a window or access a physical cursor.
"""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

from check_dds_archives import BUILD, GAME
from stock_scripts import stock


def check(executable, full=False, lynch=False, experimenter=False, defeat=False):
    if sum((full, lynch, experimenter, defeat)) > 1:
        raise ValueError("select one U05 route")
    executable = executable.resolve()
    with tempfile.TemporaryDirectory(prefix="stockfamily-", dir=executable.parent) as folder:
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
        args = [executable, GAME / "gamedata"]
        if full:
            args.append("--full")
        if lynch:
            args.append("--lynch-first")
        if experimenter:
            args.append("--experimenter")
        if defeat:
            args.append("--defeat")
        result = subprocess.run(
            args, cwd=root, timeout=900,
            stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
            env=env)
        print(result.stdout.decode("utf-8", errors="replace"), end="", flush=True)
        if result.returncode:
            raise SystemExit(f"Factions or Family Plan exited with 0x{result.returncode & 0xffffffff:08x}")
        markers = [
            b"campaign viewport SC2_CA_U05 seed 73531",
            b"first frame 49 units 1466 entities 3 armies",
            b"family opening ready 1 dialogue 62 objective 543 active 543",
            b"family stream 0 transports 12", b"stockfamily passed SC2_CA_U05",
        ]
        if defeat:
            markers += [b"family move uul0001", b"family loss advance 1 commander 0 dialog 1",
                        b"family loss U06 unavailable restart"]
        else:
            markers += [
                b"build uub0702", b"build uub0801",
                b"family research UAU_GUNSHIP", b"family research ULU_KINGKRIPTOR",
                b"family group uua0101", b"family move uua0101",
                b"family stream 1", b"family stream 2", b"family stream 3",
                b"family nuclear launch detected with lighting disabled",
                b"family second handoff", b"area 128 116 928 796", b"family landings west",
            ]
        if experimenter:
            markers += [
                b"family research UAU_AC1000TERROR", b"build uub0012",
                b"family group uux0102", b"family four AC-1000s active",
                b"family Experimenter complete",
            ]
        elif not defeat:
            markers += [b"build uub0002", b"family research UAP_SHIELDS", b"family Broadswords"]
        if full or lynch:
            markers += [
                b"family group uua0103", b"family attack uub0107", b"family attack uul0001",
                b"family Following Orders 1/1", b"family Nuke Nuker 1/2", b"family Nuke Nuker 2/2",
                b"family summary four completed goals", b"tutorial summary requested SC2_CA_U06",
                b"family victory SC2_CA_U05 " + (b"Lynch first" if lynch else b"silos first")
                + b" goals 4 unlocked SC2_CA_U06",
            ]
            if lynch:
                markers.append(b"first wave of ")
            commander = result.stdout.find(b"family Following Orders 1/1")
            first = result.stdout.find(b"family Nuke Nuker 1/2")
            second = result.stdout.find(b"family Nuke Nuker 2/2")
            if not (commander < first < second if lynch else first < second < commander):
                raise RuntimeError("Unexpected order of the commander and silo objectives")
        elif b"family victory" in result.stdout:
            raise RuntimeError("The defense check continued through victory")
        for marker in markers:
            if marker not in result.stdout:
                raise RuntimeError(f"Missing Factions or Family Plan output {marker!r}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, default=BUILD / "port64_stockfamily.exe")
    route = parser.add_mutually_exclusive_group()
    route.add_argument("--full", action="store_true", help="Destroy both launch facilities, then defeat Lynch")
    route.add_argument("--lynch-first", action="store_true", dest="lynch", help="Defeat Lynch before the launch facilities")
    route.add_argument("--experimenter", action="store_true", help="Earn Experimenter during the evacuation")
    route.add_argument("--defeat", action="store_true", help="Lose the commander and request Restart")
    args = parser.parse_args()
    check(args.executable, args.full, args.lynch, args.experimenter, args.defeat)
