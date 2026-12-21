"""Exercise the stock RuleInit entry point on both ABIs.

Run python -B tests/check_ruleinit.py after building rulesdata. The restricted
VM reads six stock scripts and the original bp.scd. Modes base, dlc1, campaign
and all select test mod lists only. No player mods or Steam session are used.
"""
import argparse
from contextlib import ExitStack
import hashlib
from pathlib import Path
import subprocess
import tempfile

from check_rulesdata import BUILD, GAME, compare, gather
from stock_scripts import RULE_FILES, stage_scripts, stock


def execute(arch, layer, work, stack):
    output = stack.enter_context(tempfile.TemporaryFile(dir=work))
    exe = BUILD / f"{arch}_rulesdata.exe"
    subprocess.run([exe, "--ruleinit", GAME / "bin" / "SupremeCommander2.exe", "bp.scd", layer],
                   cwd=work, stdin=subprocess.DEVNULL, stdout=output, check=True,
                   timeout=180, creationflags=subprocess.CREATE_NO_WINDOW)
    output.seek(0)
    return output


def check(work, layer, scripts):
    # Infer counts and expected unit-to-weapon links independently from
    # straight-line table records, without relying on either engine's output.
    groups = gather(layer)
    previous = None
    for mode in scripts:
        stage_scripts(work / "data", RULE_FILES, source=mode == "source")
        with ExitStack() as stack:
            orig = execute("orig32", layer, work, stack)
            port = execute("port64", layer, work, stack)
            counts, ordinal, links, total = compare(orig, port, groups, search_trace=False)
            size = port.tell()
            if not ordinal or size != total + 4 * sum(counts.values()):
                raise ValueError("Missing or truncated catalog")
            port.seek(0)
            digest = hashlib.file_digest(port, "sha256").digest()
            if previous is not None and previous != digest:
                raise ValueError(f"Source and compiled RuleInit differ for {layer}")
            previous = digest
            print(f"RuleInit {layer} {mode} matched {sum(counts.values()):,} records, "
                  f"{ordinal:,} ordinals, {counts['RUnitBlueprint']:,} units, "
                  f"{links:,} weapon links, {counts['category']:,} categories and {size:,} bytes",
                  flush=True)


if __name__ == "__main__":
    layers = ("base", "dlc1", "campaign", "all")
    modes = ("compiled", "source")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--overlay", choices=(*layers, "each"), default="each")
    parser.add_argument("--scripts", choices=(*modes, "both"), default="both")
    options = parser.parse_args()
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="ruleinit-") as directory:
        folder = Path(directory)
        (folder / "bp.scd").write_bytes(stock("bp.scd"))
        for overlay in layers if options.overlay == "each" else [options.overlay]:
            check(folder, overlay, modes if options.scripts == "both" else [options.scripts])
