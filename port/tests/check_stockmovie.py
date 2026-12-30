"""Verify all menu, loading, credits and campaign portrait frames, rewind and plane stride in the native decoder."""
import ctypes
import subprocess

from check_stockframe import BUILD, DATA


def check():
    result = subprocess.run([BUILD / "port64_stockmovie.exe", DATA.parent / "movies"],
                            cwd=BUILD, timeout=240, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT)
    report = result.stdout.decode("utf-8", errors="replace")
    print(report, end="")
    if result.returncode:
        raise SystemExit(f"Stock movie failed with 0x{result.returncode & 0xffffffff:08x}")
    # Frame signatures are sampled after copying each plane into a padded
    # destination using the PC floating point transform and the current
    # sequence's quantizers. The title and Cybran use the same sequence.
    cybran = ("48a00f6684fff08e", "d2370944bcd41555", "3df5f9d276548457",
              "17220068f85fe8ea", "7556d94615cac374", "255294ca1b7b3684", "b7d26e12cbf65a71")
    videos = {
        "fmv_frontend": cybran,
        "UEF_load": ("480d9854e6d0dd80", "ed0a23dd823dfe31", "ac362cabfca09c18",
                     "398594b3181345c1", "887ecbf2944fe7e6", "0897493840007241", "c8159e6407c510b3"),
        "cybran_load": cybran,
        "illuminate_load": ("495009cad0c251a3", "6e6dafbae839b9ad", "c37c1e03b42c849c",
                            "49ba9e151c45c40b", "dc8f8469facc6297", "3894c19ac30ca2a5", "88e181014952d816"),
        "FMV_CREDITS": (
            "a839705c0fba8325", "66cc01f76a29882b", "5178b0be57f1403a", "edf2747ca472af7a",
            "43098774b7c90736", "d70526cc4610bc4a", "a915d3ec6a051010", "abff02ad70f421d6",
            "3c6cf7aefdf3bc0a", "ab027707c5972f1b", "13d8a21b07e1536f", "13c03995d6debbdf",
            "5c50bdc9649f4bd1", "1749d23fc44307e2", "d8bc412be379eecf", "a13ec539eb50a3ed",
            "b3496cab6feb4d3d", "7119d7d0b018d77c", "1d01ad542a327a13", "a6a23e84b4e27017",
            "1dab2313db925ff7", "57b911e9aa95ee78", "9136a594c160553b", "3c9409684c25636f",
            "a839705c0fba8325"),
    }
    portraits = {
        "PH_Brain": (192, 240, 238, "15beeee2c0a8880f", "2933cb280add4b25"),
        "U1_NIS_VICTORY_010_SD_0070": (192, 14, 13, "0d3b72944ca1ca4e", "74b8f60d504191e5"),
        "U6_NIS_OP_010_GR_0020": (200, 123, 122, "9df8919d1d43518a", "eed83626871c3046"),
    }
    sections = report.replace("\r", "").split("File ")[1:]
    if len(sections) != len(videos) + len(portraits):
        raise SystemExit("Missing movie reports")
    for section, (name, checksums) in zip(sections, videos.items()):
        frames, changes = (7200, 7189) if name == "FMV_CREDITS" else (1600, 1599)
        positions = [*range(0, frames, 300), frames - 1]
        expected = [name, *(f"frame {i} {value}" for i, value in zip(positions, checksums)),
                    f"Stock movie 1280x720 frames {frames} changes {changes} pause and restart passed"]
        if len(positions) != len(checksums) or section.splitlines() != expected:
            raise SystemExit(f"Unexpected movie frames or playback state for {name}")
    for section, (name, (size, frames, changes, first, last)) in zip(sections[len(videos):], portraits.items()):
        expected = [name, f"frame 0 {first}", f"frame {frames - 1} {last}",
                    f"Stock movie {size}x{size} frames {frames} changes {changes} pause and restart passed"]
        if section.splitlines() != expected:
            raise SystemExit(f"Unexpected campaign portrait frames or playback state for {name}")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    check()
