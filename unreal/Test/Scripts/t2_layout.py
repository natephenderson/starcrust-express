"""Pure-Python layout of T2_TunnelGreybox (Cheddar Reach Run, T-061): path, radius profile, traffic, patrol Enforcers and gate chains.
No Unreal import, so it can be run and checked on its own:  python unreal/Test/Scripts/t2_layout.py
Scripts/build_t2_tunnel_greybox.py imports it and turns the plan into a map.

Positions are written as the place where the player (flying cruise, 11000 cm/s from the start) meets the object, "X" in metres. A ship that moves at
speed v along the tunnel is placed (placement distance) at X * (1 - v / cruise), because it keeps driving until the player catches up; an oncoming ship
at X * (1 + |v| / cruise). Static debris and asteroids are placed at X.
"""
import math
import random

CRUISE = 11000.0
SPACING = 10000.0
POINTS = 76                   # 75 spans = 750,000 cm = 68.2 s at cruise 11000 (par), timer = par + 15
LENGTH = (POINTS - 1) * SPACING
LANE_OFF = 2800.0
SAFE = 5.0 * CRUISE           # nothing in the first 5 s
END_CLEAR = 15000.0           # nothing in the last 150 m

# (start span, end span, total turn in degrees, positive = left); everything else is straight.
TURNS = [(5, 15, 100.0), (22, 29, -70.0), (36, 48, 150.0), (56, 63, -90.0)]
# Wide in the bends, narrow on the straights: 120 to 148 m across.
PROFILE = [(0, 6400), (40000, 6100), (100000, 7300), (170000, 6100), (250000, 7200), (320000, 6100), (410000, 7400),
           (480000, 6100), (590000, 7300), (660000, 6200), (750000, 7200)]

# Rating (T-061). Scores needed for 2, 3, 4 and 5 stars, and the score weights this tunnel uses (everything else keeps the Design Doc default).
STAR_THRESHOLDS = [100, 300, 410, 435]   # round 7 (T-091): score = time x 6 + pizza condition x 300, calibrated with the autopilot (was 100 / 180 / 380 / 520)
SCORE_TUNING = {"PointsPerSecond": 6, "PointsPerStyle": 2, "PointsPerHeatStar": 60, "PointsPerCivilian": 30, "FastTimeFraction": 0.3}   # T-077: style 1.5 to 2; Fast = 30 percent of the 83 s timer (25 s)

# Visual half-extent of each type, as built by ATrafficObject::BuildLook (cargo and cruiser are the widest), used for the fit rule.
EXTENT = {"SMALL_DEBRIS": 220, "CIVILIAN": 380, "MEDIUM_ASTEROID": 620, "CARGO": 900, "LARGE_ASTEROID": 1450, "STAR_CRUISER": 1900, "ENFORCER": 1700}
COLLISION = {"SMALL_DEBRIS": 150, "CIVILIAN": 350, "MEDIUM_ASTEROID": 600, "CARGO": 700, "LARGE_ASTEROID": 1500, "STAR_CRUISER": 1900, "ENFORCER": 1700}
AVOID = ("LARGE_ASTEROID", "STAR_CRUISER", "ENFORCER")
LANES = {"CENTRE": (0, 0), "LEFT": (-LANE_OFF, 0), "RIGHT": (LANE_OFF, 0), "TOP": (0, LANE_OFF), "BOTTOM": (0, -LANE_OFF)}
SHELL_MARGIN = 450.0          # every object stays this far inside the shell, including its drift swing


def radius_at(d):
    if d <= PROFILE[0][0]:
        return PROFILE[0][1]
    for (d0, r0), (d1, r1) in zip(PROFILE, PROFILE[1:]):
        if d <= d1:
            return r0 + (r1 - r0) * (d - d0) / (d1 - d0)
    return PROFILE[-1][1]


