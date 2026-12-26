"""Package the combined Windows player and two supporting files for bin/."""
import argparse
import hashlib
import io
import os
from pathlib import Path
import re
import sys
import zipfile

TOOLS = Path(__file__).resolve().parent
BUILD = TOOLS.parent / "build"
sys.path.insert(0, str(TOOLS.parent / "tests"))
from check_preview_package import check_images, filenames, verify
from preview_inputs import check_payload, verify_game


def package(destination, player, revision=""):
    if os.path.lexists(destination):
        raise FileExistsError(f"Choose a new destination. Already exists: {destination}")
    if revision and not re.fullmatch(r"[0-9a-f]{7,40}", revision):
        raise ValueError("Expected a hexadecimal Git revision")
    source = (TOOLS / "preview_launcher.cpp").read_text(encoding="utf-8")
    version = int(re.search(r"^#define PREVIEW_VERSION (\d+)$", source, re.M)[1])
    archive = f"SC2 x64 - Preview {version}.zip"
    notices = (TOOLS / "third_party_notices.txt").read_text(encoding="ascii")
    exe, support, license_file = filenames(version)
    files = {
        exe: player.read_bytes(),
        support: player.with_name(support).read_bytes(),
        license_file: notices.replace("\n", "\r\n").encode("ascii"),
    }
    check_images(files, version)
    check_payload(files, verify_game())
    # Inspectable checksums without another file in the player's bin folder.
    comment = [f"Supreme Commander 2 x64 Preview {version}", "Extract all three files into bin."]
    if revision:
        comment.append("Source " + revision)
    comment.extend(hashlib.sha256(data).hexdigest() + "  " + name for name, data in files.items())
    buffer = io.BytesIO()
    with zipfile.ZipFile(buffer, "w") as bundle:
        for name, data in files.items():
            bundle.writestr(zipfile.ZipInfo(name), data, zipfile.ZIP_DEFLATED, compresslevel=7)
        bundle.comment = "\n".join(comment).encode("ascii")
    destination.mkdir(parents=True)
    for name, data in {**files, archive: buffer.getvalue()}.items():
        with (destination / name).open("xb") as output:
            output.write(data)
    verify(destination, version)
    print("Created", destination / archive)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path, help="new output directory")
    parser.add_argument("--player", type=Path, default=BUILD / "port64_stockplay.exe",
                        help="combined Windows player beside SC2-StockAudio32.exe")
    parser.add_argument("--revision", default="", help="optional source commit for the ZIP comment")
    args = parser.parse_args()
    try:
        package(args.destination.absolute(), args.player.resolve(), args.revision)
    except (OSError, ValueError, RuntimeError) as exc:
        sys.exit(str(exc))
