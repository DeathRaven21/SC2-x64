"""Compare collision and pose transfer in fresh sessions with the supplied SCM files."""
import subprocess
from collections import Counter

from check_sca import BUILD, GAME, record, resources
from check_scm import checked_mesh


def compare(payload, names):
    def run(arch):
        exe = BUILD / f"{arch}_appearance.exe"
        return subprocess.check_output([exe, str(len(names)), GAME / "bin" / "SupremeCommander2.exe",
                                        "--input"], cwd=BUILD, input=payload, timeout=120)

    original = run("orig32")
    native = run("port64")
    left = original.splitlines()[-len(names):]
    right = native.splitlines()[-len(names):]
    if len(left) != len(names) or len(right) != len(names):
        raise AssertionError("Incomplete model comparison")
    for (archive, name, bones), a, b in zip(names, left, right):
        if a != b:
            raise AssertionError((name, a, b))
        if not a.rstrip().endswith(b"/trued]"):
            raise AssertionError(f"Pose transfer failed for {archive} member {name}")
        if int(a.split(b" [setup:", 1)[0].split()[-2], 16) != bones:
            raise AssertionError(f"Wrong pose size for {name}")
    if original != native:
        raise AssertionError("Mismatched Lua registration metadata")
    return len(original)


def main():
    payload = bytearray()
    names = []
    totals = Counter()
    for archive, name, data in resources(".scm"):
        _, bones, _, _ = checked_mesh(data)
        payload += record(name, data, False)
        names.append((archive, name, bones))
        totals["bones"] += bones
        totals["meshes"] += 1
        if len(names) >= 96 or len(payload) >= 16 << 20:
            totals["bytes"] += compare(payload, names)
            payload.clear()
            names.clear()
    if names:
        totals["bytes"] += compare(payload, names)
    if not totals["meshes"]:
        raise ValueError("No SCM resources")
    print("Matched {meshes:,} models, {bones:,} bones and {bytes:,} transcript bytes".format(**totals))


if __name__ == "__main__":
    main()
