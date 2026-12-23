"""Check the stock victory script, summary input and local profile across processes."""
import ctypes
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from check_dds_archives import BUILD, GAME
from stock_scripts import stock


def check(executable):
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stocksummary-", dir=BUILD) as directory:
        root = Path(directory)
        profile = root / "system-profile"
        profile.mkdir()
        env = os.environ.copy()
        for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
            env[key] = str(profile)
        for name in ("lua.old", "loc_US.scd"):
            (root / name).write_bytes(stock(name))
        for name in ("ui.scd", "fonts.scd"):
            shutil.copyfile(GAME / "gamedata" / name, root / name)
        folder = root / "x64-profile" / "Gas Powered Games" / "Supreme Commander 2"
        saved = folder / "Game.prefs"

        def run(expected, *args):
            result = subprocess.run([executable.resolve(), *args], cwd=root, env=env,
                                    creationflags=subprocess.CREATE_NO_WINDOW, timeout=420,
                                    stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            out = result.stdout.decode("utf-8", errors="replace")
            print(out, end="")
            if result.returncode or expected not in out:
                raise RuntimeError(f"stocksummary {args} failed with 0x{result.returncode & 0xffffffff:08x}")

        run("stocksummary passed")
        if (root / "x64-profile").exists():
            raise RuntimeError("The in-memory summary created a profile")
        run("Saved Prime Target victory and wheel 55", "--write-profile")
        contents = saved.read_bytes()
        if b"SC2_CA_U01" not in contents or b"wheel_sensitivity" not in contents:
            raise RuntimeError("Incomplete local profile")
        run("Profile reopened with wheel 55, Prime Target 14752, Off Base available and U03 locked",
            "--read-profile")
        if list(folder.iterdir()) != [saved] or saved.read_bytes() != contents or any(profile.iterdir()):
            raise RuntimeError("Readback changed the saved profile or wrote outside the local store")


if __name__ == "__main__":
    check(BUILD / "port64_stocksummary.exe")
