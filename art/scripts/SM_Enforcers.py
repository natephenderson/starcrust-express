"""Enforcer ships (T-107): patrol saucer and cruiser. Concepts: art/reference/enforcer/sheet_patrol.png (pick A, striped dome
saucer) and sheet_cruiser.png (pick A, red/white hazard-stripe cruiser). Both face +Y, Z up, 1 unit = 1 m, pivot = centre
of the ship (as the greybox AEnforcerShip). The greybox draws them with SetActorScale3D(1.7), so these meshes are built at the
PRE-scale size (patrol 8.6 m across, cruiser 23 m long) and at actor scale 1.7 come out the same size as the greybox.
Emissive material slots the Programmer can drive: M_Enf_LightRed / M_Enf_LightBlue (the two flashing beacons), M_Enf_Window.
  SM_Enforcer_Patrol   8.6 x 8.6 x 6.2 m
  SM_Enforcer_Cruiser  10.6 x 24 x 7.6 m. Tractor dish centre at (0, 7.4, -2.5); the beam starts there.
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from t107_lib import *  # noqa: E402,F401,F403

clean_scene()
mat("M_Enf_Red", "#D8362E")
mat("M_Enf_White", "#F2EFE9")
mat("M_Enf_Purple", "#7C5BB8")
mat("M_Enf_Blue", "#3F9BE0")
mat("M_Enf_Grey", "#8E95A8")
mat("M_Enf_Teal", "#3FD0D8")
mat("M_Enf_Glass", "#9FE0F0", emit=0.3)
mat("M_Enf_DarkGlass", "#243A5A", emit=0.3)
mat("M_Enf_Window", "#5FE3FF", emit=3.0)
mat("M_Enf_LightRed", "#FF2A2A", emit=4.0)
mat("M_Enf_LightBlue", "#2A8AFF", emit=4.0)
mat("M_Enf_Glow", "#7FD8FF", emit=4.0)
mat("M_Enf_Gold", "#F5C230")

objs = []
groups = []

# ============================================================ patrol saucer (sheet_patrol pick A)
b = B("SM_Enforcer_Patrol")
SEG = 40
P = [(-1.6, 0), (-1.6, 2.2), (-1.2, 3.2), (-0.5, 4.0), (0.3, 4.3), (1.0, 4.0), (1.7, 3.3), (2.2, 2.2), (2.4, 1.3), (2.4, 0)]


def patrol_mat(i, j):
    if i in (0, 1, 2):
        return "M_Enf_Purple"
    if i in (3, 4):
        return "M_Enf_White"
    return "M_Enf_Red" if (j // 3) % 2 == 0 else "M_Enf_White"


b.lathe(P, axis="Z", seg=SEG, mat=patrol_mat, smooth=False)
for k in range(12):                                   # lit windows along the white band
    a = 2 * math.pi * k / 12
    b.box((math.cos(a) * 4.18, math.sin(a) * 4.18, 0.35), (0.95, 0.14, 0.5), "M_Enf_Window", rot=(0, 0, math.degrees(a) + 90))
b.lathe([(2.3, 0), (2.3, 2.1), (2.6, 2.2), (2.8, 1.6), (2.8, 0)], axis="Z", seg=SEG, mat="M_Enf_Teal", smooth=False)        # top platform
b.lathe([(2.8, 0), (2.8, 1.1), (3.4, 1.0), (4.0, 0.6), (4.3, 0)], axis="Z", seg=SEG, mat="M_Enf_Glass")                      # dome
b.lathe([(4.2, 0), (4.2, 0.07), (5.6, 0.05), (5.6, 0)], axis="Z", seg=8, mat="M_Enf_Grey")                                   # antenna
b.lathe([(5.5, 0), (5.5, 0.3), (5.9, 0.2), (6.2, 0)], axis="Z", seg=10, mat="M_Enf_LightRed")
for s in (-1, 1):                                                                                                            # flashing beacons
    b.lathe([(0, 0), (0, 0.5), (0.45, 0.4), (0.65, 0)], axis="Z", seg=10, c=(s * 1.7, 0, 2.55), mat="M_Enf_LightRed" if s < 0 else "M_Enf_LightBlue")
for k in range(3):                                                                                                           # engine pods
    a = 2 * math.pi * k / 3 + math.pi / 2
    b.lathe([(-2.6, 0), (-2.6, 0.65), (-1.9, 0.8), (-1.5, 0.7), (-1.5, 0)], axis="Z", seg=12,
            c=(math.cos(a) * 2.5, math.sin(a) * 2.5, 0), mat=lambda i, j: "M_Enf_Glow" if i == 0 else "M_Enf_Grey")
    b.box((math.cos(a) * 2.5, math.sin(a) * 2.5, -1.45), (0.4, 0.4, 0.5), "M_Enf_Grey")
patrol = b.build()
objs.append(patrol)
groups.append([patrol])

# ============================================================ cruiser (sheet_cruiser pick A)
b = B("SM_Enforcer_Cruiser")
SEGC = 32
H = [(-10.5, 0), (-10.2, 2.2), (-9.0, 3.6), (-7.0, 4.6), (-4.5, 5.1), (-2.0, 5.2), (0.5, 5.15), (3.0, 4.9), (5.5, 4.5), (7.5, 3.9), (9.0, 3.1), (10.0, 2.1), (10.4, 1.0), (10.6, 0)]


def hull_mat(i, j):
    top = math.sin(2 * math.pi * (j + .5) / SEGC) > 0.05
    if not top:
        return "M_Enf_White"
    if i in (5, 6):
        return "M_Enf_Blue"
    return "M_Enf_Red" if i % 2 == 1 else "M_Enf_White"


b.lathe(H, axis="Y", seg=SEGC, e=(1.0, 0.5), mat=hull_mat, smooth=False)
b.lathe([(-3.2, 0), (-2.7, 1.5), (0, 1.9), (2.6, 1.5), (3.2, 0)], axis="Y", seg=20, c=(0, -1.6, 2.5), e=(1.0, 0.75),
        mat=lambda i, j: "M_Enf_White")                                                                                   # bridge
for s in (-1, 1):
    for y in (-3.4, -2.2, -1.0, 0.2):
        b.box((s * 1.78, y, 2.65), (0.3, 0.85, 0.6), "M_Enf_DarkGlass")                                      # bridge windows
b.lathe([(0, 0), (0, 1.2), (0.6, 1.0), (0.9, 0.5), (1.0, 0)], axis="Z", seg=16, c=(0, -1.6, 3.9), mat="M_Enf_Glass")        # cupola
for s in (-1, 1):
    b.lathe([(0, 0), (0, 0.5), (0.4, 0.4), (0.55, 0)], axis="Z", seg=10, c=(s * 0.9, -4.8, 3.0), mat="M_Enf_LightRed" if s < 0 else "M_Enf_LightBlue")
    b.lathe([(0, 0), (0, 0.1), (3.2, 0.06), (3.2, 0)], axis="Z", seg=6, c=(s * 1.2, -4.2, 3.0), mat="M_Enf_Grey")                 # antennas
    nozzle = [(-11.7, 0), (-11.7, 1.25), (-10.8, 1.45), (-9.2, 1.1), (-9.2, 0)]
    b.lathe(nozzle, axis="Y", seg=14, c=(s * 2.6, 0, -0.2), mat=lambda i, j: "M_Enf_Glow" if i == 0 else "M_Enf_Grey")
    b.prism([(s * 4.2, -5.0), (s * 7.4, -9.8), (s * 7.4, -10.6), (s * 3.0, -9.5)], "XY", 0.35, "M_Enf_Red", c=(0, 0, -0.1))      # tail fins
# tractor dish under the nose (gold bowl, faces forward)
b.lathe([(-0.3, 0), (-0.3, 0.8), (0.4, 1.5), (1.1, 1.9), (1.2, 0)], axis="Y", seg=20, c=(0, 7.0, -2.5), mat="M_Enf_Gold")
b.lathe([(0.0, 0), (0.0, 0.35), (0.8, 0.12), (0.9, 0)], axis="Y", seg=10, c=(0, 7.0, -2.5), mat="M_Enf_LightRed")
b.box((0, 6.2, -1.7), (0.5, 0.5, 1.2), "M_Enf_Grey")
cruiser = b.build()
objs.append(cruiser)
groups.append([cruiser])

arrange(groups, gap=8, axis=0)
for o in objs:
    print("STUDIO:", o.name, tri_count(o), "tris")
