"""Sign and billboard kit (T-120). Flat-shaded, hand-painted flat colour as material slots, no outlines, no readable words.

Pivot = the wall-mount point: origin at the centre of the mounting bracket on the wall plane (y = 0, z = middle of the sign).
The sign face points +Y (away from the wall, into the tunnel); Unreal yaws each piece about Z to angle it toward the road.
Scale: built for the 60 m reference tunnel radius (billboards 28 x 22 m, banners 7 x 26 m, arrows 18 x 12 m).
  SM_Sign_Banner_A/B/C   vertical glyph banners (red / orange / yellow)
  SM_Sign_Arrow_L/R/Bent angled arrow signs (rolled about the mount)
  SM_Sign_Shop_A/B/C     boxy shop signs with alien glyph bands
  SM_Sign_Star           round star-badge sign
  SM_Billboard_Plorzod_A/B/C  Peppy Plorzod mascot: smiling pizza face on a weathered cream board
  SM_Kiosk               shopfront with a striped awning (origin: back centre of the base)
"""
import math
import os
import random
import sys

import bmesh
from mathutils import Matrix

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from t107_lib import *  # noqa: E402,F401,F403

clean_scene()

PAL = {
    "Red": "#D6392B", "RedDark": "#A82A20", "Orange": "#EE7B22", "OrangeDark": "#C9611A", "Yellow": "#F2C230",
    "YellowDark": "#C9A026", "Cream": "#E4D9B2", "CreamShade": "#CFC398", "Grime": "#BDB083", "Dirt": "#6B5A44",
    "Olive": "#6E6F3C", "Khaki": "#8A8456", "Slate": "#3E4B4C", "Brown": "#3A2A22", "Teal": "#3F7F7A", "TealDark": "#2F6460",
    "Crust": "#D9893A", "Cheese": "#F2C65A", "Pepperoni": "#C8392B", "Teeth": "#F4F1E8", "Tongue": "#D6495B", "Cheek": "#E58A55",
    "Body": "#DD6E2A", "BodyDark": "#B4551E",
}
for k, v in PAL.items():
    mat("M_Sign_" + k, v)


def M(k):
    return "M_Sign_" + k


# ---------------------------------------------------------------- helpers
def board(b, pts, y, d, m, z=0.0, x=0.0):
    b.prism(pts, "XZ", d, m, c=(x, y + d / 2, z))


def rect(w, h, ch=0.0):
    x, z = w / 2, h / 2
    if ch <= 0:
        return [(-x, -z), (x, -z), (x, z), (-x, z)]
    return [(-x + ch, -z), (x - ch, -z), (x, -z + ch), (x, z - ch), (x - ch, z), (-x + ch, z), (-x, z - ch), (-x, -z + ch)]


def disc(r, n=20, cx=0.0, cz=0.0):
    return [(cx + r * math.cos(2 * math.pi * i / n), cz + r * math.sin(2 * math.pi * i / n)) for i in range(n)]


def arc_band(r_out, r_in, a0, a1, n=8):
    ang = [math.radians(a0 + (a1 - a0) * i / n) for i in range(n + 1)]
    return [(r_out * math.cos(a), r_out * math.sin(a)) for a in ang] + [(r_in * math.cos(a), r_in * math.sin(a)) for a in reversed(ang)]


def stroke(b, p0, p1, w, y, d, m):
    dx, dz = p1[0] - p0[0], p1[1] - p0[1]
    ln = math.hypot(dx, dz) + w * 0.5
    b.box(((p0[0] + p1[0]) / 2, y + d / 2, (p0[1] + p1[1]) / 2), (ln, d, w), m, rot=(0, -math.degrees(math.atan2(dz, dx)), 0))


def glyph(b, cx, cz, gw, gh, seed, y, m, sw=None, d=0.3):
    """Abstract alien glyph: 3-4 strokes between nodes of a 2 x 3 grid, plus sometimes a dot. Invented, never a letter."""
    rng = random.Random(seed)
    sw = sw or gw * 0.16
    nodes = [(cx + sx * gw / 2, cz + sz * gh / 2) for sx in (-1, 1) for sz in (-1, 0, 1)]
    used = set()
    for _ in range(rng.choice((3, 4, 4))):
        for _try in range(10):
            a, c = rng.sample(range(6), 2)
            if (a, c) not in used and (c, a) not in used:
                used.add((a, c))
                stroke(b, nodes[a], nodes[c], sw, y, d, m)
                break
    if rng.random() < 0.6:
        board(b, disc(sw * 0.8, 8), y, d, m, x=cx + rng.choice((-1, 1)) * gw * 0.9, z=cz + rng.choice((-1, 1)) * gh * 0.55)


