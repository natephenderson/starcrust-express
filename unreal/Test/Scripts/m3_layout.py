"""Pure-Python layout of the two M3 tunnels (T-102): Sauce Nebula Bypass (Medium) and Pepperoni Rings Loop (Hard).
No Unreal import, so it can be run and checked on its own:  python unreal/Test/Scripts/m3_layout.py
Scripts/build_m3_tunnels.py imports it and turns the plan into the two maps. The numbers are the Design Doc's "Tunnel briefs (M3)", with the tolerances of
Source/TestTests/M3MapChecks.h. Same conventions as t2_layout.py: "x" is where the player (flying cruise from the start) meets an object, in metres;
a ship that drives at speed v along the tunnel is placed (placement distance) at x * (1 - v / cruise), an oncoming one at x * (1 + |v| / cruise).
"""
import math
import random
import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import t2_layout as T

CRUISE = T.CRUISE
SPACING = T.SPACING
SAFE = T.SAFE
END_CLEAR = T.END_CLEAR
LANES = T.LANES
EXTENT = T.EXTENT
AVOID = T.AVOID
SHELL_MARGIN = T.SHELL_MARGIN
placement_distance = T.placement_distance
SHIP_SPEEDS = {"CIVILIAN": (4000, 5000, 6000, 7000, -5000, -6000, 1500, 2500), "CARGO": (3000, 4000, 5000, -4000, 1000, 1500)}
TARGETS = {}   # filled below


# ------------------------------------------------------------------ paths
def _bump_rates(n, turns):
    """Heading change per span (degrees): smooth sin^2 bump over each (start, end, total) turn, so the tunnel has no kinks."""
    rate = [0.0] * n
    for a, b, deg in turns:
        for i in range(a, min(b, n)):
            x = (i - a + 0.5) / (b - a)
            rate[i] += deg * 2.0 * math.sin(math.pi * x) ** 2 / (b - a)
    return rate


def sauce_path():
    """Four long S-bends (+, -, +, - then a short +), two gentle dips, then a straight run to the drop ring. 76 points = 75 spans = 7500 m = 68.2 s."""
    n = 76
    turns = [(5, 15, 95.0), (17, 29, -115.0), (32, 44, 115.0), (47, 58, -100.0), (61, 69, 50.0)]
    rate = _bump_rates(n, turns)
    pts, x, y, z, h = [], 0.0, 0.0, 0.0, 0.0
    for i in range(n):
        pts.append((x, y, z))
        h += math.radians(rate[i])
        pitch = 0.0
        for a, b, amp in [(17, 29, -5.0), (47, 59, -5.0)]:   # two dips: down, then back up
            if a <= i < b:
                pitch += math.radians(amp * math.sin(2.0 * math.pi * (i - a + 0.5) / (b - a)))
        x += SPACING * math.cos(pitch) * math.cos(h)
        y += SPACING * math.cos(pitch) * math.sin(h)
        z += SPACING * math.sin(pitch)
    return pts


def rings_path():
    """A helix that coils about two and a half turns around the gas giant and descends through the ring plane at about 45 percent. 96 points = 95 spans = 9500 m = 86.4 s."""
    n = 96
    first, last = 5, 90                      # straight launch ramp and straight run to the exit bay
    span = last - first
    total_turn = 900.0                       # 2.5 turns
    w = []
    for k in range(span):
        u = (k + 0.5) / span
        ease = min(1.0, u / 0.06, (1.0 - u) / 0.06)             # eases in and out, so no kink
        w.append(max(0.05, ease) * (1.0 + 0.12 * math.sin(2.0 * math.pi * 2.5 * u + 0.6)))   # wide and tight arcs alternate
    s = sum(w)
    rate = [0.0] * n
    for k in range(span):
        rate[first + k] = total_turn * w[k] / s
    pts, x, y, z, h = [], 0.0, 0.0, 0.0, 0.0
    for i in range(n):
        pts.append((x, y, z))
        h += math.radians(rate[i])
        u = i / (n - 1)
        pitch = -5.5 if first <= i < last else 0.0
        pitch -= 3.5 * math.exp(-((u - 0.45) / 0.07) ** 2)      # steeper through the ring plane
        if i >= last:
            pitch = 0.0
        p = math.radians(pitch)
        x += SPACING * math.cos(p) * math.cos(h)
        y += SPACING * math.cos(p) * math.sin(h)
        z += SPACING * math.sin(p)
    return pts


def closest_approach(pts):
    worst = 1.0e12
    for i in range(len(pts)):
        for j in range(i + 5, len(pts)):
            worst = min(worst, math.dist(pts[i], pts[j]))
    return worst


