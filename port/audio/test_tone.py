"""Generate two tiny sound projects and a constant 96-frame PCM tone for CTest."""
from pathlib import Path
import struct
import sys


def words(*values):
    return struct.pack("<" + "I" * len(values), *values)


def name(text):
    data = text.encode("ascii") + b"\0"
    return words(len(data)) + data


def bus(label, children):
    return name(label) + struct.pack("<ff8xI", 1., 0., children)


def project(label, fade=0):
    header = b"FEV1" + words(0x003D0000) + bytes(8) + name(label)
    bank = words(1) + bytes(16) + name("tone")
    categories = bus("master", 1) + bus("SoundFX", 1) + bus("ducking", 0)
    group = words(1) + name("Test") + words(0, 0, 1)
    event = words(16) + name("Pulse") + bytes(16)
    # The base project spatializes the pulse, the second one plays it in 2D.
    mode = 0x10 if label == "SC2" else 0
    event += struct.pack("<ff8xI8xIff", 1., 0., 30, mode, 1., 100.)
    event += bytes(17 * 4) + words(fade, fade) + bytes(4 * 4)
    region = words(1) + struct.pack("<HffIIi16xf16x", 0, 0., 1., 0, 1, 0, 1.)
    region += words(1) + name("SoundFX/ducking")
    profile = words(1) + struct.pack("<16xf44x", 1.)
    wave = words(1) + name("ToneDefinition") + words(0, 1, 0, 1)
    wave += name("tone.wav") + name("tone") + words(0, 2)
    return header + bank + categories + group + event + region + profile + wave + words(0, 8, 0x706D6F63)


def tone():
    pcm = struct.pack("<96h", *([8192] * 96))
    header = b"FSB4" + words(1, 80, len(pcm), 0x40000, 0x20) + bytes(24)
    sample = struct.pack("<H30s6IHhHH16x", 80, b"pulse", 96, len(pcm), 0, 95,
                         0x2130, 48000, 255, 128, 128, 1)
    return header + sample + pcm


if __name__ == "__main__":
    output = Path(sys.argv[1])
    output.mkdir(exist_ok=True, parents=True)
    (output / "fade").mkdir(exist_ok=True)
    # Never overwrite a real project, even if passed the wrong directory.
    for file, data in (("SC2.fev", project("SC2")), ("SC2_DLC1.fev", project("SC2_DLC1")),
                       ("tone.fsb", tone()), ("fade/tone.fsb", tone()),
                       ("fade/SC2.fev", project("SC2", 1))):
        dest = output / file
        if dest.exists():
            if dest.read_bytes() != data:
                raise FileExistsError(dest)
        else:
            with dest.open("xb") as stream:
                stream.write(data)
