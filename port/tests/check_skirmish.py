"""Exercise the x64 local client and simulation with shipped scripts and models.

Run python -B tests/check_skirmish.py after building rulesdata. All inputs are
staged in an isolated test directory. The stock scripts are not patched.
The paired x86 fixtures cover individual calls. The full match is x64 only.
"""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import re
import subprocess
import tempfile
import zipfile

from check_mapobjects import expected as check_markers
from check_rulesdata import BUILD, GAME
from check_siminit import stage_terrain, terrain
from stock_scripts import stock


MODELS = {
    "units.scd": "0012ad7b487c0a4107b24586ed9a8793f45c47ad533fd752c114381ef495e519",
    "meshes.scd": "d4c17781eadbefb11a9429be77133586d4f1c72155fa5e4982c9b4bef2fc18e1",
    "projectiles.scd": "3b5a803016acdd09f4d3b96fa4f90095f8da203b82896974c9c19647e342db38",
    "props.scd": "9251445c92cda77e5b5fef4b3a57fe4220cca9c82dbe9c35146ae4795ccc6a69",
    "effects.scd": "fea57556fd6eb47c35d237e104bfb0b7225e96bb700f31b62a49f7a78428ceeb",
}


def stage_models(dest):
    seen = set()
    with zipfile.ZipFile(dest, "w") as models:
        for name, expected in MODELS.items():
            with (GAME / "gamedata" / name).open("rb") as handle:
                digest = hashlib.sha256()
                for data in iter(lambda: handle.read(1 << 20), b""):
                    digest.update(data)
                if digest.hexdigest() != expected:
                    raise ValueError(f"Expected the supplied stock {name}")
                handle.seek(0)
                with zipfile.ZipFile(handle) as archive:
                    for item in archive.infolist():
                        path = item.filename.lower()
                        if path.endswith((".scm", ".sca")) and path not in seen:
                            seen.add(path)
                            models.writestr(path, archive.read(item))
    return len(seen)


def stage(root):
    data = root / "data"
    level = "sc2_mp_001"
    for name in ("bp.scd", "lua.old", "loc_US.scd"):
        (root / name).write_bytes(stock(name))
    _, parts = stage_terrain(data, level)
    list(terrain(**parts))
    path = f"maps/{level}/{level}.mapobjs.win.bdf"
    with zipfile.ZipFile(GAME / "gamedata" / "maps.scd") as archive:
        entry = next(i for i in archive.infolist() if i.filename.lower() == path)
        if entry.file_size > 64 << 20:
            raise ValueError("Oversized map object data")
        markers = archive.read(entry)
        check_markers(markers)
        (data / path).write_bytes(markers)
    count = stage_models(root / "models.scd")
    print(f"{level} with {count} mesh and animation files")


def exercise(root, mode, repeats, strict, verbose):
    reference = None
    for i in range(repeats):
        run = subprocess.run([BUILD / "port64_rulesdata.exe", "--skirmish-" + mode],
                             cwd=root, capture_output=True, timeout=120)
        output = run.stdout.decode("utf-8", errors="replace").splitlines()
        errors = run.stderr.decode("utf-8", errors="replace").splitlines()
        callbacks = [line for line in errors if line.startswith("callback ")]
        if not i:
            for line in output:
                if line.startswith(("launch ", "build ", "moved ", "AI jobs ", "AI army restored ", "army 1500 ",
                                    "frames ", "outcome ", "shake ", "collect ", "wreck ", "research ",
                                    "experimental ", "formation ", "shield ", "station damage ", "field ", "finished ")):
                    print(line)
            missing = Counter()
            for line in callbacks:
                name = re.search(r"attempt to call (?:global|method|field) '([^']+)'", line)
                missing[name[1] if name else line] += 1
            for name, count in missing.most_common():
                print(f"  {count} callback error(s) involving {name}")
            if verbose:
                for line in errors:
                    print(line)
            reference = run.stdout, callbacks
        elif reference != (run.stdout, callbacks):
            raise RuntimeError(f"Run {i + 1} diverged in {mode} mode")
        if run.returncode:
            if not verbose:
                for line in errors:
                    if not line.startswith("callback ") or line.startswith("callback lua_resume "):
                        print(line)
            raise RuntimeError(f"{mode} exited with {run.returncode:#x}")
        if not output or not output[-1].startswith("finished "):
            raise RuntimeError("Missing simulation result")
        if mode == "reclaim" and [s.split()[1] for s in output if s.startswith("collect ")] != ["radar", "wreck"]:
            raise RuntimeError("Missing stock reclaim cases")
        if mode == "formation":
            for event in ("crossing", "arrival", "end"):
                ids = [int(s.split()[2]) for s in output if s.startswith(f"formation {event} ")]
                if sorted(ids) != list(range(6)):
                    raise RuntimeError(f"Missing or repeated formation {event}")
        required = {
            "formation": ("formation group 6 ",),
            "defense": ("shield hit ", "shield down ", "station damage ", "shield up "),
            "experimental": ("research ULB_RANGE ", "research ULU_ARTILLERY ", "research ULU_FATBOY ",
                             "experimental release ", "experimental fired ", "experimental impact "),
        }.get(mode, ())
        if [prefix for s in output for prefix in required if s.startswith(prefix)] != list(required):
            raise RuntimeError(f"Missing or out-of-order {mode} observations")
        if strict and callbacks:
            raise RuntimeError(f"{mode} had {len(callbacks)} protected script errors")
    print(f"{mode} completed {repeats} run(s)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mode", choices=("human", "ai", "both", "archive", "reclaim",
                                           "formation", "defense", "experimental"), default="both",
                        help="both runs human and AI play. Other modes run focused stock scenarios")
    parser.add_argument("--repeat", type=int, default=2)
    policy = parser.add_mutually_exclusive_group()
    policy.add_argument("--strict", action="store_true", default=True,
                        help="fail on every protected callback error (default)")
    policy.add_argument("--allow-callback-errors", action="store_false", dest="strict",
                        help="report protected errors while exploring unported script calls")
    parser.add_argument("--verbose", action="store_true", help="print all Lua diagnostics")
    args = parser.parse_args()
    if args.repeat < 1:
        parser.error("--repeat must be positive")
    with tempfile.TemporaryDirectory(dir=BUILD) as folder:
        root = Path(folder)
        stage(root)
        for mode in (("human", "ai") if args.mode == "both" else (args.mode,)):
            exercise(root, mode, args.repeat, args.strict, args.verbose)


if __name__ == "__main__":
    main()
