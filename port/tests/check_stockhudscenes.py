"""Exercise stock scenario launch, PC scenes and controller scenes without a display."""
import os
import re
import subprocess
import tempfile
from pathlib import Path

from check_dds_archives import BUILD, GAME
from stock_scripts import stock


def run(root, name, expected, *args):
    exe = BUILD / f"port64_{name}.exe"
    profile = root / "profile"
    profile.mkdir(exist_ok=True)
    env = os.environ.copy()
    for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
        env[key] = str(profile)
    result = subprocess.run([exe.resolve(), *args], cwd=root, env=env, timeout=420,
                            creationflags=subprocess.CREATE_NO_WINDOW, stdin=subprocess.DEVNULL,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    report = result.stdout.decode("utf-8", errors="replace")
    print(report, end="")
    if result.returncode:
        raise SystemExit(f"{name} exited with 0x{result.returncode & 0xffffffff:08x}")
    for pattern in (*expected, f"{name} passed"):
        if not re.search(pattern, report):
            raise RuntimeError(f"Missing {name} check {pattern}")


def check():
    with tempfile.TemporaryDirectory(prefix="hud-scenes-", dir=BUILD) as folder:
        root = Path(folder)
        for name in ("lua.old", "loc_US.scd"):
            (root / name).write_bytes(stock(name))
        for name in ("ui.scd", "fonts.scd"):
            (root / name).write_bytes((GAME / "gamedata" / name).read_bytes())
        run(root, "stockdisplaysettings", [])
        run(root, "stockscoreboard", ["controller 0, 8 rows", "controller 1, 4 rows"])
        run(root, "stockingamechat", [r"chat label Team Players Only, channel 2, message \[TEAM: Player\] ready"])
        run(root, "stockstretchcursor", [r"scene .+360_sd_.+", r"scene .+360_hd_.+"])
        run(root, "stockgamecommand", [
            rf"(?i)/maps/{name}/{name}\.scmap performance={perf} armies={size} teams={size} player=0"
            for name, perf, size in (("SC2_MP_001", 0, 8), ("SC2_MP_001", 1, 8), ("SC2_CA_U01", 0, 4))
        ], GAME / "gamedata")
        run(root, "stockstrategicscene", [rf"strategic scene controller={i}, [1-9]\d* base layers"
                                          for i in (0, 1)])
        run(root, "stockhudtooltip", ["hud_tip 19 layers", "events 12 controls, direct",
                                     "events 12 controls, title"])
        run(root, "stockhoverboxes", [r"pc_hover_box.* 165 layers 197 textures",
                                      r"360_hd.* 33 layers 218 textures",
                                      r"360_sd.* 33 layers 218 textures"], GAME / "gamedata")


if __name__ == "__main__":
    check()
