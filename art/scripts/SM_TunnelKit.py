"""Warp tunnel modular kit (T-107). Matches art/reference/tunnel/r2_frame1_straight.png and the T-068 look in TunnelTrack.h.

Reference tunnel radius 60 m (TunnelTrack default 6000 cm); Unreal scales a piece uniformly by R / 60 m. Tube axis = +Y,
origin on the centre line. Ring pieces are centred on y = 0; the longitudinal pieces (rail, deck, lane marking) start at
y = 0 and run to +30 m (= one rib spacing, 0.5 R) and are cut into slices so a spline mesh can bend them.
  SM_Tunnel_Rib         minor rib ring (pink, cream core line)     0.07 R wide, 0.06 R deep
  SM_Tunnel_RibMajor    major rib ring (orange, cream edge lines)  0.12 R wide, 0.10 R deep
  SM_Tunnel_Rail        one glowing longitudinal rail, at the top of the tube (rotate about Y for the other 5)
  SM_Tunnel_Deck        lane deck: purple road, bands, teal edge tiles (0.58 R below the centre, 1.62 R wide)
  SM_Tunnel_LaneMarking pink lane dashes for the 4-lane deck (3 dividers), sits 0.15 m above the deck
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from t107_lib import *  # noqa: E402,F401,F403

clean_scene()
R = 60.0
SEG = 48
L = 30.0

mat("M_Tun_RibPink", "#FF4FA8", emit=1.6)
mat("M_Tun_RibOrange", "#FF8A2A", emit=1.4)
mat("M_Tun_Core", "#FFF0C8", emit=3.0)
mat("M_Tun_Rail", "#8C78E6", emit=2.0)
mat("M_Tun_Deck", "#3A1F5C")
mat("M_Tun_DeckAlt", "#4A2870")
mat("M_Tun_DeckEdge", "#27E6D6", emit=1.2)
mat("M_Tun_Dash", "#FF4FA8", emit=2.0)

objs = []

# ---- minor rib: body r in [R-3.6, R], 4.2 m wide; cream core line on the inner face
b = B("SM_Tunnel_Rib")
r1, r2, h = R - 0.06 * R, R, 0.035 * R
prof = [(-h, r1), (-h, r2), (h, r2), (h, r1), (0.7, r1), (-0.7, r1)]
b.lathe(prof, axis="Y", seg=SEG, closed=True, smooth=False, mat=lambda i, j: "M_Tun_Core" if i == 4 else "M_Tun_RibPink")
objs.append(b.build())

# ---- major rib: 7.2 m wide, 6 m deep, orange with cream lines along both edges of the inner face
b = B("SM_Tunnel_RibMajor")
r1, r2, h = R - 0.10 * R, R, 0.06 * R
prof = [(-h, r1), (-h, r2), (h, r2), (h, r1), (h - 0.8, r1), (-h + 0.8, r1)]
b.lathe(prof, axis="Y", seg=SEG, closed=True, smooth=False, mat=lambda i, j: "M_Tun_Core" if i in (3, 5) else "M_Tun_RibOrange")
objs.append(b.build())

# ---- rail: trapezoid section with a cream glow line on top, hugging the shell at the top of the tube
b = B("SM_Tunnel_Rail")
zb = R - 2.2
pts = [(-0.9, zb), (0.9, zb), (0.55, zb + 1.4), (0.25, zb + 1.7), (-0.25, zb + 1.7), (-0.55, zb + 1.4)]
b.sweep(pts, 0.0, L, 10, lambda i, k: "M_Tun_Core" if i == 3 else "M_Tun_Rail")
objs.append(b.build())

# ---- deck: flat road, top at -0.58 R, 1.62 R wide, bands + teal edge tiles
zt = -0.58 * R
hw = 0.81 * R
ew = 3.0
b = B("SM_Tunnel_Deck")
pts = [(-hw, zt - 2.0), (hw, zt - 2.0), (hw, zt), (hw - ew, zt), (-hw + ew, zt), (-hw, zt)]


def deck_mat(i, k):
    if i == 3:  # centre top
        return "M_Tun_Deck" if k < 3 else "M_Tun_DeckAlt"
    if i in (2, 4):  # edge tiles, a dark gap every third slice
        return "M_Tun_DeckEdge" if k % 3 != 2 else "M_Tun_Deck"
    return "M_Tun_Deck"


# note: edges: 0 bottom, 1 right side, 2 right edge top, 3 centre top, 4 left edge top, 5 left side
b.sweep(pts, 0.0, L, 6, lambda i, k: deck_mat(i if i != 5 else 5, k) if i != 5 else "M_Tun_Deck")
objs.append(b.build())

# ---- lane markings: 4 lanes -> 3 dividers, 15 m dashes every 30 m
b = B("SM_Tunnel_LaneMarking")
for x in (-hw / 2, 0.0, hw / 2):
    b.box((x, 7.5, zt + 0.075), (3.0, 15.0, 0.15), "M_Tun_Dash")
objs.append(b.build())

arrange(objs, gap=10, axis=0)
for o in objs:
    print("STUDIO:", o.name, tri_count(o), "tris")
