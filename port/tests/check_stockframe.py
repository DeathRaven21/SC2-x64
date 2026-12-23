"""Exercise the native player, simulation and renderer using the supplied game files.

Run python -B tests/check_stockframe.py from port after building. The hardware
check uses an unshown window. All writable session files stay under build/.
"""
import ctypes
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

from check_shaderbuild import BUILD, DATA, bundle
from check_skirmish import stage


def publish_capture(source, target):
    """Give a finished PNG the destination folder's inherited permissions."""
    # On Windows a rename from TemporaryDirectory keeps the private ACL.
    # Write a sibling first so readers only see the complete capture.
    temporary = target.with_name(target.name + f".{os.getpid()}.part")
    with source.open("rb") as original:
        pending = temporary.open("xb")
        try:
            with pending:
                shutil.copyfileobj(original, pending)
            temporary.replace(target)
        finally:
            temporary.unlink(missing_ok=True)


def run_packages(root, name, args, timeout):
    """Run a PC package check, letting tests also inspect expected failures."""
    if name == "stockplay":
        if not args or not args[0].startswith(("--test-", "--exercise", "--check-", "--inspect")):
            raise ValueError("Select a hidden player check for PC package loading")
    elif name != "stocksetup" or args:
        raise ValueError("Unknown PC package check")
    inputs = ("data", "bp.scd", "lua.old", "loc_US.scd", "models.scd", "effects.scd")
    if any((root / path).exists() for path in inputs):
        raise ValueError("Expected an empty player data directory")
    profile = root / "profile"
    profile.mkdir(exist_ok=True)
    env = os.environ.copy()
    for variable in ("USERPROFILE", "HOME", "APPDATA", "LOCALAPPDATA", "TEMP", "TMP"):
        env[variable] = str(profile)
    exe = BUILD / ("port64_" + name + ".exe")
    result = subprocess.run([exe, "--game", DATA.parent, *args], cwd=root, env=env,
                            creationflags=subprocess.CREATE_NO_WINDOW, stderr=subprocess.STDOUT,
                            stdout=subprocess.PIPE, timeout=timeout)
    report = result.stdout.decode("utf-8", errors="replace")
    if not result.returncode and "PC file index 17 packages 20334 entries" not in report.splitlines():
        raise RuntimeError("Unexpected PC package or index count for the full game")
    if any((root / path).exists() for path in inputs):
        raise RuntimeError("Unexpected player data staging")
    return result.returncode, report


def launch(root, name, args, timeout=420, *, game=False):
    exe = BUILD / ("port64_" + name + ".exe")
    if not exe.is_file():
        raise FileNotFoundError(f"Build {exe.name} before running the check")
    if game:
        code, report = run_packages(root, name, args, timeout)
    else:
        stage(root)
        bundle(root, False)
        result = subprocess.run([exe, DATA, root / "effects.scd", *args], cwd=root,
                                creationflags=subprocess.CREATE_NO_WINDOW, stderr=subprocess.STDOUT,
                                stdout=subprocess.PIPE, timeout=timeout)
        code, report = result.returncode, result.stdout.decode("utf-8", errors="replace")
    print(report, end="")
    if code:
        raise SystemExit(f"{name} exited with 0x{code & 0xffffffff:08x}")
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
    publish_capture(image, output)
    print(f"Stock skirmish frame saved to {output}")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockframe-", dir=BUILD) as folder:
        check(Path(folder))
