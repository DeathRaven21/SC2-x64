"""Create an isolated x64 preview folder and ZIP from an existing player build."""
import argparse
import hashlib
import io
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import zipfile

TOOLS = Path(__file__).resolve().parent
BUILD = TOOLS.parent / "build"
sys.path.insert(0, str(TOOLS.parent / "tests"))
from check_preview_package import verify


def read_x64(source):
    image = source.read_bytes()
    if len(image) >= 64 and image[:2] == b"MZ":
        offset = struct.unpack_from("<I", image, 60)[0]
        if image[offset:offset+6] == b"PE\0\0\x64\x86":
            return image
    raise ValueError(f"Expected a Windows x64 image at {source}")


def windows_text(text):
    return text.replace("\r\n", "\n").replace("\n", "\r\n").encode("ascii")


def package(destination, compiler, player, revision):
    # Refuse existing paths before compilation. No existing player, profile
    # or local replay is ever an output of the packager.
    if os.path.lexists(destination):
        raise FileExistsError(f"Choose a new destination. Already exists: {destination}")
    if revision and not re.fullmatch(r"[0-9a-f]{7,40}", revision):
        raise ValueError("Expected a Git revision in hexadecimal")
    source = TOOLS / "preview_launcher.cpp"
    version = int(re.search(r"^#define PREVIEW_VERSION (\d+)$", source.read_text(), re.M)[1])
    folder = f"engine/port/build/play-preview-{version}"
    name = f"Play SC2 x64 - Preview {version}.exe"
    batch = f"Play x64 Campaign and Skirmish - Preview {version}.bat"
    archive = f"SC2 x64 - Preview {version}.zip"
    template = (TOOLS / "preview_batch.txt").read_text(encoding="ascii")
    executable = read_x64(player)
    zlib = read_x64(player.with_name("zlib1.dll"))
    with tempfile.TemporaryDirectory(prefix="sc2-launch-") as temp:
        launcher = Path(temp) / "launcher.exe"
        subprocess.run([compiler / "x86_64-w64-mingw32-clang++.exe", "-std=c++17", "-O2",
                        "-static", "-municode", "-mwindows", "-Wl,--no-insert-timestamp",
                        source, "-o", launcher, "-luser32"], check=True)
        files = {name: read_x64(launcher),
                 batch: windows_text(template.replace("@VERSION@", str(version))),
                 f"{folder}/port64_stockplay_{version}.exe": executable,
                 f"{folder}/zlib1.dll": zlib}

    message = f"""Supreme Commander 2 x64 | Preview {version}
Offline skirmish build{f' from source {revision}' if revision else ''}

Extract all five files into your matching PC game folder, beside
toc.win.bdf and the gamedata folder. Leave your existing bin, maps,
gamedata and other game files intact. Do not overwrite an existing
preview or mix versions. You can also extract to a separate writable
folder with your own game in a subfolder named SC2 Game Copy.

Use the matching Windows game release and its DirectX runtime. The player
needs D3DX9_42.dll and XInput1_3.dll. The separate launchers leave the
original executable, retail saves and Steam settings alone.

This package contains no game data. Optional local PCM banks go under
sound\\fsb or in the folder named by SC2_PCM_BANKS. Without the full set,
this build runs silently.

Double-click {name}. Press Escape to skip the opening
clips. Choose Skirmish, Create Game, add an AI opponent and click Launch.
F1 opens key bindings. F10 opens the menu. Extras opens local replays.
Use the BAT file for direct launches and startup switches.

Fresh profiles start windowed. Changes to Primary Adapter, VSync and
anti-aliasing apply when the player reopens. To override a saved mode,
open a command prompt here and run
"{batch}" --frontend /windowed 1280 768

Keep the launchers beside engine. Settings, saves, recordings and the
native last-launch.log have a separate folder for each preview.
For an in-game installation, open %LOCALAPPDATA%\\SC2-x64\\Preview-{version}.
For the separate SC2 Game Copy layout, open {folder}.
Keep several save slots. Movement can change after a reload. Physical
fullscreen switching, original saves, campaign completion and multiplayer
remain unverified.

SHA-256
"""
    message += "".join(f"{hashlib.sha256(data).hexdigest()}  {path}\n" for path, data in files.items())
    buffer = io.BytesIO()
    with zipfile.ZipFile(buffer, "w") as bundle:
        members = {**files, f"README-SC2-x64-{version}.txt": windows_text(message)}
        for path, data in members.items():
            bundle.writestr(zipfile.ZipInfo(path), data, zipfile.ZIP_DEFLATED, compresslevel=7)

    # New ordinary files inherit the destination ACL. Renaming a private
    # temporary directory into place can leave the player inaccessible.
    destination.mkdir(parents=True)
    (destination / folder).mkdir(parents=True)
    for path, data in {**files, archive: buffer.getvalue()}.items():
        with (destination / path).open("xb") as output:
            output.write(data)
    verify(destination, version)
    print("Created", destination / archive)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path, help="new output folder")
    parser.add_argument("--compiler", type=Path, default=os.environ.get("SC2_TC"),
                        help="llvm-mingw bin directory")
    parser.add_argument("--player", type=Path, default=BUILD / "port64_stockplay.exe",
                        help="path to the built x64 player beside zlib1.dll")
    parser.add_argument("--revision", default="", help="optional source commit for the README")
    args = parser.parse_args()
    if args.compiler is None:
        parser.error("Set SC2_TC or supply --compiler")
    try:
        package(args.destination.absolute(), args.compiler.resolve(), args.player.resolve(), args.revision)
    except (OSError, ValueError, RuntimeError, subprocess.CalledProcessError) as exc:
        sys.exit(str(exc))
