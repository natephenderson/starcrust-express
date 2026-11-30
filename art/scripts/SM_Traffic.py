"""Traffic ships (T-107): civilian commuter pod, cargo ship (+ burstable cargo pod and a loose crate), star cruiser.
Concepts: art/reference/traffic/sheet_traffic.png (commuter pod, cargo ship, star cruiser).
Sizes follow the greybox actors (TrafficTypes.cpp RadiusCm: civilian 350, cargo 700, star cruiser 1900), pivot = centre of
the ship as in ATrafficObject, ships face +Y, Z up, 1 unit = 1 m. Parts of one ship share the ship origin.
  SM_Civilian               6.7 x 4.5 x 3.3 m
  SM_Cargo_Hull             13.6 x 13 x 6 m   (fuselage, wings, tail, open cargo bay tray)
  SM_Cargo_Pod              the crates in the bay, shares the hull origin; hide it and spawn SM_Cargo_Crate pieces to burst
  SM_Cargo_Crate            one 1.5 m crate (debris for the burst), pivot at its centre
  SM_StarCruiser            37 x 37 x 15 m, red/white striped (AVOID: do not shoot)
"""
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from t107_lib import *  # noqa: E402,F401,F403

clean_scene()
SEG = 24

# civilian
mat("M_Civ_Teal", "#2BC4A8")
mat("M_Civ_Purple", "#8A5CC8")
mat("M_Civ_Orange", "#FF9A2E")
mat("M_Civ_Glass", "#9FE8F4", emit=0.25)
mat("M_Civ_Glow", "#FFD27A", emit=4.0)
# cargo
mat("M_Cargo_Orange", "#F0A030")
mat("M_Cargo_Tan", "#C9A064")
mat("M_Cargo_Green", "#7DB04A")
mat("M_Cargo_GreenDark", "#4F7F30")
mat("M_Cargo_Teal", "#2BC4A8")
mat("M_Cargo_Glass", "#9FE8F4", emit=0.25)
mat("M_Cargo_Glow", "#FFD27A", emit=4.0)
mat("M_Crate_Blue", "#3FA0D0")
mat("M_Crate_Purple", "#9060C8")
mat("M_Crate_Orange", "#D98A30")
mat("M_Crate_Wood", "#B07A40")
mat("M_Crate_Strap", "#FFF0C8")
# star cruiser
mat("M_Star_Red", "#E03A3A")
mat("M_Star_White", "#F4F1EC")
mat("M_Star_Lavender", "#B8A8F0")
mat("M_Star_Purple", "#7A4FB0")
mat("M_Star_Glass", "#2F6FA0", emit=0.4)
mat("M_Star_Dome", "#9FE0F0", emit=0.3)
mat("M_Star_Beacon", "#FFB020", emit=4.0)

objs = []
groups = []

# ============================================================ civilian: teal commuter pod
b = B("SM_Civilian")
body = [(-3.3, 0), (-3.2, 0.4), (-2.4, 1.0), (-1.0, 1.35), (1.0, 1.4), (2.4, 1.15), (3.1, 0.65), (3.3, 0)]
b.lathe(body, axis="Y", seg=SEG, e=(1.0, 0.85), mat=lambda i, j: "M_Civ_Purple" if math.sin(2 * math.pi * (j + .5) / SEG) < -0.3 else "M_Civ_Teal")
canopy = [(-1.3, 0), (-1.0, 0.85), (0, 1.25), (1.0, 0.95), (1.5, 0)]
b.lathe(canopy, axis="Y", seg=SEG, c=(0, 0.8, 0.7), e=(0.95, 0.9), mat="M_Civ_Glass")
for s_ in (-1, 1):
    for y_ in (-0.9, -2.0):
        b.box((s_ * 1.28, y_, 0.1), (0.14, 0.55, 0.55), "M_Civ_Purple", rot=(0, 0, 0))   # portholes
