"""Drive a normal local AI game to its PC postgame screen in a hidden window."""
import ctypes
from pathlib import Path
import re
import tempfile

from check_stockframe import BUILD, launch


def check(root):
    result = launch(root, "stockresult", [root / "match"])
    for player, won in (("0 Player 1", 0), ("1 AI 2", 1)):
        if not re.search(rf"Score {player} \d+ synced [\d.]+ won {won}(?: [\d.-]+){{14}}", result):
            raise SystemExit("Missing end-of-match stats for " + player)
    stopped = re.search(r"finished (\d+) callback_errors 0 fatal 0", result)
    if not stopped:
        raise SystemExit("Did not stop with clean simulation callbacks")
    for side in ("victory", "defeat"):
        if f"Postgame {side} tick {stopped[1]} text " not in result:
            raise SystemExit("Missing outcome for " + side)
        if not (root / f"match.{side}.png").is_file():
            raise SystemExit("Missing rendered summary for " + side)


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockresult-", dir=BUILD) as directory:
        check(Path(directory))
