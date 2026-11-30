"""Sky dome (T-120): a large inverted sphere in sun-faded teal with flat painted cream clouds and a soft planet and moon.

SM_Sky_Dome: radius 3000 m, origin at the centre (the game centres it on the camera / tunnel), faces point inward (the camera sits inside).
No texture: every cloud, shade band and planet patch is flat-coloured geometry laid just inside the sphere (1 percent steps),
so it needs only flat unlit material slots (M_Sky_*), no gradients. Sky is three flat latitude bands of teal, kept bright.
"""
import math
import os
import random
import sys

import bmesh

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from t107_lib import *  # noqa: E402,F401,F403

clean_scene()
R = 3000.0

mat("M_Sky_Top", "#78A8AC")
mat("M_Sky_Mid", "#86B4B4")
mat("M_Sky_Low", "#93BDB8")
mat("M_Sky_Cloud", "#F0E8CC")
mat("M_Sky_CloudShade", "#D9D0A8")
mat("M_Sky_Planet", "#A6C3A8")
mat("M_Sky_PlanetLand", "#7DA38E")
mat("M_Sky_PlanetShade", "#8AAC9A")
mat("M_Sky_Moon", "#EDE6CC")
mat("M_Sky_MoonPit", "#D6CFAE")

b = B("SM_Sky_Dome")


def dirv(az, el, rad):
    a, e = math.radians(az), math.radians(el)
    return (rad * math.cos(e) * math.sin(a), rad * math.cos(e) * math.cos(a), rad * math.sin(e))


# ---- base sphere: 3 flat latitude bands
SEGS, RINGS = 48, 24
rows = []
for i in range(RINGS + 1):
    el = -90 + 180 * i / RINGS
    rows.append([b.bm.verts.new(dirv(360 * j / SEGS, el, R)) for j in range(SEGS)] if 0 < i < RINGS else [b.bm.verts.new(dirv(0, el, R))] * SEGS)
for i in range(RINGS):
    el_mid = -90 + 180 * (i + 0.5) / RINGS
    m = "M_Sky_Top" if el_mid > 25 else ("M_Sky_Mid" if el_mid > -20 else "M_Sky_Low")
    for j in range(SEGS):
        j2 = (j + 1) % SEGS
        # counter-clockwise seen from the centre = normals point inward
        b._face([rows[i][j], rows[i][j2], rows[i + 1][j2], rows[i + 1][j]], m)


# ---- patches: polygon in the tangent plane (x right, y up, in metres at radius R) projected onto the sphere at a given depth
def patch(az, el, pts, depth, m, scale=1.0, fan=False):
    rad = R * (1.0 - depth)
    out = []
    for (x, y) in pts:
        a = az + math.degrees(x * scale / R) / max(0.2, math.cos(math.radians(el)))
        e = el + math.degrees(y * scale / R)
        out.append(b.bm.verts.new(dirv(a, e, rad)))
    # counter-clockwise seen from the centre = inward-facing. A fan from a centre vertex kept on the sphere stops big flat
    # polygons from sagging below the sphere (which would hide them behind the layers under them).
    if fan:
        cx = sum(x for x, _ in pts) / len(pts)
        cy = sum(y for _, y in pts) / len(pts)
        c = b.bm.verts.new(dirv(az + math.degrees(cx * scale / R) / max(0.2, math.cos(math.radians(el))), el + math.degrees(cy * scale / R), rad))
        for i in range(len(out)):
            b._face([c, out[i], out[(i + 1) % len(out)]], m)
        return
    b._face(out, m, rev=False)


def ellipse(rx, ry, n=24, cx=0.0, cy=0.0, a0=0, a1=360):
    return [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * k / n)), cy + ry * math.sin(math.radians(a0 + (a1 - a0) * k / n))) for k in range(n + 1)]


def cloud_poly(w, h, rng):
    """Flat-bottomed cloud: bumpy top made of overlapping lobes, straight bottom."""
    lobes = rng.randint(3, 5)
    xs = sorted(rng.uniform(-w / 2 * 0.7, w / 2 * 0.7) for _ in range(lobes))
    xs[0], xs[-1] = -w / 2 * 0.78, w / 2 * 0.78
    top = []
    for k in range(0, 41):
        x = -w / 2 + w * k / 40
        y = 0.0
        for lx in xs:
            r = h * (0.55 + 0.35 * math.sin(lx * 0.013))
            dx = (x - lx) / r
            if abs(dx) < 1:
                y = max(y, h * 0.8 * math.sqrt(1 - dx * dx) * (0.8 + 0.2 * math.cos(lx * 0.01)))
        top.append((x, y))
    # trim to the contour: ends sit on the base line
    pts = [(-w / 2, 0.0)] + top[1:-1] + [(w / 2, 0.0)]
    return pts