def fits(kind, d, lane, amp, drift_dir=None):
    """Inside the shell with SHELL_MARGIN to spare, over the whole drift swing, along the object's own length (one extent either side)."""
    ox, oy = LANES[lane]
    ext = EXTENT[kind]
    for dd in (d - ext, d, d + ext):
        r = radius_at(max(0.0, min(LENGTH, dd)))
        for sgn in (-1.0, 1.0):
            if drift_dir is None:
                dx, dy = (amp, 0.0) if lane in ("TOP", "BOTTOM", "CENTRE") else (0.0, amp)
            else:
                dx, dy = drift_dir[0] * amp, drift_dir[1] * amp
            if math.hypot(ox + sgn * dx, oy + sgn * dy) + ext + SHELL_MARGIN > r:
                return False
    return True


def placement_distance(x_m, speed):
    """Where to place (cm) an object the player meets at X metres."""
    x = x_m * 100.0
    if speed > 0:
        return x * (1.0 - speed / CRUISE)
    if speed < 0:
        return x * (1.0 + abs(speed) / CRUISE)
    return x


def build():
    rng = random.Random(61)
    plan = []       # dicts: type, x (m), lane, speed, amp
    patrols = []

    def add(kind, x, lane, speed=0.0, amp=0.0, patrol=False):
        item = dict(type=kind, x=float(x), lane=lane, speed=float(speed), amp=float(amp))
        (patrols if patrol else plan).append(item)

    ship_speeds = {"CIVILIAN": (5000, 6000, 7000), "CARGO": (4000, 5000)}   # T-077: doubled with the cruise speed

    def ship(x, lane, kind=None):
        kind = kind or rng.choice(["CIVILIAN", "CIVILIAN", "CARGO"])
        add(kind, x, lane, rng.choice(ship_speeds[kind]))

    def debris(x, lane, amp=0.0):
        add("SMALL_DEBRIS", x, lane, 0.0, amp)

    def rock(x, lane, amp=0.0):
        add("MEDIUM_ASTEROID", x, lane, 0.0, amp)

    # ---- avoid-only objects (red and white). BOTTOM never holds one, so a pure weave always exists. Never in the first 10 s (550 m), never the last thing before a bend.
    add("LARGE_ASTEROID", 1150, "RIGHT")
    add("STAR_CRUISER", 1700, "TOP", 3000)
    add("LARGE_ASTEROID", 2350, "LEFT")
    add("ENFORCER", 3080, "RIGHT", 4000, patrol=True)
    add("LARGE_ASTEROID", 3180, "TOP")
    add("STAR_CRUISER", 3260, "LEFT", 3000)
    add("LARGE_ASTEROID", 4920, "RIGHT")
    add("ENFORCER", 5020, "LEFT", 4000, patrol=True)
    add("STAR_CRUISER", 5140, "TOP", 3000)
    add("LARGE_ASTEROID", 6420, "LEFT")
    add("STAR_CRUISER", 6520, "TOP", 3000)
    add("ENFORCER", 6600, "RIGHT", 4000, patrol=True)
    add("LARGE_ASTEROID", 6740, "RIGHT")
    add("LARGE_ASTEROID", 6740, "LEFT")
    add("STAR_CRUISER", 6880, "TOP", 3000)

    # ---- opening (calm, teaches): a few debris on the centre line for the laser, slow civilians out on the sides.
    # Ships are placed at X * (1 - v / cruise) and nothing spawns before 550 m (5 s at 11000), so the opening ships drive slowly (4000) and start at 950 m.
    debris(700, "CENTRE")
    debris(840, "CENTRE", 500)
    rock(980, "CENTRE")
    for x, lane in [(950, "LEFT"), (1020, "RIGHT"), (1090, "TOP"), (1180, "LEFT"), (1300, "TOP"), (1420, "RIGHT")]:
        add("CIVILIAN", x, lane, 4000)
    debris(1260, "BOTTOM")

    # ---- dense stretches ("fields"): a row every 60 m (T-077, was 45). The centre lane is always blocked (blast it or go around), a ship drives in a side lane, one more clutter piece.
    side = ["LEFT", "TOP", "RIGHT", "BOTTOM"]

    def field(x0, x1, step, gap_tight=False):
        k = 0
        x = x0
        while x <= x1:
            # Centre lane clutter on every other row (T-077: a target every 120 m, so a blast refills about as much boost as it drains): debris, debris, rock.
            if k % 2 == 0:
                if k % 6 == 4:
                    rock(x, "CENTRE", 500 if k % 4 else 0)
                else:
                    debris(x, "CENTRE", 500 if k % 4 else 0)
            lane = side[(k * 3 + (1 if gap_tight else 0)) % 4]
            ship(x + 12, lane)
            other = side[(k * 3 + 2) % 4]
            (rock if (k % 4 == 1) else debris)(x + 24, other, 600 if k % 2 == 0 else 0)
            if gap_tight and k % 2 == 1:
                third = side[(k * 3 + 3) % 4]
                if third not in (lane, other):
                    ship(x + 30, third)
            x += step
            k += 1

    field(1500, 1900, 60)
    field(2900, 3300, 60)
    field(4850, 5250, 60)
    field(6350, 6650, 54, gap_tight=True)
    field(6690, 6990, 50, gap_tight=True)

    # ---- sparse traffic between the fields: ships about every 70 m, clutter about every 140 m.
    zones = [(1980, 2200), (2200, 2900), (3340, 4850), (5260, 6350)]
    for z0, z1 in zones:
        x = z0 + 20
        while x < z1 - 20:
            ship(x, rng.choice(["LEFT", "RIGHT", "TOP", "BOTTOM", "CENTRE", "LEFT", "RIGHT"]))
            if rng.random() < 0.5:
                ship(x + 25, rng.choice(["TOP", "BOTTOM", "LEFT", "RIGHT"]))
            if rng.random() < 0.6:
                (debris if rng.random() < 0.6 else rock)(x + 45, rng.choice(["CENTRE", "LEFT", "RIGHT", "TOP"]), rng.choice([0, 0, 600]))
            x += rng.choice([45, 55, 65])
    # A few oncoming civilians (harder tunnels use more), well apart from each other.
    for x, lane in [(2050, "TOP"), (3500, "BOTTOM"), (3900, "RIGHT"), (5300, "LEFT")]:
        add("CIVILIAN", x, lane, -5000)

    # ---- gate chains (T-077): the opening is 18 m, so every next gate is offset by a lane or a height (zig-zag) and a chain needs steering.
    # Four chains are about 2.4 s apart at boost speed (400 m), the last run in is 220 m, and two TIGHT chains (4 gates, 125 m = 0.76 s at boost, each
    # offset 14 to 17 m from the one before) are the hard ones; those two are also what Test.Traffic.Map.HasGateChainsInSeveralLanes pins (4+ gates 90 to 130 m apart).
    # (distance m, lane, offset right/up cm)
    gate_defs = []

    def chain(start, spacing, items):
        for k, (lane, off) in enumerate(items):
            gate_defs.append((start + spacing * k, lane, off))

    chain(500, 400, [("CENTRE", (0, 0)), ("RIGHT", (0, 0)), ("TOP", (0, 0)), ("LEFT", (0, 0))])
    chain(1990, 360, [("TOP", (0, 0)), ("BOTTOM", (0, 0)), ("CENTRE", (900, 0)), ("TOP", (-800, 0))])
    chain(3400, 125, [("CENTRE", (-700, 500)), ("CENTRE", (700, -500)), ("CENTRE", (-700, 500)), ("CENTRE", (700, -500))])
    chain(3930, 400, [("BOTTOM", (0, 0)), ("RIGHT", (0, 0)), ("CENTRE", (0, 0)), ("LEFT", (0, 0))])
    chain(5300, 125, [("TOP", (-700, 0)), ("TOP", (700, -1000)), ("CENTRE", (-700, 400)), ("CENTRE", (700, -400))])
    chain(6980, 220, [("CENTRE", (0, 0)), ("TOP", (0, 0)), ("CENTRE", (0, 0))])
    gates = [dict(d=d * 100.0, lane=lane, off=(float(o[0]), float(o[1]))) for d, lane, o in gate_defs]
    return plan, patrols, gates


