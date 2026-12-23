"""Check a local offline Windows preview and the matching three-file archive."""
import argparse
import hashlib
import os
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


def check_images(files, version):
    exe = f"SC2-x64-{version}.exe"
    for name in (exe, "zlib1.dll"):
        image = files[name]
        if len(image) < 64 or image[:2] != b"MZ":
            raise ValueError("Invalid Windows binary " + name)
        pe = int.from_bytes(image[60:64], "little")
        if (pe + 94 > len(image) or image[pe:pe+6] != b"PE\0\0\x64\x86"
                or image[pe+24:pe+26] != b"\x0b\x02"):
            raise ValueError("Expected a Windows x64 image at " + name)
        if bool(image[pe+23] & 0x20) != (name == "zlib1.dll"):
            raise ValueError("Incorrect DLL flag " + name)
        if name == exe and (image[pe+92:pe+94] != b"\x02\x00"
                            or f"SC2-x64-{version} combined Windows player".encode() not in image):
            raise ValueError("Build the matching combined GUI player with build.py first")


def verify(root, version):
    if version < 24:
        raise ValueError("The bin layout starts with Preview 24")
    archive = root / f"SC2 x64 - Preview {version}.zip"
    files = [f"SC2-x64-{version}.exe", "zlib1.dll", "THIRD-PARTY-NOTICES.txt"]
    check_access([archive, *(root / name for name in files)])
    with zipfile.ZipFile(archive) as z:
        if sorted(z.namelist()) != sorted(files) or z.testzip() is not None:
            raise ValueError("Expected three intact files with no subdirectories")
        lines = z.comment.decode("ascii").splitlines()
        payload = {name: z.read(name) for name in files}
        check_images(payload, version)
        for name, data in payload.items():
            line = hashlib.sha256(data).hexdigest() + "  " + name
            if data != (root / name).read_bytes() or lines.count(line) != 1:
                raise ValueError("Unexpected payload or checksum for " + name)
        if not payload["THIRD-PARTY-NOTICES.txt"].strip():
            raise ValueError("Missing third-party notices")
    print(f"Preview {version} passed layout, x64 GUI, checksum and player access checks")


def installed_check(executable, expect_audio):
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
        for key in ("USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOME", "TEMP", "TMP"):
            env[key] = str(profile)
        image = work / "display.png"
        result = subprocess.run([executable, "--test-display", image], cwd=work, env=env,
                                creationflags=subprocess.CREATE_NO_WINDOW, timeout=300)
        version = executable.stem.rsplit("-", 1)[1]
        log = profile / "SC2-x64" / ("Preview-" + version) / "last-launch.log"
        if not log.is_file():
            raise RuntimeError(f"No launch log, player exit {result.returncode}")
        text = log.read_text(encoding="utf-8", errors="replace")
        if (result.returncode or "Title movie resumed after reset" not in text
                or "PC file index " not in text or "Player audio opened XAudio" in text):
            raise RuntimeError("Installed player did not reach the title\n" + text[-600:])
        if expect_audio:
            import re
            if ("Player audio source sounds/fsb\n" not in text
                    or "Player audio opened offline events " not in text
                    or not re.search(r"Player audio title frames \d+ signal [1-9]\d* .* missing 0 errors 0", text)):
                raise RuntimeError("Expected mixer output from sounds/fsb\n" + text[-600:])
        print("Installed bin launch passed, isolated profile, no output device")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="directory containing the three files and ZIP")
    parser.add_argument("version", type=int)
    parser.add_argument("--installed", type=Path, help="also check an installed copy in this bin folder")
    parser.add_argument("--expect-audio", action="store_true", help="require working sounds/fsb banks")
    args = parser.parse_args()
    if args.expect_audio and not args.installed:
        parser.error("--expect-audio requires --installed")
    verify(args.root.resolve(), args.version)
    if args.installed:
        folder = args.installed.resolve()
        for name in (f"SC2-x64-{args.version}.exe", "zlib1.dll", "THIRD-PARTY-NOTICES.txt"):
            if (folder / name).read_bytes() != (args.root / name).read_bytes():
                raise ValueError("Mismatched installed file " + name)
        installed_check(folder / f"SC2-x64-{args.version}.exe", args.expect_audio)