def glyph_row(b, cx, cz, total_w, gh, n, seed, y, m, d=0.3):
    step = total_w / n
    for i in range(n):
        glyph(b, cx - total_w / 2 + step * (i + 0.5), cz, step * 0.42, gh, seed * 31 + i, y, m, d=d)


def star(r, ri=None, n=5):
    ri = ri or r * 0.42
    pts = []
    for i in range(2 * n):
        rr = r if i % 2 == 0 else ri
        a = math.pi / 2 + math.pi * i / n
        pts.append((rr * math.cos(a), rr * math.sin(a)))
    return pts


def planet(b, cx, cz, r, y, m_disc, m_ring, d=0.3):
    board(b, disc(r, 14), y, d, m_disc, z=cz, x=cx)
    b.box((cx, y + d * 1.5, cz), (r * 2.9, d, r * 0.28), m_ring, rot=(0, -18, 0))


def arms(b, zs, y_to, w=1.4):
    for z in zs:
        b.box((0, y_to / 2, z), (w, y_to, w), M("Khaki"))
    if len(zs) > 1:
        b.box((0, 0.5, (zs[0] + zs[-1]) / 2), (w, 1.0, abs(zs[0] - zs[-1]) + w), M("Olive"))
    else:
        b.box((0, 0.5, zs[0]), (w * 2, 1.0, w * 2), M("Olive"))


def roll(b, deg):
    bmesh.ops.transform(b.bm, matrix=Matrix.Rotation(math.radians(deg), 4, "Y"), verts=list(b.bm.verts))


objs = []
Y0 = 2.0                                   # standoff: panel back sits 2 m off the wall plane


# ---------------------------------------------------------------- banners
def banner(name, field, frame, ink, accent, w, h, seed, shape):
    b = B(name)
    if shape == "swallow":
        outline = [(-w / 2, h / 2), (w / 2, h / 2), (w / 2, -h / 2), (0, -h / 2 + w * 0.55), (-w / 2, -h / 2)]
        inner = [(-w / 2 + .6, h / 2 - .6), (w / 2 - .6, h / 2 - .6), (w / 2 - .6, -h / 2 + 1.2), (0, -h / 2 + w * 0.55 - .1), (-w / 2 + .6, -h / 2 + 1.2)]
    elif shape == "round":
        outline = rect(w, h, ch=w * 0.35)
        inner = rect(w - 1.2, h - 1.2, ch=w * 0.28)
    else:
        outline = rect(w, h)
        inner = rect(w - 1.2, h - 1.2)
    board(b, outline, Y0, 0.6, M(frame))
    board(b, inner, Y0 + 0.6, 0.3, M(field))
    y = Y0 + 0.9
    planet(b, 0, h / 2 - 3.6, 2.0, y, M(accent), M("Cream"))
    board(b, rect(w - 2.4, 0.5), y, 0.25, M(accent), z=h / 2 - 6.6)
    rows = 4
    top, bot = h / 2 - 9.2, -h / 2 + (w * 0.6 if shape == "swallow" else 3.0)
    for i in range(rows):
        glyph(b, 0, top + (bot - top) * i / (rows - 1), w * 0.38, (top - bot) / rows * 0.62, seed * 7 + i, y, M(ink), sw=0.7)
    arms(b, (h * 0.3, -h * 0.3), Y0)
    return b.build()


objs.append(banner("SM_Sign_Banner_A", "Red", "RedDark", "Cream", "Yellow", 7.0, 26.0, 1, "swallow"))
objs.append(banner("SM_Sign_Banner_B", "Orange", "OrangeDark", "Yellow", "Red", 7.5, 22.0, 2, "round"))
objs.append(banner("SM_Sign_Banner_C", "Yellow", "YellowDark", "Red", "Orange", 6.5, 18.0, 3, "flat"))


# ---------------------------------------------------------------- arrow signs
def arrow_poly(L_, hl, hh, sh):
    """Right-pointing arrow centred on its bbox."""
    return [(-L_ / 2, -sh / 2), (L_ / 2 - hl, -sh / 2), (L_ / 2 - hl, -hh / 2), (L_ / 2, 0), (L_ / 2 - hl, hh / 2), (L_ / 2 - hl, sh / 2), (-L_ / 2, sh / 2)]


