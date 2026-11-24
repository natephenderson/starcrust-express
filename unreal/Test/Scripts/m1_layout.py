"""Pure-Python layout data for M1_Greybox (no Unreal imports), shared by build_m1_greybox.py and its self-check.

Coordinates are cm. +X is the general flight direction, Z is up. Full 3D layout per the Design Doc, Level design rules:
three height bands (low / middle / high), every shop-to-customer leg climbs or dives at least a quarter of its length,
the next shop is 15 to 40 s of cruise from the last drop and at a different height, and the benchmark order (0) keeps the
warp shortcut that beats the safe route.
"""
import math
import random

CRUISE = 3000.0  # layout reference speed (pacing, par times, tiers): unchanged for now (T-042 did not re-tune the layout)
TOP_SPEED = 5500.0  # throttle top speed: the timer formula's base speed since T-042
GRACE = 10.0
WARP_DIST = 80000.0
WARP_SEC = 1.2


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def add(a, b):
    return tuple(x + y for x, y in zip(a, b))


def mul(a, k):
    return tuple(x * k for x in a)


def norm(a):
    return math.sqrt(sum(x * x for x in a))


def unit(a):
    n = norm(a)
    return tuple(x / n for x in a)


def dist(a, b):
    return norm(sub(a, b))


def path_len(pts):
    return sum(dist(pts[i - 1], pts[i]) for i in range(1, len(pts)))


DOCK = (0.0, 0.0, 0.0)

# Shops (hatch centres) and customers. Heights: S1 low, S2 mid, S3 high, S4 mid (underside hatch, come up from below).
SHOPS = {
    "Shop_Crater": (45000.0, 0.0, -28000.0),
    "Shop_Orbit": (290000.0, -50000.0, 4000.0),
    "Shop_Skyline": (290000.0, 120000.0, 16000.0),
    "Shop_Cellar": (120000.0, 150000.0, -4000.0),
}
CUSTOMERS = {
    "Cust_Pennant": (240000.0, 10000.0, 28000.0),
    "Cust_Basin": (350000.0, 60000.0, -30000.0),
    "Cust_Gully": (190000.0, 190000.0, -22000.0),
    "Cust_Spire": (30000.0, 80000.0, 30000.0),
}
# (shop, customer, fare). Order 0 is the benchmark with the Route_* waypoints.
ORDERS = [
    ("Shop_Crater", "Cust_Pennant", 100),
    ("Shop_Orbit", "Cust_Basin", 200),
    ("Shop_Skyline", "Cust_Gully", 400),
    ("Shop_Cellar", "Cust_Spire", 200),
]

# ---- Order 0 geometry: shop hatch -> customer, with a rock cluster on the direct line.
S0 = SHOPS[ORDERS[0][0]]
C0 = CUSTOMERS[ORDERS[0][1]]
LEG0 = dist(S0, C0)
U0 = unit(sub(C0, S0))


def along(d):
    return add(S0, mul(U0, d))


# Lateral (horizontal, perpendicular to the leg) direction used for the safe detour.
LAT = unit((-U0[1], U0[0], 0.0))
CLUSTER_AT = 95000.0
CLUSTER_RADIUS = 22000.0
DETOUR = 38000.0
WARP_ENTRY = along(40000.0)
WARP_EXIT = along(40000.0 + WARP_DIST)
SAFE = [add(along(70000.0), mul(LAT, DETOUR)), add(along(125000.0), mul(LAT, DETOUR))]

SAFE_LEN = path_len([S0] + SAFE + [C0])
WARP_REST = dist(S0, WARP_ENTRY) + dist(WARP_EXIT, C0)
SAFE_SEC = SAFE_LEN / CRUISE
WARP_SEC_TOTAL = WARP_REST / CRUISE + WARP_SEC
TIMER0 = SAFE_LEN / TOP_SPEED + GRACE


def order_specs():
    """[(shop, customer, fare, timer_sec, pickup_par_sec)]"""
    out = []
    called = DOCK
    for i, (s, c, fare) in enumerate(ORDERS):
        sp, cp = SHOPS[s], CUSTOMERS[c]
        if i == 0:
            timer = TIMER0
        else:
            timer = dist(sp, cp) * 1.12 / TOP_SPEED + GRACE
        par = math.ceil(dist(called, sp) * 1.35 / CRUISE)
        out.append((s, c, fare, round(timer, 2), float(par)))
        called = cp
    return out


