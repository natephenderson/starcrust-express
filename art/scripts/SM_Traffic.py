"""Traffic ships, restyled in T-117 to the approved new-look concepts (T-107 version rebuilt).
Concepts: art/reference/traffic/civilian_front34.jpg, cargo_front34.jpg, starcruiser_front34.jpg.
Low-poly, flat-shaded faces, hand-painted flat colours as material slots (sun-faded teal/cream, olive green/brown, teal/cream
with yellow/black hazard chevrons), emissive slots for lights. 1 unit = 1 m, Z up, ships face +Y, pivot = ship centre, transforms
applied (same conventions as T-107: greybox RadiusCm civilian 350, cargo 700, star cruiser 1900). Parts of one ship share its origin.
  SM_Civilian           teal/cream commuter egg pod, glass nose canopy, tail fin, stub wings            6.7 x 4.6 x 3.4 m
  SM_Cargo_Hull         olive-green hover hauler: boxy cab (front), open bed with sloped rear              5.6 x 13.6 x 5.2 m
  SM_Cargo_Pod          rope-bound crate stack in the bed (hide it when the pod bursts)
  SM_Cargo_PodLid       tarp lid over the stack, its own mesh so it can fly off first (shares the hull origin)
  SM_Cargo_Crate        1.5 m wooden crate, debris piece, pivot at its centre
  SM_Cargo_Duck         rubber duck debris, ~1.5 m, faces +Y, pivot at its centre
  SM_Cargo_Gnome        garden gnome debris, ~1.3 m tall, faces +Y, pivot at its centre
  SM_Cargo_Rug          rolled carpet debris, 2.2 m long along X, pivot at its centre
  SM_StarCruiser        37 x 37 x 15 m saucer, yellow/black hazard chevrons + flashing beacon (AVOID: do not shoot)
Emissive slots: M_Civ_Glow, M_Cargo_Headlight, M_Cargo_Indicator, M_Star_Beacon (the flashing yellow beacon), M_Star_Light.
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from t107_lib import *  # noqa: E402,F401,F403

clean_scene()

# ---- palette (sun-faded; docs/art-style.md and art/style/style_guide.md)
mat("M_Civ_Teal", "#4FA89C")
mat("M_Civ_Cream", "#E4D9B2")
mat("M_Civ_Yellow", "#F2C230")
mat("M_Civ_Dark", "#3E4B4C")
mat("M_Civ_Glass", "#7FC4C0", alpha=0.45)
mat("M_Civ_Seat", "#B79A66")
mat("M_Civ_Pilot", "#8FA58A")
mat("M_Civ_Glow", "#FFD27A", emit=4.0)

mat("M_Cargo_Green", "#7C9A4E")
mat("M_Cargo_GreenDark", "#55703A")
mat("M_Cargo_Brown", "#8C603C")
mat("M_Cargo_Yellow", "#E0A92B")
mat("M_Cargo_Grey", "#6F706A")
mat("M_Cargo_Glass", "#3E5A66")
mat("M_Cargo_Headlight", "#F6E7A0", emit=3.0)
mat("M_Cargo_Indicator", "#EE7B22", emit=2.0)
mat("M_Crate_Wood", "#A9743F")
mat("M_Crate_Slat", "#7C5230")
mat("M_Cargo_Tarp", "#D8C79B")
mat("M_Cargo_TarpShade", "#B8A67A")
mat("M_Cargo_Rope", "#8F6B3F")
mat("M_Duck_Yellow", "#FACB2C")
mat("M_Duck_Beak", "#EE7B22")
mat("M_Duck_Eye", "#1A1020")
mat("M_Gnome_Red", "#D6392B")
mat("M_Gnome_Blue", "#3F6FB0")
mat("M_Gnome_White", "#F4F1E8")
mat("M_Gnome_Skin", "#E8B98A")
mat("M_Gnome_Black", "#26222A")
mat("M_Rug_Cream", "#E4D9B2")
mat("M_Rug_Blue", "#4A5FA0")
mat("M_Rug_Red", "#C8503A")

mat("M_Star_Teal", "#3F7F7A")
mat("M_Star_TealDark", "#2E5E5C")
mat("M_Star_Cream", "#E4D9B2")
mat("M_Star_Yellow", "#F2C230")
mat("M_Star_Black", "#1A1A1E")
mat("M_Star_Glass", "#7FB8C0", alpha=0.5)
mat("M_Star_Beacon", "#FFC21A", emit=5.0)
mat("M_Star_Light", "#FFE9A0", emit=2.0)

objs = []
groups = []


def add(b, group=None):
    o = b.build()
    objs.append(o)
    if group is not None:
        group.append(o)
    return o


# ============================================================ civilian: teal/cream commuter egg pod
b = B("SM_Civilian")
SEGV = 16
egg = [(-3.3, 0), (-3.1, 0.8), (-2.4, 1.3), (-1.0, 1.6), (1.0, 1.65), (2.3, 1.4), (3.0, 0.9), (3.3, 0)]


def civ_mat(i, j):
    s = math.sin(2 * math.pi * (j + .5) / SEGV)       # +1 = top, -1 = belly
    if s < -0.62:
        return "M_Civ_Teal"
    if s < -0.18:
        return "M_Civ_Cream"
    if s < 0.28:
        return "M_Civ_Yellow"
    return "M_Civ_Teal" if i % 3 != 1 else "M_Civ_Cream"


b.lathe(egg, axis="Y", seg=SEGV, e=(1.0, 0.9), mat=civ_mat, smooth=False, rot=math.pi / SEGV)
b.lathe([(-0.2, 0), (0.0, 1.15), (1.2, 1.35), (2.6, 1.15), (3.1, 0)], axis="Y", seg=SEGV, c=(0, 0.2, 0.3), e=(0.96, 0.88),
        mat="M_Civ_Glass", smooth=False, rot=math.pi / SEGV)                                   # big nose canopy
b.box((0, 0.7, 0.15), (1.1, 0.35, 1.0), "M_Civ_Seat")                                          # seat
b.box((0, 1.2, -0.1), (0.8, 0.55, 0.6), "M_Civ_Pilot")                                         # pilot torso
b.box((0, 1.25, 0.45), (0.5, 0.5, 0.5), "M_Civ_Pilot")                                         # pilot head
b.box((0, 2.3, -0.3), (1.8, 0.8, 0.3), "M_Civ_Dark")                                           # dash
for s in (-1, 1):
    b.box((s * 1.52, -1.0, 0.5), (0.14, 1.7, 0.8), "M_Civ_Glass")                              # side windows
    b.box((s * 1.56, -2.1, 0.0), (0.10, 0.5, 0.5), "M_Civ_Dark")                               # door plate
    b.prism([(s * 1.3, -2.0), (s * 2.3, -3.1), (s * 2.3, -3.7), (s * 0.9, -3.4)], "XY", 0.14, "M_Civ_Teal", c=(0, 0, 0.5))   # tail stub wings
    b.lathe([(-0.7, 0), (-0.7, 0.32), (0.4, 0.34), (0.5, 0)], axis="Y", seg=8, c=(s * 1.05, 1.0, -1.2),
            mat=lambda i, j: "M_Civ_Dark" if i == 0 else "M_Civ_Cream", smooth=False)         # under-slung jets
b.prism([(-3.1, 0.9), (-1.9, 1.35), (-2.9, 2.7), (-3.6, 2.8)], "YZ", 0.22, "M_Civ_Teal")        # tail fin
b.prism([(-3.15, 1.9), (-2.85, 2.0), (-2.9, 2.45), (-3.3, 2.45)], "YZ", 0.24, "M_Civ_Cream")    # fin patch
b.lathe([(-3.75, 0), (-3.75, 0.5), (-3.2, 0.6), (-3.2, 0)], axis="Y", seg=8,
        mat=lambda i, j: "M_Civ_Glow" if i == 0 else "M_Civ_Dark", smooth=False)               # rear jet
groups.append([add(b)])

# ============================================================ cargo hauler
b = B("SM_Cargo_Hull")
CAB_W = 4.8
# cab: green body in YZ profile (front at +Y)
b.prism([(6.6, -1.3), (6.6, 0.6), (5.5, 2.5), (2.2, 2.5), (1.6, 2.1), (1.6, -1.3)], "YZ", CAB_W, "M_Cargo_Green")
b.prism([(6.7, -1.3), (6.7, -0.3), (1.6, -0.3), (1.6, -1.3)], "YZ", CAB_W + 0.1, "M_Cargo_Brown")          # brown lower panel
b.prism([(5.7, -0.3), (6.7, -0.3), (6.7, 0.3), (5.8, 0.3), (4.3, -0.3)], "YZ", CAB_W + 0.12, "M_Cargo_Yellow")   # yellow chevron stripe
b.box((0, 4.0, 2.55), (2.0, 1.8, 0.14), "M_Cargo_Yellow")                                                    # roof hatch
b.box((0, 6.05, 1.55), (3.8, 0.12, 1.55), "M_Cargo_Glass", rot=(30, 0, 0))                                   # windscreen
for s in (-1, 1):
    b.box((s * 2.44, 3.6, 0.2), (0.1, 2.5, 2.4), "M_Cargo_Brown")                                            # door
    b.box((s * 2.5, 3.9, 1.1), (0.1, 1.6, 0.95), "M_Cargo_Glass")                                            # side window
    b.box((s * 2.52, 2.6, 0.25), (0.1, 0.5, 0.15), "M_Cargo_Grey")                                           # handle
    b.box((s * 1.7, 6.7, -0.4), (0.8, 0.14, 0.55), "M_Cargo_Headlight")
    b.box((s * 2.3, 6.68, -1.0), (0.4, 0.14, 0.3), "M_Cargo_Indicator")
b.box((0, 6.7, -0.9), (2.0, 0.12, 0.8), "M_Cargo_GreenDark")                                                 # grille
b.box((0, 6.95, -1.6), (5.0, 0.8, 0.8), "M_Cargo_Grey")                                                      # bumper
# hover chassis and skids
b.box((0, 0.0, -1.75), (3.8, 12.4, 0.5), "M_Cargo_Grey")
for s in (-1, 1):
    for y in (5.0, -4.0):
        b.box((s * 1.9, y, -2.3), (0.9, 2.6, 0.45), "M_Cargo_Grey")
# open bed: floor, sloped sides (tail rises), rear wall, front wall
b.box((0, -2.7, -1.15), (4.8, 8.6, 0.3), "M_Cargo_GreenDark")
for s in (-1, 1):
    b.prism([(1.6, -1.3), (1.6, 0.9), (-5.6, 1.0), (-6.8, 0.3), (-6.8, -1.3)], "YZ", 0.4, "M_Cargo_Green", c=(s * 2.4, 0, 0))
    b.prism([(1.6, 0.9), (-5.6, 1.0), (-5.6, 1.2), (1.6, 1.1)], "YZ", 0.5, "M_Cargo_Yellow", c=(s * 2.4, 0, 0))   # rail trim
    b.box((s * 2.62, -3.0, -0.2), (0.1, 1.2, 0.5), "M_Cargo_GreenDark")                                           # side panel detail
b.box((0, -6.6, 0.0), (4.8, 0.4, 2.6), "M_Cargo_Green")
b.box((0, -6.6, 1.45), (5.0, 0.5, 0.25), "M_Cargo_Yellow")
b.box((0, -6.95, -0.9), (3.0, 0.2, 0.5), "M_Cargo_Grey")                                                     # rear bumper
cargo_hull = add(b)

rope = "M_Cargo_Rope"
b = B("SM_Cargo_Pod")
rows = [-1.9, -3.4, -4.9]
for yi, y in enumerate(rows):
    for x in (-1.0, 1.0):
        b.box((x, y, -0.15), (1.5, 1.5, 1.5), "M_Crate_Wood")
        b.box((x, y, -0.15), (1.56, 0.14, 1.56), "M_Crate_Slat")
        b.box((x, y, -0.15), (0.14, 1.56, 1.56), "M_Crate_Slat")
for y in rows[1:]:
    for x in (-1.0, 1.0):
        b.box((x, y, 1.35), (1.5, 1.5, 1.5), "M_Crate_Wood")
        b.box((x, y, 1.35), (1.56, 0.14, 1.56), "M_Crate_Slat")
for y in (-2.65, -4.15):
    b.box((0, y, 2.15), (4.1, 0.16, 0.1), rope)                     # rope straps over the top layer
cargo_pod = add(b)

b = B("SM_Cargo_PodLid")
LID = [(-6.0, 0), (-5.8, 1.0), (-4.9, 1.85), (-1.2, 2.0), (-0.6, 1.6), (-0.3, 0)]


def lid_mat(i, j):
    s = math.sin(2 * math.pi * (j + .5) / 12)
    if s < -0.1:
        return None
    return "M_Cargo_Tarp" if j % 2 == 0 else "M_Cargo_TarpShade"


b.lathe(LID, axis="Y", seg=12, c=(0, 0, 0.45), e=(1.0, 1.0), mat=lid_mat, smooth=False)
for y in (-2.6, -4.2):
    b.lathe([(y, 2.02), (y + 0.22, 2.02)], axis="Y", seg=12, c=(0, 0, 0.45), mat=lambda i, j: None if math.sin(2 * math.pi * (j + .5) / 12) < -0.1 else rope, smooth=False)   # rope bands round the tarp
cargo_lid = add(b)
groups.append([cargo_hull, cargo_pod, cargo_lid])

# crate debris
b = B("SM_Cargo_Crate")
b.box((0, 0, 0), (1.5, 1.5, 1.5), "M_Crate_Wood")
b.box((0, 0, 0), (1.58, 0.16, 1.58), "M_Crate_Slat")
b.box((0, 0, 0), (0.16, 1.58, 1.58), "M_Crate_Slat")
b.box((0, 0, 0), (1.58, 1.58, 0.16), "M_Crate_Slat")
groups.append([add(b)])

# duck debris (faces +Y)
b = B("SM_Cargo_Duck")
b.lathe([(-0.75, 0), (-0.6, 0.5), (0.0, 0.65), (0.6, 0.5), (0.75, 0)], axis="Y", seg=8, c=(0, 0, -0.2), e=(0.95, 0.85), mat="M_Duck_Yellow", smooth=False)
b.lathe([(-0.4, 0), (-0.3, 0.38), (0.2, 0.42), (0.4, 0)], axis="Y", seg=8, c=(0, 0.55, 0.45), mat="M_Duck_Yellow", smooth=False)  # head
b.box((0, 1.05, 0.38), (0.34, 0.3, 0.1), "M_Duck_Beak")                                                                           # beak
for s in (-1, 1):
    b.box((s * 0.24, 0.9, 0.58), (0.08, 0.08, 0.1), "M_Duck_Eye")
    b.prism([(-0.4, -0.1), (0.4, 0.0), (0.1, 0.4)], "YZ", 0.08, "M_Duck_Yellow", c=(s * 0.58, -0.05, -0.05))                       # wing
b.prism([(-0.7, 0.1), (-1.0, 0.45), (-0.5, 0.25)], "YZ", 0.3, "M_Duck_Yellow", c=(0, -0.05, 0.0))                                 # tail
groups.append([add(b)])

# gnome debris
b = B("SM_Cargo_Gnome")
b.lathe([(-0.65, 0), (-0.65, 0.3), (0.0, 0.32), (0.3, 0.25), (0.35, 0)], axis="Z", seg=8, mat="M_Gnome_Blue", smooth=False)       # body
b.lathe([(-0.2, 0), (-0.2, 0.34), (-0.12, 0.34), (-0.12, 0)], axis="Z", seg=8, mat="M_Gnome_Black", smooth=False)                  # belt
b.lathe([(0.3, 0), (0.3, 0.2), (0.55, 0.25), (0.55, 0)], axis="Z", seg=8, mat="M_Gnome_Skin", smooth=False)                        # face
b.lathe([(-0.3, 0), (0.05, 0.22), (0.4, 0.2), (0.4, 0)], axis="Z", seg=8, c=(0, 0.24, 0.15), e=(0.9, 0.6), mat="M_Gnome_White", smooth=False)   # beard
b.box((0, 0.3, 0.45), (0.1, 0.14, 0.1), "M_Gnome_Skin")                                                                                              # nose
b.lathe([(0.5, 0), (0.5, 0.28), (0.85, 0.2), (1.25, 0)], axis="Z", seg=8, mat="M_Gnome_Red", smooth=False)                        # pointy hat
for s in (-1, 1):
    b.box((s * 0.14, 0.04, -0.62), (0.2, 0.42, 0.14), "M_Gnome_Black")
    b.box((s * 0.34, 0.08, 0.0), (0.12, 0.12, 0.4), "M_Gnome_Blue")
for v in b.bm.verts:
    v.co.z -= 0.3        # centre pivot
groups.append([add(b)])

# rolled carpet debris
b = B("SM_Cargo_Rug")
b.lathe([(-1.1, 0), (-1.1, 0.38), (1.1, 0.38), (1.1, 0)], axis="X", seg=10, mat=lambda i, j: "M_Rug_Cream" if i != 1 else ("M_Rug_Blue" if j % 3 else "M_Rug_Red"), smooth=False)
b.lathe([(1.1, 0), (1.1, 0.2), (1.12, 0.2), (1.12, 0)], axis="X", seg=10, mat="M_Rug_Blue", smooth=False)
groups.append([add(b)])

# ============================================================ star cruiser (AVOID: yellow/black hazard chevrons + beacon)
b = B("SM_StarCruiser")
SEGC = 48
# (z, r) rings, bottom pole -> rim -> upper tiers -> dome -> top; band k joins ring k and k+1
RINGS = [(-3.0, 0), (-3.0, 4.5), (-1.8, 9.0), (-1.0, 15.0), (-0.7, 18.3), (0.05, 18.5), (0.8, 18.3), (1.4, 16.0), (3.0, 12.4),
         (3.6, 11.8), (4.0, 11.6), (4.5, 11.4), (5.6, 8.8), (6.0, 7.9), (7.4, 7.5), (7.7, 7.3), (8.1, 7.0), (9.6, 3.0), (10.6, 0)]
BANDS = ["M_Star_TealDark", "M_Star_Cream", "M_Star_Teal", "M_Star_Cream", ("c", 1), ("c", -1), "M_Star_Teal", "M_Star_Cream",
         "M_Star_Teal", ("c", 1), ("c", -1), "M_Star_Cream", "M_Star_Teal", "M_Star_Glass", "M_Star_Teal", ("c", 1), "M_Star_Cream",
         "M_Star_Cream"]


def star_mat(i, j):
    bd = BANDS[i]
    if isinstance(bd, tuple):
        return None
    return bd


b.lathe(RINGS, axis="Z", seg=SEGC, mat=star_mat, smooth=False)


def chevron_band(b, p0, p1, shear):
    """Yellow/black hazard stripes: one band between rings p0 and p1 = (z, r); stripes slant by `shear` segments.
    Stacking a +1 band on a -1 band makes the V chevrons."""
    n = SEGC
    r0, r1 = [], []
    for j in range(n + 1):
        t0 = 2 * math.pi * j / n
        t1 = 2 * math.pi * (j + shear) / n
        r0.append(b.bm.verts.new((p0[1] * math.cos(t0), p0[1] * math.sin(t0), p0[0])))
        r1.append(b.bm.verts.new((p1[1] * math.cos(t1), p1[1] * math.sin(t1), p1[0])))
    for j in range(n):
        m = "M_Star_Yellow" if j % 2 == 0 else "M_Star_Black"
        b._face([r0[j], r0[j + 1], r1[j + 1], r1[j]], m, False, rev=True)


for k, bd in enumerate(BANDS):
    if isinstance(bd, tuple):
        chevron_band(b, RINGS[k], RINGS[k + 1], bd[1])

# spire: stripe-banded yellow/black mast and a flashing yellow beacon (emissive slot M_Star_Beacon)
zz = 10.0
for k, (z0, z1, r0, r1) in enumerate([(10.0, 11.4, 0.9, 0.75), (11.4, 12.8, 0.75, 0.6), (12.8, 14.0, 0.6, 0.45)]):
    b.lathe([(z0, 0), (z0, r0), (z1, r1), (z1, 0)], axis="Z", seg=8, mat="M_Star_Yellow" if k % 2 == 0 else "M_Star_Black", smooth=False)
b.lathe([(14.0, 0), (14.0, 0.5), (14.7, 0.6), (15.3, 0.35), (15.5, 0)], axis="Z", seg=8, mat="M_Star_Beacon", smooth=False)
# forward hangar arm with a dark mouth (front is +Y), chevron frame
b.prism([(-3.4, 9.5), (3.4, 9.5), (3.0, 18.2), (-3.0, 18.2)], "XY", 2.2, "M_Star_Teal", c=(0, 0, 1.9))
b.prism([(-3.6, 9.5), (3.6, 9.5), (3.4, 10.6), (-3.4, 10.6)], "XY", 2.0, "M_Star_Cream", c=(0, 0, 1.9))
b.box((0, 18.3, 1.9), (4.4, 0.3, 1.3), "M_Star_Black")                                                    # mouth
for k in range(8):
    x = -3.0 + k * 0.86
    b.prism([(x, 0), (x + 0.43, 0), (x + 0.86, 0.5), (x + 0.43, 0.5)], "XZ", 0.2, "M_Star_Yellow" if k % 2 == 0 else "M_Star_Black",
            c=(0, 18.3, 1.25))                                                                               # mouth chevron lip
b.box((0, 17.0, 3.1), (1.2, 1.0, 0.25), "M_Star_Light")
for k in range(6):                                                                                           # amber lights round the lower rim
    a = 2 * math.pi * k / 6 + math.pi / 6
    b.box((math.cos(a) * 15.6, math.sin(a) * 15.6, -0.9), (0.7, 0.7, 0.35), "M_Star_Beacon", rot=(0, 0, math.degrees(a)))
cruiser = add(b)
groups.append([cruiser])

arrange(groups, gap=8, axis=0)
for o in objs:
    print("STUDIO:", o.name, tri_count(o), "tris")
