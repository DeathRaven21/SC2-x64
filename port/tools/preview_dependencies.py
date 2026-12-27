"""Build the preview's dependencies from source without copying installed game files."""
from pathlib import Path
import hashlib
import subprocess
import tarfile
import tempfile

PORT = Path(__file__).resolve().parents[1]
ZLIB_SHA256 = "02dd159783677a749c04adbdd02b55b8a2bcc7e054f51b76b549199a916ad584"
HELPER = "SC2-StockAudio32.exe"


def build_zlib(tc, folder, archive, *, tests=False, arch="x86_64"):
    """Link inflate into the player. Legacy comparison runners still use a DLL."""
    if arch not in ("x86_64", "i686"):
        raise ValueError("Choose a Windows x86 or x64 toolchain")
    cc = tc / f"{arch}-w64-mingw32-clang.exe"
    folder.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=folder, prefix="zlib-") as tmp:
        with archive.open("rb") as stream:
            if hashlib.file_digest(stream, "sha256").hexdigest() != ZLIB_SHA256:
                raise ValueError("Expected upstream zlib-1.4.tar.gz for the preview build")
            stream.seek(0)
            with tarfile.open(fileobj=stream, mode="r:gz") as source:
                members = [m for m in source if m.isfile() and m.name.startswith("zlib-1.4/")
                           and (m.name.count("/") == 1 or m.name == "zlib-1.4/win32/zlib.def")]
                source.extractall(tmp, members=members, filter="data")
        src = Path(tmp) / "zlib-1.4"
        if tests:
            # build_zlib.bat copies the input DLL to build/zlib1.dll.
            dll = folder / "test-dependencies" / "zlib1.dll"
            dll.parent.mkdir(exist_ok=True)
            subprocess.run([cc, "-O2", "-shared", "-Wl,--no-insert-timestamp", "-o", dll,
                            *sorted(src.glob("*.c")), "win32/zlib.def"], check=True, cwd=src)
            return dll
        names = ("adler32", "crc32", "inffast", "inflate", "inftrees", "zutil")
        subprocess.run([cc, "-O2", "-c", *(n + ".c" for n in names)], cwd=src, check=True)
        subprocess.run([tc / "llvm-ar.exe", "rcs", "libz.a", *(n + ".o" for n in names)],
                       cwd=src, check=True)
        library = folder / "libz.a"
        (src / "libz.a").replace(library)
        return library


def build_audio_helper(tc, folder):
    """Build the small companion for the installed 32-bit event runtime."""
    target = folder / HELPER
    subprocess.run([tc / "i686-w64-mingw32-clang++.exe", "-std=c++17", "-O1", "-Wall",
                    "-Wextra", "-static", "-Iinclude", "-I../third_party/lua51",
                    "-I../third_party/pl_mpeg", "-Wl,--no-insert-timestamp",
                    "-Wl,--image-base,0x100000", "-Wl,--disable-dynamicbase",
                    "-o", target, "tests/orig32/loader.cpp", "tests/orig32/stock_audio_host.cpp",
                    "-lwinmm", "-lole32", "-lgdi32", "-luser32", "-lbcrypt"], cwd=PORT, check=True)
    return target


def helper_flags(path):
    """The player launches only the exact helper from the same build."""
    image = path.read_bytes()
    digest = hashlib.sha256(image).hexdigest()
    return ["-DSC2_PC_AUDIO", f'-DSC2_PC_AUDIO_SHA256="{digest}"', f"-DSC2_PC_AUDIO_BYTES={len(image)}"]


def audio_resource(tc, helper, arch="x86_64"):
    """Embed the unchanged companion as Windows RCDATA in the combined player."""
    if helper.name != HELPER or arch not in ("x86_64", "i686"):
        raise ValueError("Expected the local PC audio companion and a Windows player architecture")
    rc = helper.with_suffix(".rc")
    obj = helper.with_suffix("." + arch + ".o")
    rc.write_text(f'311 RCDATA "{HELPER}"\n', encoding="ascii")
    subprocess.run([tc / f"{arch}-w64-mingw32-windres.exe", "-i", rc.name,
                    "-O", "coff", "-o", obj.name], cwd=helper.parent, check=True)
    return obj
