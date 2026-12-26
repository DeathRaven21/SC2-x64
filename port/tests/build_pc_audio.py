"""Build the optional device-free PC audio checks and local development player.

Run after building the x64 player or comparison suite. This only compiles
source. It never starts a game, reads a sound bank or edits an installation.
"""
from pathlib import Path
import argparse
import os
import subprocess
import sys

PORT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(PORT / "tools"))
from preview_dependencies import build_audio_helper


def build(compiler, build_dir, archive=None):
    tc = Path(compiler).resolve()
    folder = Path(build_dir).resolve()
    cxx = tc / "x86_64-w64-mingw32-clang++.exe"
    pc = tc / "i686-w64-mingw32-clang++.exe"
    if archive is None:
        archive = folder / "preview-objects/libport.a"
        if not archive.is_file():
            archive = folder / "libport.a"
    archive = Path(archive).resolve()
    lua = folder / "liblua51.a"
    static = archive.parent.name == "preview-objects" and (folder / "libz.a").is_file()
    zlib = folder / ("libz.a" if static else "libz.dll.a")
    for file in (cxx, pc, archive, lua, zlib):
        if not file.is_file():
            raise FileNotFoundError(file)
    out = folder / "pc-audio-tests"
    out.mkdir(exist_ok=True)
    flags = ["-std=c++17", "-O1", "-Wall", "-Wextra", "-static", "-Iinclude",
             "-I../third_party/lua51", "-I../third_party/pl_mpeg", "-Wl,--no-insert-timestamp"]

    if static:
        flags.append("-DSC2_STATIC_ZLIB")

    def compile_one(target, *sources):
        print("Building", target, flush=True)
        cmd = [cxx, *flags, "-o", out / target, *sources, archive, lua, archive, zlib,
               "-lxinput1_3", "-lgdi32", "-luser32", "-ld3d9", "-ld3dx9_42"]
        subprocess.run(cmd, cwd=PORT, check=True)

    build_audio_helper(tc, out)
    compile_one("port64_projectframes.exe", "tests/port_projectframes.cpp")
    compile_one("port64_stockeventplay.exe", "tests/port_stockeventplay.cpp")
    compile_one("SC2-x64-Audio-Test.exe", "-DSC2_BIN_PREVIEW", "-DSC2_PC_AUDIO", "-mwindows",
                "tests/port_stockplay.cpp", "tools/preview_launcher.cpp")
    print("Built development programs in", out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", default=os.environ.get("SC2_TC"), help="llvm-mingw bin directory")
    parser.add_argument("--build-dir", type=Path, default=PORT / "build")
    parser.add_argument("--archive", type=Path, help="explicit libport.a from a matching build")
    args = parser.parse_args()
    if not args.compiler:
        parser.error("Pass --compiler or set SC2_TC")
    try:
        build(args.compiler, args.build_dir, args.archive)
    except (OSError, subprocess.CalledProcessError) as error:
        sys.exit(str(error))
