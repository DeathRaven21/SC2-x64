"""Render synthetic selection states over a supplied map using the hidden Direct3D device."""
import argparse
from pathlib import Path
import subprocess
import tempfile

from check_shaderbuild import BUILD, DATA, bundle


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--map", default="SC2_MP_001")
    args = parser.parse_args()
    output = BUILD / "selectionframe.png"
    with tempfile.TemporaryDirectory(prefix="selectionframe_", dir=BUILD) as tmp:
        root = Path(tmp)
        bundle(root, False)
        subprocess.run(
            [BUILD / "port64_selectionframe.exe", DATA, root / "effects.scd", output, args.map],
            cwd=root, check=True, timeout=150)
    print(output)


if __name__ == "__main__":
    main()
