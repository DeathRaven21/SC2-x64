"""Opt-in Windows exclusive focus check against a running local match.

Launch the test player on the visible desktop, briefly switch to a second
process's window and return to the same match. Only windows created by the
test are addressed. No keystrokes are generated or display settings saved.
"""
import argparse
from ctypes import wintypes as W
import os
from pathlib import Path
import re
import subprocess
import sys
import time


def require(ok, reason):
    if not ok:
        raise RuntimeError(reason)


def check(exe, game, folder):
    import ctypes as c
    user = c.WinDLL("user32", use_last_error=True)
    user.SetProcessDPIAware()
    width, height = (user.GetSystemMetrics(i) for i in (0, 1))
    require(width >= 1024 and height >= 720, "No suitable primary display")
    user.GetForegroundWindow.restype = W.HWND
    user.CreateWindowExW.restype = W.HWND
    user.CreateWindowExW.argtypes = [W.DWORD, W.LPCWSTR, W.LPCWSTR, W.DWORD, c.c_int, c.c_int,
                                    c.c_int, c.c_int, W.HWND, W.HMENU, W.HINSTANCE, W.LPVOID]
    enumproc = c.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    user.EnumWindows.argtypes = [enumproc, W.LPARAM]
    user.GetWindowThreadProcessId.argtypes = [W.HWND, c.POINTER(W.DWORD)]
    user.GetClassNameW.argtypes = [W.HWND, W.LPWSTR, c.c_int]
    user.GetWindowTextW.argtypes = [W.HWND, W.LPWSTR, c.c_int]
    user.ShowWindowAsync.argtypes = [W.HWND, c.c_int]
    user.SetForegroundWindow.argtypes = [W.HWND]
    user.PostMessageW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM]
    user.DestroyWindow.argtypes = [W.HWND]
    user.IsIconic.argtypes = [W.HWND]
    user.ShowWindow.argtypes = [W.HWND, c.c_int]
    folder.mkdir()
    desktop = (width, height)
    helper = user.CreateWindowExW(0, "STATIC", "SC2 focus recovery check", 0x00C00001,
                                  width//2-200, height//2-45, 400, 90, None, None, None, None)
    require(helper, "Could not create the focus target")
    log = folder/"player.log"
    command = [exe, "--game", game, "/map", "SC2_MP_001", "/seed", "73531", "/faction", "1",
               "/factionall", "2", "/playerlimit", "2", "/victory", "demoralization", "/nofmv",
               "/fullscreen", str(width), str(height)]
    env = os.environ.copy()
    for key in ("USERPROFILE", "HOME", "APPDATA", "LOCALAPPDATA", "TMP", "TEMP"):
        env[key] = str(folder)
    env["SC2_TEST_FOCUS_WINDOW"] = str(helper)
    owned = []

    def pump():
        msg = W.MSG()
        while user.PeekMessageW(c.byref(msg), None, 0, 0, 1):
            user.TranslateMessage(c.byref(msg))
            user.DispatchMessageW(c.byref(msg))

    def still_owned(hwnd):
        owner = W.DWORD()
        user.GetWindowThreadProcessId(hwnd, c.byref(owner))
        return owner.value == process.pid

    @enumproc
    def window(hwnd, _):
        if still_owned(hwnd):
            name = c.create_unicode_buffer(96)
            user.GetClassNameW(hwnd, name, len(name))
            if name.value == "SC2StockPlay":
                owned.append(hwnd)
        return True

    def find():
        owned.clear()
        user.EnumWindows(window, 0)
        return owned[0] if len(owned) == 1 else None

    def current():
        hwnd = find()
        if hwnd and user.GetForegroundWindow() == hwnd:
            text = c.create_unicode_buffer(512)
            user.GetWindowTextW(hwnd, text, len(text))
            m = re.search(r"Running\s+\|\s+tick (\d+)", text.value)
            if m:
                return hwnd, int(m[1])

    def until(probe, timeout, message):
        start = time.monotonic()
        while time.monotonic()-start < timeout:
            require(process.poll() is None, f"Player exited early with {process.returncode}")
            pump()
            result = probe()
            if result:
                return result
            user.MsgWaitForMultipleObjects(0, None, False, 60, 0x04ff)
        raise RuntimeError(message)

    def at(tick):
        state = current()
        return state if state and state[1] >= tick else None

    def lines():
        return log.read_text(encoding="utf-8", errors="replace")

    try:
        with log.open("xb") as out:
            process = subprocess.Popen(command, cwd=folder, env=env, stdout=out,
                                       stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NO_WINDOW)
            print("player", process.pid, "desktop", *desktop, flush=True)
            try:
                def exclusive():
                    mode = re.search(r"PC display (\w+) (\d+x\d+) refresh \d+ adapter \d+ exclusive (\d+)", lines())
                    if not mode:
                        return False
                    require(mode[1] == "fullscreen" and mode[3] == "1",
                            "Player did not select exclusive mode")
                    return mode[0]

                print(until(exclusive, 120, "No exclusive display report"), flush=True)
                hwnd, before = until(lambda: at(10), 195, "No live foreground match")
                until(lambda: "Companion ready for focus test" in lines(), 12, "Player did not authorize transfer")
                print("live player window", hwnd, "tick", before, flush=True)
                user.ShowWindow(helper, 5)
                user.SetForegroundWindow(helper)
                if user.GetForegroundWindow() != helper:
                    require(still_owned(hwnd), "Game window no longer belongs to player")
                    user.ShowWindowAsync(hwnd, 6)
                    user.SetForegroundWindow(helper)
                def transfer():
                    if user.GetForegroundWindow() == helper:
                        return True
                    user.SetForegroundWindow(helper)
                    return False
                until(transfer, 8, "Focus never reached the other app")
                t0 = time.monotonic()
                until(lambda: user.GetForegroundWindow() == helper and time.monotonic()-t0 >= 1.0,
                      4, "The other app lost focus prematurely")
                print("other process", os.getpid(), "foreground for one second",
                      "player minimized", int(bool(user.IsIconic(hwnd))), flush=True)
                require(still_owned(hwnd), "Game window was replaced")
                user.ShowWindowAsync(hwnd, 9)
                user.SetForegroundWindow(hwnd)
                user.ShowWindow(helper, 0)
                returned, tick = until(current, 20, "Game did not regain foreground")
                after, end = until(lambda: at(max(tick, before)+15), 45, "Match did not resume")
                require(hwnd == returned == after and tick >= before, "Different session or tick reversal")
                print("same window", hwnd, "returned at tick", tick, "continued to", end, flush=True)
                data = lines()
                require(data.count("PC launch ") == 1 and "armies 2 seed 73531" in data,
                        "Missing or repeated map launch")
                require("Player observed foreground transfer" in data and "Player observed foreground recovery" in data,
                        "Player did not observe the application switch")
                require(data.count("PC display fullscreen") == 1, "Unexpected display recreation")
            finally:
                if process.poll() is None:
                    handle = find()
                    if handle and still_owned(handle):
                        user.PostMessageW(handle, 0x10, 0, 0)
                    try:
                        process.wait(timeout=20)
                    except subprocess.TimeoutExpired:
                        process.terminate()
                        process.wait(timeout=12)
            require(process.returncode == 0, f"Player exit code {process.returncode}")
    finally:
        user.DestroyWindow(helper)
    require(desktop == tuple(user.GetSystemMetrics(i) for i in (0, 1)), "Desktop size changed")
    print("Exclusive switch and return verified. Player exited cleanly.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--visible", action="store_true", required=True,
                        help="Temporarily open a fullscreen game and switch applications")
    parser.add_argument("--game", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True, help="New folder outside the game install")
    parser.add_argument("--runner", type=Path, default=Path(__file__).resolve().parents[1] / "build/port64_stockfocus.exe")
    opts = parser.parse_args()
    if sys.platform != "win32":
        parser.error("This check requires Windows")
    if opts.output.resolve().is_relative_to(opts.game.resolve()):
        parser.error("Choose an output folder outside the game install")
    try:
        check(opts.runner.resolve(strict=True), opts.game.resolve(strict=True), opts.output.resolve())
    except (RuntimeError, OSError, subprocess.SubprocessError) as exc:
        sys.exit(str(exc))
