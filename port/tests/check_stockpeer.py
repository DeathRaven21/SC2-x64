"""Two independent local simulation processes over two anonymous byte pipes."""

import ctypes
import msvcrt
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile

from check_skirmish import BUILD, GAME, stage
from check_stockreplay import compare


def peer(exe, root, seat, rx, tx, log):
    handles = [msvcrt.get_osfhandle(fd) for fd in (rx, tx)]
    startup = subprocess.STARTUPINFO()
    startup.lpAttributeList = {"handle_list": handles}
    for handle in handles:
        os.set_handle_inheritable(handle, True)
    try:
        return subprocess.Popen([exe, GAME / "gamedata", str(seat), *map(str, handles)],
                                cwd=root, stdout=log, stderr=subprocess.STDOUT,
                                stdin=subprocess.DEVNULL, startupinfo=startup, close_fds=True,
                                creationflags=subprocess.CREATE_NO_WINDOW)
    finally:
        for handle in handles:
            os.set_handle_inheritable(handle, False)


def both(exe, roots):
    # Keep no duplicate direction open in the parent. This lets a half-close
    # reach the connector and a failed process wake the other immediately.
    left_read, right_write = os.pipe()
    right_read, left_write = os.pipe()
    ends = [(left_read, left_write), (right_read, right_write)]
    tasks = []
    try:
        try:
            for i, root in enumerate(roots):
                with (root / "peer.log").open("xb") as log:
                    tasks.append(peer(exe, root, i, *ends[i], log))
        finally:
            for pair in ends:
                for fd in pair:
                    os.close(fd)
        for task in tasks:
            task.wait(timeout=540)
    finally:
        for task in tasks:
            if task.poll() is None:
                task.kill()
                task.wait()
    reports = [(root / "peer.log").read_text(errors="replace") for root in roots]
    for i, log in enumerate(reports):
        print("Seat", i)
        print("\n".join(line for line in log.splitlines() if not line.startswith("frame ")))
    for task in tasks:
        if task.returncode:
            raise SystemExit(f"Peer process exited with 0x{task.returncode & 0xffffffff:08x}")
    return reports


def verify_commands(data, frames):
    # Decode the original fields independently of the C++ reader.
    if len(frames) != 600:
        raise SystemExit("Incomplete peer frame reference")
    prefix = b"Supreme Commander v1.26\0\r\n\0Replay v1.9\r\nSkirmish\0\r\n\x1a\0"
    if not data.startswith(prefix):
        raise SystemExit("Missing replay format")
    pos = len(prefix)

    def blob():
        nonlocal pos
        n, = struct.unpack_from("<I", data, pos)
        pos += 4 + n
        return data[pos-n:pos]

    def take(expected):
        nonlocal pos
        if not data.startswith(expected, pos):
            raise SystemExit(f"Unexpected launch field at {pos}")
        pos += len(expected)

    if blob() or not blob():
        raise SystemExit("Missing scenario data")
    take(b"\x02Player 1\0" + struct.pack("<I", 3) +
         b"Player 2\0" + struct.pack("<IBB", 3, 0, 2))
    for seat in (0, 1):
        if not blob():
            raise SystemExit("Missing player record")
        take(bytes([seat, 255]))
    take(struct.pack("<I", 73531))
    beat = 0
    sender = None
    checks = [[], []]
    orders = [[], []]
    pauses = []
    while pos < len(data):
        if len(data) - pos < 3:
            raise SystemExit("Incomplete peer packet header")
        kind, length = struct.unpack_from("<BH", data, pos)
        if length < 3 or pos + length > len(data):
            raise SystemExit("Incomplete packet")
        payload = data[pos+3:pos+length]
        pos += length
        if kind == 0:
            if payload != struct.pack("<I", 1):
                raise SystemExit("Expected single beat")
            beat += 1
        elif kind == 1:
            if payload not in (b"\0", b"\1"):
                raise SystemExit("Unexpected sender")
            sender = payload[0]
        elif sender is None:
            raise SystemExit("Missing command source")
        elif kind == 3:
            if len(payload) != 20:
                raise SystemExit("Unexpected peer sync length")
            digest, index = struct.unpack("<16sI", payload)
            if index != beat-1 or index >= len(frames) or digest.hex() != frames[index].split()[5]:
                raise SystemExit(f"Checksum {index} from player {sender} differs")
            checks[sender].append(index)
        elif kind in (4, 5):
            if payload:
                raise SystemExit("Unexpected pause data")
            pauses.append((sender, beat, kind))
        elif kind == 15:
            if len(payload) < 17:
                raise SystemExit("Incomplete peer order")
            count, unit, command, _, action = struct.unpack_from("<IIIIB", payload)
            sequence = len(orders[sender]) + 1
            if count != 1 or unit >> 20 != sender or command != (sender << 24) + sequence:
                raise SystemExit(f"Invalid command IDs at beat {beat}")
            orders[sender].append(action)
            if action == 10 and beat != 10:
                raise SystemExit("Both factories must be ordered on beat 10")
        else:
            raise SystemExit(f"Unrecognized command {kind}")
    if beat != 600 or any(row != list(range(0, 600, 50)) for row in checks):
        raise SystemExit("Missing synchronization checks")
    if pauses != [(0, 110, 4), (0, 112, 5), (0, 200, 4), (0, 201, 5), (0, 230, 4),
                  (0, 231, 5), (0, 260, 4), (1, 410, 4), (1, 412, 5)]:
        raise SystemExit(f"Wrong pause ownership, boundaries or order {pauses}")
    if orders != [[10, 9, 2], [10, 9, 2]]:
        raise SystemExit(f"Unexpected order streams {orders}")


