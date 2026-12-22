"""Check mouse events and Lua Sync through the local x64 client on the supplied SC2_MP_001.

Run build_port.bat first to build the native simulation and input test. All ten
runs use the same unmodified game scripts in an isolated asset directory.
"""
from pathlib import Path
import subprocess
import tempfile

from check_skirmish import BUILD, stage


def run(root, mode):
    args = [BUILD / "port64_stockinput.exe"]
    if mode:
        args.append(mode)
    p = subprocess.run(args, cwd=root, capture_output=True, timeout=120)
    errors = p.stderr.decode("utf-8", errors="replace").splitlines()
    if p.returncode or any(line.startswith("callback ") for line in errors):
        raise RuntimeError(f"Stock input failed with {p.returncode:#x}\n" + "\n".join(errors))
    output = p.stdout.decode("utf-8", errors="replace").splitlines()
    if mode == "--sync":
        if "sync frames 1600 payloads 1600 clients 1" not in output or \
                output[-1] != "finished 1600 callback_errors 0 fatal 0":
            raise RuntimeError("Unexpected client Sync result\n" + "\n".join(output))
        return output
    if mode == "--patrol":
        expected = "patrol 0 1 changes 5 stop 2 retired tick 180"
        if expected not in output or output[-1] != "finished 180 callback_errors 0 fatal 0":
            raise RuntimeError("Unexpected patrol result\n" + "\n".join(output))
        return output
    if mode == "--route":
        expected = "route 0 from 677.5 345.5 to 677.5 349.5 acknowledged and retired tick 190"
        if expected not in output or output[-1] != "finished 190 callback_errors 0 fatal 0":
            raise RuntimeError("Unexpected command edit result\n" + "\n".join(output))
        return output
    if mode == "--build":
        expected = [
            "power uul0001 order 0 site 662 351 start 15 end 136 tick 280",
            "power uul0002 order 1 site 656 332 start 20 end 261 tick 280",
        ]
        if [line for line in output if line.startswith("power ")] != expected or \
                output[-1] != "finished 280 callback_errors 0 fatal 0":
            raise RuntimeError("Unexpected construction result\n" + "\n".join(output))
        return output
    if "selection box 2 shift 0 control 2 shift-control 0 single 1 double 2" not in output:
        raise RuntimeError("Missing engineer selection checks")
    if "camera zoom 45.4715 back 60 orbit reset picks 152" not in output:
        raise RuntimeError("Missing perspective camera checks")
    expected = ("shift-right ", "move-button ", "right-click ")
    orders = [line for line in output if line.startswith(expected)]
    if len(orders) != len(expected) or not output[-1].startswith("finished 550 callback_errors 0 fatal 0"):
        raise RuntimeError("Missing mouse order or match result")
    for label, line in zip(expected, orders):
        if not line.startswith(f"{label}uul0001 order 0 "):
            raise RuntimeError(f"Unexpected order {line}")
    return output


def main():
    with tempfile.TemporaryDirectory(dir=BUILD) as folder:
        root = Path(folder)
        stage(root)
        for mode in (None, "--build", "--route", "--patrol", "--sync"):
            first = run(root, mode)
            if first != run(root, mode):
                raise RuntimeError("Stock input runs diverged")
            for line in first:
                if line.startswith(("shift-right ", "move-button ", "right-click ", "launch ",
                                    "selection ", "power ", "camera ", "route ", "patrol ", "sync ", "finished ")):
                    print(line)


if __name__ == "__main__":
    main()
