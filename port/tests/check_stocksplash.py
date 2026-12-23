"""Drive the PC splash scripts without a window, hardware or real-time waits."""
import ctypes
import os
from pathlib import Path
import subprocess
import tempfile

from check_skirmish import BUILD, stage


def check(exe):
    with tempfile.TemporaryDirectory(prefix="splash-", dir=exe.parent) as folder:
        root = Path(folder)
        stage(root)
        profile = root / "profile"
        profile.mkdir()
        env = os.environ.copy()
        for name in ("APPDATA", "LOCALAPPDATA", "USERPROFILE", "HOME", "TEMP", "TMP"):
            env[name] = str(profile)
        result = subprocess.run([exe.resolve()], cwd=root, env=env, timeout=360,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
        print(result.stdout.decode("utf-8", "replace"), end="")
        if result.returncode or b"PC splash playback, skip, missing clips and cancellation passed" not in result.stdout:
            raise SystemExit(f"Splash check failed with 0x{result.returncode & 0xffffffff:08x}")
        if any(profile.iterdir()):
            raise RuntimeError("The startup test wrote to the profile")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    check(BUILD / "port64_stocksplash.exe")
