"""Test the supplied construction shortcuts and the player Lua bindings in an unshown window."""
import ctypes
import re
import tempfile
from pathlib import Path

from check_stockframe import BUILD, launch


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockpanel-", dir=BUILD) as folder:
        report = launch(Path(folder), "stockpanel", [])
        for pattern in (
            r"player panel power E commander 0 engineer 1 complete [2-9]\d*",
            r"finished 280 callback_errors 0 fatal 0",
        ):
            if not re.search(r"(?m)^" + pattern, report):
                raise SystemExit(f"Missing {pattern}")