# ------------------------------------------------------------------ the specs
def _profile(length, keys):
    return [(f * length, r) for f, r in keys]


SAUCE = dict(
    name="Sauce Nebula Bypass", length=7500.0 * 100.0, seed=102,
    # 100 m across at the three pinches (30, 56 and 80 percent), 146 m on the long bends.
    profile=_profile(750000.0, [(0.0, 7200), (0.14, 7300), (0.23, 7300), (0.30, 5000), (0.37, 7200), (0.49, 7300), (0.56, 5000), (0.63, 7200), (0.73, 7300), (0.80, 5000), (0.87, 7100), (1.0, 7200)]),
    star_thresholds=[100.0, 300.0, 410.0, 435.0],   # replaced by the calibration, see STAR_THRESHOLDS below
)
RINGS = dict(
    name="Pepperoni Rings Loop", length=9500.0 * 100.0, seed=103,
    # ring-shadow pinches at 30 and 62 percent (100 m minimum), 146 m elsewhere.
    profile=_profile(950000.0, [(0.0, 7200), (0.12, 7300), (0.21, 7300), (0.30, 5000), (0.39, 7300), (0.53, 7400), (0.54, 7400), (0.62, 5000), (0.70, 7300), (0.85, 7200), (1.0, 7200)]),
    star_thresholds=[100.0, 300.0, 410.0, 435.0],
)

# Scores needed for 2, 3, 4 and 5 stars (calibrated with the autopilot, see work/T-102/handoff.md).
STAR_THRESHOLDS = {"sauce": [100.0, 300.0, 380.0, 440.0], "rings": [100.0, 300.0, 380.0, 420.0]}
SCORE_TUNING = {"FastTimeFraction": 0.3}   # the only override the T2 map still has (the other T-077 weights were retired in round 7); everything else keeps the Design Doc default

# Enforcer encounters: (fraction, entry style, side, saucers, cruisers)
SAUCE_ENCOUNTERS = [(0.22, "STAKEOUT", "RIGHT", 2, 0), (0.50, "ON_RAMP", "LEFT", 3, 0), (0.78, "STATION", "RIGHT", 2, 1)]
RINGS_ENCOUNTERS = [(0.15, "STAKEOUT", "RIGHT", 3, 0), (0.37, "STATION", "LEFT", 4, 1), (0.59, "ROADBLOCK", "RIGHT", 3, 2), (0.81, "ON_RAMP", "LEFT", 3, 1)]


