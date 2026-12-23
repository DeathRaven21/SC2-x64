"""Exercise a local skirmish launch and the PC results scene with an isolated profile."""
import ctypes
import os
from pathlib import Path
import subprocess
import tempfile

from check_dds_archives import BUILD, GAME
from stock_scripts import stock


def check(executable):
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockresults-", dir=executable.parent) as folder:
        root = Path(folder)
        for name in ("bp.scd", "lua.old", "loc_US.scd"):
            (root / name).write_bytes(stock(name))
        for name in ("ui.scd", "fonts.scd"):
            (root / name).write_bytes((GAME / "gamedata" / name).read_bytes())
        profile = root / "profile"
        profile.mkdir()
        env = os.environ.copy()
        for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
            env[key] = str(profile)
        result = subprocess.run([executable.resolve()], cwd=root, env=env, timeout=360,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        print(result.stdout.decode("utf-8", errors="replace"), end="")
        if result.returncode:
            raise SystemExit(f"stockresults exited with 0x{result.returncode & 0xffffffff:08x}")
        if b"stockresults passed" not in result.stdout:
            raise RuntimeError("missing results menu completion")


if __name__ == "__main__":
    check(BUILD / "port64_stockresults.exe")