def check(root):
    exe = BUILD / "port64_stockpeer.exe"
    roots = [root / "first", root / "second"]
    roots[0].mkdir()
    stage(roots[0])
    shutil.copytree(roots[0], roots[1])
    reports = both(exe, roots)
    counts = []
    wire = []
    for i, report in enumerate(reports):
        for line in ("agreed 600 checks 12 disconnected", "finished 594 callback_errors 0 fatal 0",
                     "peer pause frames 600 ticks 594 held 6",
                     "result 0 uub0001", "result 1 ucb0001", "released"):
            if line not in report:
                raise SystemExit(f"Missing peer {i} result {line}")
        if report.count("queued 7 partial 3 moved") != 2:
            raise SystemExit("A player did not finish both production jobs and a move")
        transfer = re.search(fr"transport seat {i} sent (\d+) received (\d+) split (\d+) shutdown (\d+)",
                             report)
        if not transfer or not int(transfer[3]) or int(transfer[4]) > 1:
            raise SystemExit(f"Missing transport result for peer {i}")
        counts.append(tuple(map(int, transfer.groups())))
        wire.append((roots[i] / "Battle.SC2Replay").read_bytes())
    if not (counts[0][0] == counts[1][1] and counts[0][1] == counts[1][0] and
            counts[0][3] + counts[1][3] >= 1):
        raise SystemExit("Peer byte counts or half-close did not agree")
    if wire[0] != wire[1]:
        raise SystemExit("The two clients recorded different command streams")

    def frames(report):
        return [s for s in report.splitlines() if s.startswith("frame ")]

    reference = frames(reports[0])
    if len(reference) != 600:
        raise SystemExit("Missing simulation frames")
    compare(reference, frames(reports[1]))
    verify_commands(wire[0], reference)
    play = subprocess.run([exe, GAME / "gamedata", "play"], cwd=roots[0],
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=540)
    report = play.stdout.decode("utf-8", errors="replace")
    print("\n".join(s for s in report.splitlines() if not s.startswith("frame ")))
    if (play.returncode or "released" not in report or "replay finished 594 beats 600" not in report
            or "peer pause frames 600 ticks 594 held 6" not in report):
        raise SystemExit("Replay failed")
    compare(reference, frames(report))
    if (roots[0] / "Battle.SC2Replay").read_bytes() != wire[0]:
        raise SystemExit("Replay changed during playback")
    print(f"Two players and a fresh replay matched 600 frames and {len(wire[0])} recorded bytes")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="peer-", dir=BUILD) as directory:
        check(Path(directory))
