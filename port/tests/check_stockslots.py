"""Exercise the PC save manager over a hidden real skirmish frame.

All saves, file collisions and image captures belong to a new private directory.
No file in an existing player profile is listed or modified.
"""
import ctypes
import re
import tempfile
from pathlib import Path

from check_stockframe import BUILD, launch


def check(root):
    marker = root / "Save1.sav"
    with marker.open("xb") as stream:
        stream.write(b"unrelated")
    staging = root / "InProgress.sav.writing"
    staging.mkdir()
    image = root / "preview.png"
    report = launch(root, "stockslots", [image])
    for pattern in (
        r"Local slots 41 sizes 1280x720 1366x768 changed [1-9]\d{5,}",
        r"Imported rows preserve paths, refuse fallback and exclude DLC from base game",
        r"Programs \d+ additional permutations 0",
        r"finished \d+ callback_errors 0 fatal 0",
    ):
        if not re.search(pattern, report):
            raise SystemExit("Missing save panel result " + pattern)
    if marker.read_bytes() != b"unrelated" or not staging.is_dir() or any(staging.iterdir()):
        raise SystemExit("The manager modified a reserved name")
    saved = root / "Play_1.sav"
    links = [root / f"Local_Match_{i}.sav" for i in range(100, 140)]
    imports = {root / name for name in ("Play_1.SC2SkirmishSaveGame", "A First Match.SC2SkirmishSaveGame",
                                       "ZZZ.SC2SkirmishSaveGameDLC", "ZZZ.SC2SaveGame")}
    if (not saved.is_file() or saved.stat().st_size < 0x2028 or
            (root / "Play_1.sav.writing").exists() or
            (root / "Moved.tmp").exists() or set(root.glob("*.SC2*")) != imports or
            set(root.glob("*.sav")) != {marker, saved, *links} or
            not all(link.samefile(saved) for link in [*links, *imports])):
        raise SystemExit("Unexpected set of local save files")
    save = image.read_bytes()
    load = image.with_name(image.name + ".load.png").read_bytes()
    if save == load or any(data[:8] != b"\x89PNG\r\n\x1a\n" for data in (save, load)):
        raise SystemExit("Missing or identical save and load renders")
    print("Save and load panels verified with 41 slots and two reserved names")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    with tempfile.TemporaryDirectory(prefix="stockslots-", dir=BUILD) as folder:
        check(Path(folder))
