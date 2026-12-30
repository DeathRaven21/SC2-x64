"""Check a local offline Windows preview and the matching download."""
import argparse
import hashlib
import os
import re
from pathlib import Path
import subprocess
import zipfile


def check_access(paths):
    """Reject owner-only staging permissions even when this builder can read the files."""
    if os.name != "nt":
        raise RuntimeError("Check the final files on the destination Windows volume")
    # GetAccessControl reads the descriptor even when the ACL is protected.
    # The owner, SYSTEM and elevated administrators can all read private
    # temporary files. That says nothing about a normal player opening them.
    script = r"""
$ErrorActionPreference = 'Stop'
foreach ($path in $env:SC2_CHECK_FILES.Split('|')) {
    $item = Get-Item -Force -LiteralPath $path
    $security = $item.GetAccessControl()
    $owner = $security.GetOwner([System.Security.Principal.SecurityIdentifier]).Value
    $excluded = @($owner,'S-1-3-4','S-1-5-18','S-1-5-32-544')
    $rules = $security.GetAccessRules($true,$true,[System.Security.Principal.SecurityIdentifier])
    $access = [System.Security.AccessControl.FileSystemRights]::ReadAndExecute
    if (!$item.PSIsContainer -and $item.Extension -notin '.exe','.dll') {
        $access = [System.Security.AccessControl.FileSystemRights]::Read
    }
    $usable = $rules | Where-Object {
        $_.IdentityReference.Value -notin $excluded -and $_.AccessControlType -eq 'Allow' -and
        !($_.PropagationFlags -band [System.Security.AccessControl.PropagationFlags]::InheritOnly) -and
        ($_.FileSystemRights -band $access) -eq $access
    }
    if (!$usable) { throw "No ordinary player access to $path. Check inherited permissions." }
}
"""
    env = dict(os.environ, SC2_CHECK_FILES="|".join(map(str, paths)))
    subprocess.run(["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", script],
                   env=env, check=True, creationflags=subprocess.CREATE_NO_WINDOW)


def release(value):
    """Keep numbered previews installable alongside the named alpha builds."""
    if re.fullmatch(r"[0-9]+", str(value)):
        return int(value)
    match = re.fullmatch(r"alpha-([1-9][0-9]*(?:\.[1-9][0-9]*)?)", str(value), re.I)
    if not match:
        raise ValueError("Use a preview number or a release such as Alpha-3 or Alpha-3.1")
    return "Alpha-" + match[1]


def release_folder(version):
    return f"Preview-{version}" if isinstance(version, int) else release(version)


def release_label(version):
    return release_folder(version).replace("-", " ")


def combined(version):
    return not isinstance(version, int) or version >= 26


def filenames(version):
    version = release(version)
    support = [] if combined(version) else ["zlib1.dll"]
    return [f"SC2-x64-{version}.exe", *support, "THIRD-PARTY-NOTICES.txt"]


def embedded_audio(image):
    """Read our single RCDATA/311 resource as data, without starting either EXE."""
    def integer(data, pos, size=4):
        if pos < 0 or pos + size > len(data):
            raise ValueError("Incomplete audio resource table")
        return int.from_bytes(data[pos:pos+size], "little")

    pe = integer(image, 60)
    start = pe + 24 + integer(image, pe+20, 2)
    for i in range(integer(image, pe+6, 2)):
        entry = start + i * 40
        if image[entry:entry+8] == b".rsrc\0\0\0":
            rva = integer(image, entry+12)
            size = integer(image, entry+16)
            raw = integer(image, entry+20)
            section = image[raw:raw+size]
            if len(section) != size:
                raise ValueError("Truncated audio resource section")
            break
    else:
        raise ValueError("Missing bundled audio resource")

    # The LLVM-MinGW resource section starts with the directory. Type and
    # ID lead to subdirectories, then one language leads to the data entry.
    node = 0
    for wanted in (10, 311, None):
        count = integer(section, node+12, 2) + integer(section, node+14, 2)
        children = []
        for n in range(count):
            cur = node + 16 + 8 * n
            if wanted is None or integer(section, cur) == wanted:
                children.append(integer(section, cur+4))
        if len(children) != 1 or bool(children[0] >> 31) != (wanted is not None):
            raise ValueError("Expected one bundled audio resource")
        node = children[0] & 0x7fffffff
    offset = integer(section, node) - rva
    length = integer(section, node+4)
    if offset < 0 or not length or offset+length > len(section):
        raise ValueError("Invalid bundled audio size")
    return section[offset:offset+length]