def arrow_sign(name, field, frame, ink, direction, tilt, seed, bent=False):
    b = B(name)
    w, h = 18.0, 12.0
    board(b, rect(w, h, ch=1.2), Y0, 0.6, M(frame))
    board(b, rect(w - 1.2, h - 1.2, ch=0.9), Y0 + 0.6, 0.3, M(field))
    y = Y0 + 0.9
    if bent:
        sc = 0.95
        pts = [(-7, 1), (0.5, 1), (0.5, -2), (-1.5, -2), (1.75, -6), (5, -2), (3, -2), (3, 3.5), (-7, 3.5)]
        pts = [((x + 1) * sc, (z + 1.25) * sc) for x, z in pts]
        board(b, pts, y, 0.4, M(ink), x=-1.5)
        glyph(b, 5.3, 3.2, 1.8, 3.2, seed, y, M("Cream"), sw=0.55)
        glyph(b, 5.3, -2.4, 1.8, 3.2, seed + 1, y, M("Cream"), sw=0.55)
    else:
        pts = [(direction * x, z) for x, z in arrow_poly(12.5, 5.0, 7.0, 3.0)]
        board(b, pts, y, 0.4, M(ink), x=-direction * 1.6, z=-0.3)
        glyph_row(b, direction * 1.0, 4.0, 7.0, 1.7, 3, seed, y, M("Cream"))
        board(b, star(1.3), y, 0.3, M("Cream"), x=direction * 6.8, z=-3.8)
    roll(b, tilt)
    arms(b, (0.0,), Y0)
    return b.build()


objs.append(arrow_sign("SM_Sign_Arrow_L", "Red", "RedDark", "Yellow", -1, 9, 11))
objs.append(arrow_sign("SM_Sign_Arrow_R", "Orange", "OrangeDark", "Yellow", 1, -8, 12))
objs.append(arrow_sign("SM_Sign_Arrow_Bent", "Red", "RedDark", "Yellow", 1, 6, 13, bent=True))


# ---------------------------------------------------------------- boxy shop signs
def shop_sign(name, field, frame, ink, trim, seed, icon):
    b = B(name)
    w, h, dp = 22.0, 8.0, 3.0
    b.box((0, Y0 + dp / 2, 0), (w, dp, h), M(frame))
    board(b, rect(w - 1.4, h - 1.4), Y0 + dp, 0.35, M(field))
    y = Y0 + dp + 0.35
    board(b, rect(w - 1.4, 0.7), y, 0.2, M(trim), z=h / 2 - 1.5)
    board(b, rect(w - 1.4, 0.7), y, 0.2, M(trim), z=-h / 2 + 1.5)
    glyph_row(b, -2.0, 0, w - 9.0, 3.0, 4, seed, y, M(ink), d=0.35)
    ix = w / 2 - 3.6
    board(b, disc(2.3, 16), y, 0.3, M(trim), x=ix)
    if icon == "star":
        board(b, star(2.0), y + 0.3, 0.25, M(ink), x=ix)
    elif icon == "planet":
        planet(b, ix, 0, 1.4, y + 0.3, M(ink), M(frame), d=0.25)
    else:
        board(b, [(-1.4, 1.3), (1.4, 1.3), (0, -1.6)], y + 0.3, 0.25, M(ink), x=ix)
    b.box((0, Y0 + dp / 2, h / 2 + 0.3), (w + 0.8, dp + 0.8, 0.6), M("Olive"))
    if icon == "star":
        for i in range(7):
            board(b, disc(0.45, 6), Y0 + dp + 0.35, 0.3, M("Yellow"), x=-w / 2 + 2.2 + i * 3.0, z=h / 2 - 0.55)
    arms(b, (0.0,), Y0, w=2.0)
    return b.build()


objs.append(shop_sign("SM_Sign_Shop_A", "Yellow", "YellowDark", "Red", "Red", 21, "slice"))
objs.append(shop_sign("SM_Sign_Shop_B", "Orange", "OrangeDark", "Yellow", "Red", 22, "planet"))
objs.append(shop_sign("SM_Sign_Shop_C", "Red", "RedDark", "Cream", "Yellow", 23, "star"))

# ---------------------------------------------------------------- star badge
b = B("SM_Sign_Star")
board(b, disc(6.2, 24), Y0, 0.6, M("YellowDark"))
board(b, disc(5.4, 24), Y0 + 0.6, 0.35, M("Red"))
board(b, star(4.4), Y0 + 0.95, 0.4, M("Yellow"), z=-0.3)
board(b, disc(0.9, 10), Y0 + 1.35, 0.25, M("RedDark"), z=-0.1)
arms(b, (0.0,), Y0, w=1.6)
objs.append(b.build())


