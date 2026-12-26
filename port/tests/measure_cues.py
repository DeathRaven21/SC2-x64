"""Measure one isolated cue run on Windows. This tool saves levels, never audio.

Use a tested developer build in a separate local game copy. Pass --listen to
run the player cue program, or supply the PID and log of a private PC match
already using probes/audio_cues.lua. The original process is never controlled.
"""
import argparse
import ctypes
import os
from pathlib import Path
import subprocess
import sys
import time

from check_cue_levels import read_trace


def now():
    counter, frequency = ctypes.c_longlong(), ctypes.c_longlong()
    kernel = ctypes.windll.kernel32
    if not (kernel.QueryPerformanceCounter(ctypes.byref(counter)) and
            kernel.QueryPerformanceFrequency(ctypes.byref(frequency))):
        raise RuntimeError("No performance counter")
    return counter.value * 10000000 // frequency.value


def original_marks(log, meter):
    offset, carry, events = 0, b"", []
    while meter.poll() is None:
        if log.is_file():
            with log.open("rb") as f:
                f.seek(offset)
                data = f.read()
                offset = f.tell()
            lines = (carry + data).split(b"\n")
            carry = lines.pop()
            for line in lines:
                if b"SC2CUE " in line:
                    tag = line.split(b"SC2CUE ", 1)[1].strip().decode("ascii")
                    events.append((now(), tag))
                    if tag.startswith(("END ", "FAIL ")):
                        return events
        time.sleep(.005)
    return events


def player_marks(output):
    events = []
    for line in output.splitlines():
        if line.startswith(b"CUE "):
            stamp, tag = line[4:].split(b"\t", 1)
            events.append((int(stamp), tag.strip().decode("ascii")))
    return events


def save_marks(path, markers, pid):
    observed, start = map(int, (path / "ready.txt").read_text(encoding="ascii").strip().split(","))
    if observed != pid:
        raise RuntimeError("Unexpected meter PID")
    with (path / "timing.tsv").open("x", encoding="ascii") as stream:
        for stamp, tag in markers:
            stream.write(f"{(stamp-start)/10000:.4f}\t{tag}\n")
    return read_trace(path)


def measure(args):
    if os.name != "nt":
        raise RuntimeError("Windows process loopback is required")
    folder = args.game.resolve() / "bin"
    exe = folder / ("port64_stockplay_cues.exe" if args.listen else "SupremeCommander2.exe")
    meter = folder / "pc_audio_meter.exe"
    for file in (exe, meter):
        if not file.is_file() or file.resolve() != file:
            raise FileNotFoundError(file)
    dest = args.output.resolve()
    dest.mkdir(parents=True)
    child, capture = None, None
    try:
        pid = args.pc_pid
        if args.listen:
            command = [exe, "--listen"]
            if args.near:
                command.append("--near")
            child = subprocess.Popen(command, cwd=folder, stdout=subprocess.PIPE,
                                     creationflags=subprocess.CREATE_NO_WINDOW)
            pid = child.pid
        command = [meter, "--pid", str(pid), "--image", exe, "--seconds",
                   "60" if args.listen else "120", "--output", dest / "meter.csv",
                   "--ready", dest / "ready.txt"]
        capture = subprocess.Popen(command, cwd=folder, creationflags=subprocess.CREATE_NO_WINDOW)
        if child is None:
            markers = original_marks(args.log, capture)
        else:
            output, _ = child.communicate(timeout=60)
            if child.returncode:
                raise RuntimeError(f"Player failed with exit code {child.returncode}")
            markers = player_marks(output)
        if capture.wait(timeout=20):
            raise RuntimeError("Level capture failed")
        result = save_marks(dest, markers, pid)
        for name, info in result["cues"].items():
            print(f"{name:10} {info['rms_db']:8.3f} dBFS    onset {info['onset_ms']} ms")
    finally:
        for proc in (capture, child):
            if proc is not None and proc.poll() is None:
                proc.terminate()
                proc.wait(timeout=10)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, required=True, help="private game root containing bin")
    parser.add_argument("--output", type=Path, required=True, help="new directory for the measurements")
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--listen", action="store_true", help="play the 5 percent master test")
    mode.add_argument("--pc-pid", type=int, help="observe a PC match while the map loads")
    parser.add_argument("--log", type=Path, help="fresh log of the private PC match")
    parser.add_argument("--near", action="store_true", help="move the cue player near the 3D sources")
    args = parser.parse_args()
    if args.listen and args.log:
        parser.error("--log is only for the PC probe")
    if not args.listen and (args.pc_pid <= 0 or not args.log or args.near):
        parser.error("Use --pc-pid with a positive PID and --log. Set near in the private PC probe.")
    try:
        measure(args)
    except (OSError, ValueError, RuntimeError, KeyError, subprocess.SubprocessError) as error:
        sys.exit(str(error))
