"""Warp tunnel modular kit, restyled to the approved frame 1 (T-120; first built in T-107).
Look: art/reference/tunnel/tunnel_1_faceted_bend_I1.jpg, palette from art/style/style_guide.md ("faded street cel").

Same mesh names, pivots and 60 m reference radius as T-107 (Unreal scales a piece uniformly by R / 60 m). Tube axis = +Y,
origin on the centre line. Ring pieces are centred on y = 0; longitudinal pieces (rail, deck, lane marking, shell) start at
y = 0 and run to +30 m (= one rib spacing, 0.5 R) and are cut into slices so a spline mesh can bend them.
The tube is a 16-sided prism: its flats (inscribed radius) sit at R, so the deck still touches the wall.
  SM_Tunnel_Rib         minor rib ring: chunky faceted olive, light moss inner face, dark sides
  SM_Tunnel_RibMajor    major rib ring: bigger and deeper, same colouring
  SM_Tunnel_Rail        one olive/khaki longitudinal rail at the top of the tube (rotate about Y for the other 5)
  SM_Tunnel_Deck        sage road, cream edge lines, khaki kerbs (0.58 R below the centre, 1.62 R wide)
  SM_Tunnel_LaneMarking cream lane dashes for the 4-lane deck (3 dividers), sits 0.15 m above the deck
  SM_Tunnel_Shell       NEW: flat very-light-teal glass panels with olive seams, translucent (alpha is in the FBX slot)
All slots are NEW names (M_Tun2_*): the game's TunnelTrack recolours only the old M_Tun_* slots, so these keep their painted colours.
Flat colour only: no emission, no gradients, no outlines.
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from t107_lib import *  # noqa: E402,F401,F403

clean_scene()
R = 60.0
SEG = 16
APO = 1.0 / math.cos(math.pi / SEG)     # circumradius factor so the flats sit at R
ROT = math.pi / SEG                     # flats (not corners) at top, bottom and sides
L = 30.0

mat("M_Tun2_RibSide", "#6A6E3E")
mat("M_Tun2_RibTop", "#A3AB62")
mat("M_Tun2_MajSide", "#5A5E36")
mat("M_Tun2_MajTop", "#939C58")
mat("M_Tun2_Rail", "#8A8456")
mat("M_Tun2_RailTop", "#B3AC7A")
mat("M_Tun2_Road", "#8E9374")
mat("M_Tun2_RoadAlt", "#868B6D")
mat("M_Tun2_EdgeLine", "#E4D9B2")
mat("M_Tun2_Kerb", "#7A7452")
mat("M_Tun2_KerbTop", "#A29B6E")
mat("M_Tun2_DeckSide", "#5F5B42")
mat("M_Tun2_Dash", "#E4D9B2")
mat("M_Tun2_Glass", "#D2EEE8", alpha=0.16)
mat("M_Tun2_Seam", "#6E6F3C", alpha=0.55)

objs = []


def ring(name, rin, depth, side, top):
    """Faceted ring: inner face (top) is the light one seen from inside, the two annulus sides are dark."""
    b = B(name)
    h = depth / 2
    r1, r2 = rin * APO, R * APO
    prof = [(-h, r1), (-h + 1.0, r2), (h - 1.0, r2), (h, r1)]
    b.lathe(prof, axis="Y", seg=SEG, closed=True, smooth=False, rot=ROT,
            mat=lambda i, j: top if i == 3 else side)
    return b.build()


objs.append(ring("SM_Tunnel_Rib", R - 0.075 * R, 0.07 * R, "M_Tun2_RibSide", "M_Tun2_RibTop"))
objs.append(ring("SM_Tunnel_RibMajor", R - 0.13 * R, 0.11 * R, "M_Tun2_MajSide", "M_Tun2_MajTop"))

# ---- rail: chunky trapezoid hugging the flat at the top of the tube
b = B("SM_Tunnel_Rail")
zb = R - 2.2
pts = [(-1.1, zb), (1.1, zb), (0.7, zb + 1.5), (0.3, zb + 1.8), (-0.3, zb + 1.8), (-0.7, zb + 1.5)]
b.sweep(pts, 0.0, L, 10, lambda i, k: "M_Tun2_RailTop" if i == 3 else "M_Tun2_Rail")
objs.append(b.build())

# ---- deck: top at -0.58 R, 1.62 R wide. Sage road, cream edge line, khaki kerb on each side.
zt = -0.58 * R
hw = 0.81 * R
b = B("SM_Tunnel_Deck")
pts = [(-hw, zt - 2.0), (hw, zt - 2.0), (hw, zt), (hw - 2.2, zt), (hw - 3.4, zt), (-hw + 3.4, zt), (-hw + 2.2, zt), (-hw, zt)]


def deck_mat(i, k):
    if i in (1, 7, 0):
        return "M_Tun2_DeckSide"
    if i in (2, 6):
        return "M_Tun2_Kerb"
    if i in (3, 5):
        return "M_Tun2_EdgeLine" if k != 4 else "M_Tun2_Road"      # a worn gap in the edge line
    return "M_Tun2_RoadAlt" if k in (1, 4) else "M_Tun2_Road"        # flat patched bands in the road


b.sweep(pts, 0.0, L, 6, deck_mat)
for sx in (-1, 1):
    b.box((sx * (hw - 0.8), L / 2, zt + 0.45), (1.6, L, 0.9), "M_Tun2_Kerb")
    b.box((sx * (hw - 0.8), L / 2, zt + 0.95), (1.2, L, 0.2), "M_Tun2_KerbTop")
objs.append(b.build())

# ---- lane markings: 4 lanes -> 3 dividers, 15 m dashes every 30 m
b = B("SM_Tunnel_LaneMarking")
for x in (-hw / 2, 0.0, hw / 2):
    b.box((x, 7.5, zt + 0.075), (3.0, 15.0, 0.15), "M_Tun2_Dash")
objs.append(b.build())

# ---- shell: 16 flat panels, translucent; thin olive seams on every corner edge and a seam across the middle
b = B("SM_Tunnel_Shell")
rs = (R - 0.35) * APO
n = 2
ys = [L * k / n for k in range(n + 1)]
for j in range(SEG):
    t0, t1 = 2 * math.pi * j / SEG + ROT, 2 * math.pi * (j + 1) / SEG + ROT
    for k in range(n):
        vs = [b.bm.verts.new((rs * math.cos(t) , y, rs * math.sin(t))) for t, y in ((t0, ys[k]), (t1, ys[k]), (t1, ys[k + 1]), (t0, ys[k + 1]))]
        b._face(vs, "M_Tun2_Glass", rev=True)
    # seam strips along the corner at t0 (narrow quad, offset slightly inside)
    rr = rs - 0.1
    w = 0.45
    for (ta, tb) in ((t0, t0),):
        pa = (rr * math.cos(ta), 0.0, rr * math.sin(ta))
        d = (-math.sin(ta), 0.0, math.cos(ta))
        vs = [b.bm.verts.new((pa[0] + s * d[0] * w, y, pa[2] + s * d[2] * w)) for (s, y) in ((-1, 0.0), (1, 0.0), (1, L), (-1, L))]
        b._face(vs, "M_Tun2_Seam", rev=True)
    # cross seam at mid-length
    ra, rb = rr, rr
    vs = [b.bm.verts.new((ra * math.cos(t0), L / 2 - w, ra * math.sin(t0))), b.bm.verts.new((rb * math.cos(t1), L / 2 - w, rb * math.sin(t1))),
          b.bm.verts.new((rb * math.cos(t1), L / 2 + w, rb * math.sin(t1))), b.bm.verts.new((ra * math.cos(t0), L / 2 + w, ra * math.sin(t0)))]
    b._face(vs, "M_Tun2_Seam", rev=True)
objs.append(b.build())

arrange(objs, gap=10, axis=0)
for o in objs:
    print("STUDIO:", o.name, tri_count(o), "tris")
