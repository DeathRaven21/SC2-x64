"""Check the PC groups probe against --exercise-ai on a 16:9 skirmish.

The original and player use the same map and commanders. The two tank
paths differ. Check following a moving unit within each run. Compare
actual zoom targets and the commander view across runs. For the minimap,
use the PC projection of the player's two drag endpoints.
"""
import math
import re
import sys

from check_groups_probe import point
from check_opening_probe import require
from check_outcome_probe import difference
from check_trial import player_world, probe_report, probe_rows


def track(origin, current, focus):
    distance = math.dist(origin, current)
    error = math.dist(focus, current)
    return dict(moved=distance, error=error, followed=distance > 2 and error < .5)


def compare(pc, player):
    rows = list(probe_rows(pc, "SC2GROUP"))
    player_world(player)
    require(rows and rows[-1] == ["END", "15"] and sum(r[0] == "END" for r in rows) == 1
            and not any(r[0] == "ERROR" for r in rows), "Missing extended PC camera capture")

    def take(tag):
        words = tag.split()
        found = [r[len(words):] for r in rows if r[:len(words)] == words]
        require(len(found) == 1, "Missing or repeated PC " + tag)
        return found[0]

    def hud(tag):
        found = re.findall("^HUD " + re.escape(tag) + r" (.+)$", player, re.M)
        require(len(found) == 1, "Missing or repeated player " + tag)
        return found[0].split()

    def camera(tag):
        return point(take("CAMERA " + tag), 4)

    w, h, _, _, low, high = point(take("VIEW"), 6)
    require(w > 0 and w*9 == h*16 and "Player window 1280x720" in player,
            "Need two 16:9 views")
    settings = hud("map camera")
    require(settings and settings[0].lower() == "sc2_mp_001", "Unexpected map")
    mult, pitch, aspect, maximum = point(settings[1:], 4)
    require(math.isclose(aspect, w/h, abs_tol=1e-6), "Wrong aspect")
    pc_zoom = [camera(k)[2] for k in ("start", "near", "nearer", "out")]
    require(point(take("LIMITS"), 2) == [low, high] and camera("return")[2] == pc_zoom[-1],
            "PC zoom was not restored")
    wide, back = camera("wide"), camera("jump")
    require(math.dist(wide[:2], [512, 512]) < .2 and wide[2] == high
            and camera("pan")[0] > back[0] and camera("commander")[:3] == back[:3],
            "PC map view, pan or commander jump failed")
    player_wide = point(hud("overview"), 4)
    pan = point(hud("pan"), 6)
    require(pan[:2] == pan[-2:] and pan[2] > pan[0]
            and "HUD tracking indicator followed T and cleared" in player,
            "Missing home, pan or tracking indicator")
    pc_follow = track(point(take("TANK 3"), 2), point(take("MOVED 3"), 2), camera("tracked")[:2])
    pts = point(hud("track"), 6)
    follow = track(pts[:2], pts[2:4], pts[4:])
    require(pc_follow["followed"], "PC capture did not follow a moving tank")

    expected = dict(limits=[low, high], zoom=pc_zoom, commander=back[:3], overview=[512, 512, high, high],
                    tracking=True, settings=[1.5, .5, high])
    observed = dict(limits=point(hud("limits"), 2), zoom=point(hud("zoom"), 4),
                    commander=point(hud("commander"), 3), overview=player_wide,
                    tracking=follow["followed"], settings=[mult, pitch, maximum])
    view_check = difference(expected, observed)

    seconds, mass, energy = point(take("HUD 10"), 3)
    used, cap = point(take("CAP 10"), 2)
    counters = hud("clock")
    require(len(counters) == 13 and counters[1::2] == ["mass", "energy", "units", "minimap", "ACU", "engineers"],
            "Invalid HUD counters")
    pc_status = dict(time=f"00:00:{int(seconds):02d}", mass=str(int(mass)), energy=str(int(energy)),
                     units=f"{int(used)}/{int(cap)}")
    status = dict(zip(pc_status, counters[::2][:4]))
    require(counters[8::2] == ["3", "1", "2"], "Incorrect starting minimap roster")

    hidden, x, y, width, height = point(take("MINI"), 5)
    active, w2, h2, mx, my, limit = point(take("MAP"), 6)
    require(hidden == 0 and active == 1 and take("MINIMIZED") == ["true"]
            and w2 == width == h2 == height == 192 and limit == 1024
            and math.dist([mx, my], [512, 512]) < .2, "Invalid PC minimap")
    first, last = [point(take("DOT " + i), 4) for i in ("1", "2")]
    require(first[2:] == last[2:] == [x, y] and math.dist(first[:2], [96, 96]) < .2,
            "Wrong PC projection origin")
    delta = [b-a for a, b in zip(first[:2], last[:2])]
    require(math.dist(delta, [14, -9]) < .001, "Unexpected PC drag projection")
    drag = hud("minimap")
    require(drag[:3] == ["+14", "-9", "expected"] and drag[5:6] == ["actual"]
            and "minimap drag, builders and orders passed" in player, "Missing player minimap drag")
    target, actual = point(drag[3:5], 2), point(drag[6:], 2)
    # Projected test point in groups_ui.lua. The actual player camera
    # also applies the terrain correction checked by the window exercise.
    world = [586.666687, 464.]
    pc_status["map_target"] = world
    status["map_target"] = target
    status_check = difference(pc_status, status)
    error = math.dist(actual, world)
    different = view_check["different"] or status_check["different"] or error >= .1
    return dict(status="different" if different else "match", camera=view_check, hud=status_check,
                pc_zoom=pc_zoom, player_zoom=observed["zoom"], pc_follow=pc_follow, player_follow=follow,
                pc_projection=delta, player_target=target, player_focus=actual, drag_error=error)


if __name__ == "__main__":
    sys.exit(probe_report(compare, __doc__, names=("pc", "player")))
