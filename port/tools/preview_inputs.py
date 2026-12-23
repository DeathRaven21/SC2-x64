"""Verify local PC input and keep its built-in shader text out of releases."""
import hashlib
from pathlib import Path

EXE = Path(__file__).resolve().parents[3] / "SC2 Game Copy" / "bin" / "SupremeCommander2.exe"
# Offsets into the verified Windows game executable. No executable code is run here.
IMAGE = "e80136ba3851ab6f37a8fb0b7fbcafd9d9276b2f1290911b554973d6a7477581"
SOURCES = (
    ("layoutsHlsl", 0x111c938, 7789, "b5d9d028b9bb6f2fc01b547823e530c9cce2050d54acd723e3d1868ad1cfb637"),
    ("blitHlsl", 0x111e7a8, 1041, "71d985fc76693293b1dfc31f55943ffe4417834b9250b013d31448decc122d17"),
)


def verify_game():
    """Read the installed image as data. Never run it or generate an include."""
    image = EXE.read_bytes()
    if hashlib.sha256(image).hexdigest() != IMAGE:
        raise ValueError("Expected the supported SupremeCommander2.exe in SC2 Game Copy/bin")
    shaders = []
    for name, offset, size, digest in SOURCES:
        source = image[offset:offset+size]
        if hashlib.sha256(source).hexdigest() != digest or source[-1:] != b"\0":
            raise ValueError("Unexpected shader data for " + name)
        shaders.append(source[:-1])
    return tuple(shaders)


def check_payload(files, shaders):
    """Reject old players that still embed the two local graphics effects."""
    for path, data in files.items():
        if any(shader in data for shader in shaders):
            raise ValueError(f"{path} includes game shader data. Rebuild from current source.")
