"""Exercise campaign and skirmish filtering and a real private skirmish save."""
import ctypes
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage


def exercise(executable, root):
    # A real preamble with an incomplete declared payload must not be listed.
    product = bytes.fromhex("3ab442fa151f704fb08f3e7c025bbc68")
    block = struct.pack("<6I16s", 0x484D4752, 1, 0x2028, 256, 0, 128, product)
    sentinels = {"sAvE1.SAV": b"not a game", "unrelated.sav": b"keep me",
                 "truncated.sav": block.ljust(0x2028, b"\0") + b"partial"}
    # These small records are menu fixtures only. Leave both older than
    # the new skirmish and put the newer operation last alphabetically.
    for index, name in enumerate(("A_first", "Z_latest")):
        header = struct.pack("<6I16s", 0x484D4752, 1, 0x2028, 1, 0, 0, product)
        caption = f"SC2_CA_U0{index + 1}".encode("utf-16-le")
        sentinels[name + ".sav"] = (header.ljust(0x828, b"\0") + caption).ljust(0x2028, b"\0") + b"x"
    for filename, contents in sentinels.items():
        with (root / filename).open("xb") as stream:
            stream.write(contents)
    for filename, stamp in (("A_first.sav", 1000000000), ("Z_latest.sav", 1100000000)):
        os.utime(root / filename, (stamp, stamp))
    for name in ("save2.SAV.writing", "Save3.sav", "profile"):
        (root / name).mkdir()
    before = {p.name for p in root.iterdir()}
    env = os.environ.copy()
    for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
        env[key] = str((root / "profile").resolve())
    result = subprocess.run([executable.resolve(), GAME / "gamedata"], cwd=root, env=env,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=540)
    report = result.stdout.decode("utf-8", errors="replace")
    print(report, end="")
    if result.returncode or re.search(r"(?m)^callback |callback_errors [1-9]", report):
        raise SystemExit(f"stocklocalfiles exited with 0x{result.returncode & 0xffffffff:08x}")
    for line in ("saved Native.sav tick 11", "title chose the same private slot",
                 "PC label collisions, missing file, DLC and spaces verified",
                 "campaign menu and Continue exclude newer skirmish",
                 "Campaign collision and wrong-mode import rejected in place",
                 "research complete at tick 41", "stocklocalfiles passed"):
        if line not in report:
            raise RuntimeError(f"missing {line}")
    for filename, contents in sentinels.items():
        if (root / filename).read_bytes() != contents:
            raise RuntimeError(f"changed {filename}")
    aliases = {"A_first.SC2SaveGame", "Native.SC2SkirmishSaveGame", "Native.SC2SkirmishSaveGameDLC",
               "First match.sC2SkirmishSaveGame"}
    if {p.name for p in root.iterdir()} != before | {"Native.sav"} | aliases:
        raise RuntimeError("unexpected files left after the local save")
    original = (root / "Native.sav").read_bytes()
    if len(original) <= 0x2028 or any((root / name).read_bytes() != original for name in aliases):
        raise RuntimeError("empty archive or changed imported save")


def check(executable):
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stocklocalfiles-", dir=executable.parent) as folder:
        root = Path(folder)
        stage(root)
        exercise(executable, root)


if __name__ == "__main__":
    check(BUILD / "port64_stocklocalfiles.exe")
