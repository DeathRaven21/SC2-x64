"""Run supplied prop creation scripts and verify bone movement without a window."""
import ctypes
import subprocess
import tempfile
from pathlib import Path

from check_dds_archives import BUILD, GAME
from stock_scripts import stock


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="anim-", dir=BUILD) as folder:
        root = Path(folder)
        (root / "lua.old").write_bytes(stock("lua.old"))
        subprocess.run([BUILD / "port64_stockanim.exe", GAME / "gamedata" / "props.scd",
                        GAME / "gamedata" / "z_diff1.scd"],
                       cwd=root, check=True, timeout=60)