# ---------------------------------------------------------------- Plorzod billboards
def pizza(b, cx, cz, r, y, style):
    board(b, disc(r, 28), y, 0.5, M("Crust"), x=cx, z=cz)
    board(b, disc(r * 0.86, 28), y + 0.5, 0.4, M("Cheese"), x=cx, z=cz)
    y2 = y + 0.9
    for (px, pz, pr) in ((-0.55, 0.52, 0.13), (0.15, 0.7, 0.12), (0.62, 0.38, 0.14), (-0.7, -0.35, 0.12), (0.72, -0.4, 0.13),
                         (-0.25, -0.76, 0.12), (0.32, -0.78, 0.11), (-0.05, 0.4, 0.07)):
        board(b, disc(r * pr, 10), y2, 0.3, M("Pepperoni"), x=cx + px * r, z=cz + pz * r)
    y3 = y2 + 0.3
    for sx in (-1, 1):
        board(b, disc(r * 0.1, 10), y3, 0.15, M("Cheek"), x=cx + sx * r * 0.58, z=cz - r * 0.02)
    for sx in (-1, 1):
        if style == "wink" and sx == 1:
            b.box((cx + sx * r * 0.33, y3 + 0.15, cz + r * 0.3), (r * 0.3, 0.3, r * 0.08), M("Brown"), rot=(0, 10, 0))
        else:
            b.prism(arc_band(r * 0.16, r * 0.09, 20, 160, n=6), "XZ", 0.3, M("Brown"), c=(cx + sx * r * 0.33, y3 + 0.15, cz + r * 0.24))
    mouth = [(cx + r * 0.62 * math.cos(math.radians(a)), cz - r * 0.04 + r * 0.46 * math.sin(math.radians(a))) for a in range(180, 361, 20)]
    b.prism(mouth, "XZ", 0.3, M("Brown"), c=(0, y3 + 0.15, 0))
    teeth = [(cx + r * 0.55 * math.cos(math.radians(a)), cz - r * 0.07 + r * 0.30 * math.sin(math.radians(a))) for a in range(180, 361, 20)]
    b.prism(teeth, "XZ", 0.3, M("Teeth"), c=(0, y3 + 0.4, 0))
    for i in range(-3, 4):
        b.box((cx + i * r * 0.15, y3 + 0.55, cz - r * 0.22), (r * 0.025, 0.25, r * 0.3 * math.cos(i * 0.28)), M("Brown"))
    b.box((cx, y3 + 0.55, cz - r * 0.2), (r * 1.08, 0.25, r * 0.03), M("Brown"))
    if style == "wink":
        tg = [(cx + r * 0.3 + r * 0.2 * math.cos(math.radians(a)), cz - r * 0.45 + r * 0.2 * math.sin(math.radians(a))) for a in range(180, 361, 30)]
        b.prism(tg, "XZ", 0.3, M("Tongue"), c=(0, y3 + 0.7, 0))
    return y3 + 0.9


def billboard(name, style, seed, shape="rect"):
    b = B(name)
    rng = random.Random(seed)
    if shape == "round":
        w, h = 25.0, 25.0
        outline = disc(12.5, 32)
    else:
        w, h = 28.0, 22.0
        outline = [(-w / 2, -h / 2), (w / 2, -h / 2), (w / 2, h / 2 - 3.0), (w / 2 - 3.0, h / 2), (-w / 2 + 4.0, h / 2), (-w / 2, h / 2 - 4.5)]
    board(b, outline, Y0, 0.8, M("Khaki"))
    inner = [(x * (1 - 1.4 / (w / 2)), z * (1 - 1.4 / (h / 2))) for x, z in outline]
    board(b, inner, Y0 + 0.8, 0.3, M("Cream"))
    y = Y0 + 1.1
    if shape == "round":
        board(b, star(11.0, 8.4, 12), y, 0.2, M("Yellow"))
    for i in range(5):
        px, pz = rng.uniform(-w / 2 + 3, w / 2 - 3), rng.uniform(-h / 2 + 3, h / 2 - 3)
        blob = [(px + rng.uniform(2.0, 4.0) * math.cos(k * math.pi / 3), pz + rng.uniform(1.4, 3.0) * math.sin(k * math.pi / 3)) for k in range(6)]
        board(b, blob, y, 0.1, M("Grime" if i % 2 else "CreamShade"))
    if shape != "round":
        for sx in (-1, 1):
            board(b, [(0, 0), (sx * 3.5, 0), (0, 3.0)], y, 0.1, M("Dirt"), x=sx * (w / 2 - 1.5), z=-h / 2 + 1.0)
    y = pizza(b, 0, 0.5 if shape != "round" else 0, 8.8 if shape != "round" else 9.0, y + 0.1, style)
    if shape != "round":
        b.box((w / 2 - 3.5, y, h / 2 - 3.2), (5.5, 0.2, 1.4), M("Khaki"), rot=(0, 40, 0))
        board(b, [(0, 0), (3.2, 0), (0, 3.2)], y, 0.12, M("Grime"), x=-w / 2 + 4.0, z=h / 2 - 4.2)
        glyph_row(b, 0, -h / 2 + 1.7, 9.0, 1.7, 4, seed, y, M("Red"), d=0.2)
        for sx in (-1, 1):
            b.box((sx * 8, Y0 + 2.2, h / 2 + 1.2), (1.4, 4.4, 0.9), M("Olive"))
            b.box((sx * 8, Y0 + 4.2, h / 2 + 0.9), (2.4, 1.0, 1.2), M("Yellow"))
    else:
        b.box((8.5, y, 8.5), (5.0, 0.2, 1.3), M("Khaki"), rot=(0, 40, 0))
    arms(b, (h * 0.28, -h * 0.28), Y0, w=1.8)
    return b.build()


