"""Check D3D9 startup, window sizing, popup hit areas and skirmish device recovery."""
import argparse
import ctypes
from pathlib import Path
import re
import tempfile

from check_stockframe import BUILD, launch
from check_stockmenu import capture


def resize(root, *, game):
    work = root / "resize"
    work.mkdir()
    image = work / "frame.png"
    log = launch(work, "stockplay", ["--test-resize", image], timeout=900, game=game)
    (BUILD / "stockdisplay-resize.txt").write_text(log, encoding="utf-8")
    if "Windowed resize and skirmish popups passed" not in log:
        raise RuntimeError("The hidden resize check did not finish")
    sizes = re.findall(r"^PC display applied windowed (\d+x\d+) ", log, re.M)
    if sizes != ["1216x816", "1024x768", "2400x1080", "1251x815", "2400x1080", "1024x768"]:
        raise RuntimeError(f"Expected one reset per drag, got {sizes}")
    frames = set()
    capture(Path(f"{image}.wide.png"), "resized-wide", frames, (2400, 1080))
    capture(Path(f"{image}.small.png"), "resized-small", frames, (1024, 768))


def check(root, *, game=False):
    def display(name, sync=None, packed=0, *, skirmish=False, fallback=False,
                primary="windowed", window=False, saved=None):
        work = root / name
        work.mkdir()
        image = work / "frame.png"
        if sync is not None:
            profile = work / "x64-profile" / "Gas Powered Games" / "Supreme Commander 2"
            profile.mkdir(parents=True)
            position = ("Windows={Main={x=84,y=48,width=%d,height=%d}}\n" % saved) if saved else ""
            (profile / "Game.prefs").write_text(
                f"version = {{major=1,minor=0}}\n{position}"
                "profile = {current=1,profiles={[1]={Name='Default',options={"
                f"vsync={sync},antialiasing={packed},primary_adapter='{primary}'" + "}}}}\n", encoding="ascii")
        args = ["--test-display", image]
        if window:
            args.extend(["/windowed", "1280", "720", "/position", "96", "64"])
        if skirmish:
            args.extend(["/map", "SC2_MP_001", "/seed", "73531", "/playerlimit", "2",
                         "/faction", "1", "/nofmv"])
        log = launch(work, "stockplay", args, timeout=900, game=game).replace("\r", "")
        (BUILD / f"stockdisplay-{name}.txt").write_text(log, encoding="utf-8")
        size = (1280, 720) if window else (1024, 768)
        if saved and not window and saved[0] >= 1024 and saved[1] >= 720:
            size = saved
        if f"Player window {size[0]}x{size[1]}" not in log:
            raise RuntimeError(f"Wrong client size for {name}")
        positions = re.findall(r"^Player position (-?\d+) (-?\d+)\s*$", log, re.M)
        if not positions:
            raise RuntimeError(f"Missing monitor-clamped window position for {name}")
        if (window or saved) and positions[-1] != (("96", "64") if window else ("84", "48")):
            raise RuntimeError(f"Wrong window position for {name}")
        expected = 0 if fallback else packed
        interval = 2147483648 if sync == 0 else 1
        swap = f"Physical swap interval {interval} samples {expected >> 5} quality {expected & 31}"
        if log.splitlines().count("Display loss, retry, native reset and restore passed") != 1:
            raise RuntimeError(f"Missing device reset for {name}")
        if (log.splitlines().count(swap) != 1 or "PC display fullscreen" in log
                or ("Invalid saved resolution" in log) != (primary == "invalid")
                or ("retrying without AA" in log) != fallback
                or re.search(r"^callback |callback_errors [1-9]|fatal [1-9]|Invalid local Game", log, re.M)):
            raise RuntimeError(f"Unexpected display startup for {name}, expected {swap}")
        if skirmish:
            if ("Display restored tick 30 same pixels " not in log
                    or "armies 2 seed 73531" not in log or "PC saved sc2_mp_001 tick 30" not in log
                    or "Title movie " in log):
                raise RuntimeError(f"Expected the seeded skirmish for {name}")
            # The player has already compared the resolved RGB scene and
            # the actual swap-chain image. Check for a visible change too.
            capture(image, f"display-{name}", frames, size)
        else:
            if "Title movie 1280x720 " not in log or "Title movie resumed after reset" not in log:
                raise RuntimeError(f"Expected the PC title for {name}")
            if "Stored window position 58 42" not in log:
                raise RuntimeError(f"Missing position update in {name}")
            before = Path(f"{image}.title_before.png")
            restored = Path(f"{image}.title_reset.png")
            capture(before, f"title-{name}", set(), size)
            if before.read_bytes() != restored.read_bytes():
                raise RuntimeError(f"First title frame changed during display reset for {name}")
            capture(Path(f"{image}.display.png"), f"display-{name}", set(), size)
            if name == "restored":
                again = launch(work, "stockplay", args, timeout=900, game=game)
                if "Player position 58 42" not in again or "Player window 1152x800" not in again:
                    raise RuntimeError("Window geometry did not survive a second process")
        return [int(v) for v in re.findall(r"^Supported sampling (\d+)$", log, re.M)]

    frames = set()
    supported = display("defaults")
    resize(root, game=game)
    display("restored", 1, saved=(1152, 800))
    display("invalid", 0, 17 << 5, fallback=True, primary="invalid", saved=(-1, 0))
    display("off", 0, skirmish=True, primary="1600,900,60", window=True, saved=(1152, 800))
    modes = [v for v in supported if 2 <= (v >> 5) <= 16]
    if modes:
        preferred = 4 << 5
        selected = preferred if preferred in modes else modes[0]
        display("multisampled", 0, selected, skirmish=True, saved=(1280, 720))
        print(f"PC display passed including {selected >> 5}x quality {selected & 31}")
    else:
        print("PC display passed. Multisampled world check skipped on this device.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", action="store_true", help="read the PC packages directly without staging")
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="pc-display-", dir=BUILD) as work:
        check(Path(work), game=args.game)
