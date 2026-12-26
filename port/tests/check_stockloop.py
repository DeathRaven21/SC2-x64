"""Two local clients through a single ephemeral IPv4 loopback listener."""

import argparse
import ctypes
import msvcrt
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from check_stockpeer import BUILD, GAME, compare, stage, verify_commands


def report(text):
    print("\n".join(s for s in text.splitlines() if not s.startswith("frame ")))
    return [s for s in text.splitlines() if s.startswith("frame ")]


def pair(exe, roots, mode, guest=None):
    # The only out-of-band information is the OS-assigned port. Each
    # process inherits just its own end of this private one-way channel.
    read_fd, write_fd = os.pipe()
    tasks = []
    try:
        try:
            for seat, fd in enumerate((write_fd, read_fd)):
                handle = msvcrt.get_osfhandle(fd)
                startup = subprocess.STARTUPINFO()
                startup.lpAttributeList = {"handle_list": [handle]}
                os.set_handle_inheritable(handle, True)
                try:
                    with (roots[seat] / f"{mode}.log").open("xb") as log:
                        tasks.append(subprocess.Popen(
                            [guest if seat and guest else exe, GAME / "gamedata", mode, str(seat), str(handle)],
                            cwd=roots[seat], stdout=log, stderr=subprocess.STDOUT,
                            stdin=subprocess.DEVNULL, startupinfo=startup, close_fds=True,
                            creationflags=subprocess.CREATE_NO_WINDOW))
                finally:
                    os.set_handle_inheritable(handle, False)
        finally:
            os.close(write_fd)
            os.close(read_fd)
        for task in tasks:
            task.wait(timeout=540)
    finally:
        for task in tasks:
            if task.poll() is None:
                task.kill()
                task.wait()
    logs = [(root / f"{mode}.log").read_text(errors="replace") for root in roots]
    frames = [report(text) for text in logs]
    for i, task in enumerate(tasks):
        if task.returncode or "released" not in logs[i]:
            raise SystemExit(f"{mode} player {i} exited with 0x{task.returncode & 0xffffffff:08x}")
    if mode == "quick":
        if any("immediate close ok" not in text for text in logs):
            raise SystemExit("Missing close acknowledgement")
        return None

    length = 600 if mode == "live" else 75
    seed = 98761 if mode == "drop" else 73531
    ticks = length - 6 if mode == "live" else length
    compare(*frames)
    if len(frames[0]) != length:
        raise SystemExit("Incomplete loopback match")
    for seat, text in enumerate(logs):
        if (f"launch sc2_mp_001 seed {seed} colors 3 8 settings " not in text or
                f"finished {ticks} callback_errors 0 fatal 0" not in text):
            raise SystemExit("Negotiated launch or callbacks differed")
        if mode == "drop":
            if ("dropped at 75", "cancelled at 75")[seat] not in text:
                raise SystemExit("Unexpected connection state")
        elif mode == "concede":
            if ("agreed 75 concession disconnected" not in text or text.count("army 1 victory") != 1
                    or text.count("army 2 defeat") != 1):
                raise SystemExit("Missing published concession results")
        elif ("agreed 600 disconnected" not in text or "peer pause frames 600 ticks 594 held 6" not in text or
              text.count("queued 7 partial 3 moved") != 2):
            raise SystemExit("Missing production or shutdown results")
    if mode == "concede":
        results = [[line for line in text.splitlines() if line.startswith("outcome ")] for text in logs]
        if len(results[0]) != 2 or results[0] != results[1]:
            raise SystemExit(f"Different player outcomes {results}")
        print(*results[0], sep="\n")
    return frames[0]


def check(root, *, guest=None):
    exe = BUILD / "port64_stockloop.exe"
    roots = [root / "host", root / "guest"]
    roots[0].mkdir()
    stage(roots[0])
    shutil.copytree(roots[0], roots[1])
    guard = subprocess.run([exe, GAME / "gamedata", "guard"], cwd=roots[0],
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=90,
                           creationflags=subprocess.CREATE_NO_WINDOW)
    details = guard.stdout.decode("utf-8", errors="replace")
    print(details, end="")
    if guard.returncode or "listener timeout cancellation settings ok" not in details:
        raise SystemExit("Listener or settings checks failed")
    pair(exe, roots, "quick", guest)
    pair(exe, roots, "drop", guest)
    pair(exe, roots, "concede", guest)
    frames = pair(exe, roots, "live", guest)
    files = [p / "Battle.SC2Replay" for p in roots]
    data = files[0].read_bytes()
    if files[1].read_bytes() != data:
        raise SystemExit("The two players recorded different command packets")
    verify_commands(data, frames)
    play = subprocess.run([BUILD / "port64_stockpeer.exe", GAME / "gamedata", "play"],
                          cwd=roots[0], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          timeout=540, creationflags=subprocess.CREATE_NO_WINDOW)
    text = play.stdout.decode("utf-8", errors="replace")
    compare(frames, report(text))
    if (play.returncode or "released" not in text or "replay finished 594 beats 600" not in text or
            files[0].read_bytes() != data):
        raise SystemExit("Replay failed")
    print(f"Clean close, drop at 75, concession, full 600-frame rematch and playback, {len(data)} bytes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--guest", type=Path, help="Second stockloop executable, e.g. a local i686 build")
    args = parser.parse_args()
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="loop-", dir=BUILD) as directory:
        check(Path(directory), guest=args.guest.resolve(strict=True) if args.guest else None)
