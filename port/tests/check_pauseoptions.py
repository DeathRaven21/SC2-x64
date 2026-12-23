"""Check the options menu from the PC title, a skirmish, a campaign and a replay."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from check_dds_archives import BUILD, GAME
from stock_scripts import stock


def check(title, pause):
    with tempfile.TemporaryDirectory(prefix="pause-options-", dir=BUILD) as directory:
        root = Path(directory)
        profile = root / "profile"
        profile.mkdir()
        env = os.environ.copy()
        for key in ("APPDATA", "LOCALAPPDATA", "USERPROFILE", "HOME", "TEMP", "TMP"):
            env[key] = str(profile)
        for name in ("lua.old", "loc_US.scd"):
            (root / name).write_bytes(stock(name))
        for name in ("ui.scd", "fonts.scd"):
            shutil.copyfile(GAME / "gamedata" / name, root / name)
        original = set(root.iterdir())
        for executable, label in ((title, "stockoptions"), (pause, "pauseoptions")):
            result = subprocess.run([executable.resolve()], cwd=root, env=env, timeout=420,
                                    stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT,
                                    creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
            log = result.stdout.decode("utf-8", "replace").splitlines()
            print(*log, sep="\n", flush=True)
            if result.returncode or label + " passed" not in log:
                raise RuntimeError(f"{label} failed with 0x{result.returncode & 0xffffffff:08x}")
            if set(root.iterdir()) != original or any(profile.iterdir()):
                raise RuntimeError(f"{label} changed the private profile or working directory")
        contexts = [line for line in log if " viewport=" in line]
        expected = [
            "pauseoptions skirmish direct profile=Player wheel=45 transitions=16 viewport=1280x720",
            "pauseoptions skirmish retained profile=Local Pilot wheel=55 transitions=16 viewport=1280x720",
            "pauseoptions campaign retained profile=Local Pilot wheel=60 transitions=16 viewport=1600x900",
            "pauseoptions replay retained profile=Local Pilot wheel=65 transitions=16 viewport=1280x720",
        ]
        if contexts != expected:
            raise RuntimeError(f"Incomplete local settings coverage {contexts}")


if __name__ == "__main__":
    check(BUILD / "port64_stockoptions.exe", BUILD / "port64_pauseoptions.exe")
