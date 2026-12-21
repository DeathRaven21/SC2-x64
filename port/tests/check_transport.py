"""Check UEF transport pickup, flight and two unloading orders on stock Seton's Clutch."""

from pathlib import Path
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
