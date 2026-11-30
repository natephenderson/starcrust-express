"""Exit bay kit (T-123): gold drop ring, landing pad, and the capsule tower (an original building, a stack of bolt-on sleeping-pod boxes on two concrete cores).
Look: art/reference/exit_bay/exitbay_D.jpg, pushed further: the capsules hang at much steeper, crookeder angles than the concept (yaw up to 30 deg, roll 20, pitch 16)
on visible bracket arms, with ladders, a sagging catwalk and pipes. Flat colour slots, no outlines, no readable words.

Built for the 60 m reference tunnel (Unreal scales uniformly by tunnel R / 60 m). Z up, +Y forward (the tunnel direction), 1 unit = 1 m.
  SM_ExitBay_DropRing          gold ring, axis +Y, origin at its centre: inner radius 36 m (the ship flies through), outer 44 m, 20 glowing tiles on each face.
  SM_ExitBay_Pad               landing pad decal: two cream rings and approach arrows, 0.2 m thick, origin at its centre on the deck.
  SM_ExitBay_Tower             the tower on its floating rock island: two cores (9 x 9 m, 54 m and 60 m tall) 34 m apart, catwalk bridge, 29 capsules each with one round
                               porthole, ladders, pipes, antennas. Origin = centre of the island top (the grass) on the ground; the island rock hangs 30 m below.
  SM_ExitBay_CustomerCapsule   the delivery target: 15 x 11 x 10 m (about 2.3x the width and 2.4x the height of a normal pod), glowing yellow with a lit awning and a bobbing arrow marker. SAME ORIGIN
                               as the tower: place both at the same transform. Its slot colours are emissive, so it is the brightest thing in the bay.
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m3_lib import *  # noqa: E402,F401,F403

clean_scene()
sign_mats()
mat("M_Bay_Gold", "#D9A93A")
mat("M_Bay_GoldDark", "#9C7424")
mat("M_Bay_Tile", "#FFF0A8", emit=2.0)
mat("M_Bay_Concrete", "#BDB8A0")
mat("M_Bay_ConcreteShade", "#9A957C")
mat("M_Bay_ConcreteDark", "#6F6C58")
mat("M_Bay_Metal", "#4B4F47")
mat("M_Bay_MetalLight", "#8C9189")
mat("M_Bay_Grass", "#78996F")
mat("M_Bay_GrassDark", "#5E7F58")
mat("M_Bay_Rock", "#7A6A5A")
mat("M_Bay_RockDark", "#5B4E44")
mat("M_Bay_RockLight", "#948270")
for k, v in (("Sage", "#9DAA86"), ("Teal", "#3F7F7A"), ("Cream", "#E4D9B2"), ("Rust", "#B8663A"), ("Brown", "#8C4A3A"),
             ("Green", "#78996F"), ("Khaki", "#8A8456"), ("Blue", "#6F9AA0")):
    mat("M_Bay_Cap" + k, v)
CAP_KEYS = ("Sage", "Teal", "Cream", "Rust", "Brown", "Green", "Khaki", "Blue")
for k, v in (("Sage", "#7C8A67"), ("Teal", "#2F6460"), ("Cream", "#CFC398"), ("Rust", "#8E4C28"), ("Brown", "#6B3529"),
             ("Green", "#5C7A55"), ("Khaki", "#6A6640"), ("Blue", "#4F7378")):
    mat("M_Bay_Trim" + k, v)
mat("M_Bay_PortRim", "#3A3A30")
mat("M_Bay_PortGlass", "#8FD4E4")
mat("M_Bay_PortLit", "#FFD76A", emit=1.4)
mat("M_Bay_Window", "#FFD76A", emit=1.2)
mat("M_Bay_Cust", "#FFB22E", emit=1.1)
mat("M_Bay_CustTrim", "#FFF2B0", emit=1.8)
mat("M_Bay_CustGlow", "#FFF6C8", emit=2.6)
mat("M_Bay_CustMarker", "#FFC21A", emit=2.4)

objs = []

# ================================================================ gold drop ring
b = B("SM_ExitBay_DropRing")
RIN, ROUT, TH = 36.0, 44.0, 3.0
N = 20
b.lathe([(-TH / 2, RIN), (-TH / 2, ROUT), (TH / 2, ROUT), (TH / 2, RIN)], axis="Y", seg=N, closed=True, smooth=False,
        mat=lambda i, j: "M_Bay_GoldDark" if i in (0, 2) else "M_Bay_Gold", rot=math.pi / N)
for side in (-1, 1):
    for j in range(N):
        a = 2 * math.pi * j / N
        c = ((RIN + ROUT) / 2 * math.cos(a), side * (TH / 2 + 0.25), (RIN + ROUT) / 2 * math.sin(a))
        b.box(c, (5.2, 0.6, 5.2), "M_Bay_Tile", rot=(0, -math.degrees(a), 0))
        b.box((c[0], side * (TH / 2 + 0.05), c[2]), (6.2, 0.2, 6.2), "M_Bay_GoldDark", rot=(0, -math.degrees(a), 0))
objs.append(b.build())

# ================================================================ landing pad
b = B("SM_ExitBay_Pad")
for r0, r1 in ((26.0, 30.0), (19.0, 21.5)):
    b.lathe([(0.15, r1), (0.15, r0)], axis="Z", seg=32, mat=S("Cream"), smooth=False)
for sx in (-1, 1):                                    # yellow approach arrows either side, pointing +Y
    b.prism([(-3, -4), (0, 4), (3, -4), (0, -1.5)], "XY", 0.2, S("Yellow"), c=(sx * 38.0, -22.0, 0.1))
    b.prism([(-3, -4), (0, 4), (3, -4), (0, -1.5)], "XY", 0.2, S("Yellow"), c=(sx * 38.0, -34.0, 0.1))
b.prism([(-3.5, -4.5), (0, 4.5), (3.5, -4.5), (0, -2.0)], "XY", 0.2, S("Yellow"), c=(0, -40.0, 0.1))
objs.append(b.build())

# ================================================================ tower
rng = random.Random(23)
b = B("SM_ExitBay_Tower")
CX = 17.0
CORES = ((-CX, 54.0), (CX, 60.0))
CW = 9.0
CAT_Z = 24.0

# ---- floating rock island (faceted, jittered), grass cap, trees, floating chunks
rock_prof = [(-0.1, 37.0), (-4.0, 36.0), (-10.0, 29.0), (-17.0, 19.0), (-24.0, 9.0), (-30.0, 0.0)]
b.lathe(list(reversed(rock_prof)), axis="Z", seg=9, smooth=False, rot=0.2,
        mat=lambda i, j: ("M_Bay_RockDark", "M_Bay_Rock", "M_Bay_RockLight")[(i + j) % 3])
for v in b.bm.verts:
    if -29.0 < v.co.z < -0.5:
        v.co += Vector((rng.uniform(-2.0, 2.0), rng.uniform(-2.0, 2.0), rng.uniform(-1.5, 1.5)))
b.prism(disc(38.4, 9), "XY", 0.9, "M_Bay_Grass", c=(0, 0, 0.0))
b.prism(disc(26.0, 9, cx=-3, cz=5), "XY", 0.15, "M_Bay_GrassDark", c=(0, 0, 0.5))
for (tx, ty, th) in ((-30, -10, 7.0), (29, -14, 6.0), (-26, 14, 8.0), (30, 12, 7.0), (0, -27, 6.0), (6, 24, 5.0)):
    b.box((tx, ty, 1.2), (0.9, 0.9, 2.4), "M_Bay_RockDark")
    b.lathe([(2.0, 0.0), (2.0, 3.4), (2.0 + th * 0.5, 2.6), (2.0 + th, 0.0)], axis="Z", seg=6, c=(tx, ty, 0), smooth=False, mat="M_Bay_GrassDark")
for (fx, fy, fz, fs) in ((-44, -10, -12, 5), (46, 6, -20, 6.5), (-36, 22, -26, 4), (40, -22, 6, 3.5), (-48, 8, 12, 3.0)):
    grouped(b, lambda fs=fs: b.lathe([(-fs * 0.6, 0.0), (-fs * 0.2, fs * 0.7), (fs * 0.3, fs * 0.6), (fs * 0.6, 0.0)], axis="Z", seg=5, smooth=False, mat="M_Bay_Rock"),
            trs((fx, fy, fz), (rng.uniform(-20, 20), rng.uniform(-20, 20), rng.uniform(0, 70))))


# ---- helpers
def ladder(x, y, z0, z1, facing=-1, width=1.4):
    """Vertical ladder on a wall plane at y (rails stand 0.55 m proud of it toward `facing` -Y/+Y)."""
    yy = y + facing * 0.55
    for sx in (-1, 1):
        b.box((x + sx * width / 2, yy, (z0 + z1) / 2), (0.16, 0.16, z1 - z0), "M_Bay_MetalLight")
    n = int((z1 - z0) / 1.0)
    for i in range(n):
        b.box((x, yy, z0 + 0.5 + i * 1.0), (width, 0.12, 0.12), "M_Bay_MetalLight")
    for z in (z0 + 1.0, (z0 + z1) / 2, z1 - 1.0):
        for sx in (-1, 1):
            b.box((x + sx * width / 2, y + facing * 0.27, z), (0.12, 0.55, 0.12), "M_Bay_Metal")


def core(cx, H):
    b.box((cx, 0, H / 2), (CW, CW, H), "M_Bay_Concrete")
    for z in range(8, int(H), 9):                                  # form lines: dark bands
        b.box((cx, 0, z), (CW + 0.5, CW + 0.5, 0.5), "M_Bay_ConcreteShade")
    b.box((cx, 0, H + 0.8), (CW + 1.6, CW + 1.6, 1.6), "M_Bay_ConcreteShade")      # cap
    b.box((cx, 0, 1.2), (CW + 1.2, CW + 1.2, 2.4), "M_Bay_ConcreteDark")            # footing
    for sx in (-1, 1):                                                              # vertical shadow slabs on the front and back faces
        for sy in (-1, 1):
            b.box((cx + sx * 3.7, sy * (CW / 2 + 0.1), H / 2), (0.7, 0.3, H - 4), "M_Bay_ConcreteShade")
    for i, z in enumerate(range(10, int(H) - 6, 11)):                               # narrow slit windows front, some lit
        m = "M_Bay_Window" if (i + int(cx)) % 2 == 0 else "M_Bay_ConcreteDark"
        b.box((cx + 1.0, -CW / 2 - 0.1, z), (1.2, 0.3, 3.0), m)
    # roof kit: mast, dish, small water tank on legs
    b.box((cx - 2.5, 1.0, H + 5.6), (0.3, 0.3, 8.0), "M_Bay_Metal")
    b.box((cx - 2.5, 1.0, H + 9.2), (1.6, 0.2, 0.2), "M_Bay_Metal")
    grouped(b, lambda: b.lathe([(0, 0), (0, 2.2), (0.7, 2.2), (0.7, 0)], axis="Z", seg=8, smooth=False, mat="M_Bay_MetalLight"),
            trs((cx + 2.0, -1.0, H + 3.4), (-70, 0, 25)))
    b.box((cx + 2.0, -1.0, H + 2.2), (0.4, 0.4, 1.4), "M_Bay_Metal")


for cx, H in CORES:
    core(cx, H)
    sgn = 1 if cx > 0 else -1
    # a hand-painted glyph sign (red field, cream glyphs, star badge) high on the front face of each core
    def sign(cx=cx, H=H):
        board(b, rect(3.6, 6.6, ch=0.5), 0.0, 0.35, S("RedDark"))
        board(b, rect(3.0, 6.0, ch=0.4), 0.35, 0.2, S("Red"))
        glyph_row(b, 0, 1.2, 1.9, 2.0, 1, int(cx * 3) + 4, 0.55, S("Cream"), d=0.2)
        glyph(b, 0, -1.8, 1.4, 1.8, int(cx) + 9, 0.55, S("Yellow"), sw=0.3, d=0.2)
    grouped(b, sign, trs((cx - 1.0 * sgn, -CW / 2 - 0.2, H - 6.0), (0, 0, 180)))
ladder(-CX - 3.0, -CW / 2, 2.4, CAT_Z + 1.0)                        # island up to the catwalk (left core, front)
ladder(CX + 3.0, -CW / 2, CAT_Z, 59.0)                             # catwalk level up to the right roof

# ---- catwalk bridge between the cores (sags 3 deg: bolted on, not level), rails, truss, ladders at both ends
def catwalk():
    L = 2 * CX - CW + 1.0
    b.box((0, 0, 0), (L, 4.2, 0.5), "M_Bay_Metal")
    b.box((0, 0, 0.3), (L - 1.0, 3.6, 0.15), "M_Bay_MetalLight")
    for sy in (-1, 1):
        b.box((0, sy * 2.0, 1.3), (L, 0.15, 0.15), "M_Bay_MetalLight")
        b.box((0, sy * 2.0, 0.7), (L, 0.12, 0.12), "M_Bay_MetalLight")
        for i in range(9):
            b.box((-L / 2 + 0.4 + i * (L - 0.8) / 8, sy * 2.0, 0.65), (0.15, 0.15, 1.3), "M_Bay_Metal")
    for i in range(6):                                                           # underside zig-zag truss
        x0 = -L / 2 + i * L / 6
        b.box((x0 + L / 12, 0, -1.2), (L / 6 * 1.12, 0.2, 0.2), "M_Bay_Metal", rot=(0, 28 if i % 2 == 0 else -28, 0))
    b.box((0, -1.8, -2.1), (L, 0.2, 0.2), "M_Bay_Metal")
    b.box((0, 1.8, -2.1), (L, 0.2, 0.2), "M_Bay_Metal")
    for x in (-L / 2 + 0.5, L / 2 - 0.5):
        b.box((x, 0, -0.5), (1.0, 4.6, 1.0), "M_Bay_ConcreteDark")


grouped(b, catwalk, trs((0, 0, CAT_Z), (0, 3.0, 0)))

# ---- pipes: two bundles run down the outside of the cores, with elbows
for cx, H in CORES:
    sx = -1 if cx < 0 else 1
    px = cx + sx * (CW / 2 + 0.5)
    for k in (0, 1):
        b.box((px + sx * 0.7 * k, 1.5 + 2.0 * k, H * 0.45), (0.5, 0.5, H * 0.9), "M_Bay_Metal")
    b.box((px + sx * 0.35, 1.5, H * 0.9 + 0.3), (1.6, 0.5, 0.5), "M_Bay_Metal")
    b.box((px + sx * 0.35, 3.5, 6.0), (1.6, 0.5, 0.5), "M_Bay_Metal")


# ---- capsules
def capsule_geometry(w, d, h, ckey, lit, porthole=0.30):
    """A pod built in its own frame: attached face on the y = 0 plane, extends to +Y, round porthole on the far (+Y) end."""
    body, trim = "M_Bay_Cap" + ckey, "M_Bay_Trim" + ckey
    b.box((0, d / 2, 0), (w, d, h), body)
    b.box((0, d / 2, h / 2 + 0.2), (w + 0.5, d + 0.5, 0.4), trim)                    # roof slab
    b.box((0, d / 2, -h / 2 - 0.15), (w + 0.2, d + 0.2, 0.3), trim)                    # floor lip
    b.box((0, 0.3, 0), (w * 0.62, 0.6, h * 0.62), "M_Bay_ConcreteDark")               # mounting plate
    pr = min(w, h) * porthole
    board(b, disc(pr * 1.3, 10), d, 0.35, "M_Bay_PortRim")
    board(b, disc(pr, 10), d + 0.35, 0.15, "M_Bay_PortLit" if lit else "M_Bay_PortGlass")
    board(b, [(-pr * 0.55, pr * 0.15), (-pr * 0.25, pr * 0.65), (-pr * 0.05, pr * 0.58), (-pr * 0.4, pr * 0.05)], d + 0.5, 0.08, S("Teeth"))   # one hard highlight


# faces: 0 front (-Y), 1 outer side, 2 inner side, 3 back (+Y)
FACE_ROT = {"front": 180.0, "back": 0.0, "px": -90.0, "mx": 90.0}


def place_capsule(cx, face, z, off, size, ckey, lit, crook, arm=True):
    w, d, h = size
    yaw, roll, pitch = crook
    shift = abs(math.sin(math.radians(yaw))) * w / 2 + abs(math.sin(math.radians(pitch))) * h / 2 + abs(math.sin(math.radians(roll))) * 0.6 + 0.8
    nrm = {"front": (0, -1), "back": (0, 1), "px": (1, 0), "mx": (-1, 0)}[face]
    base = (cx + nrm[0] * CW / 2, nrm[1] * CW / 2)
    # lateral offset runs along the face
    lat = (-nrm[1], nrm[0])
    at = (base[0] + lat[0] * off, base[1] + lat[1] * off, z)
    Rf = Matrix.Rotation(math.radians(FACE_ROT[face]), 4, "Z")
    local_crook = Matrix.Rotation(math.radians(yaw), 4, "Z") @ Matrix.Rotation(math.radians(roll), 4, "Y") @ Matrix.Rotation(math.radians(pitch), 4, "X")
    M = Matrix.Translation(at) @ Rf @ Matrix.Translation((0, shift, 0)) @ local_crook
    grouped(b, lambda: capsule_geometry(w, d, h, ckey, lit), M)
    if arm:                                                                      # bolt-on bracket arms, in the wall frame
        Ma = Matrix.Translation(at) @ Rf
        def arms():
            for sx in (-1, 1):
                b.box((sx * w * 0.28, shift / 2, 0), (0.55, shift + 0.8, 0.55), "M_Bay_Metal")
            b.box((0, 0.2, 0), (w * 0.7, 0.45, 0.45), "M_Bay_Metal")
            b.box((0, 0.1, h * 0.28), (0.5, 0.4, 0.5), "M_Bay_MetalLight")                  # bolt heads
            b.box((0, 0.1, -h * 0.28), (0.5, 0.4, 0.5), "M_Bay_MetalLight")
        grouped(b, arms, Ma)


CUST_Z = 36.0
slots = []
for ci, (cx, H) in enumerate(CORES):
    n = 14 if ci == 0 else 15
    face_cycle = ["front", "px" if cx > 0 else "mx", "front", "mx" if cx > 0 else "px", "back", "front"]
    for i in range(n):
        z = 5.5 + i * (H - 13.0) / (n - 1)
        face = face_cycle[(i + ci * 2) % len(face_cycle)]
        if face in ("px", "mx"):
            inner = (face == "mx") == (cx > 0)
            if inner and abs(z - CAT_Z) < 5.5:
                face = "front"
        if cx > 0 and face == "front" and abs(z - CUST_Z) < 9.0:
            face = "back"
        slots.append((cx, face, z))
cap_count = 0
crook_mag = [(1, 0.5), (-1, 0.8), (1, 1.0), (-1, 0.6)]
for (cx, face, z) in slots:
    size = (rng.uniform(5.6, 7.4), rng.uniform(5.0, 6.6), rng.uniform(3.6, 4.6))
    ckey = CAP_KEYS[rng.randrange(len(CAP_KEYS))]
    sg = lambda: rng.choice((-1, 1))
    crook = (sg() * rng.uniform(13, 30), sg() * rng.uniform(8, 20), sg() * rng.uniform(6, 16))
    off = rng.uniform(-1.6, 1.6)
    place_capsule(cx, face, z, off, size, ckey, rng.random() < 0.4, crook)
    cap_count += 1
print("STUDIO: capsules", cap_count)

# ---- hanging ladders between a few capsules and the catwalk
ladder(-CX + 3.0, CW / 2, 4.0, 22.0, facing=1)
ladder(CX - 3.0, CW / 2, 26.0, 46.0, facing=1)
tower = b.build()
objs.append(tower)

# ================================================================ customer capsule (same origin as the tower)
b = B("SM_ExitBay_CustomerCapsule")
CW_, CD_, CH_ = 15.0, 11.0, 10.0


def cust():
    b.box((0, CD_ / 2, 0), (CW_, CD_, CH_), "M_Bay_Cust")
    b.box((0, CD_ / 2, CH_ / 2 + 0.3), (CW_ + 1.0, CD_ + 1.0, 0.6), "M_Bay_CustTrim")
    b.box((0, CD_ / 2, -CH_ / 2 - 0.25), (CW_ + 0.6, CD_ + 0.6, 0.5), "M_Bay_CustTrim")
    for sx in (-1, 1):                                                             # glowing corner posts
        b.box((sx * (CW_ / 2 + 0.05), CD_ / 2, 0), (0.5, CD_ + 0.4, CH_ + 0.2), "M_Bay_CustTrim")
    b.box((0, 0.4, 0), (CW_ * 0.7, 0.8, CH_ * 0.7), "M_Bay_ConcreteDark")
    pr = 3.4
    board(b, disc(pr * 1.35, 12), CD_, 0.45, "M_Bay_PortRim")          # the one big round porthole
    board(b, disc(pr, 12), CD_ + 0.45, 0.2, "M_Bay_CustGlow")
    board(b, disc(pr * 0.45, 8), CD_ + 0.65, 0.12, S("Orange"), x=0.5, z=0.3)    # a figure-shaped dot waiting inside
    n = 6                                                                          # striped awning over the porthole (orange / yellow)
    for i in range(n):
        xc = -CW_ / 2 + CW_ / n * (i + 0.5)
        m = S("Orange") if i % 2 == 0 else S("Yellow")
        b.prism([(CD_, CH_ / 2 - 0.6), (CD_ + 3.4, CH_ / 2 - 2.0), (CD_ + 3.4, CH_ / 2 - 2.8), (CD_, CH_ / 2 - 1.4)], "YZ", CW_ / n, m, c=(xc, 0, 0))
    b.box((0, CD_ * 0.55, CH_ / 2 + 2.4), (7.0, 0.6, 3.6), "M_Bay_CustTrim")           # roof sign: pizza-slice icon on a lit board
    board(b, tri_pts(3.0, 2.6, down=True), CD_ * 0.55 + 0.3, 0.3, S("Red"), z=CH_ / 2 + 2.4)
    for sx in (-1, 1):
        b.box((sx * 2.8, CD_ * 0.55, CH_ / 2 + 0.9), (0.3, 0.3, 1.6), "M_Bay_Metal")


# on the right core's front face: bigger and crookeder than the others (yaw -17, roll 10, pitch 7)
cshift = 6.5
cat = (CX + 1.5, -CW / 2, CUST_Z)
Rf = Matrix.Rotation(math.radians(180), 4, "Z")
grouped(b, cust, Matrix.Translation(cat) @ Rf @ Matrix.Translation((0, cshift, 0)) @ trs(rot=(7, 10, -17)))


def cust_arms():
    for sx in (-1, 1):
        b.box((sx * CW_ * 0.3, cshift / 2, 0), (0.8, cshift + 1.0, 0.8), "M_Bay_Metal")
        b.box((sx * CW_ * 0.3, cshift / 2, -2.6), (0.5, cshift + 1.0, 0.5), "M_Bay_Metal", rot=(0, 0, 0))
    b.box((0, 0.2, 0), (CW_ * 0.8, 0.6, 0.6), "M_Bay_Metal")
    b.box((0, 0.2, -3.0), (CW_ * 0.8, 0.6, 0.6), "M_Bay_Metal")


grouped(b, cust_arms, Matrix.Translation(cat) @ Rf)


def marker():
    """Chunky gold down-arrow with a ring below it: the delivery target, hovering above and in front of the capsule."""
    b.prism([(-5.0, 6.0), (-1.8, 6.0), (-1.8, 11.0), (1.8, 11.0), (1.8, 6.0), (5.0, 6.0), (0, -1.0)], "XZ", 1.2, "M_Bay_CustMarker")


grouped(b, marker, Matrix.Translation((cat[0], cat[1] - 6.0, cat[2] + 9.0)))
objs.append(b.build())

arrange(objs, gap=30, axis=0)
report(objs)
