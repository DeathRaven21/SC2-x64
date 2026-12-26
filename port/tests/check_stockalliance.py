"""Check End of an Alliance with the stock campaign scripts and native input.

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


def check(executable, full=False, defeat=False, nuke=False, bridge=False):
    executable = executable.resolve()
    with tempfile.TemporaryDirectory(prefix="stockalliance-", dir=executable.parent) as folder:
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
        if defeat:
            args.append("--defeat")
        if nuke:
            args.append("--nuke")
        if bridge:
            args.append("--bridge")
        result = subprocess.run(
            args, cwd=root, timeout=900,
            stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
            env=env)
        print(result.stdout.decode("utf-8", errors="replace"), end="", flush=True)
        if result.returncode:
            raise SystemExit(f"End of an Alliance exited with 0x{result.returncode & 0xffffffff:08x}")
        markers = [
            b"campaign viewport SC2_CA_U06 seed 73531",
            b"first frame 38 units 1177 entities 4 armies",
            b"alliance opening ready 1 dialogue 23 objective 490 active 490",
            b"alliance commander dialog Normal build options disabled - advance to Commander Greer.",
            b"alliance move uul0001", b"alliance move uul0101",
            b"alliance move uul0103", b"alliance move uul0105",
            b"alliance Greer rescued, Chain Reaction 0/3, technology UBU_NOAHUNITCANNON",
            b"stockalliance passed SC2_CA_U06",
        ]
        if full or bridge:
            held = b"alliance bridge award 1" in result.stdout
            crossed = b"alliance bridge award 0" in result.stdout
            if held == crossed or (bridge and not held):
                raise SystemExit("Inconsistent bridge objective outcome")
            markers += [
                b"alliance research UAU_AC1000TERROR", b"alliance research UBB_MASSINCOME",
                b"alliance move uua0101", b"alliance group uux0102",
                b"alliance research UBB_BUILDCOST", b"alliance research UBB_BUILDTIME",
                b"build uub0801", b"build uub0702",
                b"alliance research UBU_LONGRANGEARTILLERY", b"build uub0012", b"alliance AC-1000 production",
                b"alliance research UBU_NOAHUNITCANNON",
                b"alliance attack scb1602", b"alliance attack scb1601",
                b"alliance Chain Reaction 1/3", b"alliance Chain Reaction 2/3",
                b"alliance Chain Reaction 3/3", b"alliance Core Damage",
                b"alliance summary 5 completed goals" if held else b"alliance summary 4 completed goals",
                b"tutorial summary requested SC2_CA_I01",
                b"alliance victory SC2_CA_U06 goals ", b"unlocked SC2_CA_I01",
            ]
        if defeat:
            markers += [b"alliance loss advance 1 commander 0 dialog 1", b"alliance loss I01 unavailable restart"]
        if nuke:
            markers += [b"alliance research UBU_ICBMLAUNCHFACILITY", b"build uub0107",
                        b"alliance SiloBuildNuke", b"alliance Nuke King", b"alliance west silo 5 to 4"]
        if bridge:
            markers += [b"alliance attack uux0111", b"alliance bridge protected"]
        for marker in markers:
            if marker not in result.stdout:
                raise RuntimeError(f"Missing End of an Alliance output {marker!r}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, default=BUILD / "port64_stockalliance.exe")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--full", action="store_true", help="Win the operation and verify the next campaign request")
    group.add_argument("--defeat", action="store_true", help="Lose the commander and check the restart request")
    group.add_argument("--nuke", action="store_true", help="Use the silo commands to earn Nuke King")
    group.add_argument("--bridge", action="store_true", help="Stop all three King Kriptors before the bridge")
    args = parser.parse_args()
    check(args.executable, args.full, args.defeat, args.nuke, args.bridge)
