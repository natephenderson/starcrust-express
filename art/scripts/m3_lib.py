"""Shared modelling helpers for the T-123/124/125 M3 set pieces (built on t107_lib).

Conventions as the sign kit (T-120): 1 unit = 1 m, Z up, flat colour material slots (M_*), no textures, no outlines, no readable words.
Signs and mascot colours reuse the SM_SignKit slot names (M_Sign_*, same hex) so the importer shares one instance per colour.
"""
import math
import os
import random
import sys

import bmesh
from mathutils import Euler, Matrix, Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from t107_lib import *  # noqa: E402,F401,F403

SIGN = {
    "Red": "#D6392B", "RedDark": "#A82A20", "Orange": "#EE7B22", "OrangeDark": "#C9611A", "Yellow": "#F2C230",
    "YellowDark": "#C9A026", "Cream": "#E4D9B2", "CreamShade": "#CFC398", "Grime": "#BDB083", "Dirt": "#6B5A44",
    "Olive": "#6E6F3C", "Khaki": "#8A8456", "Slate": "#3E4B4C", "Brown": "#3A2A22", "Teal": "#3F7F7A", "TealDark": "#2F6460",
    "Crust": "#D9893A", "Cheese": "#F2C65A", "Pepperoni": "#C8392B", "Teeth": "#F4F1E8", "Tongue": "#D6495B", "Cheek": "#E58A55",
    "Body": "#DD6E2A", "BodyDark": "#B4551E",
}


def sign_mats():
    for k, v in SIGN.items():
        mat("M_Sign_" + k, v)


def S(k):
    return "M_Sign_" + k


# ---------------------------------------------------------------- 2D shape helpers (points are (x, z))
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


def star(r, ri=None, n=5):
    ri = ri or r * 0.42
    pts = []
    for i in range(2 * n):
        rr = r if i % 2 == 0 else ri
        a = math.pi / 2 + math.pi * i / n
        pts.append((rr * math.cos(a), rr * math.sin(a)))
    return pts


def tri_pts(w, h, down=False):
    """Triangle (apex up, or down), centred on its bbox."""
    if down:
        return [(-w / 2, h / 2), (w / 2, h / 2), (0, -h / 2)]
    return [(-w / 2, -h / 2), (w / 2, -h / 2), (0, h / 2)]


def chevron(w, h, t, up=True):
    """V-shaped chevron band centred on its bbox (point up if up)."""
    s = 1 if up else -1
    return [(-w / 2, -s * h / 2), (0, s * h / 2), (w / 2, -s * h / 2), (w / 2, -s * (h / 2 - t)), (0, s * (h / 2 - t)), (-w / 2, -s * (h / 2 - t))] \
        if up else [(-w / 2, h / 2), (0, -h / 2), (w / 2, h / 2), (w / 2, h / 2 - t), (0, -h / 2 + t), (-w / 2, h / 2 - t)]


def stroke(b, p0, p1, w, y, d, m):
    dx, dz = p1[0] - p0[0], p1[1] - p0[1]
    ln = math.hypot(dx, dz) + w * 0.5
    b.box(((p0[0] + p1[0]) / 2, y + d / 2, (p0[1] + p1[1]) / 2), (ln, d, w), m, rot=(0, -math.degrees(math.atan2(dz, dx)), 0))


def glyph(b, cx, cz, gw, gh, seed, y, m, sw=None, d=0.3):
    """Abstract alien glyph (invented, never a letter): 3-4 strokes between nodes of a 2 x 3 grid, plus sometimes a dot."""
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


# ---------------------------------------------------------------- grouped transforms (crooked bolt-ons)
def grouped(b, fn, matrix):
    """Run fn() (which adds geometry to b) and then apply `matrix` to just the vertices it created."""
    before = set(b.bm.verts)
    fn()
    new = [v for v in b.bm.verts if v not in before]
    bmesh.ops.transform(b.bm, matrix=matrix, verts=new)


def trs(loc=(0, 0, 0), rot=(0, 0, 0), scale=1.0):
    return Matrix.Translation(loc) @ Euler([math.radians(a) for a in rot], "XYZ").to_matrix().to_4x4() @ Matrix.Scale(scale, 4)


def pizza(b, cx, cz, r, y, style):
    """Peppy Plorzod mascot (same as the T-120 billboards): smiling pizza face. Returns the y of its front."""
    board(b, disc(r, 28), y, 0.5, S("Crust"), x=cx, z=cz)
    board(b, disc(r * 0.86, 28), y + 0.5, 0.4, S("Cheese"), x=cx, z=cz)
    y2 = y + 0.9
    for (px, pz, pr) in ((-0.55, 0.52, 0.13), (0.15, 0.7, 0.12), (0.62, 0.38, 0.14), (-0.7, -0.35, 0.12), (0.72, -0.4, 0.13),
                         (-0.25, -0.76, 0.12), (0.32, -0.78, 0.11), (-0.05, 0.4, 0.07)):
        board(b, disc(r * pr, 10), y2, 0.3, S("Pepperoni"), x=cx + px * r, z=cz + pz * r)
    y3 = y2 + 0.3
    for sx in (-1, 1):
        board(b, disc(r * 0.1, 10), y3, 0.15, S("Cheek"), x=cx + sx * r * 0.58, z=cz - r * 0.02)
    for sx in (-1, 1):
        if style == "wink" and sx == 1:
            b.box((cx + sx * r * 0.33, y3 + 0.15, cz + r * 0.3), (r * 0.3, 0.3, r * 0.08), S("Brown"), rot=(0, 10, 0))
        else:
            b.prism(arc_band(r * 0.16, r * 0.09, 20, 160, n=6), "XZ", 0.3, S("Brown"), c=(cx + sx * r * 0.33, y3 + 0.15, cz + r * 0.24))
    mouth = [(cx + r * 0.62 * math.cos(math.radians(a)), cz - r * 0.04 + r * 0.46 * math.sin(math.radians(a))) for a in range(180, 361, 20)]
    b.prism(mouth, "XZ", 0.3, S("Brown"), c=(0, y3 + 0.15, 0))
    teeth = [(cx + r * 0.55 * math.cos(math.radians(a)), cz - r * 0.07 + r * 0.30 * math.sin(math.radians(a))) for a in range(180, 361, 20)]
    b.prism(teeth, "XZ", 0.3, S("Teeth"), c=(0, y3 + 0.4, 0))
    for i in range(-3, 4):
        b.box((cx + i * r * 0.15, y3 + 0.55, cz - r * 0.22), (r * 0.025, 0.25, r * 0.3 * math.cos(i * 0.28)), S("Brown"))
    b.box((cx, y3 + 0.55, cz - r * 0.2), (r * 1.08, 0.25, r * 0.03), S("Brown"))
    if style == "wink":
        tg = [(cx + r * 0.3 + r * 0.2 * math.cos(math.radians(a)), cz - r * 0.45 + r * 0.2 * math.sin(math.radians(a))) for a in range(180, 361, 30)]
        b.prism(tg, "XZ", 0.3, S("Tongue"), c=(0, y3 + 0.7, 0))
    return y3 + 0.9


def report(objs):
    tot = 0
    for o in objs:
        t = tri_count(o)
        tot += t
        print("STUDIO:", o.name, t, "tris")
    print("STUDIO: total", tot)
