"""Run the stock frontend off screen, including map and unit choices."""
import argparse
from pathlib import Path
import subprocess
import tempfile

from check_dds_archives import BUILD, GAME
from stock_scripts import stock


def check(executable, *, restricted=False, custom=False):
    with tempfile.TemporaryDirectory(prefix="stockfrontend-", dir=executable.parent) as folder:
        root = Path(folder)
        for name in ("bp.scd", "lua.old", "loc_US.scd"):
            (root / name).write_bytes(stock(name))
        data = GAME / "gamedata"
        for name in ("ui.scd", "fonts.scd"):
            (root / name).write_bytes((data / name).read_bytes())
        args = [executable.resolve(), data]
        if restricted:
            args.append("--exclusions")
        elif custom:
            args.append("--custom-ai")
        result = subprocess.run(args, cwd=root, timeout=360,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        print(result.stdout.decode("utf-8", errors="replace"), end="")
        if result.returncode:
            raise SystemExit(f"stockfrontend exited with 0x{result.returncode & 0xffffffff:08x}")
        if b"stockfrontend passed" not in result.stdout:
            raise RuntimeError("missing simulation completion")
        if restricted and b"exclusions rows 14 cancel 0 accept AIR cancel AIR" not in result.stdout:
            raise RuntimeError("missing exclusions popup transitions")
        if custom and b"custom brain Balanced build 51 income 65 veterancy 25 intel None target Strongest" not in result.stdout:
            raise RuntimeError("missing Custom AI brain settings")
        rows = [line for line in result.stdout.splitlines() if line.startswith(b"factory options ")]
        if rows != [f"factory options side {side} air {int(not restricted)} land 1".encode() for side in (0, 1)]:
            raise RuntimeError("incorrect per-army factory options")


def map_packs():
    # Only query local scenario metadata. The menu has an in-memory
    # profile and a synthetic installation service for its switch.
    with tempfile.TemporaryDirectory(prefix="stockpacks-", dir=BUILD) as folder:
        for exe, marker, expected in (
            ("stocksetup", "catalog app ", [
                "catalog app 40136 base 26 optional 0 total 26",
                "catalog app 40135 base 26 optional 10 total 36",
                "catalog app 40125 base 26 optional 10 total 36",
                "catalog app 0 base 26 optional 0 total 26"]),
            ("stockfrontend", "menu packs ", [
                "menu packs app 40135 stored -1 on 1 maps 36",
                "menu packs app 40135 stored -1 on 0 maps 26",
                "menu packs app 40135 stored -1 on 1 maps 36",
                "menu packs app 0 stored 1 on 0 maps 26",
                "menu packs app 40135 stored 1 on 1 maps 36",
                "menu packs app 40135 stored 1 on 0 maps 26",
                "menu packs app 40125 stored 0 on 1 maps 36",
                "menu packs app 40125 stored 0 on 0 maps 26",
                "menu packs app 40136 stored 0 on 1 maps 26"]),
        ):
            run = subprocess.run([BUILD / f"port64_{exe}.exe", "--game", GAME], cwd=folder,
                                 creationflags=subprocess.CREATE_NO_WINDOW, timeout=360,
                                 stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            text = run.stdout.decode("utf-8", "replace")
            rows = [s for s in text.splitlines() if s.startswith(marker)]
            if run.returncode or rows != expected:
                raise SystemExit(f"Invalid optional map check from {exe}\n{text[-1000:]}")
            print(*rows, sep="\n")
    print("Catalog, title switch, profile preference and official mod passed using test ownership responses")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--custom-ai", action="store_true", help="verify all seven settings in a launched AI brain")
    mode.add_argument("--exclusions", action="store_true", help="compare No Air against the same unrestricted lobby")
    mode.add_argument("--map-packs", action="store_true", help="test installed pack selection and the DLC switch")
    args = parser.parse_args()
    if args.map_packs:
        map_packs()
    else:
        check(BUILD / "port64_stockfrontend.exe", custom=args.custom_ai)
        if args.exclusions:
            check(BUILD / "port64_stockfrontend.exe", restricted=True)
