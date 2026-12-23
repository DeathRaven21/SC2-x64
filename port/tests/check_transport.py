"""Check single and group transport trips over land and water on Seton's Clutch."""

from pathlib import Path
import re
import subprocess
import tempfile

from check_skirmish import BUILD, stage


def run(root, executable):
    result = subprocess.run([executable, "--skirmish-transport"], cwd=root,
                            capture_output=True, timeout=120)
    output = result.stdout.decode("utf-8", errors="replace").splitlines()
    if result.returncode or result.stderr:
        raise RuntimeError(f"Transport run exited with {result.returncode:#x}\n"
                           + result.stderr.decode("utf-8", errors="replace"))
    trips = [s for s in output if s.startswith("transport ")]
    if len(trips) != 2 or not trips[0].startswith("transport selected ") or not trips[1].startswith("transport all "):
        raise RuntimeError("Missing transport pickup or delivery")
    crossing = [s for s in output if s.startswith("crossing ")]
    if len(crossing) != 6:
        raise RuntimeError("Expected two passengers on the water crossing")
    pickup = re.fullmatch(r"crossing pickup (\d+) slots 13 cargo 2", crossing[0])
    landing = re.fullmatch(r"crossing landing (\d+) water (\d+) at \S+ \S+ slots 15 queue -1", crossing[1])
    if not pickup or not landing or not (int(pickup[1]) < int(landing[1]) and int(landing[2]) > 0):
        raise RuntimeError("Incomplete water crossing")
    tick = int(landing[1])
    for i in range(2):
        before = re.fullmatch(rf"crossing rider {i} at (\S+) (\S+) command -1", crossing[2+i*2])
        after = re.fullmatch(rf"crossing moved {i} tick (\d+) at (\S+) (\S+) goal (\S+) (\S+) queue -1",
                             crossing[3+i*2])
        if not before or not after or int(after[1]) <= tick:
            raise RuntimeError("Missing post-drop order")
        tick = int(after[1])
        x, z, gx, gz = map(float, after.groups()[1:])
        if not ((x-gx)**2 + (z-gz)**2 < 1 and abs(z-float(before[2])) > 8):
            raise RuntimeError("Engineer did not reach its destination")
    if not output[-1].startswith("finished ") or not output[-1].endswith("callback_errors 0 fatal 0"):
        raise RuntimeError("Transport session did not shut down cleanly")
    return output


def main():
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="transport-") as tmp:
        root = Path(tmp)
        stage(root)
        executable = BUILD / "port64_rulesdata.exe"
        first = run(root, executable)
        if run(root, executable) != first:
            raise RuntimeError("Transport transcript changed between runs")
        print("\n".join(first))


if __name__ == "__main__":
    main()
