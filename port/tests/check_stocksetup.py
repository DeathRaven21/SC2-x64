"""Check the PC skirmish catalog using the supplied base scripts only."""
import ctypes
import subprocess
import tempfile
from pathlib import Path

from check_rulesdata import BUILD
from stock_scripts import stock


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="setup-", dir=BUILD) as folder:
        root = Path(folder)
        (root / "lua.old").write_bytes(stock("lua.old"))
        subprocess.run([BUILD / "port64_stocksetup.exe"], cwd=root, check=True, timeout=60)