def hatch_normals():
    """Forward vector of each shop: the way the ship is meant to cross the hatch."""
    out = {}
    for s, c, _ in ORDERS:
        out[s] = unit(sub(CUSTOMERS[c], SHOPS[s]))
    # The underside shop: its hatch faces up (come up from below) with a lean towards its customer.
    s, c, _ = ORDERS[3]
    lean = unit(sub(CUSTOMERS[c], SHOPS[s]))
    out[s] = unit((lean[0] * 0.34, lean[1] * 0.34, 0.94))
    return out


# ---- Power-ups: one Warp Drive charge on the approach of every leg, on the line, 40 km after the shop.
def pickups():
    out = [("WarpPickup_0", WARP_ENTRY)]
    for s, c, _ in ORDERS[1:]:
        sp, cp = SHOPS[s], CUSTOMERS[c]
        out.append(("WarpPickup_" + s, add(sp, mul(unit(sub(cp, sp)), 30000.0))))
    # Shop-approach shortcuts: a charge before the first shop, and one on the way to Cellar from Gully.
    out.append(("WarpPickup_Approach", (20000.0, -9000.0, -12000.0)))
    out.append(("WarpPickup_High", (252000.0, -4000.0, 22000.0)))
    return out


# ---- Pepperoni Rings (Design Doc: chains 90 to 130 m apart, all three height bands, a few slightly off the line).
RING_SPACING = 11000.0
# (order index, fraction along shop -> customer, rings in the chain, [(lateral, vertical) offset in cm per ring]).
RING_CHAINS = [
    (0, 0.20, 3, [(0, 0), (0, 0), (2200, 800)]),          # low, leaving the first shop
    (0, 0.80, 3, [(0, 0), (-2200, 1000), (0, 0)]),        # high, the climb into the Pennant flagpole
    (1, 0.30, 3, [(0, 0), (0, 0), (0, 0)]),               # middle, the long run out of Hover Hut
    (1, 0.75, 3, [(0, 0), (1800, -1200), (0, 0)]),        # low, the dive into the basin
    (2, 0.50, 3, [(0, 0), (-1500, 0), (0, 1500)]),        # middle, across the skyline
    (3, 0.70, 3, [(0, 0), (0, 0), (2000, 0)]),            # high, the climb to the spire
]


def rings():
    """[(name, centre, forward unit)] ring chains laid along each order leg; the ring faces the way the ship flies."""
    out = []
    for oi, t, n, offs in RING_CHAINS:
        s, c, _ = ORDERS[oi]
        a, b = SHOPS[s], CUSTOMERS[c]
        u = unit(sub(b, a))
        lat = unit((-u[1], u[0], 0.0))
        centre = add(a, mul(sub(b, a), t))
        for k in range(n):
            d = (k - (n - 1) / 2.0) * RING_SPACING
            lo, vo = offs[k]
            p = add(add(add(centre, mul(u, d)), mul(lat, lo)), (0.0, 0.0, vo))
            out.append((f"Ring_{oi}_{int(t * 100):02d}_{k}", p, u))
    return out