def finish(plan, patrols, gates):
    """Turns the X positions into placements, then drops what breaks a rule (and says what it dropped)."""
    dropped = []
    out = []
    for it in plan + patrols:
        d0 = placement_distance(it["x"], it["speed"])
        it["d"] = d0
        it["patrol"] = it in patrols
    keep = []
    gate_pos = []
    for g in gates:
        ox, oy = LANES[g["lane"]]
        gate_pos.append((g["d"], ox + g["off"][0], oy + g["off"][1]))
    for it in sorted(plan + patrols, key=lambda p: (p["type"] not in AVOID, p["x"])):
        d0, x_cm = it["d"], it["x"] * 100.0
        why = None
        if d0 < SAFE or d0 > LENGTH - END_CLEAR or x_cm > LENGTH - END_CLEAR:
            why = "start/end clear"
        elif not fits(it["type"], x_cm, it["lane"], it["amp"]) or not fits(it["type"], d0, it["lane"], it["amp"]):
            why = "shell fit"
        elif it["type"] in AVOID and x_cm < 10 * CRUISE:
            why = "avoid in first 10 s"
        else:
            for q in keep:
                same = q["lane"] == it["lane"]
                if same and abs(q["x"] - it["x"]) < 36.0:
                    why = "same lane too close"
                    break
                if same and abs(q["d"] - d0) < 1800.0:
                    why = "same lane too close at placement"
                    break
        if why is None:
            ox, oy = LANES[it["lane"]]
            for gd, gx, gy in gate_pos:   # a gate must not sit in a ship's face
                if abs(gd - x_cm) < 3000.0 and math.hypot(gx - ox, gy - oy) < 2600.0:
                    why = "in a gate"
                    break
        if why:
            dropped.append((it["type"], it["x"], it["lane"], why))
        else:
            keep.append(it)
    keep.sort(key=lambda p: p["x"])
    # Avoid-only objects never cover more than 3 lanes within 100 m (by meeting position and by placement).
    avoid = [i for i in keep if i["type"] in AVOID]
    for a in avoid:
        for key in ("x", "d"):
            lanes = {b["lane"] for b in avoid if abs(b[key] - a[key]) <= (100.0 if key == "x" else 10000.0)}
            assert len(lanes) <= 3, (a, key, lanes)
        assert a["lane"] != "BOTTOM"
    return keep, dropped


