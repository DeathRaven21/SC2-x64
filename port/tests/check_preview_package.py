"""Check a local offline Windows preview and the matching content-free archive."""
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


def verify(root, version):
    if version < 17:
        raise ValueError("The native launcher was added to Preview 17")
    archive = root / f"SC2 x64 - Preview {version}.zip"
    folder = f"engine/port/build/play-preview-{version}"
    files = [f"Play SC2 x64 - Preview {version}.exe",
             f"Play x64 Campaign and Skirmish - Preview {version}.bat",
             f"{folder}/port64_stockplay_{version}.exe", f"{folder}/zlib1.dll"]
    if version >= 21:
        files.append(f"{folder}/THIRD-PARTY-NOTICES.txt")
    readme = f"README-SC2-x64-{version}.txt"
    check_access([archive, root / folder, *(root / name for name in files)])
    with zipfile.ZipFile(archive) as z:
        if sorted(z.namelist()) != sorted(files + [readme]):
            raise ValueError("Missing, duplicate or extra package entries")
        lines = z.read(readme).decode("utf-8").splitlines()
        for name in files:
            data = z.read(name)
            line = hashlib.sha256(data).hexdigest() + "  " + name
            if data != (root / name).read_bytes() or line not in lines:
                raise ValueError("Unexpected payload or checksum for " + name)
    print(f"Preview {version} passed archive, checksum and player access checks")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="directory containing the launchers and zip")
    parser.add_argument("version", type=int)
    args = parser.parse_args()
    verify(args.root.resolve(), args.version)
