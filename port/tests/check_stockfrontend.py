"""Run the supplied PC frontend into one local simulation frame, off screen."""
from pathlib import Path
import subprocess
import tempfile

from check_dds_archives import BUILD, GAME
from stock_scripts import stock


def check(executable):
    with tempfile.TemporaryDirectory(prefix="stockfrontend-", dir=executable.parent) as folder:
        root = Path(folder)
        for name in ("bp.scd", "lua.old", "loc_US.scd"):
            (root / name).write_bytes(stock(name))
        data = GAME / "gamedata"
        for name in ("ui.scd", "fonts.scd"):
            (root / name).write_bytes((data / name).read_bytes())
        result = subprocess.run([executable.resolve(), data], cwd=root, timeout=360,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        print(result.stdout.decode("utf-8", errors="replace"), end="")
        if result.returncode:
            raise SystemExit(f"stockfrontend exited with 0x{result.returncode & 0xffffffff:08x}")
        if b"stockfrontend passed" not in result.stdout:
            raise RuntimeError("missing simulation completion")


if __name__ == "__main__":
    check(BUILD / "port64_stockfrontend.exe")