rng = random.Random(7)
# clouds: (azimuth, elevation, width m at R, height m)
CLOUDS = [(-150, 18, 520, 110), (-118, 38, 380, 85), (-95, -8, 560, 120), (-62, 52, 420, 95), (-35, 14, 330, 80),
          (-8, 62, 480, 100), (22, 30, 560, 115), (52, -12, 420, 90), (78, 46, 520, 110), (110, 8, 440, 95),
          (140, 34, 360, 80), (165, -20, 520, 105), (180, 58, 400, 90), (-170, -35, 480, 100), (95, -45, 520, 105),
          (-60, -40, 440, 95), (10, -50, 500, 105), (35, 70, 360, 80), (-130, 70, 400, 85), (130, -58, 420, 90)]
for (az, el, w, h) in CLOUDS:
    w, h = w * 2.0, h * 3.0
    lobes = rng.randint(4, 6)
    for li in range(lobes):
        t = (li + 0.5) / lobes
        cx = -w / 2 * 0.8 + w * 0.8 * t + rng.uniform(-0.04, 0.04) * w
        mid = 1.0 - abs(t - 0.5) * 1.3
        rx = w * rng.uniform(0.11, 0.17)
        ry = h * mid * rng.uniform(0.7, 1.0)
        patch(az, el, ellipse(rx, ry, 14, cx, h * 0.12, 0, 180), 0.012 + 0.0004 * li, "M_Sky_Cloud")
    base = [(-w / 2 * 0.95, 0.0), (w / 2 * 0.95, 0.0), (w / 2 * 0.95, h * 0.3), (-w / 2 * 0.95, h * 0.3)]
    patch(az, el, [(x, y + h * 0.0) for x, y in base], 0.0128, "M_Sky_Cloud")
    shade = [(-w / 2 * 0.95, 0.0), (w / 2 * 0.95, 0.0), (w / 2 * 0.95, h * 0.14), (-w / 2 * 0.95, h * 0.14)]
    patch(az, el, shade, 0.016, "M_Sky_CloudShade")

# ---- planet: big, soft, upper right, with flat continents and a crescent shade
paz, pel, pr = 48, 36, 700.0
patch(paz, pel, ellipse(pr, pr, 36)[:-1], 0.02, "M_Sky_Planet", fan=True)
for (dx, dy, rx, ry, rot) in ((-190, 130, 250, 150, 0), (150, -110, 280, 190, 0), (-40, -260, 190, 105, 0), (230, 260, 150, 95, 0)):
    land = [(dx + rx * math.cos(math.radians(a)) * (1 + 0.15 * math.sin(3 * math.radians(a))), dy + ry * math.sin(math.radians(a))) for a in range(0, 360, 20)]
    land = [(x, y) for x, y in land if x * x + y * y < (pr * 0.93) ** 2]
    patch(paz, pel, land, 0.04, "M_Sky_PlanetLand", fan=True)
crescent = ellipse(pr, pr, 18, 0, 0, 100, 280) + ellipse(pr * 0.78, pr, 18, 0, 0, 280, 100)[::-1][:0]
crescent = [(pr * math.cos(math.radians(a)), pr * math.sin(math.radians(a))) for a in range(100, 281, 10)] + \
           [(pr * 0.74 * math.cos(math.radians(a)), pr * math.sin(math.radians(a))) for a in range(280, 99, -10)]
patch(paz, pel, crescent, 0.06, "M_Sky_PlanetShade")

# ---- small moon, lower left
maz, mel, mr = -75, 20, 180.0
patch(maz, mel, ellipse(mr, mr, 24)[:-1], 0.02, "M_Sky_Moon", fan=True)
for (dx, dy, r) in ((-53, 42, 34), (53, -32, 46), (-10, -75, 21)):
    patch(maz, mel, ellipse(r, r, 10, dx, dy)[:-1], 0.04, "M_Sky_MoonPit", fan=True)

o = b.build()
print("STUDIO:", o.name, tri_count(o), "tris")