def stats(keep, gates):
    ships = [i for i in keep if i["type"] in ("CIVILIAN", "CARGO")]
    cruisers = [i for i in keep if i["type"] == "STAR_CRUISER"]
    counts = {}
    for i in keep:
        counts[i["type"]] = counts.get(i["type"], 0) + 1
    km = LENGTH / 100.0
    return dict(counts=counts, total=len(keep), length_m=km, ships_per_100m=(len(ships) + len(cruisers)) / (km / 100.0),
                all_per_100m=len(keep) / (km / 100.0), gates=len(gates))


if __name__ == "__main__":
    p, pat, g = build()
    keep, dropped = finish(p, pat, g)
    print(stats(keep, g))
    print("dropped", len(dropped))
    for d in dropped[:40]:
        print("  ", d)


# ---- Enforcer encounters (round 7, T-093): the four waves of the Cheddar Reach Run, at 20 / 40 / 60 / 80 percent of the tunnel.
# (fraction of the length, entry style, side, saucers, cruisers). Scripts/place_t2_encounters.py puts them in the map; the build script calls it too.
# Never in the first 10 s (110000 cm) and the last 150 m stay clear (the roadblock's ships stand 450 m past its trigger).
ENCOUNTERS = [
    (0.20, "STAKEOUT", "RIGHT", 2, 0),
    (0.40, "STATION", "LEFT", 3, 1),
    (0.60, "ON_RAMP", "RIGHT", 2, 1),
    (0.80, "ROADBLOCK", "RIGHT", 2, 2),
]
