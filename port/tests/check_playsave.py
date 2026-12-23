"""Test the stock player session across two save boundaries in a private directory."""
import ctypes
from hashlib import sha256
from pathlib import Path
import re
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage


def launch(root, mode, source="-", destination="-"):
    exe = BUILD / "port64_playsave.exe"
    result = subprocess.run(
        [exe, GAME / "gamedata", mode, source, destination],
        cwd=root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=540,
    )
    report = result.stdout.decode("utf-8", errors="replace")
    print(report, end="")
    if result.returncode or re.search(r"(?m)^callback |callback_errors [1-9]", report):
        raise SystemExit(f"{mode} failed with 0x{result.returncode & 0xffffffff:08x}")
    if not re.search(r"(?m)^complete tick [0-9]+ stack 0", report):
        raise SystemExit(f"{mode} left an incomplete session")
    if destination != "-":
        slot = root / destination
        if not slot.is_file():
            raise SystemExit(f"{mode} did not publish its save")
        with slot.open("rb") as stream:
            preamble = stream.read(0x2028)
        label = preamble[40 + 2 * 0x400:].decode("utf-16-le").split("\0", 1)[0]
        if label != "Skirmish":
            raise SystemExit(f"{mode} published an unexpected title {label!r}")
    if list(root.glob("*.writing")) or list(root.glob("*.NEW")):
        raise SystemExit("temporary save was not released")
    return report


def state(report, kind):
    match = re.search(rf"(?m)^{kind} (tick [^\r\n]+)", report)
    if not match:
        raise SystemExit(f"No {kind} state in transcript")
    # The archive loader reassigns all commands to the simulation source.
    return re.sub(r" ids -?\d+ -?\d+", "", match[1])


def check(root):
    stage(root)
    initial, later = "factory.sav", "queue.sav"
    unrelated = root / "unrelated.sav"
    sentinel = b"Keep this unrelated file"
    with unrelated.open("xb") as f:
        f.write(sentinel)
    a = launch(root, "new", "-", initial)
    checksum = sha256((root / initial).read_bytes()).digest()
    b = launch(root, "load", initial, later)
    if state(a, "write") != state(b, "read") or "resumed command" not in b:
        raise SystemExit("reload changed the active factory, research or AI state")
    c = launch(root, "verify", later)
    if state(b, "append") != state(c, "read") or "continued tick" not in c:
        raise SystemExit("next reload lost the additional order")
    reference = launch(root, "baseline")
    checkpoints = r"(?m)^(?:at |continued tick |distance )[^\r\n]+"
    if re.findall(checkpoints, c) != re.findall(checkpoints, reference):
        raise SystemExit("movement, production or AI count diverged after reloading")
    if sha256((root / initial).read_bytes()).digest() != checksum:
        raise SystemExit("the initial save was replaced")
    pending = launch(root, "pending", "-", "research.sav")
    d = launch(root, "pending", "research.sav")
    # The simulation debited the first purchase before writing. The new
    # player reserves only the waiting purchase and must show the same funds.
    values = r"(?m)^research tick 11 .* available (-?\d+)"
    before = re.search(values, pending)
    after = re.search(values, d)
    if not before or not after or before[1] != after[1]:
        raise SystemExit("remaining research balance changed on reload")
    if "levels 1 1 count 0 spent 0" not in d:
        raise SystemExit("active and queued research did not finish")
    e = launch(root, "cycle", "-", "alternate.sav")
    if "alternate tick 10 AI" not in e or "alternate tick 30 AI" not in e:
        raise SystemExit("alternate faction did not resume")
    if unrelated.read_bytes() != sentinel:
        raise SystemExit("an unrelated file was overwritten")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="playsave-", dir=BUILD) as folder:
        check(Path(folder))
