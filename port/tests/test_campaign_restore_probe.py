"""Require complete campaign restore evidence, including AI and objective timing."""
import unittest

from check_campaign_restore_probe import compare


def sample():
    pc = ["Map loader /maps/sc2_ca_u02/sc2_ca_u02.scmap", "OnPostLoad", "SC2LAB LOAD 170",
          "SC2LAB UI 170"]
    native = ["loaded SC2_CA_U02 tick 170 armies 3 difficulty 2 skip 1"]
    for rows in (pc, native):
        rows.append("SC2FILM BEGIN 170")
        rows.append("SC2FILM PLAY 174 DIALOG_ID_3 1.20000 /movies/clip.sfd")
        rows.append("SC2FILM FINISH 192 DIALOG_ID_3")
        rows.append("SC2FILM END 330")
        for tick in range(170, 331):
            rows.append(f"SC2TEAMS U {tick} 1 0 uul0001 11 12 13 0 0 0 22 1 Move 1 2 3")
            rows.append(f"SC2TEAMS U {tick} 3 2097152 uub0001 4 5 6 0 0 0 1200 1 "
                        "BuildFactory 1.#QNAN 1.#QNAN 1.#QNAN")
            rows.append(f"SC2TEAMS T {tick} 3 2")
        rows.append("SC2TEAMS END 331")
    pc.extend(["SC2CP ADD 170 Objective1|primary|Defense||incomplete",
               "SC2CP SET 170 Objective1|progress|(0/8)",
               "SC2CP ADD 170 Objective0|primary|Main||incomplete",
               "SC2CP SET 199 Objective1|progress|(1/8)",
               "SC2CP SET 277 Objective0|complete|complete",
               "SC2CP SET 298 Objective0|delete|true",
               "SC2LAB FINISH 341", "CloseConnector"])
    native.extend(["PC movie input 192 3", "SC2CP STATE 170 Objective0|primary|Main||incomplete",
                   "SC2CP STATE 170 Objective1|primary|Defense|(0/8)|incomplete",
                   "SC2CP STATE 199 Objective1|primary|Defense|(1/8)|incomplete",
                   "SC2CP STATE 277 Objective0|primary|Main||complete",
                   "SC2CP REMOVED 298 Objective0", "SC2CP END 331"])
    return "\n".join(pc), "\n".join(native)


class CampaignRestore(unittest.TestCase):
    def setUp(self):
        self.pc, self.x64 = sample()

    def test_same_tick_updates_and_order(self):
        result = compare(self.pc, self.x64)
        self.assertEqual(result["status"], "match")
        self.assertEqual(result["unit_samples"], {"pc": 322, "x64": 322})
        self.assertEqual(result["objectives"], {"pc": 5, "x64": 5})
        self.assertEqual(result["dialogue"], {"played": 1, "replies": 1})

    def test_wrong_objective_time_status_or_progress(self):
        for a, b, tick in (("STATE 199", "STATE 200", 199), ("(1/8)", "(2/8)", 199),
                           ("Main||complete", "Main||failed", 277),
                           ("REMOVED 298", "REMOVED 306", 298)):
            with self.subTest(field=a):
                result = compare(self.pc, self.x64.replace(a, b))
                self.assertEqual(result["status"], "different")
                self.assertEqual(result["first_difference"], tick)

    def test_non_position_is_an_order(self):
        result = compare(self.pc, self.x64.replace("BuildFactory 1.#QNAN 1.#QNAN 1.#QNAN",
                                                  "BuildFactory 1 2 3", 1))
        self.assertEqual(result["changes"]["queue"]["count"], 1)
        for a, b in (("BuildFactory", "Move"), ("1.#QNAN", "1.0"), ("Move 1", "Move nan")):
            self.assertRaises(ValueError, compare, self.pc, self.x64.replace(a, b, 1))

    def test_mismatched_dialogue(self):
        result = compare(self.pc, self.x64.replace("/clip.sfd", "/wrong.sfd"))
        self.assertEqual(result["first_difference"], 174)
        self.assertIn("dialogue_difference", result)
        for a, b in (("input 192", "input 193"), ("SC2FILM END 330", ""),
                     ("FINISH 192 DIALOG_ID_3", "FINISH 192 DIALOG_ID_4")):
            self.assertRaises(ValueError, compare, self.pc, self.x64.replace(a, b))

    def test_bad_mission_and_incomplete_observations(self):
        for a, b in (("sc2_ca_u02", "sc2_ca_u04"), ("SC2LAB UI 170", "SC2LAB UI 171"),
                     ("SC2CP SET 199 Objective1", "SC2CP SET 199 Objective8"),
                     ("SC2TEAMS END 331", ""), ("CloseConnector", "")):
            self.assertRaises(ValueError, compare, self.pc.replace(a, b), self.x64)
        for a, b in (("armies 3", "armies 4"), ("difficulty 2", "difficulty 3"),
                     ("SC2CP END 331", ""), ("SC2TEAMS T 185 3 2", "SC2TEAMS T 185 3 3")):
            self.assertRaises(ValueError, compare, self.pc, self.x64.replace(a, b))


if __name__ == "__main__":
    unittest.main()
