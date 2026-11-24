"""Pure-Python layout of T2_TunnelGreybox (Cheddar Reach Run, T-061): path, radius profile, traffic, patrol Enforcers and gate chains.
No Unreal import, so it can be run and checked on its own:  python unreal/Test/Scripts/t2_layout.py
Scripts/build_t2_tunnel_greybox.py imports it and turns the plan into a map.

Positions are written as the place where the player (flying cruise, 5500 cm/s from the start) meets the object, "X" in metres. A ship that moves at
speed v along the tunnel is placed (placement distance) at X * (1 - v / cruise), because it keeps driving until the player catches up; an oncoming ship
at X * (1 + |v| / cruise). Static debris and asteroids are placed at X.
"""
import math
import random

CRUISE = 5500.0
SPACING = 10000.0
POINTS = 76                   # 75 spans = 750,000 cm = 136.4 s at cruise (par), timer = par + 15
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
STAR_THRESHOLDS = [80, 150, 500, 690]
SCORE_TUNING = {"PointsPerSecond": 6, "PointsPerStyle": 1.5, "PointsPerHeatStar": 60, "PointsPerCivilian": 30, "FastTimeFraction": 0.2}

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

    ship_speeds = {"CIVILIAN": (2500, 3000, 3500), "CARGO": (2000, 2500)}

    def ship(x, lane, kind=None):
        kind = kind or rng.choice(["CIVILIAN", "CIVILIAN", "CARGO"])
        add(kind, x, lane, rng.choice(ship_speeds[kind]))

    def debris(x, lane, amp=0.0):
        add("SMALL_DEBRIS", x, lane, 0.0, amp)

    def rock(x, lane, amp=0.0):
        add("MEDIUM_ASTEROID", x, lane, 0.0, amp)

    # ---- avoid-only objects (red and white). BOTTOM never holds one, so a pure weave always exists. Never in the first 10 s (550 m), never the last thing before a bend.
    add("LARGE_ASTEROID", 1150, "RIGHT")
    add("STAR_CRUISER", 1700, "TOP", 1500)
    add("LARGE_ASTEROID", 2350, "LEFT")
    add("ENFORCER", 3080, "RIGHT", 2000, patrol=True)
    add("LARGE_ASTEROID", 3180, "TOP")
    add("STAR_CRUISER", 3260, "LEFT", 1500)
    add("LARGE_ASTEROID", 4920, "RIGHT")
    add("ENFORCER", 5020, "LEFT", 2000, patrol=True)
    add("STAR_CRUISER", 5140, "TOP", 1500)
    add("LARGE_ASTEROID", 6420, "LEFT")
    add("STAR_CRUISER", 6520, "TOP", 1500)
    add("ENFORCER", 6600, "RIGHT", 2000, patrol=True)
    add("LARGE_ASTEROID", 6740, "RIGHT")
    add("LARGE_ASTEROID", 6740, "LEFT")
    add("STAR_CRUISER", 6880, "TOP", 1500)

    # ---- opening (calm, teaches): a few debris on the centre line for the laser, slow civilians out on the sides.
    debris(700, "CENTRE")
    debris(840, "CENTRE", 500)
    rock(980, "CENTRE")
    for x, lane in [(800, "LEFT"), (920, "RIGHT"), (1040, "TOP"), (1180, "LEFT"), (1300, "TOP"), (1420, "RIGHT")]:
        ship(x, lane, "CIVILIAN")
    debris(1260, "BOTTOM")

    # ---- dense stretches ("fields"): a row every 45 m. The centre lane is always blocked (blast it or go around), a ship drives in a side lane, one more clutter piece.
    side = ["LEFT", "TOP", "RIGHT", "BOTTOM"]

    def field(x0, x1, step, gap_tight=False):
        k = 0
        x = x0
        while x <= x1:
            # Centre lane clutter: two debris then a rock.
            if k % 3 == 2:
                rock(x, "CENTRE", 500 if k % 2 else 0)
            else:
                debris(x, "CENTRE", 500 if k % 2 else 0)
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

    field(1500, 1900, 45)
    field(2900, 3300, 45)
    field(4850, 5250, 45)
    field(6350, 6650, 42, gap_tight=True)
    field(6690, 6990, 38, gap_tight=True)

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
        add("CIVILIAN", x, lane, -2500)

    # ---- gate chains: 5 gates 110 m apart, lanes zig-zag, gates 2 and 4 sit off the line. Meeting positions (m).
    chains = [(500, ["CENTRE", "RIGHT", "RIGHT", "CENTRE", "LEFT"]), (2050, ["TOP", "TOP", "CENTRE", "BOTTOM", "BOTTOM"]),
              (3400, ["LEFT", "CENTRE", "RIGHT", "RIGHT", "TOP"]), (4150, ["BOTTOM", "CENTRE", "CENTRE", "LEFT", "LEFT"]),
              (5300, ["RIGHT", "TOP", "CENTRE", "BOTTOM", "LEFT"]), (7050, ["CENTRE", "TOP", "CENTRE", "BOTTOM", "CENTRE"])]
    gates = []
    for start, lanes in chains:
        for k, lane in enumerate(lanes):
            off = (0.0, 0.0)
            if k == 1:
                off = (900.0, -700.0)
            elif k == 3:
                off = (-800.0, 800.0)
            gates.append(dict(d=(start + 110.0 * k) * 100.0, lane=lane, off=off))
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
