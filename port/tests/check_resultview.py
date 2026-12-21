"""Check the packaged PC local skirmish results on an unshown hardware renderer."""
import ctypes
import re
import subprocess
import tempfile
from pathlib import Path

from check_shaderbuild import BUILD, DATA, bundle
from stock_scripts import stock


def check(root):
    (root / "lua.old").write_bytes(stock("lua.old"))
    bundle(root, False)
    result = subprocess.run(
        [BUILD / "port64_resultview.exe", DATA, root / "effects.scd", root / "result"],
        cwd=root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=180,
    )
    text = result.stdout.decode("utf-8", errors="replace")
    print(text, end="")
    if result.returncode:
        raise SystemExit(f"resultview failed with 0x{result.returncode & 0xffffffff:08x}")
    tabs = re.findall(r"Tab rb_(\w+) pixels [1-9]\d*", text)
    if tabs != ["units", "resources", "research"] or "PC result view passed" not in text:
        raise SystemExit("Missing result tab or PC action checks")
    for name in ("summary", "units", "resources", "research", "defeat"):
        if not (root / f"result.{name}.png").is_file():
            raise SystemExit("Missing capture for " + name)


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="result-", dir=BUILD) as directory:
        check(Path(directory))