class Layout:
    """Collects placements and refuses the ones that break a rule, so the finished list is already valid."""

    def __init__(self, spec):
        self.spec = spec
        self.length = spec["length"]
        self.profile = spec["profile"]
        self.items = []
        self.gates = []
        self.rng = random.Random(spec["seed"])
        self.refused = []

    def radius_at(self, d):
        p = self.profile
        if d <= p[0][0]:
            return p[0][1]
        for (d0, r0), (d1, r1) in zip(p, p[1:]):
            if d <= d1:
                return r0 + (r1 - r0) * (d - d0) / (d1 - d0)
        return p[-1][1]

    def fits(self, kind, d, lane, amp):
        ox, oy = LANES[lane]
        ext = EXTENT[kind]
        dx, dy = (amp, 0.0) if lane in ("TOP", "BOTTOM", "CENTRE") else (0.0, amp)
        for dd in (d - ext, d, d + ext):
            r = self.radius_at(max(0.0, min(self.length, dd)))
            for sgn in (-1.0, 1.0):
                if math.hypot(ox + sgn * dx, oy + sgn * dy) + ext + SHELL_MARGIN > r:
                    return False
        return True

    def why_not(self, it):
        kind, x, lane, speed, amp = it["type"], it["x"], it["lane"], it["speed"], it["amp"]
        x_cm = x * 100.0
        d = placement_distance(x, speed)
        it["d"] = d
        if d < SAFE or x_cm < SAFE:
            return "first 5 s"
        if d > self.length - END_CLEAR or x_cm > self.length - END_CLEAR:
            return "last 150 m"
        if kind in AVOID and (x_cm < 10 * CRUISE or d < 10 * CRUISE):
            return "avoid in first 10 s"
        if kind in AVOID and lane == "BOTTOM":
            return "BOTTOM stays clear"
        if not self.fits(kind, x_cm, lane, amp) or not self.fits(kind, d, lane, amp):
            return "shell fit"
        ox, oy = LANES[lane]
        for q in self.items:
            if q["lane"] == lane and (abs(q["x"] - x) < 36.0 or abs(q["d"] - d) < 1800.0):
                return "same lane too close"
        for g in self.gates:
            gx, gy = LANES[g["lane"]]
            gx += g["off"][0]
            gy += g["off"][1]
            if (abs(g["d"] - x_cm) < 3000.0 or abs(g["d"] - d) < 3000.0) and math.hypot(gx - ox, gy - oy) < 2600.0:
                return "in a gate"
        if kind in AVOID:
            for key, win in (("x", 100.0), ("d", 10000.0)):
                lanes = {q["lane"] for q in self.items if q["type"] in AVOID and abs(q[key] - it[key]) <= win} | {lane}
                if len(lanes) > 3:
                    return "more than 3 lanes blocked"
        return None

    def add(self, kind, x, lane, speed=0.0, amp=0.0, must=False):
        it = dict(type=kind, x=float(x), lane=lane, speed=float(speed), amp=float(amp))
        why = self.why_not(it)
        if why:
            if must:
                raise AssertionError(f"{self.spec['name']}: could not place {it}: {why}")
            return False
        self.items.append(it)
        return True

    def gate_chain(self, start_m, spacing_m, pattern):
        for k, (lane, off) in enumerate(pattern):
            self.gates.append(dict(d=(start_m + spacing_m * k) * 100.0, lane=lane, off=(float(off[0]), float(off[1]))))

    def count(self, kind):
        return sum(1 for i in self.items if i["type"] == kind)

    def destructible(self):
        return sum(1 for i in self.items if i["type"] not in AVOID)

    def bucket(self, f0, f1):
        return sum(1 for i in self.items if f0 * self.length <= i["d"] < f1 * self.length + (1 if f1 >= 1.0 else 0))

    def fill(self, name, f0, f1, target, weights, clusters=(), cluster_share=0.45, tries=40000, avoid_lane_free=None):
        """Adds destructible traffic whose PLACEMENT lies in [f0, f1) of the tunnel until the bucket holds `target` placements (the tests count by placement)."""
        rng = self.rng
        kinds = [k for k, _ in weights]
        wts = [w for _, w in weights]
        n = 0
        while self.bucket(f0, f1) < target and n < tries:
            n += 1
            if clusters and rng.random() < cluster_share:
                c0, c1 = rng.choice(clusters)
                d = rng.uniform(c0, c1) * 100.0
            else:
                d = rng.uniform(f0 * self.length, f1 * self.length)
            if not (f0 * self.length <= d < f1 * self.length):
                continue
            kind = rng.choices(kinds, wts)[0]
            lane = rng.choice(["LEFT", "RIGHT", "TOP", "BOTTOM", "CENTRE", "LEFT", "RIGHT", "CENTRE"])
            speed, amp = 0.0, 0.0
            if kind in SHIP_SPEEDS:
                speed = rng.choice(SHIP_SPEEDS[kind])
            elif rng.random() < 0.35:
                amp = rng.choice([500.0, 600.0])
            # x = where the player meets it, from the placement
            if speed > 0:
                x = d / 100.0 / (1.0 - speed / CRUISE)
            elif speed < 0:
                x = d / 100.0 / (1.0 + abs(speed) / CRUISE)
            else:
                x = d / 100.0
            if avoid_lane_free and avoid_lane_free(kind, lane, x):
                continue
            self.add(kind, x, lane, speed, amp)
        if self.bucket(f0, f1) < target:
            print(f"  fill {name}: only {self.bucket(f0, f1)} of {target}")


