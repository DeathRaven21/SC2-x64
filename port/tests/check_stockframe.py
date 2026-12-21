"""Exercise the native player, simulation and renderer using the supplied game files.

Run python -B tests/check_stockframe.py from port after building. The hardware
check uses an unshown window. All writable session files stay under build/.
"""
import ctypes
import re
import subprocess
import tempfile
from pathlib import Path

from check_shaderbuild import BUILD, DATA, bundle
from check_skirmish import stage


def launch(root, name, args, timeout=420):
    exe = BUILD / ("port64_" + name + ".exe")
    if not exe.is_file():
        raise FileNotFoundError(f"Build {exe.name} before running the check")
    stage(root)
    bundle(root, False)
    result = subprocess.run([exe, DATA, root / "effects.scd", *args], cwd=root,
                            stderr=subprocess.STDOUT, stdout=subprocess.PIPE, timeout=timeout)
    report = result.stdout.decode("utf-8", errors="replace")
    print(report, end="")
    if result.returncode:
        raise SystemExit(f"{name} exited with 0x{result.returncode & 0xffffffff:08x}")
    return report


def check(root):
    output = BUILD / "stockframe.png"
    image = root / "frame.png"
    report = launch(root, "stockframe", [image])
    checks = [
        # With water and no fog/post processing, depth mask 1 selects
        # only the four groups that reach below the surface (0x9e2770).
        r"Tick 280 models 10 batches 5 depth 4 opaque 7 blended 0",
        r"Stock normalized team color changed [1-9]\d*",
        r"Changed [1-9]\d+ repeat 0 individual 0 opaque 14",
        r"Water clip pre [1-9]\d* post [1-9]\d* hidden 0 repeat 0",
        r"Move .* tick 400 frames [1-9]\d* changed [1-9]\d+",
        r"Programs \d+ additional permutations 0",
        r"finished 400 callback_errors 0 fatal 0",
    ]
    for pattern in checks:
        if not re.search(pattern, report):
            raise SystemExit("Missing stock frame result " + pattern)
    with image.open("rb") as stream:
        if stream.read(8) != b"\x89PNG\r\n\x1a\n":
            raise SystemExit("Invalid frame image")
    image.replace(output)
    print(f"Stock skirmish frame saved to {output}")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockframe-", dir=BUILD) as folder:
        check(Path(folder))
