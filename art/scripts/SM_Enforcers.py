"""Enforcer ships, restyled in T-117 to the approved new-look concepts (T-107 version rebuilt).
Concepts: art/reference/enforcer/patrol_front34.jpg + patrol_side.png (faceted red/white striped saucer, white dome with
window ring, round headlights, grille, grey engine pods) and cruiser_front34.jpg + cruiser_side.png (long faceted wedge hull,
wide red/white bands, red cabin with dark windscreen, twin white rear engines, antenna with red lamp, big white TRACTOR DISH on the NOSE).
Both face +Y, Z up, 1 unit = 1 m, pivot = centre of the ship (as the greybox AEnforcerShip). Flat-shaded low-poly, flat colours.
The greybox draws them with SetActorScale3D(1.7): keep that, the meshes are built at PRE-scale size (as in T-107).
Enforcers stay red/white (hazard yellow/black chevrons are for avoid-only hazards).
Emissive material slots the Programmer can drive: M_Enf_LightRed / M_Enf_LightBlue (the two flashing beacons), M_Enf_Window
(patrol dome ring), M_Enf_Lamp (headlights), M_Enf_Glow (engine exhausts).
  SM_Enforcer_Patrol   8.6 x 8.6 x 6 m (saucer 4.9 m tall + antenna)
  SM_Enforcer_Cruiser  10.4 x 23 x 6.2 m. Tractor dish is on the NOSE now: its centre / beam start is (0, 10.9, 0)
                       (T-107 had it under the nose at (0, 7.0, -2.5)).
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from t107_lib import *  # noqa: E402,F401,F403

clean_scene()
mat("M_Enf_Red", "#D6392B")
mat("M_Enf_RedDark", "#A82A20")
mat("M_Enf_White", "#F4F1E8")
mat("M_Enf_Grey", "#8E8E86")
mat("M_Enf_DarkGrey", "#3E4B4C")
mat("M_Enf_DarkGlass", "#2E3B45")
mat("M_Enf_Window", "#9FE8F0", emit=3.0)
mat("M_Enf_Lamp", "#F6EBB4", emit=3.0)
mat("M_Enf_LightRed", "#FF2A2A", emit=4.0)
mat("M_Enf_LightBlue", "#2A8AFF", emit=4.0)
mat("M_Enf_Glow", "#FFC060", emit=4.0)

objs = []
groups = []

# ============================================================ patrol saucer
b = B("SM_Enforcer_Patrol")
SEG = 16
RINGS = [(-1.2, 0), (-1.2, 2.2), (-0.7, 3.4), (-0.15, 4.25), (0.25, 4.3), (0.65, 4.2), (1.3, 3.6), (1.9, 2.7), (2.1, 2.0)]


def patrol_mat(i, j):
    if i in (0, 1, 2):
        return "M_Enf_Red" if i != 1 else "M_Enf_RedDark"      # red lower belly
    if i == 3:
        return "M_Enf_Red"
    if i == 4:
        return "M_Enf_White"                                     # white rim band
    return "M_Enf_Red" if (j // 2) % 2 == 0 else "M_Enf_White"   # broad red/white stripes on the top slope


b.lathe(RINGS, axis="Z", seg=SEG, mat=patrol_mat, smooth=False)
# central faceted white dome with a window ring (red and lit windows alternate)
DOME = [(2.0, 0), (2.0, 2.0), (2.25, 2.0), (2.85, 1.85), (3.05, 2.0), (3.9, 0)]
b.lathe(DOME, axis="Z", seg=12, smooth=False,
        mat=lambda i, j: {0: "M_Enf_White", 1: "M_Enf_White", 2: ("M_Enf_Window" if j % 2 == 0 else "M_Enf_Red"),
                          3: "M_Enf_White", 4: ("M_Enf_White" if j % 2 == 0 else "M_Enf_Red")}[i])
b.lathe([(3.85, 0), (3.85, 0.07), (5.0, 0.05), (5.0, 0)], axis="Z", seg=6, mat="M_Enf_Grey", smooth=False)                 # antenna
b.lathe([(4.95, 0), (4.95, 0.26), (5.4, 0.2), (5.55, 0)], axis="Z", seg=8, mat="M_Enf_LightRed", smooth=False)
for s in (-1, 1):                                                                                                         # flashing beacons
    b.lathe([(0, 0), (0, 0.45), (0.4, 0.38), (0.55, 0)], axis="Z", seg=8, c=(s * 3.0, 0, 1.65),
            mat="M_Enf_LightRed" if s < 0 else "M_Enf_LightBlue", smooth=False)
for s in (-1, 1):                                                                                                         # round headlights
    b.lathe([(3.7, 0), (3.7, 0.52), (4.45, 0.52), (4.45, 0)], axis="Y", seg=8, c=(s * 1.55, 0, 0.2), mat="M_Enf_Grey", smooth=False)
    b.lathe([(4.44, 0), (4.44, 0.38), (4.55, 0.38), (4.55, 0)], axis="Y", seg=8, c=(s * 1.55, 0, 0.2), mat="M_Enf_Lamp", smooth=False)
b.box((0, 4.27, 0.15), (1.7, 0.2, 0.55), "M_Enf_DarkGlass")                                                                # grille
b.box((0, 4.29, -0.15), (0.5, 0.1, 0.12), "M_Enf_Grey")
b.box((0, 4.33, 0.15), (1.9, 0.08, 0.1), "M_Enf_White")                                                                    # grille bar
for sx, sy, sz in ((-2.8, -2.8, -0.15), (2.8, -2.8, -0.15), (0.0, -3.6, -0.55)):                                          # grey octagonal engine pods
    b.lathe([(-0.8, 0), (-0.8, 0.5), (0.0, 0.55), (0.8, 0.45), (0.8, 0)], axis="Y", seg=8, c=(sx, sy, sz),
            mat=lambda i, j: "M_Enf_Glow" if i == 0 else "M_Enf_Grey", smooth=False)
patrol = b.build()
objs.append(patrol)
groups.append([patrol])

# ============================================================ cruiser
b = B("SM_Enforcer_Cruiser")
SEGC = 16
H0 = [(-9.4, 0), (-9.2, 2.4), (-7.8, 3.9), (-5.0, 4.8), (-2.0, 5.1), (1.5, 5.2), (4.5, 5.0), (7.0, 4.4), (8.6, 3.3), (9.3, 2.2), (9.5, 0)]
H = [H0[0]]
for p0, p1 in zip(H0[1:-1], H0[2:-1]):          # subdivide the long middle rings so the diagonal stripes stay smooth
    H += [p0, ((p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2)]
H += [H0[-2], H0[-1]]
HROT = math.pi / SEGC


def hull_mat(i, j):
    """Broad diagonal red/white swooshes over the top (stripe coordinate y - 1.1|x|), red flanks with a white lower skirt, white belly."""
    y = (H[i][0] + H[i + 1][0]) / 2
    r = (H[i][1] + H[i + 1][1]) / 2
    t = 2 * math.pi * (j + .5) / SEGC + HROT
    x, z = r * math.cos(t), r * math.sin(t) * 0.5
    if z < -1.3:
        return "M_Enf_White"                                            # white belly
    if z < -0.55:
        return "M_Enf_Red"                                              # red lower flank
    return "M_Enf_White" if math.floor((y - 1.1 * abs(x)) / 3.4) % 2 == 0 else "M_Enf_Red"


b.lathe(H, axis="Y", seg=SEGC, e=(1.0, 0.5), mat="M_Enf_White", smooth=False, rot=HROT)
# cut the hull along the stripe edges so the diagonal swooshes are clean, then colour every face by its centroid
import bmesh as _bm
for k in range(-5, 4):
    c = k * 3.4
    for nx in (-1.1, 1.1, None):
        if nx is None:
            co, no = (0, 0, 0), (1, 0, 0)
        else:
            co, no = (0, c, 0), (nx, 1, 0)
        geom = list(b.bm.verts) + list(b.bm.edges) + list(b.bm.faces)
        _bm.ops.bisect_plane(b.bm, geom=geom, dist=1e-4, plane_co=co, plane_no=no)
    if k == -5:
        pass
for f in b.bm.faces:
    cx, cy, cz = f.calc_center_median()
    if cz < -1.3:
        m = "M_Enf_White"
    elif cz < -0.55:
        m = "M_Enf_Red"
    else:
        m = "M_Enf_White" if math.floor((cy - 1.1 * abs(cx)) / 3.4) % 2 == 0 else "M_Enf_Red"
    f.material_index = b.slot(m)
# rounded red cabin canopy: faceted lozenge, dark glass windscreen/side windows wrapping the front, white roof cap
CAB = [(-4.4, 0), (-4.0, 1.7), (-2.6, 2.0), (-1.6, 2.0), (-0.4, 1.9), (0.4, 1.6), (1.0, 1.0), (1.2, 0)]
CSEG = 12


def cab_mat(i, j):
    s_ = math.sin(2 * math.pi * (j + .5) / CSEG)
    if s_ < -0.3:
        return None
    if i in (2, 3, 4, 5) and -0.1 < s_ < 0.8:
        return "M_Enf_DarkGlass"
    return "M_Enf_White" if (i == 1 and s_ > 0.7) or s_ > 0.92 else "M_Enf_Red"


b.lathe(CAB, axis="Y", seg=CSEG, c=(0, 0, 2.1), e=(0.85, 0.8), mat=cab_mat, smooth=False)
for s in (-1, 1):
    b.lathe([(0, 0), (0, 0.4), (0.35, 0.3), (0.45, 0)], axis="Z", seg=8, c=(s * 1.0, -3.0, 3.55),
            mat="M_Enf_LightRed" if s < 0 else "M_Enf_LightBlue", smooth=False)                                               # flashing beacons
    # twin white rear engines on the shoulders, dark ring, glowing exhaust
    b.lathe([(-1.0, 0), (-1.0, 0.8), (-0.6, 0.95), (1.8, 0.95), (2.3, 0.7), (2.3, 0)], axis="Y", seg=8, c=(s * 2.2, -8.6, 1.5),
            mat=lambda i, j: {0: "M_Enf_Glow", 1: "M_Enf_DarkGrey", 2: "M_Enf_White", 3: "M_Enf_White", 4: "M_Enf_White"}[i], smooth=False)
    b.lathe([(-0.1, 0), (-0.1, 0.98), (0.2, 0.98), (0.2, 0)], axis="Y", seg=8, c=(s * 2.2, -7.6, 1.5), mat="M_Enf_DarkGrey", smooth=False)
b.lathe([(0, 0), (0, 0.08), (1.6, 0.06), (1.6, 0)], axis="Z", seg=6, c=(0, -3.8, 2.4), mat="M_Enf_White", smooth=False)         # antenna mast
b.lathe([(1.55, 0), (1.55, 0.3), (1.9, 0.26), (1.95, 0)], axis="Z", seg=8, c=(0, -3.8, 2.4), mat="M_Enf_Red", smooth=False)  # red lamp cap
# tractor dish on the nose: faceted white bowl facing +Y, grey feed cone in the middle
b.lathe([(9.4, 0), (9.4, 0.9), (10.6, 2.6), (10.95, 2.6), (10.95, 2.45), (10.1, 0.8), (10.1, 0)], axis="Y", seg=12, mat="M_Enf_White", smooth=False)
b.lathe([(10.1, 0), (10.1, 0.3), (10.9, 0.22), (11.25, 0)], axis="Y", seg=8, mat="M_Enf_Grey", smooth=False)
b.lathe([(11.2, 0), (11.2, 0.12), (11.3, 0.1), (11.3, 0)], axis="Y", seg=8, mat="M_Enf_LightRed", smooth=False)
cruiser = b.build()
objs.append(cruiser)
groups.append([cruiser])

arrange(groups, gap=8, axis=0)
for o in objs:
    print("STUDIO:", o.name, tri_count(o), "tris")