def hazards(seed=1337):
    """Rock list [(centre, radius)]: the cluster on leg 0 plus layered belts at several heights."""
    rng = random.Random(seed)
    rocks = []
    # Three big blockers on the direct line, then a scatter around it.
    for d, r in ((72000.0, 7000.0), (96000.0, 8200.0), (120000.0, 7000.0)):
        rocks.append((along(d), r))
    keep = [(p, r) for p, r in rocks]
    tries = 0
    while len(rocks) < 18 and tries < 5000:
        tries += 1
        centre = add(along(CLUSTER_AT + rng.uniform(-24000, 24000)), (rng.uniform(-14000, 14000), rng.uniform(-14000, 14000), rng.uniform(-14000, 14000)))
        r = rng.uniform(2200, 4600)
        # keep clear of the safe detour corridor and the warp pickup
        if dist(centre, along(CLUSTER_AT)) > CLUSTER_RADIUS - r:
            continue
        if any(dist(centre, c) < r + cr + 1800 for c, cr in rocks):
            continue
        rocks.append((centre, r))
    # Layered belts: a low sheet, a middle sheet and a high sheet, each with a gap, spread across the zone.
    belts = [(-26000.0, 11), (-12000.0, 0), (2000.0, 0), (12000.0, 0), (24000.0, 11)]
    fixed = [(S0, 9000.0), (C0, 9000.0)] + [(p, 9000.0) for p in SHOPS.values()] + [(p, 9000.0) for p in CUSTOMERS.values()] + [(DOCK, 9000.0)]
    tries = 0
    target = {"low": 12, "mid": 12, "high": 12}
    counts = {"low": 0, "mid": 0, "high": 0}
    zs = [p[2] for p in list(SHOPS.values()) + list(CUSTOMERS.values())]
    zmin, zmax = min(zs) - 4000.0, max(zs) + 4000.0
    span = zmax - zmin

    def band_of(z):
        return min(2, max(0, int((z - zmin) / span * 3)))

    for r_, c_ in rocks:
        counts[("low", "mid", "high")[band_of(r_[2])]] += 1
    names = ("low", "mid", "high")
    lines = [(DOCK, S0), (S0, C0)]
    legs = []
    called = DOCK
    for s, c, _ in ORDERS:
        legs.append((called, SHOPS[s]))
        legs.append((SHOPS[s], CUSTOMERS[c]))
        called = CUSTOMERS[c]

    def clear_of_legs(p, r):
        for a, b in legs[2:]:   # legs after the benchmark's: keep a straight line mostly clear (rocks sit beside it)
            ab = sub(b, a)
            t = max(0.0, min(1.0, sum(x * y for x, y in zip(sub(p, a), ab)) / sum(x * x for x in ab)))
            q = add(a, mul(ab, t))
            if dist(p, q) < r + 4500:
                return False
        return True

    while tries < 20000 and min(counts.values()) < 12:
        tries += 1
        b = min(counts, key=counts.get)
        bi = names.index(b)
        z = zmin + span * (bi + rng.uniform(0.08, 0.92)) / 3.0
        centre = (rng.uniform(40000, 380000), rng.uniform(-60000, 220000), z)
        r = rng.uniform(1800, 4400)
        if any(dist(centre, p) < 14000 + r for p, _ in fixed):
            continue
        if any(dist(centre, c) < r + cr + 1500 for c, cr in rocks):
            continue
        if dist(centre, along(CLUSTER_AT)) < CLUSTER_RADIUS + 12000:
            continue
        if not clear_of_legs(centre, r):
            continue
        if any(dist(centre, p) < 9000 for _, p in pickups()):
            continue
        rocks.append((centre, r))
        counts[b] += 1
    return rocks


if __name__ == "__main__":
    specs = order_specs()
    print("LEG0", LEG0, "SAFE_LEN", SAFE_LEN, "safe_s", SAFE_SEC, "warp_s", WARP_SEC_TOTAL, "timer", TIMER0)
    print("saving", (SAFE_SEC - WARP_SEC_TOTAL) / SAFE_SEC, "warp remaining", 1 - WARP_SEC_TOTAL / TIMER0, "safe remaining", 1 - SAFE_SEC / TIMER0)
    print("warp seg", dist(WARP_ENTRY, WARP_EXIT))
    for s in specs:
        print(s)
    called = DOCK
    for i, (s, c, _) in enumerate(ORDERS):
        sp, cp = SHOPS[s], CUSTOMERS[c]
        v = abs(cp[2] - sp[2])
        d = dist(sp, cp)
        print(i, s, "->", c, "dist", round(d), "vertical", round(v), "ratio", round(v / d, 3), "| from called", round(dist(called, sp) / CRUISE, 1), "s dZ", round(abs(sp[2] - called[2])))
        called = cp
    zs = []
    for p in list(SHOPS.values()) + list(CUSTOMERS.values()) + [p for _, p in pickups()] + [c for c, _ in hazards()]:
        zs.append(p[2])
    zmin, zmax = min(zs), max(zs)

    def band(z):
        return min(2, max(0, int((z - zmin) / (zmax - zmin) * 3)))

    def counts(pts):
        c = [0, 0, 0]
        for p in pts:
            c[band(p[2])] += 1
        return c

    rs = rings()
    print("rings", len(rs), "bands", counts([p for _, p, _ in rs]))
    rocks = hazards()
    for name, p, _ in rs:
        near = min(dist(p, c) - r for c, r in rocks)
        if near < 2500:
            print("ROCK CLEARANCE", name, near)
    print("span", zmax - zmin, "shops", counts(SHOPS.values()), "customers", counts(CUSTOMERS.values()),
          "powerups", counts([p for _, p in pickups()]), "hazards", counts([c for c, _ in hazards()]))