objs.append(billboard("SM_Billboard_Plorzod_A", "grin", 31))
objs.append(billboard("SM_Billboard_Plorzod_B", "wink", 32))
objs.append(billboard("SM_Billboard_Plorzod_C", "grin", 33, shape="round"))

# ---------------------------------------------------------------- kiosk
b = B("SM_Kiosk")
W, D, H = 24.0, 12.0, 14.0
b.box((0, D / 2, H / 2), (W, D, H), M("Body"))
b.box((0, D / 2, H + 0.5), (W + 1.6, D + 1.6, 1.0), M("Olive"))
b.box((-6, 5, H + 1.9), (5.0, 3.5, 1.8), M("Khaki"))
b.box((0, D, 0.5), (W, 0.2, 1.0), M("BodyDark"))
b.box((-5.0, D + 0.15, 7.6), (11.0, 0.3, 5.6), M("Cream"))
b.box((-5.0, D + 0.35, 7.6), (9.6, 0.3, 4.2), M("Teal"))
b.box((-5.0, D + 0.7, 5.0), (12.0, 2.4, 0.7), M("Khaki"))
b.box((-5.0, D + 0.4, 9.6), (8.6, 0.2, 0.5), M("TealDark"))
b.box((6.8, D + 0.15, 5.2), (6.0, 0.3, 10.4), M("Cream"))
b.box((6.8, D + 0.35, 5.0), (5.0, 0.3, 9.4), M("BodyDark"))
glyph(b, 6.8, 6.6, 2.4, 3.6, 41, D + 0.6, M("Yellow"), sw=0.5, d=0.25)
board(b, disc(0.35, 8), D + 0.6, 0.3, M("Yellow"), x=5.0, z=3.5)
# striped awning: 8 slanted stripes alternating orange and yellow (the guide keeps red and white for the Enforcers)
n, sw_ = 8, W / 8
for i in range(n):
    xc = -W / 2 + sw_ * (i + 0.5)
    m = M("Orange") if i % 2 == 0 else M("Yellow")
    b.prism([(D, 12.2), (D + 6.0, 10.0), (D + 6.0, 9.2), (D, 11.4)], "YZ", sw_, m, c=(xc, 0, 0))
    b.prism([(D + 6.0, 10.0), (D + 6.3, 9.5), (D + 6.3, 8.2), (D + 6.0, 9.2)], "YZ", sw_, m, c=(xc, 0, 0))
for sx in (-1, 1):
    b.box((sx * (W / 2 - 0.4), D + 5.7, 4.5), (0.8, 0.8, 9.0), M("Khaki"))
b.box((6, 5, H + 3.0), (11.0, 0.6, 4.2), M("Yellow"))
b.box((6, 5.4, H + 3.0), (9.6, 0.3, 3.0), M("Red"))
glyph_row(b, 6, H + 3.0, 8.0, 1.8, 4, 51, 5.5, M("Cream"), d=0.25)
objs.append(b.build())

arrange(objs, gap=12, axis=0)
tot = 0
for o in objs:
    t = tri_count(o)
    tot += t
    print("STUDIO:", o.name, t, "tris")
print("STUDIO: total", tot)