def build_sauce():
    s = Layout(SAUCE)
    L = s.length
    # ---- avoid-only: 10 star cruisers (stripes, slow, never BOTTOM) and 5 large asteroids.
    s.add("STAR_CRUISER", 1250, "TOP", 800, must=True)        # the one opening cruiser, 16.7 percent, to teach what they are
    for x, lane, v in [(1600, "LEFT", 2000), (1630, "RIGHT", 2000),    # alley 1 (about 20 percent): a pair, centre gap
                       (3250, "RIGHT", 3000),                          # the first cruiser wall, in front of chain 2
                       (3375, "LEFT", 3000), (3405, "TOP", 3000),      # alley 2 (45 percent)
                       (5250, "TOP", 3000), (5280, "RIGHT", 3000),     # alley 3 (70 percent)
                       (5700, "LEFT", 3000), (6600, "RIGHT", 3000)]:   # the finale's walls
        s.add("STAR_CRUISER", x, lane, v, must=True)
    for x, lane in [(2300, "RIGHT"), (2950, "LEFT"), (4150, "TOP"), (4700, "RIGHT"), (6250, "LEFT")]:
        s.add("LARGE_ASTEROID", x, lane, must=True)
    # ---- gate chains (each gate is offset from the last by a lane or a height): 5 at 12, 5 at 40, 6 at 66 percent. Spacing 330 to 360 m.
    s.gate_chain(900, 330, [("CENTRE", (0, 0)), ("RIGHT", (0, 0)), ("TOP", (0, 0)), ("CENTRE", (-900, 0)), ("LEFT", (0, 0))])
    s.gate_chain(3000, 330, [("TOP", (0, 0)), ("LEFT", (0, 0)), ("BOTTOM", (0, 0)), ("RIGHT", (0, 0)), ("CENTRE", (900, 0))])
    s.gate_chain(4950, 360, [("CENTRE", (0, 0)), ("TOP", (-700, 0)), ("BOTTOM", (0, 0)), ("LEFT", (0, 0)), ("TOP", (700, 0)), ("RIGHT", (0, 0))])
    # ---- destructible traffic, counted by placement: opening 0-20 percent, middle 20-80, finale 80-100. Debris, rocks, civilians and cargo; dense fields in the middle.
    mix = [("SMALL_DEBRIS", 36), ("MEDIUM_ASTEROID", 22), ("CIVILIAN", 30), ("CARGO", 12)]
    s.fill("opening", 0.0, 0.2, 22, mix)
    s.fill("middle", 0.2, 0.8, 138, mix, clusters=[(1700, 2200), (2900, 3500), (3900, 4300), (4700, 5300), (5800, 6300), (6700, 7100)])
    s.fill("finale", 0.8, 1.0, 44, [("SMALL_DEBRIS", 40), ("MEDIUM_ASTEROID", 25), ("CIVILIAN", 25), ("CARGO", 22)], clusters=[(6200, 6700), (6800, 7100)])
    return s


def build_rings():
    s = Layout(RINGS)
    # ---- avoid-only: 6 star cruisers and 11 ring boulders (static, striped large asteroids). BOTTOM never holds one.
    for x, lane, v in [(1700, "TOP", 2000), (3650, "RIGHT", 3000), (5000, "LEFT", 3000), (6700, "TOP", 2000), (7600, "RIGHT", 2000), (8100, "LEFT", 1500)]:
        s.add("STAR_CRUISER", x, lane, v, must=True)
    for x, lane in [(1500, "RIGHT"), (2050, "LEFT"), (2700, "TOP"), (3350, "RIGHT"), (5450, "LEFT"), (5750, "TOP"), (6250, "RIGHT"), (6950, "LEFT"), (7450, "TOP"), (7900, "RIGHT"), (8400, "LEFT")]:
        s.add("LARGE_ASTEROID", x, lane, must=True)
    # ---- gate chains: 5, 6, 6, 5, 4 = 26 gates, about 305 m apart, each offset from the last. Starts at 6, 25, 48, 70 and 89 percent.
    off = (0, 0)
    ring_lanes = ["CENTRE", "RIGHT", "TOP", "LEFT", "BOTTOM", "CENTRE"]
    for start, n, shift in [(580, 5, 0), (2395, 6, 2), (4512, 6, 4), (6630, 5, 1), (8445, 4, 3)]:
        pattern = []
        for k in range(n):
            lane = ring_lanes[(k + shift) % 5]
            o = (700 if k % 3 == 2 else 0, 0)
            pattern.append((lane, o))
        s.gate_chain(start, 303, pattern)
    # ---- the ring crossing (42 to 50 percent): 24 spinning pepperoni rocks across four lanes, with the BOTTOM lane left clear.
    k = 0
    x = 4010.0
    while x < 4730.0:
        s.add("MEDIUM_ASTEROID", x, ["LEFT", "TOP", "RIGHT", "CENTRE"][k % 4], 0.0, 600.0 if k % 2 == 0 else 0.0)
        k += 1
        x += 30.0
    # ---- destructible traffic by placement: opening 2.6, middle 5.0, finale 4.0 per 100 m. No rock in the BOTTOM lane during the crossing.
    def no_crossing_bottom(kind, lane, x):
        return lane == "BOTTOM" and kind == "MEDIUM_ASTEROID" and 0.41 * s.length <= x * 100.0 <= 0.51 * s.length
    mix = [("SMALL_DEBRIS", 34), ("MEDIUM_ASTEROID", 22), ("CIVILIAN", 28), ("CARGO", 14)]
    s.fill("opening", 0.0, 0.2, 47, mix, avoid_lane_free=no_crossing_bottom)
    s.fill("middle", 0.2, 0.8, 270, mix, clusters=[(2000, 2700), (3300, 3950), (4800, 5300), (5950, 6600), (6600, 7000), (7100, 7500)], avoid_lane_free=no_crossing_bottom)
    s.fill("finale", 0.8, 1.0, 74, [("SMALL_DEBRIS", 40), ("MEDIUM_ASTEROID", 25), ("CIVILIAN", 22), ("CARGO", 18)], clusters=[(7650, 8100), (8200, 8600)], avoid_lane_free=no_crossing_bottom)
    return s


