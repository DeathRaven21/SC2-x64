"""Replay fixed eight-army archives twice per process history against recorded PC motion."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

from check_opening_probe import require
from check_stockteamsaves import BEATS, STAGES, states
from check_team_motion_probe import compare


def digest(path):
    with path.open("rb") as file:
        return hashlib.file_digest(file, "sha256").hexdigest()


def check_run(log, prior):
    lines = log.splitlines()
    expected = [f"Team reference {t} at Team_copy_{t}.sav" for t, _ in STAGES] if prior else []
    require([s for s in lines if s.startswith(("Team reference ", "Team save "))] == expected,
            "Wrong lead-in or unexpected new archive")
    completed = [s for s in lines if s.startswith("finished ")]
    require(completed == (["finished 5900 callback_errors 0 fatal 0"] if prior else []),
            "Missing or unexpected preceding match")
    require(not re.search(r"^callback |callback_errors [1-9]|fatal [1-9]", log, re.M), "Player error")
    expected = [f"Team resumed {t} to {t+BEATS} commander {alive}" for t, alive in STAGES]
    require([s for s in lines if s.startswith("Team resumed ")] == expected,
            "Incomplete archive sequence")
    try:
        return states(log)
    except SystemExit as error:
        raise ValueError(str(error)) from error


def verify(pc_fresh, pc_prior, fresh, prior, fresh_again, prior_again):
    cold, warm = check_run(fresh, False), check_run(prior, True)
    for name, original, repeated in (("fresh", cold, check_run(fresh_again, False)),
                                     ("prior", warm, check_run(prior_again, True))):
        for first, second in zip(original, repeated, strict=True):
            require(first == second, f"Repeated {name} history differs at tick {first[0]}")
    report = compare(pc_fresh, pc_prior, fresh, prior)
    different = [a[0] for a, b in zip(cold, warm, strict=True) if a != b]
    # Separate checks. A port that forces identical drone positions across
    # histories must still fail if either transcript disagrees with the PC.
    report["runs_per_history"] = 2
    report["strict_cross_history"] = {"status": "different" if different else "identical",
                                      "different_ticks": different}
    return report


def reference(folder, slot):
    source = folder / "original.log"
    stamp = json.loads((folder / "run.json").read_text(encoding="utf-8"))
    require(stamp.get("log") == digest(source), "PC log does not match its capture")
    require(stamp.get("save") == slot, "PC recording used another archive")
    require(re.fullmatch("[0-9a-f]{64}", stamp.get("retail", "")), "Missing PC build identity")
    return source.read_text(encoding="utf-8-sig", errors="replace"), stamp


def capture(player, game, output, slots, hashes, prior):
    output.mkdir()
    profile = output / "profile"
    profile.mkdir()
    env = os.environ.copy()
    for key in ("USERPROFILE", "HOME", "TEMP", "TMP", "APPDATA", "LOCALAPPDATA"):
        env[key] = str(profile)
    env.pop("SC2_PCM_BANKS", None)
    with tempfile.TemporaryDirectory(dir=output) as directory:
        root = Path(directory)
        for name, slot in slots.items():
            shutil.copyfile(slot, root / name)
        mode = "--check-team-prior" if prior else "--check-team-reopen"
        with (output / "player.log").open("xb") as log:
            subprocess.run([player, "--game", game, mode, "sample.png"], cwd=root, env=env,
                           stdout=log, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL,
                           creationflags=subprocess.CREATE_NO_WINDOW, check=True, timeout=1800)
        require({p.name: digest(p) for p in root.glob("*.sav")} == hashes
                and not list(root.glob("*.sav.writing")), "Player changed a reference save")
        for tick, _ in STAGES:
            (root / f"sample.png.team{tick}.png").replace(output / f"{tick}.png")
    return (output / "player.log").read_text(encoding="utf-8", errors="replace")


def run(args):
    player, game = args.player.resolve(strict=True), args.game.resolve(strict=True)
    slots = {f"Team_copy_{tick}.sav": p for (tick, _), p in zip(STAGES, args.saves, strict=True)}
    hashes = {name: digest(p) for name, p in slots.items()}
    pc_fresh, first = reference(args.pc_fresh, hashes["Team_copy_5900.sav"])
    pc_prior, second = reference(args.pc_prior, hashes["Team_copy_5900.sav"])
    require(first["retail"] == second["retail"], "PC build changed between recordings")
    output = args.output.resolve()
    output.mkdir(parents=True)
    identity = digest(player)
    logs, log_hashes = [], {}
    for name in ("fresh", "prior", "fresh_again", "prior_again"):
        print(f"Checking {name}", flush=True)
        logs.append(capture(player, game, output / name, slots, hashes, name.startswith("prior")))
        log_hashes[name] = digest(output / name / "player.log")
    require(digest(player) == identity, "Player changed during comparison")
    report = verify(pc_fresh, pc_prior, *logs)
    report["sha256"] = dict(player=identity, retail=first["retail"], saves=hashes,
                            pc_fresh=first["log"], pc_prior=second["log"], **log_hashes)
    (output / "history.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("Each history repeated exactly. PC comparison", report["status"],
          "across histories", report["strict_cross_history"]["status"])
    return int(report["status"] != "match")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for flag in ("player", "game", "pc-fresh", "pc-prior", "output"):
        parser.add_argument("--" + flag, type=Path, required=True)
    parser.add_argument("--saves", type=Path, nargs=3, metavar=("T2250", "T4180", "T5900"), required=True)
    try:
        return run(parser.parse_args())
    except (ValueError, OSError, subprocess.SubprocessError) as error:
        print(error, file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
