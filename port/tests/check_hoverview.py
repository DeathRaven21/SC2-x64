"""Check the packaged PC panels on an unshown hardware renderer."""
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
        [BUILD / "port64_hoverview.exe", DATA, root / "effects.scd", root / "hover"],
        cwd=root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=180,
    )
    text = result.stdout.decode("utf-8", errors="replace")
    print(text, end="")
    if result.returncode:
        raise SystemExit(f"hoverview failed with 0x{result.returncode & 0xffffffff:08x}")
    if re.findall(r"Hover \d+ group (\d+) pixels [1-9]\d*", text) != list("61152334"):
        raise SystemExit("Incorrect PC hover layouts")
    if "PC hover passed" not in text or not re.search(r"Construction pixels [1-9]\d*", text):
        raise SystemExit("Expected construction and selection panel checks")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="hover-", dir=BUILD) as directory:
        check(Path(directory))