# ------------------------------------------------------------------ the same checks the tests make (M3MapChecks.h), on the plan
def verify(layout, pts, label, par_range, ranges):
    ok = True

    def check(name, cond, info=""):
        nonlocal ok
        if not cond:
            ok = False
        print(f"  [{'ok' if cond else 'FAIL'}] {name} {info}")

    L = layout.length
    n = len(layout.items)
    hundreds = L / 10000.0
    par = L / CRUISE
    check("par", par_range[0] <= par <= par_range[1], f"{par:.1f}")
    check("avg density", ranges["avg"][0] <= n / hundreds <= ranges["avg"][1], f"{n / hundreds:.2f} ({n})")
    for nm, f0, f1 in (("open", 0, 0.2), ("mid", 0.2, 0.8), ("fin", 0.8, 1.0)):
        c = layout.bucket(f0, f1)
        dens = c / max(1.0, (f1 - f0) * L / 10000.0)
        lo, hi = ranges[nm]
        check(nm, lo <= dens <= hi, f"{dens:.2f} ({c})")
    de = layout.destructible()
    check("destructible", ranges["destr"][0] <= de <= ranges["destr"][1], str(de))
    check("cruisers", ranges["cruiser"][0] <= layout.count("STAR_CRUISER") <= ranges["cruiser"][1], str(layout.count("STAR_CRUISER")))
    check("large", ranges["large"][0] <= layout.count("LARGE_ASTEROID") <= ranges["large"][1], str(layout.count("LARGE_ASTEROID")))
    lanes = {i["lane"] for i in layout.items}
    check("all 5 lanes", len(lanes) == 5)
    types = {i["type"] for i in layout.items}
    check("types present", {"CIVILIAN", "CARGO", "SMALL_DEBRIS", "MEDIUM_ASTEROID"} <= types)
    # gates
    gs = sorted(layout.gates, key=lambda g: g["d"])
    chains, run = [], []
    for g in gs:
        if run and g["d"] - run[-1]["d"] > 60000.0:
            chains.append(run)
            run = []
        run.append(g)
    chains.append(run)
    check("chains", [len(c) for c in chains] == ranges["chains"], str([len(c) for c in chains]))
    for c, f in zip(chains, ranges["chain_frac"]):
        check("chain start", abs(c[0]["d"] / L - f) <= 0.04, f"{c[0]['d'] / L:.3f} vs {f}")
    for c in chains:
        for a, b in zip(c, c[1:]):
            pa = (LANES[a["lane"]][0] + a["off"][0], LANES[a["lane"]][1] + a["off"][1])
            pb = (LANES[b["lane"]][0] + b["off"][0], LANES[b["lane"]][1] + b["off"][1])
            check("gate gap", 30000 <= b["d"] - a["d"] <= 55000 and math.dist(pa, pb) >= 1200, "")
    check("gate lanes", len({g["lane"] for g in gs}) >= 4)
    return ok


def main():
    sp = sauce_path()
    rp = rings_path()
    print("Sauce closest approach", round(closest_approach(sp) / 100.0), "m;", "Rings", round(closest_approach(rp) / 100.0), "m")
    s = build_sauce()
    print(f"Sauce: {len(s.items)} placements, {len(s.gates)} gates")
    verify(s, sp, "sauce", (64.0, 72.0), dict(avg=(2.5, 3.5), open=(0.8, 2.5), mid=(2.7, 4.3), fin=(2.3, 3.7), destr=(170, 230), cruiser=(8, 12), large=(4, 6),
                                              chains=[5, 5, 6], chain_frac=[0.12, 0.40, 0.68]))
    r = build_rings()
    print(f"Rings: {len(r.items)} placements, {len(r.gates)} gates")
    verify(r, rp, "rings", (78.0, 88.0), dict(avg=(3.8, 5.2), open=(1.8, 3.4), mid=(4.2, 5.8), fin=(3.3, 4.8), destr=(330, 430), cruiser=(5, 7), large=(10, 12),
                                              chains=[5, 6, 6, 5, 4], chain_frac=[0.10, 0.28, 0.50, 0.68, 0.88]))


if __name__ == "__main__":
    main()
