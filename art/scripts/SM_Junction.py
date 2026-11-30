"""Plorzod's junction start kit (T-123). Look: art/reference/junction/junction_A.jpg. Flat-shaded, flat colour slots, no outlines, no readable words.

Built for the 60 m reference tunnel (Unreal scales a piece uniformly by tunnel R / 60 m). Z up, +Y forward, 1 unit = 1 m.
  SM_Junction_Shop       Peppy Plorzod's drive-through shop at the tunnel mouth: teal/cream box, tilted rooftop pizza-mascot sign, striped awning,
                         serving hatch with pizza boxes, glyph menu board, recycling door. Origin = centre of the FRONT face on the ground; front (hatch side) faces +Y.
                         44 x 30 x 26 m body x 1.6 = 70 x 48 x 42 m (rooftop sign to 70 m, awning out to 13 m, pavement 86 x 64 m).
  SM_Junction_LaunchRamp The launch ramp: 90 m wide, 80 m long, rises 6 m, slate road with five cream-edged yellow chevrons and glowing edge lamps.
                         Origin = centre of the LOW end on the ground (y = 0), ramp runs to +Y.
  SM_Junction_KerbLight  One road-edge lamp (2 x 2 x 2 m) for instancing along the approach, as seen on the concept's kerb.
The mouth itself is the T-120 tunnel kit; the banners and arrow signs on the concept are the T-120 sign kit (this file adds nothing for them).
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m3_lib import *  # noqa: E402,F401,F403

clean_scene()
sign_mats()
mat("M_Jct_Pave", "#A29B6E")
mat("M_Jct_PaveEdge", "#7A7452")
mat("M_Jct_Hatch", "#2C3A3A")
mat("M_Jct_Steel", "#9AA0A0")
mat("M_Jct_Box", "#D8B070")
mat("M_Jct_Recycle", "#5E9A5A")
mat("M_Jct_Road", "#58656A")
mat("M_Jct_RampSide", "#5F5B42")
mat("M_Jct_Lamp", "#FFF1A8", emit=1.6)
mat("M_Jct_Window", "#FFD76A", emit=1.2)

objs = []

# ================================================================ shop
b = B("SM_Junction_Shop")
SHOP_SCALE = 1.6
W, D, H = 44.0, 30.0, 26.0
b.box((0, -12, 0.4), (54, 40, 0.8), "M_Jct_Pave")
b.box((0, -12, 0.9), (54.4, 40.4, 0.3), "M_Jct_PaveEdge")                      # kerb edge band
b.box((0, -D / 2, 2.0), (W + 0.6, D + 0.6, 4.0), S("TealDark"))                # plinth
b.box((0, -D / 2, 10.5), (W, D, 13.0), S("Cream"))                              # cream mid band
b.box((0, -D / 2 + 0.15, 21.5), (W + 0.4, D + 0.3, 9.0), S("Teal"))             # teal upper band
b.box((0, -D / 2, H + 0.7), (W + 1.6, D + 1.6, 1.4), S("TealDark"))             # parapet
b.box((0, -D / 2, H + 1.45), (W - 1.0, D - 1.0, 0.3), S("CreamShade"))          # roof top
b.box((0.2, 0.15, 4.35), (W + 0.7, 0.3, 0.7), S("Khaki"))                       # ledge under the cream band

# flat painted grime and peeling patches on the front
rng = random.Random(7)
for (px, pz, gw, gh, m) in ((-16, 23, 9, 3.4, "Grime"), (9, 22, 7, 3.0, "Grime"), (16, 14, 6, 4.5, "CreamShade"), (-4, 7.4, 8, 2.6, "Grime"),
                            (-19, 15.5, 4, 3.5, "Grime"), (3, 25.2, 5, 1.6, "Cream")):
    blob = [(px + gw / 2 * math.cos(k * math.pi / 3) * rng.uniform(0.6, 1.1), pz + gh / 2 * math.sin(k * math.pi / 3) * rng.uniform(0.6, 1.1)) for k in range(6)]
    board(b, blob, 0.02, 0.14, S(m))

# serving hatch (x -9.5 .. 6.5, z 6.2 .. 15) with dark interior, steel ledge, pizza boxes
hx, hw = -1.5, 16.0
board(b, rect(hw + 2.4, 9.6 + 2.4), 0.0, 0.5, S("TealDark"), x=hx, z=10.6)
board(b, rect(hw, 9.6), 0.5, 0.25, "M_Jct_Hatch", x=hx, z=10.6)
b.box((hx, 0.9, 12.6), (hw - 1, 0.5, 5.0), S("Slate"))                               # inner shelves
b.box((hx, 0.9, 9.0), (hw - 1, 0.5, 0.35), "M_Jct_Steel")
b.box((hx, 2.6, 6.0), (hw + 2.4, 5.2, 0.8), "M_Jct_Steel")                             # steel counter ledge
for i, (bx, ang, bh) in enumerate(((-4.0, 4, 1.1), (-3.3, -6, 1.2), (-3.8, 3, 1.1), (3.6, -5, 1.2), (3.8, 4, 1.1))):
    cz = 6.4 + (i if i < 3 else i - 3) * (bh + 0.05) + bh / 2
    b.box((hx + bx, 2.7, cz), (5.8, 5.8, bh), "M_Jct_Box", rot=(0, 0, ang))
    b.box((hx + bx, 2.7, cz + bh / 2 + 0.02), (3.4, 3.4, 0.08), S("Red"), rot=(0, 0, ang))
# striped awning (teal and cream; red/white stripes are reserved for Enforcers)
AW, n = 28.0, 8
for i in range(n):
    xc = hx - AW / 2 + AW / n * (i + 0.5) + 0.0
    m = S("Teal") if i % 2 == 0 else S("Cream")
    b.prism([(0, 17.4), (8.0, 14.2), (8.0, 13.3), (0, 16.5)], "YZ", AW / n, m, c=(xc, 0, 0))
    b.prism([(8.0, 14.2), (8.4, 13.4), (8.4, 11.9), (8.0, 13.3)], "YZ", AW / n, m, c=(xc, 0, 0))
for sx in (-1, 1):
    b.box((hx + sx * (AW / 2 - 0.5), 8.0, 7.5), (0.7, 0.7, 15.0 * 0.5), S("Khaki"))
b.box((hx, 0.4, 17.8), (AW + 1, 0.8, 0.8), S("Khaki"))

# menu board with glyph rows, left of the hatch
mx = -17.2
b.box((mx, 0.5, 11.5), (8.2, 1.0, 10.4), S("Brown"))
board(b, rect(7.0, 9.2), 1.0, 0.25, S("Slate"), x=mx, z=11.5)
glyph_row(b, mx, 14.8, 5.4, 1.5, 3, 61, 1.25, S("Cream"), d=0.2)
for i in range(4):
    glyph_row(b, mx - 0.3, 12.6 - i * 1.7, 4.8, 0.7, 4, 62 + i, 1.25, S("CreamShade"), d=0.15)
board(b, [(0, 0), (3.2, 0), (0, 3.2)], 1.22, 0.1, S("Slate"), x=mx + 2.3, z=7.2)          # chipped corner
b.box((mx, 1.4, 6.0), (8.8, 0.8, 0.5), S("Khaki"))

# side door with a recycling-style icon (three arrows chasing round a green square, no words)
dx = 14.0
b.box((dx, 0.4, 7.2), (6.8, 0.8, 11.2), S("TealDark"))
board(b, rect(5.2, 10.0), 0.8, 0.3, S("Brown"), x=dx, z=6.4)
board(b, rect(3.4, 4.0), 1.1, 0.2, "M_Jct_Window", x=dx, z=9.0)
b.box((dx, 1.0, 14.8), (7.4, 0.8, 0.5), S("Khaki"))
board(b, rect(5.0, 5.0, ch=0.8), 0.0, 0.5, "M_Jct_Recycle", x=dx, z=18.6)
for k in range(3):
    a = math.radians(90 + 120 * k)
    board(b, tri_pts(1.5, 1.7), 0.5, 0.2, S("Cream"), x=1.5 * math.cos(a) + dx, z=18.6 + 1.5 * math.sin(a))
# lit glyph strip over the awning
board(b, rect(18, 2.8), 0.0, 0.4, S("TealDark"), x=hx, z=21.2)
glyph_row(b, hx, 21.2, 16.0, 1.6, 6, 70, 0.4, "M_Jct_Window", d=0.2)

# roof clutter
b.box((10, -8, H + 3.0), (6.0, 5.0, 3.2), S("Khaki"))
b.box((10, -8, H + 4.9), (6.8, 5.8, 0.6), S("Olive"))
b.box((15, -20, H + 2.6), (2.0, 2.0, 2.4), S("Slate"))
b.box((15, -20, H + 5.4), (3.0, 3.0, 0.5), S("Slate"))
b.box((-18, -22, H + 4.5), (0.4, 0.4, 7.0), S("Slate"))

# the rooftop Plorzod mascot sign: a big round pizza face leaning out over the front, on a bracket pole
def sign():
    b.box((0, -0.9, -9.0), (1.6, 1.6, 12.0), S("Khaki"))
    board(b, disc(13.2, 28), -0.9, 0.9, S("Khaki"))                        # back rim
    pizza(b, 0, 0, 12.4, 0.0, "grin")
    for ang in (35, 130, 215, 305):                                          # peeling flakes on the crust
        a = math.radians(ang)
        board(b, tri_pts(2.6, 3.0), 1.7, 0.12, S("Grime"), x=11.0 * math.cos(a), z=11.0 * math.sin(a))


grouped(b, sign, trs((-9.0, -3.5, 40.0), (0, 7, -16)))
b.box((-9.8, -6.5, H + 6.0), (1.8, 1.8, 11.0), S("Khaki"))
shop = b.build()
shop.data.transform(Matrix.Scale(SHOP_SCALE, 4))          # the concept's shop is big against the tunnel mouth: about half its height
objs.append(shop)

# ================================================================ launch ramp
b = B("SM_Junction_LaunchRamp")
RW, RL, RH = 90.0, 80.0, 6.0
al = math.degrees(math.atan2(RH, RL))
b.prism([(0, 0), (RL, 0), (RL, RH)], "YZ", RW - 1.0, "M_Jct_RampSide", c=(0, 0, 0))


def ramp_top():
    b.box((0, RL / 2, -0.3), (RW, RL / math.cos(math.radians(al)) + 0.2, 0.6), "M_Jct_Road")
    for sx in (-1, 1):                                                      # cream edge lines
        b.box((sx * (RW / 2 - 2.6), RL / 2, 0.05), (1.4, RL, 0.2), S("Cream"))
        b.box((sx * (RW / 2 - 0.6), RL / 2, 0.55), (1.8, RL, 1.2), S("Khaki"))     # kerb
    for i in range(5):                                                      # five yellow chevrons point up the ramp
        yc = 10 + i * 14.0
        b.prism(chevron(44, 17, 5.0), "XY", 0.2, S("Yellow"), c=(0, yc, 0.05))
    for i in range(8):                                                      # edge lamps: glowing slanted face on a khaki post
        yc = 6 + i * 10.0
        for sx in (-1, 1):
            b.box((sx * (RW / 2 - 0.6), yc, 1.45), (1.6, 1.6, 0.7), S("Khaki"))
            b.box((sx * (RW / 2 - 1.5), yc, 1.9), (0.5, 1.5, 1.0), "M_Jct_Lamp", rot=(0, sx * 14, 0))
    b.box((0, RL - 0.4, 0.15), (RW - 6, 0.8, 0.3), S("Cream"))             # lip stripe


grouped(b, ramp_top, Matrix.Rotation(math.radians(al), 4, "X") @ Matrix.Translation((0, 0, 0.3)))
objs.append(b.build())

# ================================================================ kerb light
b = B("SM_Junction_KerbLight")
b.box((0, 0, 0.5), (2.0, 2.0, 1.0), S("Khaki"))
b.box((0, 0, 1.15), (1.8, 1.8, 0.3), S("Olive"))
b.box((0.6, 0, 1.6), (0.5, 1.6, 1.1), "M_Jct_Lamp", rot=(0, 16, 0))
b.box((-0.5, 0, 1.4), (0.3, 1.5, 0.8), S("Olive"))
objs.append(b.build())

arrange(objs, gap=20, axis=0)
report(objs)
