"""Round-trip only the literal GameColors table through the real palette readers."""
import re
import subprocess
import zipfile

from blueprint_data import BUILD, GAME, decode, open_member


def literal(value):
    if isinstance(value, str) and re.fullmatch(r"[a-zA-Z0-9_./-]+", value):
        return f'"{value}"'
    if not isinstance(value, dict):
        raise ValueError("palette expected a table or plain text")
    if list(value) == list(range(1, len(value) + 1)):
        return "{" + ",".join(literal(v) for v in value.values()) + "}"
    return "{" + ",".join(f"[{literal(k)}]={literal(v)}" for k, v in value.items()) + "}"


def check(palette):
    payload = f"GameColors={literal(palette)}\n".encode("ascii")
    def run(arch):
        return subprocess.run([BUILD / f"{arch}_gamecolors.exe", "--input"],
                              input=payload, stdout=subprocess.PIPE, cwd=BUILD, check=True).stdout
    expected = run("orig32")
    if expected != run("port64"):
        raise ValueError("game palette reader mismatch")
    lines = expected.decode("ascii").splitlines()
    players = palette["PlayerColors"]
    if len(lines) != 1 + len(players) * 3 or not lines[0].startswith(f"C {len(players)} "):
        raise ValueError("incomplete palette")
    for line in lines[1:]:
        player, faction, name, primary, secondary, icon, *_ = line.split()
        p, f = int(player) + 1, int(faction) + 1
        if "FactionColors" in palette:
            entry = palette["FactionColors"][f][p]
            wanted = [entry[k] for k in ("primary", "secondary", "icon")]
        else:
            wanted = [players[p], palette["SecondaryPlayerColors"][p], palette["ArmyColors"][p]]
        if name != f"[{players[p]}]" or [primary, secondary, icon] != [s.lower() for s in wanted]:
            raise ValueError(f"wrong source palette for {line}")
    return len(lines) - 1, len(expected)


def main():
    with zipfile.ZipFile(GAME / "gamedata" / "lua.old") as archive:
        with open_member(archive, archive.getinfo("lua/common/GameColors.lua")) as chunk:
            (_, palette), = decode(chunk.read(), global_name="GameColors")
    count, size = check(palette)
    del palette["FactionColors"]
    fallback, extra = check(palette)
    print(f"{count} faction entries + {fallback} shared palette lookups matched, {size + extra:,} bytes")


if __name__ == "__main__":
    main()
