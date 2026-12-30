import tempfile
import unittest
from pathlib import Path

from check_map_probe import FACTIONS, NAMES, PREFIX, compare, parse_pc, parse_player
from check_trial import EXPECTED


def pair(i):
    name = NAMES[i]
    path = f"/maps/{name}/{name}.scmap"
    side, other = i % 3, (i+1) % 3
    prefix, rival = PREFIX[side], PREFIX[other]
    gen = prefix + "b0702"
    tabs = 4 if side == 2 else 5
    header = [r.copy() for r in EXPECTED]
    header[1][3], header[2][3] = str(side+1), str(other+1)
    rows = ["SC2PAIR " + " ".join(row) for row in header]
    rows.append("Map loader " + path)
    # On some starts the simulation publishes its last sample before the UI
    # finishes testing the two panels. Preserve each stream's event order.
    rows.extend("SC2MAP " + s for s in (
        f"WORLD {path} 256 512 10 15 221 450",
        f"SPAWN 1 {prefix}l0001 85.4375 70 85.4375 70",
        f"SPAWN 2 {rival}l0001 200 420 200 420",
        f"BASIC {gen}", f"CATALOG {gen} {prefix}b0301", f"BUILD {gen} 2 1 1",
        "MODE true", "END 30", f"RESEARCH {FACTIONS[side]} {tabs} 24 ToggleResearchMenu",
        "EXIT 35 5"))
    content = (
        ((23, 21), (16, 13), (25, 24), (25, 23)),
        ((17, 16), (18, 17), (19, 18), (21, 19)),
        ((17, 15), (0, 0), (22, 20), (20, 18)),
    )
    pages = [f"Research {category} nodes {nodes} links {links}"
             for category, (nodes, links) in zip(("AIR", "NAVAL", "STRUCTURES", "COMMANDER"), content[side])]
    player = "\n".join((
        f"Skirmish {name} 256 x 512 4 slots Local",
        f"Start 1 ARMY_1 faction {side+1} {prefix}l0001 at 85.4 70.0",
        f"Start 2 ARMY_2 faction {other+1} {rival}l0001 at 200.0 420.0",
        "Map spawn 1 85.4375 70", "Map spawn 2 200 420",
        "Playable 10 15 221 450", *pages, f"Map player {name} {gen} builds 1 land 24 tabs 5 icons 3 tick 30",
        "AI active 1 land 1", "finished 30 callback_errors 0 fatal 0"))
    return "\n".join(rows), player


class MapComparison(unittest.TestCase):
    def test_illuminate_opens_an_empty_naval_tab(self):
        pc, player = pair(2)
        self.assertEqual(parse_pc(NAMES[2], pc, 2)["groups"], 4)
        self.assertEqual(parse_player(NAMES[2], player, 2)["groups"], 4)
        for old, new in (("tabs 5", "tabs 4"), ("NAVAL nodes 0", "NAVAL nodes 1"),
                         ("NAVAL nodes 0 links 0", "NAVAL nodes 0 links 1"),
                         ("Research NAVAL", "Research AIR"), ("Research NAVAL", "missing")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                parse_player(NAMES[2], player.replace(old, new), 2)

    def test_catalog(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            for i, name in enumerate(NAMES):
                pc, player = pair(i)
                (root / name).mkdir()
                (root / name / "original.log").write_text(pc, encoding="utf8")
                (root / (name+".txt")).write_text(player, encoding="utf8")
            result = compare(root, root)
            self.assertEqual((result["status"], result["starts"]), ("match", 52))
            p = root / "sc2_mp_304_1k.txt"
            p.write_text(p.read_text().replace("85.4375", "85.438"), encoding="utf8")
            report = compare(root, root)
            self.assertEqual(report["status"], "different")
            self.assertEqual(report["maps"]["first"]["key"], "sc2_mp_304_1k")
            p.unlink()
            with self.assertRaises(FileNotFoundError):
                compare(root, root)

    def test_incomplete(self):
        pc, _ = pair(0)
        for old, new in (("MODE true", "MODE false"), ("END 30", "END 29"),
                         ("SEED 73531", "SEED 7"), ("BASIC uub0702", "BASIC uub0001"),
                         ("ToggleResearchMenu", "unbound"), ("EXIT 35 5", "EXIT 35 4"),
                         ("10 15 221", "100 15 221"), ("SPAWN 2", "SPAWN 1")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                parse_pc(NAMES[0], pc.replace(old, new), 0)


if __name__ == "__main__":
    unittest.main()
