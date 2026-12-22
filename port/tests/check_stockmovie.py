"""Verify all menu, loading and credits frames, rewind and plane stride in the native decoder."""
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
    # destination. The title and Cybran use the same sequence in this build.
    cybran = ("da6c77c77bd6d4c3", "d8798eeafaeee9df", "4bb6ab06a947e15e",
              "f6efce438233a7dd", "8b39ff8cd95e9ee5", "5430130b42dace19", "d39704165686bec3")
    videos = {
        "fmv_frontend": cybran,
        "UEF_load": ("ea90f785c83d1d53", "888bbc4d527dfd51", "ce55cc7bd1b3b8d4",
                     "70534aa97acdd4f4", "9475d7f0d6cf4745", "bff9d870f060f256", "c73f7d12c7f7a732"),
        "cybran_load": cybran,
        "illuminate_load": ("37cb85f19fc5c90f", "b8e96666bc803b9d", "9d0da665a653a8ac",
                            "571d7494e1317a2f", "eec6135a9db321c5", "fb24b6c92a3cdec2", "be7f07a63c25b376"),
        "FMV_CREDITS": (
            "a839705c0fba8325", "b60c0eb85b01b607", "09109cc3718427e8", "96a52a3df4f2a197",
            "cc53997aaccb83ae", "5901d09b3bb55426", "bb01b62125cdbfa1", "aad06e78af1a9720",
            "e6175e9edc7446a1", "926256660c901df6", "b35c07d426b7b5d2", "564457859405e863",
            "558eda9523320735", "9b2f8e8d5ef6e8ef", "050f255affb98ad2", "d73e8ef148b12109",
            "4726055230bf7b89", "7df2853f567e76ec", "e20f36f03704680c", "f6abe2543e6c1075",
            "e395388166a8528a", "b775cfc5f808c901", "2df240a88d8c4dcd", "6e762dd0f50e97a8",
            "a839705c0fba8325"),
    }
    sections = report.replace("\r", "").split("File ")[1:]
    if len(sections) != len(videos):
        raise SystemExit("Missing movie reports")
    for section, (name, checksums) in zip(sections, videos.items()):
        frames, changes = (7200, 7189) if name == "FMV_CREDITS" else (1600, 1599)
        positions = [*range(0, frames, 300), frames - 1]
        expected = [name, *(f"frame {i} {value}" for i, value in zip(positions, checksums)),
                    f"Stock movie 1280x720 frames {frames} changes {changes} pause and restart passed"]
        if len(positions) != len(checksums) or section.splitlines() != expected:
            raise SystemExit(f"Unexpected movie frames or playback state for {name}")


if __name__ == "__main__":
    ctypes.windll.kernel32.SetErrorMode(0x8003)
    check()