b.prism([(-3.4, 0.7), (-2.4, 0.9), (-2.8, 2.3), (-3.6, 2.4)], "YZ", 0.2, "M_Civ_Teal")             # tail fin
for s in (-1, 1):
    b.prism([(s * 1.0, 1.4), (s * 2.6, -1.6), (s * 2.5, -2.5), (s * 0.9, -1.3)], "XY", 0.16, "M_Civ_Orange", c=(0, 0, -0.45))
b.lathe([(-3.75, 0), (-3.75, 0.5), (-3.2, 0.62), (-3.2, 0)], axis="Y", seg=SEG, mat=lambda i, j: "M_Civ_Glow" if i == 0 else "M_Civ_Purple")
objs.append(b.build())
groups.append([objs[-1]])

# ============================================================ cargo ship
b = B("SM_Cargo_Hull")
fus = [(-1.5, 0), (-1.4, 1.2), (0, 2.1), (3.0, 2.3), (5.2, 1.9), (6.4, 1.0), (6.7, 0)]
b.lathe(fus, axis="Y", seg=SEG, mat="M_Cargo_Orange")
b.lathe([(-1.6, 0), (-1.2, 0.9), (0, 1.35), (1.3, 1.0), (1.9, 0)], axis="Y", seg=SEG, c=(0, 4.9, 0.95), e=(0.95, 0.85), mat="M_Cargo_Glass")  # cockpit glass
b.lathe([(-6.7, 0), (-6.6, 0.5), (-1.5, 1.0), (-1.4, 0)], axis="Y", seg=16, c=(0, 0, 0.7), mat="M_Cargo_Orange")  # tail boom
b.prism([(-6.9, 1.0), (-4.8, 1.2), (-5.2, 4.3), (-7.0, 4.5)], "YZ", 0.35, "M_Cargo_Orange")        # fin
for s in (-1, 1):
    b.prism([(s * 1.4, 3.0), (s * 6.4, -1.8), (s * 6.4, -3.2), (s * 1.4, -1.2)], "XY", 0.4, "M_Cargo_Tan", c=(0, 0, -0.35))
    b.prism([(s * 0.4, -5.0), (s * 3.4, -6.2), (s * 3.3, -7.0), (s * 0.4, -6.8)], "XY", 0.22, "M_Cargo_Tan", c=(0, 0, 1.4))
    nac = [(-2.2, 0), (-2.2, 0.55), (1.8, 0.6), (2.6, 0.35), (2.9, 0)]
    b.lathe(nac, axis="Y", seg=14, c=(s * 3.7, 0.2, -0.95), mat=lambda i, j: "M_Cargo_Glow" if i == 0 else "M_Cargo_Teal")
# open cargo bay tray under the tail boom
b.box((0, -2.8, -2.45), (3.8, 9.6, 0.3), "M_Cargo_Green")
for s in (-1, 1):
    b.box((s * 1.9, -2.8, -1.25), (0.3, 9.6, 2.5), "M_Cargo_Green")
    b.box((s * 1.9, -2.8, -0.05), (0.5, 9.6, 0.25), "M_Cargo_GreenDark")
b.box((0, 2.0, -1.25), (3.8, 0.3, 2.5), "M_Cargo_Green")
b.box((0, -7.55, -2.0), (3.8, 0.3, 1.0), "M_Cargo_Green")
cargo_hull = b.build()
objs.append(cargo_hull)

rnd = random.Random(7)
b = B("SM_Cargo_Pod")
cols = ["M_Crate_Blue", "M_Crate_Purple", "M_Crate_Orange", "M_Crate_Wood"]
ys = [-0.9, -2.4, -3.9, -5.4, -6.9]
k = 0
for yi, y in enumerate(ys):
    for x in (-0.8, 0.8):
        b.box((x + rnd.uniform(-0.04, 0.04), y, -1.55), (1.45, 1.45, 1.45), cols[k % 4], rot=(0, 0, rnd.uniform(-5, 5)))
        k += 1
