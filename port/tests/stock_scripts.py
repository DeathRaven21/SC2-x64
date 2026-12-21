"""Stage known stock scripts for the offline engine tests, without game startup."""
import hashlib
import io
from pathlib import PurePosixPath
import zipfile

from check_dds_archives import GAME

# The script runners execute the supplied stock files. Refuse modified
# archives, loose replacements and unlisted paths from other sources.
ARCHIVES = {
    "loc_US.scd": "c80fb88da81b928723985db4f666976a30cd4500af1af67fa5d2210ad4119ed8",
    "bp.scd": "b3e813355f4696e5ebce43cbeab9141eee2787f548f17ea097ac34bce64be049",
    "lua.old": "90949b9be6d488941e95c8316931e13424588ecd2d39bf051f907497c91e3e9a",
    "uncompiled_lua.old": "ee9bbb523a94f49794d31c0b8fe2d49a1f0bb28cb0be9687a572d829e80e0375",
}

RULE_FILES = (
    "lua/ruleinit.lua", "lua/system/config.lua", "lua/system/repr.lua",
    "lua/system/utils.lua", "lua/common/footprints.lua", "lua/system/blueprints.lua",
)


def stock(name):
    digest = ARCHIVES[name]
    contents = (GAME / "gamedata" / name).read_bytes()
    if hashlib.sha256(contents).hexdigest() != digest:
        raise ValueError(f"Expected the stock {name} for this build")
    return contents


def stage_scripts(root, paths, source):
    """Write only selected Lua files under a private test mount."""
    filename = "uncompiled_lua.old" if source else "lua.old"
    prefix = "uncompiled/" if source else ""
    with zipfile.ZipFile(io.BytesIO(stock(filename))) as archive:
        entries = {entry.filename.lower(): entry for entry in archive.infolist()}
        for path in paths:
            name = PurePosixPath(path.lower())
            if (not name.parts or name.parts[0] != "lua" or name.suffix != ".lua"
                    or ".." in name.parts or "\\" in path or ":" in path):
                raise ValueError(f"Unexpected script path {path!r}")
            dest = root / name
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(archive.read(entries[prefix + name.as_posix()]))
