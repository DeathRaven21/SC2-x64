"""Build the Windows x64 skirmish preview from the local source checkout."""
import argparse
import concurrent.futures
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
PORT = ROOT / "port"
BUILD = PORT / "build"
LUA = ROOT / "third_party" / "lua51"
GAME = ROOT.parent / "SC2 Game Copy"
EXE = GAME / "bin" / "SupremeCommander2.exe"
# Offsets into the verified Windows game executable. No executable code is run here.
IMAGE = "e80136ba3851ab6f37a8fb0b7fbcafd9d9276b2f1290911b554973d6a7477581"
SOURCES = (
    ("layoutsHlsl", 0x111c938, 7789, "b5d9d028b9bb6f2fc01b547823e530c9cce2050d54acd723e3d1868ad1cfb637"),
    ("blitHlsl", 0x111e7a8, 1041, "71d985fc76693293b1dfc31f55943ffe4417834b9250b013d31448decc122d17"),
)


def prepare():
    image = EXE.read_bytes()
    if hashlib.sha256(image).hexdigest() != IMAGE:
        raise ValueError("This build needs the documented SC2 executable revision")
    lines = ["// Local build input reconstructed from your own game copy."]
    for name, offset, size, digest in SOURCES:
        source = image[offset:offset+size]
        if hashlib.sha256(source).hexdigest() != digest or source[-1:] != b"\0":
            raise ValueError("Unexpected shader data for " + name)
        text = source[:-1].decode("ascii")
        lines.append(f"static constexpr char {name}[] =")
        lines.extend("    " + json.dumps(text[i:i+96]) for i in range(0, len(text), 96))
        lines[-1] += ";"
        lines.append(f"static_assert(sizeof {name}=={size});")
    output = PORT / "include" / "BuiltinShaders10.inc"
    output.write_text("\n".join(lines)+"\n", encoding="ascii")
    print("Verified game revision and prepared two local shader sources.", flush=True)


def build(args):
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
        run(["cmd.exe", "/d", "/c", "build_port.bat"])
        return
    for name in ("build_zlib.bat", "build_lua.bat"):
        run(["cmd.exe", "/d", "/c", name])
    out = BUILD / "preview-objects"
    out.mkdir(exist_ok=True)
    flags = ["-std=c++17", "-O1", "-Wall", "-Wextra", "-static", "-Iinclude", "-I"+str(LUA),
             "-I"+str(ROOT / "third_party" / "pl_mpeg")]
    units = sorted((PORT / "src").glob("*/*.cpp"))
    if not units:
        raise RuntimeError("No engine sources found")

    def compile_one(unit):
        obj = out / (unit.parent.name+"_"+unit.stem+".o")
        run([cxx, *flags, "-fms-extensions", "-c", unit, "-o", obj])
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
    run([cxx, *flags, "-o", target, "tests/port_stockplay.cpp", archive,
         BUILD / "liblua51.a", archive, BUILD / "libz.dll.a", "-lxinput1_3", "-lgdi32",
         "-luser32", "-ld3d9", "-ld3dx9_42"])
    print("Built", target)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", default=os.environ.get("SC2_TC"), help="llvm-mingw bin directory")
    parser.add_argument("--zlib", default=os.environ.get("SC2_ZLIB"), help="x64 zlib1.dll path")
    parser.add_argument("-j", "--jobs", type=int, default=2, help="parallel preview compiler jobs")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--prepare", action="store_true", help="only prepare local shader inputs")
    mode.add_argument("--tests", action="store_true", help="also build all comparison and integration runners")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    try:
        prepare()
        if not args.prepare:
            build(args)
    except (OSError, ValueError, RuntimeError, subprocess.CalledProcessError) as exc:
        sys.exit(str(exc))