def check_images(files, version):
    version = release(version)
    exe = filenames(version)[0]
    helper_name = "SC2-StockAudio32.exe"
    support = helper_name if combined(version) else "zlib1.dll"
    for name in (exe, support):
        helper = name == helper_name
        image = embedded_audio(files[exe]) if helper else files[name]
        if len(image) < 64 or image[:2] != b"MZ":
            raise ValueError("Invalid Windows binary " + name)
        pe = int.from_bytes(image[60:64], "little")
        machine, magic = ((b"\x4c\x01", b"\x0b\x01") if helper else (b"\x64\x86", b"\x0b\x02"))
        if (pe + 94 > len(image) or image[pe:pe+6] != b"PE\0\0" + machine
                or image[pe+24:pe+26] != magic):
            raise ValueError("Incorrect Windows architecture at " + name)
        if bool(image[pe+23] & 0x20) != (name == "zlib1.dll"):
            raise ValueError("Incorrect DLL flag " + name)
        if name == exe and (image[pe+92:pe+94] != b"\x02\x00"
                            or f"SC2-x64-{version} combined Windows player".encode() not in image):
            raise ValueError("Build the matching combined GUI player with build.py first")
        if combined(version) and b"zlib1.dll\0" in image.lower():
            raise ValueError("Unexpected zlib1.dll dependency in " + name)
        if helper:
            if b"--local-audio\0" not in image:
                raise ValueError("Missing stock audio companion entry point")
            if hashlib.sha256(image).hexdigest().encode("ascii") not in files[exe]:
                raise ValueError("Mismatched player and stock audio helper")


def verify(root, version):
    version = release(version)
    if isinstance(version, int) and version < 24:
        raise ValueError("The bin layout starts with Preview 24")
    archive = root / f"SC2 x64 - {release_label(version)}.zip"
    files = filenames(version)
    check_access([archive, *(root / name for name in files)])
    with zipfile.ZipFile(archive) as z:
        if sorted(z.namelist()) != sorted(files) or z.testzip() is not None:
            raise ValueError("Expected the listed intact files with no subdirectories")
        lines = z.comment.decode("ascii").splitlines()
        payload = {name: z.read(name) for name in files}
        check_images(payload, version)
        for name, data in payload.items():
            line = hashlib.sha256(data).hexdigest() + "  " + name
            if data != (root / name).read_bytes() or lines.count(line) != 1:
                raise ValueError("Unexpected payload or checksum for " + name)
        if not payload["THIRD-PARTY-NOTICES.txt"].strip():
            raise ValueError("Missing third-party notices")
    print(f"{release_label(version)} passed layout, x64 GUI, checksum and player access checks")


def installed_check(executable, expect_audio, expect_stock=False):
    """Exercise installed auto-discovery with a temporary profile and no audio device."""
    import tempfile
    if executable.parent.name.lower() != "bin":
        raise ValueError("Choose the game's bin folder")
    with tempfile.TemporaryDirectory(prefix="preview-check-") as scratch:
        work = Path(scratch).resolve()
        profile = work / "profile"
        profile.mkdir()
        env = os.environ.copy()
        env.pop("SC2_PCM_BANKS", None)
        env.pop("SC2_USE_STOCK_AUDIO", None)
        for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
            env[key] = str(profile)
        image = work / "display.png"
        result = subprocess.run([executable, "--test-display", image], cwd=work, env=env,
                                creationflags=subprocess.CREATE_NO_WINDOW, timeout=300)
        version = release(executable.stem.removeprefix("SC2-x64-"))
        log = profile / "SC2-x64" / release_folder(version) / "last-launch.log"
        if not log.is_file():
            raise RuntimeError(f"No launch log, player exit {result.returncode}")
        text = log.read_text(encoding="utf-8", errors="replace")
        if (result.returncode or "Title movie resumed after reset" not in text
                or "PC file index " not in text or "Player audio opened XAudio" in text):
            raise RuntimeError("Installed player did not reach the title\n" + text[-600:])
        if expect_audio or expect_stock:
            source = "stock PC projects" if expect_stock else "sounds/fsb"
            if (f"Player audio source {source}\n" not in text
                    or "Player audio opened offline events " not in text
                    or not re.search(r"Player audio title frames \d+ signal [1-9]\d* .* missing 0 errors 0", text)):
                raise RuntimeError(f"Expected mixer output from {source}\n" + text[-600:])
        if expect_stock and combined(version):
            companion = embedded_audio(executable.read_bytes())
            folder = "Audio-" + hashlib.sha256(companion).hexdigest()[:16]
            cached = log.parent / folder / "SC2-StockAudio32.exe"
            if not cached.is_file() or companion != cached.read_bytes():
                raise RuntimeError("Installed audio did not use the matching embedded companion")
        if expect_audio and combined(version) and list(log.parent.glob("Audio-*/SC2-StockAudio32.exe")):
            raise RuntimeError("Native playback unexpectedly installed the stock companion")
        print("Installed bin launch passed, isolated profile, no output device")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="directory containing the player files and ZIP")
    parser.add_argument("version", type=release, help="Alpha-3.1, Alpha-3 or a preview number")
    parser.add_argument("--installed", type=Path, help="also check an installed copy in this bin folder")
    audio = parser.add_mutually_exclusive_group()
    audio.add_argument("--expect-audio", action="store_true", help="require working sounds/fsb banks")
    audio.add_argument("--expect-stock", action="store_true", help="require the original PC sound projects")
    args = parser.parse_args()
    if (args.expect_audio or args.expect_stock) and not args.installed:
        parser.error("Audio checks require --installed")
    verify(args.root.resolve(), args.version)
    if args.installed:
        folder = args.installed.resolve()
        for name in filenames(args.version):
            if (folder / name).read_bytes() != (args.root / name).read_bytes():
                raise ValueError("Mismatched installed file " + name)
        installed_check(folder / f"SC2-x64-{args.version}.exe", args.expect_audio, args.expect_stock)
