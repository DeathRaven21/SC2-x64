"""Check initial skirmish geometry on a Windows desktop using private profiles."""
import argparse
import ctypes as c
from ctypes import wintypes as w
import os
from pathlib import Path
import subprocess
import sys
import time


def expected_client(request, frame_height_overhead):
    # /window first constrains the client. The PC frame then enforces
    # its default 1024 x 768 minimum on the *outer* window.
    width, height = request
    return max(1024, width), max(720, height, 768 - frame_height_overhead)


def visible_window(user, pid):
    found = []

    @c.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
    def visit(hwnd, _):
        owner = w.DWORD()
        user.GetWindowThreadProcessId(hwnd, c.byref(owner))
        if owner.value == pid and user.IsWindowVisible(hwnd):
            name = c.create_unicode_buffer(64)
            user.GetClassNameW(hwnd, name, len(name))
            if name.value == "SC2StockPlay":
                found.append(hwnd)
        return True

    user.EnumWindows(visit, 0)
    return found[0] if len(found) == 1 else None


def dimensions(get_rect, hwnd):
    rect = w.RECT()
    if not get_rect(hwnd, c.byref(rect)):
        raise c.WinError(c.get_last_error())
    return rect.right - rect.left, rect.bottom - rect.top


def check(exe, game, output):
    user = c.WinDLL("user32", use_last_error=True)
    user.SetProcessDPIAware()
    user.GetWindowThreadProcessId.argtypes = [w.HWND, c.POINTER(w.DWORD)]
    user.IsWindowVisible.argtypes = [w.HWND]
    user.GetClassNameW.argtypes = [w.HWND, w.LPWSTR, c.c_int]
    user.GetWindowRect.argtypes = user.GetClientRect.argtypes = [w.HWND, c.POINTER(w.RECT)]
    user.PostMessageW.argtypes = [w.HWND, w.UINT, w.WPARAM, w.LPARAM]
    output.mkdir()
    for request in ((800, 600), (1280, 720), (1280, 740)):
        work = output / ("%dx%d" % request)
        work.mkdir()
        env = os.environ.copy()
        for key in ("USERPROFILE", "HOME", "APPDATA", "LOCALAPPDATA", "TMP", "TEMP"):
            env[key] = str(work)
        command = [exe, "--game", game, "--frontend", "/window", *map(str, request),
                   "/nomovie", "/nofmv", "/map", "SC2_MP_001", "/seed", "73531",
                   "/faction", "1", "/factionall", "2", "/playerlimit", "2", "/victory", "demoralization"]
        log = work / "player.log"
        with log.open("xb") as out:
            process = subprocess.Popen(command, cwd=work, env=env, stdout=out, stderr=subprocess.STDOUT,
                                       creationflags=subprocess.CREATE_NO_WINDOW)
            try:
                deadline = time.monotonic() + 180
                while time.monotonic() < deadline and process.poll() is None:
                    report = log.read_text(encoding="utf-8", errors="replace")
                    hwnd = visible_window(user, process.pid)
                    if hwnd and "Loading complete" in report:
                        break
                    time.sleep(.1)
                else:
                    raise RuntimeError(f"No live skirmish for {request}, see {log}")
                frame = dimensions(user.GetWindowRect, hwnd)
                client = dimensions(user.GetClientRect, hwnd)
                want = expected_client(request, frame[1] - client[1])
                size = "%dx%d" % want
                if (client != want or "Player window " + size + "\n" not in report
                        or "PC display windowed " + size + " " not in report):
                    raise RuntimeError(f"{request} gave frame {frame}, client {client}, expected {want}, see {log}")
                if hwnd != visible_window(user, process.pid) or not user.PostMessageW(hwnd, 0x0010, 0, 0):
                    raise RuntimeError("Could not close the test player's window")
                if process.wait(timeout=45):
                    raise RuntimeError(f"Player failed at shutdown, see {log}")
                print("Requested", request, "frame", frame, "client and renderer", client)
            finally:
                if process.poll() is None:
                    process.kill()
                    process.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--visible", action="store_true", required=True, help="Open three windowed matches")
    parser.add_argument("--game", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True, help="New folder outside the installation")
    args = parser.parse_args()
    if sys.platform != "win32" or args.output.resolve().is_relative_to(args.game.resolve()):
        parser.error("Use a Windows desktop and an output folder outside the game")
    check(args.runner.resolve(strict=True), args.game.resolve(strict=True), args.output.resolve())
