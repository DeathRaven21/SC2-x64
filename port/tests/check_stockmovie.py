"""Verify all stock frontend frames, rewind and plane stride in the native decoder."""
import ctypes
import subprocess

from check_stockframe import BUILD, DATA


def check():
    result = subprocess.run([BUILD / "port64_stockmovie.exe", DATA.parent / "movies"],
                            cwd=BUILD, timeout=240, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT)
    report = result.stdout.decode("utf-8", errors="replace")
    print(report, end="")
    if result.returncode:
        raise SystemExit(f"Stock movie failed with 0x{result.returncode & 0xffffffff:08x}")
    for item in (
        "frame 0 da6c77c77bd6d4c3",
        "frame 300 d8798eeafaeee9df",
        "frame 600 4bb6ab06a947e15e",
        "frame 900 f6efce438233a7dd",
        "frame 1200 8b39ff8cd95e9ee5",
        "frame 1500 5430130b42dace19",
        "frame 1599 d39704165686bec3",
        "Stock movie 1280x720 frames 1600 changes 1599 pause and restart passed",
    ):
        if item not in report:
            raise SystemExit(f"Unexpected stock movie result for {item}")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    check()
