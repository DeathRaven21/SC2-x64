"""Two local clients through a single ephemeral IPv4 loopback listener."""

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


def pair(exe, roots, mode):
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
                            [exe, GAME / "gamedata", mode, str(seat), str(handle)],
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

    length, seed = (75, 98761) if mode == "drop" else (600, 73531)
    compare(*frames)
    if len(frames[0]) != length:
        raise SystemExit("Incomplete loopback match")
    for seat, text in enumerate(logs):
        if (f"launch sc2_mp_001 seed {seed} colors 3 8 settings " not in text or
                f"finished {length} callback_errors 0 fatal 0" not in text):
            raise SystemExit("Negotiated launch or callbacks differed")
        if mode == "drop":
            if ("dropped at 75", "cancelled at 75")[seat] not in text:
                raise SystemExit("Unexpected connection state")
        elif ("agreed 600 disconnected" not in text or
              text.count("queued 7 partial 3 moved") != 2):
            raise SystemExit("Missing production or shutdown results")
    return frames[0]


def check(root):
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
    pair(exe, roots, "quick")
    pair(exe, roots, "drop")
    frames = pair(exe, roots, "live")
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
    if (play.returncode or "released" not in text or "replay finished 600 beats 600" not in text or
            files[0].read_bytes() != data):
        raise SystemExit("Replay failed")
    print(f"Clean close, drop at 75, full 600-frame rematch and playback, {len(data)} bytes")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="loop-", dir=BUILD) as directory:
        check(Path(directory))