for y in (-1.6, -4.6, -6.1):
    b.box((rnd.uniform(-0.5, 0.5), y, -0.15), (1.4, 1.4, 1.4), cols[k % 4], rot=(0, 0, rnd.uniform(-8, 8)))
    k += 1
cargo_pod = b.build()
objs.append(cargo_pod)
groups.append([cargo_hull, cargo_pod])

b = B("SM_Cargo_Crate")
b.box((0, 0, 0), (1.5, 1.5, 1.5), "M_Crate_Orange")
b.box((0, 0, 0), (1.56, 0.3, 1.56), "M_Crate_Strap")
b.box((0, 0, 0), (0.3, 1.56, 1.56), "M_Crate_Strap")
objs.append(b.build())
groups.append([objs[-1]])

# ============================================================ star cruiser (AVOID: red/white stripes)
b = B("SM_StarCruiser")
SEGC = 48
P = [(-3.4, 0), (-3.4, 4.0), (-3.0, 4.0), (-2.2, 9.0), (-1.2, 14.0), (-0.2, 18.0), (0.5, 18.5), (1.7, 18.0), (2.5, 15.0), (3.1, 10.5),
     (3.5, 8.5), (4.9, 7.8), (5.3, 6.0), (5.3, 0)]


def cruiser_mat(i, j):
    stripe = (j // 2) % 2 == 0
    if i == 0:
        return "M_Star_Red"
    if i == 1:
        return "M_Star_White"
    if i == 2:
        return "M_Star_Purple"
    if i == 3:
        return "M_Star_White" if j % 2 == 0 else "M_Star_Red"
    if i == 4:
        return "M_Star_Red"
    if i in (5, 6):
        return "M_Star_Red" if stripe else "M_Star_White"
    if i in (7, 8):
        return "M_Star_Red" if (j // 4) % 2 == 0 else "M_Star_White"
    if i == 9:
        return "M_Star_Purple"
    if i == 10:
        return "M_Star_Glass"
    return "M_Star_Lavender"


b.lathe(P, axis="Z", seg=SEGC, mat=cruiser_mat, smooth=False)
b.lathe([(5.2, 0), (5.2, 4.6), (6.3, 4.0), (7.6, 2.4), (8.3, 0)], axis="Z", seg=SEGC, mat="M_Star_Dome")   # dome
for z0, z1, r0, r1, m in [(8.1, 10.4, 0.9, 0.7, "M_Star_Red"), (10.4, 12.6, 0.7, 0.5, "M_Star_White"), (12.6, 14.4, 0.5, 0.3, "M_Star_Red")]:
    b.lathe([(z0, 0), (z0, r0), (z1, r1), (z1, 0)], axis="Z", seg=12, mat=m)                                 # striped spire
b.lathe([(14.3, 0), (14.3, 0.45), (14.9, 0.4), (15.2, 0)], axis="Z", seg=10, mat="M_Star_Beacon")
b.lathe([(-8.4, 0), (-8.4, 2.6), (-7.2, 4.0), (-5.6, 4.9), (-3.5, 5.0), (-3.4, 0)], axis="Z", seg=SEGC,
        mat=lambda i, j: "M_Star_Red" if i in (0, 1, 3) else "M_Star_White")                                    # lower pod
for k in range(8):
    a = 2 * math.pi * k / 8 + math.pi / 8
    b.lathe([(0, 0), (0, 0.9), (0.7, 0.6), (1.0, 0)], axis="Z", seg=10, c=(math.cos(a) * 18.2, math.sin(a) * 18.2, 0.9), mat="M_Star_Beacon")
cruiser = b.build()
objs.append(cruiser)
groups.append([cruiser])

arrange(groups, gap=8, axis=0)
for o in objs:
    print("STUDIO:", o.name, tri_count(o), "tris")
