"""Encounter set pieces for the warp tunnel (T-124). Looks: art/reference/encounters/{police_A,stakeout_A,onramp_B,roadblock_A}.jpg.
Flat colour slots (M_Enc_*; M_Sign_* are the T-120 sign colours), no textures, no outlines, no readable words: signs are icon shapes plus invented glyphs
(slow = down chevrons in a red-ringed disc, closed = the no-entry disc, yield = red-bordered triangle).

Built for the 60 m reference tunnel (Unreal scales uniformly by tunnel R / 60 m). Z up, +Y forward, 1 unit = 1 m. Two origin conventions:
  CENTRE-LINE pieces (origin on the tube's centre line, deck top at z = -34.8; place at the tunnel frame centre, no further offset):
    SM_Police_Gantry        beam hung from the ribs at z = +54 (x -30..30) with a 36 x 11 m SLOW DOWN icon panel (bottom at z = +40.5: above the flight corridor, which tops out at +34.8).
                            Panel faces -Y (toward the oncoming ship); the back is a plain yellow board with glyphs.
    SM_OnRamp_SideTube      a 26 m radius faceted side tube that leaves the right wall at the merge (tube axis goes toward +X / -Y, 150 deg from +Y), glass shell, ribs,
                            a flared merge road onto the main deck, a yield triangle painted on the ramp road and a yield sign on a post.
    SM_Roadblock_Barrier    sawhorse barrier x -46..-8 (blocks the two left lanes) with a ROAD CLOSED no-entry panel; deck top z = -34.8.
    SM_Roadblock_Cone       one 6 m traffic cone, origin at its base centre (instance 9 along x -8..12 for the funnel).
    SM_Roadblock_Slots      floor marking of the two Enforcer Cruiser slots (26 x 13 m, centre x -3 yaw +28 and centre x +37 yaw -28) and gap arrows. The gap is x +6.5..+28 (22 m).
  WALL pieces (origin on the wall plane at the middle of the opening, +Y = into the tunnel, like the T-120 signs; Unreal yaws/rolls them onto the wall):
    SM_Police_Garage        station building outside the glass (52 x 50 x 44 m, lit windows, siren lights) with a 28 x 18 m garage mouth framed into the wall; roller door half up.
    SM_Stakeout_Alcove      26 x 22 m dark alcove recess, 34 m deep, framed, lamp over it.
    SM_Stakeout_Billboard   44 x 28 m Plorzod mascot billboard standing 32 m off the wall on struts, with a 20 m deep bay behind it big enough for a Cruiser.
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m3_lib import *  # noqa: E402,F401,F403

clean_scene()
sign_mats()
R = 60.0
ZD = -0.58 * R
SEG = 16
APO = 1.0 / math.cos(math.pi / SEG)
ROT = math.pi / SEG
for k, v in (("RibSide", "#6A6E3E"), ("RibTop", "#A3AB62"), ("Road", "#6B7260"), ("RoadAlt", "#868B6D"), ("Kerb", "#7A7452"), ("DeckSide", "#5F5B42"),
             ("Frame", "#6E6F3C"), ("FrameLight", "#A3AB62"), ("Dark", "#2C3A3A"), ("DarkFloor", "#4A5658"), ("Station", "#7C8C86"), ("StationShade", "#62736E"),
             ("Roof", "#9AA39C"), ("Shutter", "#B9B79A"), ("ShutterLine", "#8F8D72"), ("Steel", "#4B4F47"), ("Pale", "#E8E2C8"), ("Wood", "#B58A4E")):
    mat("M_Enc_" + k, v)
mat("M_Enc_Glass", "#D2EEE8", alpha=0.16)
mat("M_Enc_SirenRed", "#FF3A2A", emit=2.4)
mat("M_Enc_SirenBlue", "#3A6BFF", emit=2.4)
mat("M_Enc_Window", "#FFE08A", emit=1.2)
mat("M_Enc_Amber", "#FFA21A", emit=2.2)
mat("M_Enc_Lamp", "#FFF1A8", emit=1.6)


def E(k):
    return "M_Enc_" + k


objs = []


def facing_minus_y(fn, loc):
    """Build with fn() facing +Y at the origin, then turn it to face -Y and put it at loc."""
    return Matrix.Translation(loc) @ Matrix.Rotation(math.radians(180), 4, "Z")


# ================================================================ police gantry
b = B("SM_Police_Gantry")
BZ = 54.0
b.box((0, 0, BZ), (62, 2.4, 2.4), E("Steel"))
b.box((0, 0, BZ + 1.6), (62, 1.0, 0.8), S("Khaki"))
for sx in (-1, 1):
    b.box((sx * 30.5, 0, BZ), (5.0, 4.0, 5.0), S("Olive"))                          # brackets bolted into the ribs
    b.box((sx * 27, 0, BZ + 3.4), (2.4, 2.4, 2.4), E("Amber"))                      # flashing beacon bases
    b.box((sx * 27, 0, BZ + 2.2), (3.0, 3.0, 0.6), S("Slate"))
PW, PH, PZ = 36.0, 11.0, 45.5
for sx in (-1, 1):
    for sy in (-0.6, 0.6):
        b.box((sx * 15, sy, (BZ + PZ + PH / 2) / 2), (0.5, 0.5, BZ - PZ - PH / 2 + 0.2), E("Steel"))   # hanger rods
    b.box((sx * 15, 0, BZ - 1.4), (0.9, 0.9, 0.9), E("Steel"))


def panel():
    board(b, rect(PW, PH, ch=1.2), 0.0, 0.7, S("Brown"))
    board(b, rect(PW - 1.4, PH - 1.4, ch=0.9), 0.7, 0.3, S("Yellow"))
    y = 1.0
    board(b, disc(4.1, 20), y, 0.3, S("Red"))                                        # slow: red-ringed disc with a down arrow
    board(b, disc(3.3, 20), y + 0.3, 0.2, S("Cream"))
    board(b, [(-1.1, 2.0), (1.1, 2.0), (1.1, 0.2), (2.4, 0.2), (0, -2.4), (-2.4, 0.2), (-1.1, 0.2)], y + 0.5, 0.25, S("Red"))
    for sx in (-1, 1):
        for i in range(2):                                                           # two stacked down chevrons each side
            board(b, chevron(8.0, 3.8, 1.5, up=False), y, 0.3, S("Slate"), x=sx * 9.6, z=1.6 - i * 3.6)
        glyph_row(b, sx * 14.0, -3.9, 5.2, 1.2, 3, 80 + sx, y, S("Red"), d=0.2)
    board(b, star(1.3), y, 0.25, S("Red"), z=4.0, x=0.0)


grouped(b, panel, Matrix.Translation((0, -1.0, PZ)) @ Matrix.Rotation(math.radians(180), 4, "Z"))
b.box((0, 0.6, PZ), (PW, 0.5, PH), S("YellowDark"))                                   # back of the panel
board(b, rect(PW - 3, PH - 3), 0.8, 0.2, S("Yellow"), z=PZ)
glyph_row(b, 0, PZ, 20.0, 3.0, 6, 85, 1.0, S("Red"), d=0.2)
objs.append(b.build())

# ================================================================ police garage (wall piece)
b = B("SM_Police_Garage")
DW, DH, DD = 28.0, 18.0, 30.0
SW, SH, SD = 52.0, 44.0, 50.0                      # station box
b.box((0, -SD / 2 - 0.2, 8.0), (SW, SD, SH), E("Station"))
b.box((0, -SD / 2 - 0.2, 8.0 + SH / 2 + 0.5), (SW + 2.0, SD + 2.0, 1.0), E("StationShade"))
b.box((0, -0.3, 8.0 - SH / 2 + 3.0), (SW + 0.6, 0.8, 6.0), E("StationShade"))        # plinth band
for k in range(2):
    for sx in (-1, 1):
        for i in range(2):
            wx = sx * (20.0 - i * 6.2) if k else sx * (DW / 2 + 9.0 + i * 5.0)
            wz = 20.0 if k == 0 else 28.0
            if abs(wx) < DW / 2 + 5 and k == 0:
                continue
            board(b, rect(3.6, 4.4), 0.05, 0.2, S("Slate"), x=wx, z=wz + 0.0)
            board(b, rect(2.8, 3.6), 0.25, 0.15, E("Window"), x=wx, z=wz)
for (px, pz, gw, gh) in ((-20, 8, 8, 3.0), (14, 30.5, 6, 2.4)):
    blob = [(px + gw / 2 * math.cos(k * math.pi / 3), pz + gh / 2 * math.sin(k * math.pi / 3)) for k in range(6)]
    board(b, blob, 0.02, 0.1, S("Grime"))
# garage mouth: dark open box recessed into the building, framed
for (c, s) in (((0, -DD / 2, 0), (DW, DD, 0.6)), ):
    pass
b.box((0, -DD / 2, -DH / 2 - 0.3), (DW, DD, 0.6), E("DarkFloor"))
b.box((0, -DD / 2, DH / 2 + 0.3), (DW, DD, 0.6), E("Dark"))
for sx in (-1, 1):
    b.box((sx * (DW / 2 + 0.3), -DD / 2, 0), (0.6, DD, DH), E("Dark"))
b.box((0, -DD - 0.3, 0), (DW, 0.6, DH), E("Dark"))
b.box((0, -DD / 2, -DH / 2 + 0.05), (3.0, DD - 2, 0.15), S("Yellow"))                   # lane guide on the garage floor
fz = DH / 2 + 1.6
b.box((0, 1.4, fz), (DW + 7.0, 3.6, 3.2), E("Frame"))
for sx in (-1, 1):
    b.box((sx * (DW / 2 + 1.6), 1.4, 0), (3.2, 3.6, DH + 0.2), E("Frame"))
b.box((0, 1.4, -DH / 2 - 0.9), (DW + 7.0, 3.6, 1.8), E("FrameLight"))
b.box((0, 3.4, fz + 0.0), (DW + 7.0, 0.3, 0.7), E("FrameLight"))
# roller door half raised
n = 5
for i in range(n):
    b.box((0, 0.5, DH / 2 - 2.2 - i * 1.3), (DW - 0.4, 0.5, 1.2), E("Shutter" if i % 2 == 0 else "ShutterLine"))
b.box((0, 1.0, DH / 2 - 0.9), (DW - 0.4, 1.4, 1.6), E("Steel"))
# siren lights, star badge over the door
for sx, m in ((-1, E("SirenRed")), (1, E("SirenBlue"))):
    b.box((sx * 6.0, 1.4, fz + 3.0), (4.0, 2.0, 2.2), m)
    b.box((sx * 6.0, 1.4, fz + 1.8), (5.0, 2.6, 0.6), S("Slate"))
board(b, disc(3.2, 5 * 2), 3.5, 0.3, S("Yellow"), z=fz + 7.0 if False else fz - 0.0, x=0)
board(b, star(2.6), 3.8, 0.25, S("Brown"), z=fz, x=0)
for i in range(2):                                                                      # roof sirens, antenna
    b.box((-8 + i * 16, -14, 8.0 + SH / 2 + 2.4), (5, 3, 2.4), E("SirenRed" if i == 0 else "SirenBlue"))
b.box((14, -30, 8.0 + SH / 2 + 5), (0.5, 0.5, 8.0), E("Steel"))
b.box((-16, -22, 8.0 + SH / 2 + 2.0), (6.0, 5.0, 2.6), E("Roof"))
objs.append(b.build())

# ================================================================ stakeout alcove (wall piece)
b = B("SM_Stakeout_Alcove")
AW, AH, AD = 26.0, 22.0, 34.0
b.box((0, -AD / 2, -AH / 2 - 0.3), (AW, AD, 0.6), E("DarkFloor"))
b.box((0, -AD / 2, AH / 2 + 0.3), (AW, AD, 0.6), E("Dark"))
for sx in (-1, 1):
    b.box((sx * (AW / 2 + 0.3), -AD / 2, 0), (0.6, AD, AH), E("Dark"))
b.box((0, -AD - 0.3, 0), (AW, 0.6, AH), E("Dark"))
b.box((0, -AD / 2, -AH / 2 + 0.05), (AW - 8, AD - 4, 0.12), E("Dark"))
for sx in (-1, 1):                                                                      # faceted chamfered frame
    b.box((sx * (AW / 2 + 1.5), 1.2, 0), (3.0, 3.4, AH + 6.0), E("Frame"))
    b.box((sx * (AW / 2 + 3.2), 0.8, AH * 0.36), (2.4, 2.6, 8.0), E("Frame"), rot=(0, sx * -25, 0))
b.box((0, 1.2, AH / 2 + 1.5), (AW + 6.0, 3.4, 3.0), E("Frame"))
b.box((0, 1.2, -AH / 2 - 1.0), (AW + 6.0, 3.4, 2.0), E("FrameLight"))
b.box((0, 3.1, AH / 2 + 1.5), (AW + 6.0, 0.3, 0.7), E("FrameLight"))
b.box((0, 2.0, AH / 2 + 5.0), (6.0, 2.0, 2.0), E("Amber"))                              # occupied lamp
b.box((0, 1.6, AH / 2 + 3.4), (7.0, 2.6, 0.8), S("Slate"))
board(b, rect(10, 3.4), 3.0, 0.3, S("Red"), z=-AH / 2 - 1.0 if False else AH / 2 + 1.5)
glyph_row(b, 0, AH / 2 + 1.5, 8.0, 1.8, 3, 91, 3.3, S("Cream"), d=0.2)
for (px, pz, gw, gh) in ((-14, 12, 6, 6), (13, -12, 5, 4)):
    blob = [(px + gw / 2 * math.cos(k * math.pi / 3), pz + gh / 2 * math.sin(k * math.pi / 3)) for k in range(6)]
    board(b, blob, 0.02, 0.1, S("Grime"))
objs.append(b.build())

# ================================================================ stakeout billboard (wall piece, stands off the wall)
b = B("SM_Stakeout_Billboard")
BWd, BHt, BY = 44.0, 28.0, 32.0
frame = [(-BWd / 2, -BHt / 2), (BWd / 2, -BHt / 2), (BWd / 2, BHt / 2 - 3.0), (BWd / 2 - 3.0, BHt / 2), (-BWd / 2 + 4.0, BHt / 2), (-BWd / 2, BHt / 2 - 4.5)]
board(b, frame, BY, 1.0, S("Khaki"))
inner = [(x * (1 - 1.4 / (BWd / 2)), z * (1 - 1.4 / (BHt / 2))) for x, z in frame]
board(b, inner, BY + 1.0, 0.3, S("Cream"))
rng = random.Random(41)
for i in range(5):
    px, pz = rng.uniform(-18, 18), rng.uniform(-10, 10)
    blob = [(px + rng.uniform(2.0, 4.0) * math.cos(k * math.pi / 3), pz + rng.uniform(1.4, 3.0) * math.sin(k * math.pi / 3)) for k in range(6)]
    board(b, blob, BY + 1.3, 0.1, S("Grime" if i % 2 else "CreamShade"))
yy = pizza(b, -6.0, 0.4, 10.4, BY + 1.4, "wink")
glyph_row(b, 13.0, 1.0, 5.0, 4.0, 2, 95, yy, S("Red"), d=0.2) if False else None
board(b, star(3.4), yy, 0.2, S("Red"), x=15.0, z=7.5)
glyph_row(b, 14.0, -3.0, 7.0, 2.4, 3, 96, yy, S("Red"), d=0.2)
b.box((BWd / 2 - 4.0, yy, BHt / 2 - 3.5), (6.0, 0.2, 1.4), S("Khaki"), rot=(0, 40, 0))
for sx in (-1, 1):
    b.box((sx * 15.0, BY / 2, -2.0), (1.8, BY, 1.8), S("Olive"))                          # struts back to the wall
    b.box((sx * 15.0, 0.6, -2.0), (4.0, 1.2, 4.0), S("Khaki"))
    b.box((sx * 15.0, BY + 1.2, BHt / 2 + 1.2), (1.4, 2.4, 0.9), S("Olive"))             # top lamps
    b.box((sx * 15.0, BY + 2.6, BHt / 2 + 1.0), (2.4, 1.0, 1.2), E("Lamp"))
b.box((0, BY / 2, -BHt / 2 - 0.9), (BWd - 4, BY - 2, 1.0), E("DarkFloor"))             # parking shelf behind the board
b.box((0, BY / 2, -BHt / 2 - 0.3), (BWd - 4, BY - 2, 0.12), S("Yellow")) if False else None
b.box((0, BY - 1.2, -BHt / 2 - 0.2), (BWd - 8, 0.8, 0.3), S("Yellow"))
objs.append(b.build())

# ================================================================ on-ramp side tube (centre-line piece)
b = B("SM_OnRamp_SideTube")
RT = 26.0
TL = 84.0
TC = (58.0, 0.0, ZD + 0.58 * RT)
HEAD = -150.0                                     # +Y of the local tube goes toward (+0.5, -0.87, 0)


def tube():
    # ribs along local +Y
    for k, s in enumerate((0.0, 21.0, 42.0, 63.0, TL)):
        rin = RT - (3.4 if k % 4 == 0 else 2.0)
        h = 1.8 if k % 4 == 0 else 1.2
        prof = [(s - h, rin * APO), (s - h + 0.6, RT * APO), (s + h - 0.6, RT * APO), (s + h, rin * APO)]
        b.lathe(prof, axis="Y", seg=SEG, closed=True, smooth=False, rot=ROT, mat=lambda i, j: E("RibTop") if i == 3 else E("RibSide"))
    rs = (RT - 0.2) * APO                         # glass shell, 4 slices of flat panels
    for j in range(SEG):
        t0, t1 = 2 * math.pi * j / SEG + ROT, 2 * math.pi * (j + 1) / SEG + ROT
        for k in range(4):
            y0, y1 = TL * k / 4, TL * (k + 1) / 4
            vs = [b.bm.verts.new((rs * math.cos(t), y, rs * math.sin(t))) for t, y in ((t0, y0), (t1, y0), (t1, y1), (t0, y1))]
            b._face(vs, E("Glass"), rev=True)
    hw = RT * 0.80
    zt = -0.58 * RT
    b.box((0, TL / 2, zt - 1.0), (2 * hw, TL, 2.0), E("Road"))                      # ramp road inside the tube
    for sx in (-1, 1):
        b.box((sx * (hw - 1.2), TL / 2, zt + 0.5), (2.4, TL, 1.0), E("Kerb"))
        b.box((sx * (hw - 3.4), TL / 2, zt + 0.08), (1.0, TL, 0.16), S("Cream"))
    for k in range(5):
        b.box((0, 6 + k * 16, zt + 0.08), (0.9, 7.0, 0.16), S("Cream"))
    # yield triangle painted on the ramp, apex toward the approaching traffic (far end of the tube)
    ty = 30.0
    b.prism([(-6.0, -5.0), (6.0, -5.0), (0, 8.0)], "XY", 0.2, S("Red"), c=(0, ty + 1.0, zt + 0.13)) if False else None
    b.prism([(-6.5, -4.0), (6.5, -4.0), (0, 8.5)], "XY", 0.2, S("Red"), c=(0, ty, zt + 0.12))
    b.prism([(-4.4, -2.6), (4.4, -2.6), (0, 5.2)], "XY", 0.2, S("Cream"), c=(0, ty + 0.2, zt + 0.2))


grouped(b, tube, Matrix.Translation(TC) @ Matrix.Rotation(math.radians(HEAD), 4, "Z"))


def flare():
    """Merge road: flares from the tube mouth onto the main deck (flat, 0.2 m above the deck top so it reads as its own surface)."""
    mx, my = TC[0], TC[1]
    px, py = 0.87, 0.5                              # perpendicular of the tube axis in the deck plane
    hwid = RT * 0.80
    A = (mx + px * hwid, my + py * hwid)
    Bp = (mx - px * hwid, my - py * hwid)
    b.prism([Bp, A, (66.0, 62.0), (36.0, 50.0), (32.0, 20.0)], "XY", 0.4, E("Road"), c=(0, 0, ZD + 0.2))
    for i in range(4):                                                                  # cream dashes leading into the main road
        t = i / 3.0
        b.box((38.0 + t * 20.0 - 6, 20.0 + t * 24.0, ZD + 0.45), (0.9, 6.0, 0.16), S("Cream"), rot=(0, 0, -18))
    for sx in (1,):
        b.box((70.0, 30.0, ZD + 1.2), (2.4, 56.0, 2.4), E("Kerb"), rot=(0, 0, 8)) if False else None


flare()
# yield sign on a post at the mouth (red border, cream field, down-pointing triangle with a chevron: no words)
def ysign():
    b.box((0, 0, 4.0), (0.9, 0.9, 8.0), S("Slate"))
    b.prism([(-4.6, 2.6), (4.6, 2.6), (0, -5.0)], "XZ", 0.5, S("Red"), c=(0, 0.6, 10.5))
    b.prism([(-3.0, 1.5), (3.0, 1.5), (0, -3.0)], "XZ", 0.3, S("Cream"), c=(0, 1.0, 10.5))
    b.prism(chevron(3.0, 1.8, 0.7, up=False), "XZ", 0.25, S("Red"), c=(0, 1.3, 10.4))


grouped(b, ysign, Matrix.Translation((50.0, 12.0, ZD + 0.2)) @ Matrix.Rotation(math.radians(210), 4, "Z"))
for (sx, sy) in ((46.0, 4.0), (47.5, 9.0)):                                              # small orange sawhorse blocks on the kerb
    b.box((sx, sy, ZD + 1.6), (4.0, 1.2, 3.2), S("Orange"), rot=(0, 0, 30))
    b.box((sx, sy, ZD + 2.6), (4.0, 1.3, 0.8), S("Cream"), rot=(0, 0, 30))
objs.append(b.build())

# ================================================================ roadblock
b = B("SM_Roadblock_Barrier")
XL, XR = -46.0, -8.0
Z0 = ZD
for i in range(2):                                                                      # two sawhorse frames with striped planks
    pz = Z0 + 6.0 + i * 3.0
    n = 10
    for k in range(n):
        xa = XL + (XR - XL) / n * k
        m = S("Orange") if k % 2 == 0 else S("Cream")
        b.box((xa + (XR - XL) / n / 2, 0, pz), ((XR - XL) / n + 0.02, 0.8, 2.6), m)
for xs in (XL + 3.0, (XL + XR) / 2, XR - 3.0):
    for sy in (-1, 1):
        b.box((xs, sy * 2.0, Z0 + 4.0), (0.9, 0.9, 8.4), S("Khaki"), rot=(sy * -14, 0, 0))
    b.box((xs, 0, Z0 + 9.5), (1.4, 1.4, 1.0), S("Khaki"))
# ROAD CLOSED panel: cream board with a red no-entry disc (bar across it) and glyphs, facing -Y
def closed_panel():
    board(b, rect(14.0, 10.0, ch=1.0), 0.0, 0.5, S("Slate"))
    board(b, rect(13.0, 9.0, ch=0.8), 0.5, 0.3, S("Cream"))
    board(b, disc(3.8, 20), 0.8, 0.3, S("Red"), x=-2.6)
    board(b, rect(5.6, 1.5), 1.1, 0.25, S("Cream"), x=-2.6)
    glyph_row(b, 3.6, 0.0, 4.4, 4.0, 2, 101, 0.8, S("Slate"), d=0.25)
    board(b, tri_pts(1.6, 1.4, down=True), 0.8, 0.2, S("Red"), x=3.6, z=-3.3)


grouped(b, closed_panel, Matrix.Translation(((XL + XR) / 2, -1.2, Z0 + 15.2)) @ Matrix.Rotation(math.radians(180), 4, "Z"))
for sx in (-1, 1):
    b.box(((XL + XR) / 2 + sx * 4.0, 0, Z0 + 10.6), (0.6, 0.6, 3.6), S("Slate"))
for xs in (XL + 2.0, XR - 2.0):
    b.box((xs, 0, Z0 + 11.0), (2.0, 2.0, 1.8), E("Amber"))
objs.append(b.build())

b = B("SM_Roadblock_Cone")
b.lathe([(0.0, 0.0), (0.0, 3.4), (0.5, 3.4), (0.5, 2.4), (2.2, 1.9), (3.4, 1.5), (5.8, 0.5), (6.0, 0.0)], axis="Z", seg=8, smooth=False,
        mat=lambda i, j: S("Slate") if i <= 2 else (S("Cream") if i == 4 else S("Orange")))
objs.append(b.build())

b = B("SM_Roadblock_Slots")
for cx, yaw in ((-3.0, 28.0), (37.0, -28.0)):                                           # two Cruiser slots, outline only
    def slot():
        for sx in (-1, 1):
            b.box((sx * 6.5, 0, 0), (0.9, 26.0, 0.16), S("Yellow"))
        for sy in (-1, 1):
            b.box((0, sy * 13.0, 0), (13.9, 0.9, 0.16), S("Yellow"))
        b.prism([(-2.5, -4), (0, 3), (2.5, -4), (0, -1.6)], "XY", 0.16, S("Cream"), c=(0, 0, 0))
    grouped(b, slot, Matrix.Translation((cx, 0, ZD + 0.1)) @ Matrix.Rotation(math.radians(yaw), 4, "Z"))
for k in range(3):                                                                      # gap arrows (cream) through the 22 m gap, centre x +17
    b.prism([(-3.0, -5.0), (0, 4.0), (3.0, -5.0), (0, -2.0)], "XY", 0.16, S("Cream"), c=(17.0, -20.0 + k * 14.0, ZD + 0.1))
objs.append(b.build())

arrange(objs, gap=40, axis=0)
report(objs)
