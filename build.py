"""Build the Windows x64 skirmish preview from the local source checkout."""
import argparse
import concurrent.futures
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
PORT = ROOT / "port"
BUILD = PORT / "build"
LUA = ROOT / "third_party" / "lua51"
sys.path.insert(0, str(PORT / "tools"))
from preview_inputs import check_payload, verify_game
from preview_dependencies import audio_resource, build_audio_helper, build_zlib, helper_flags


def build(args, shaders):
    if not args.compiler or not args.zlib:
        raise ValueError("Pass --compiler and --zlib, or set SC2_TC and SC2_ZLIB")
    tc = Path(args.compiler).resolve()
    zlib = Path(args.zlib).resolve()
    cxx = tc / "x86_64-w64-mingw32-clang++.exe"
    ar = tc / "llvm-ar.exe"
    for p in (cxx, ar, zlib, LUA / "lua.h"):
        if not p.is_file():
            raise FileNotFoundError(p)
    env = dict(os.environ, SC2_TC=str(tc), SC2_ZLIB=str(zlib), SC2_LUA51=str(LUA))
    BUILD.mkdir(exist_ok=True)

    def run(cmd):
        subprocess.run(cmd, cwd=PORT, env=env, check=True)

    if args.tests:
        if zlib.suffix.lower() != ".dll":
            env["SC2_ZLIB"] = str(build_zlib(tc, BUILD, zlib, tests=True))
        run(["cmd.exe", "/d", "/c", "build_port.bat"])
        return
    compression = build_zlib(tc, BUILD, zlib)
    helper = build_audio_helper(tc, BUILD)
    resource = audio_resource(tc, helper)
    run(["cmd.exe", "/d", "/c", "build_lua.bat"])
    out = BUILD / "preview-objects"
    out.mkdir(exist_ok=True)
    flags = ["-std=c++17", "-O1", "-Wall", "-Wextra", "-static", "-DSC2_STATIC_ZLIB", "-Iinclude", "-I"+str(LUA),
             "-I"+str(ROOT / "third_party" / "pl_mpeg")]
    units = sorted((PORT / "src").glob("*/*.cpp"))
    if not units:
        raise RuntimeError("No engine sources found")

    def compile_one(unit):
        obj = out / (unit.parent.name+"_"+unit.stem+".o")
        run([cxx, *flags, "-fms-extensions", "-c", unit.relative_to(PORT), "-o", obj])
        return obj

    manifest = out / "objects.rsp"
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
        with manifest.open("w", encoding="utf-8") as stream:
            for i, obj in enumerate(pool.map(compile_one, units), 1):
                stream.write('"' + obj.relative_to(PORT).as_posix() + '"\n')
                if i % 50 == 0 or i == len(units):
                    print(f"Compiled {i} of {len(units)} engine sources", flush=True)
    archive = out / "libport.a"
    archive.unlink(missing_ok=True)
    run([ar, "rcs", archive, "@"+str(manifest)])
    target = BUILD / "port64_stockplay.exe"
    run([cxx, *flags, *helper_flags(helper), "-DSC2_PC_AUDIO_EMBEDDED",
         "-DSC2_BIN_PREVIEW", "-mwindows", "-Wl,--no-insert-timestamp", "-o", target,
         "tests/port_stockplay.cpp", "tools/preview_launcher.cpp", resource, archive,
         BUILD / "liblua51.a", archive, compression, "-lxinput1_3", "-lgdi32",
         "-luser32", "-ld3d9", "-ld3dx9_42", "-lole32", "-lbcrypt"])
    check_payload({target.name: target.read_bytes(), helper.name: helper.read_bytes()}, shaders)
    if target.read_bytes().count(helper.read_bytes()) != 1:
        raise ValueError("Expected the bundled PC audio companion in the player")
    print("Built", target, "with embedded stock audio companion")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", default=os.environ.get("SC2_TC"), help="llvm-mingw bin directory")
    parser.add_argument("--zlib", default=os.environ.get("SC2_ZLIB"), help="path to the upstream zlib-1.4.tar.gz (or x64 zlib1.dll for --tests)")
    parser.add_argument("-j", "--jobs", type=int, default=2, help="parallel preview compiler jobs")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--prepare", action="store_true", help="only verify the local game revision")
    mode.add_argument("--tests", action="store_true", help="also build all comparison and integration runners")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    try:
        shaders = verify_game()
        print("Verified the local game revision. No game data was generated.", flush=True)
        if not args.prepare:
            build(args, shaders)
    except (OSError, ValueError, RuntimeError, subprocess.CalledProcessError) as exc:
        sys.exit(str(exc))
