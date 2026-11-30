"""Outside landmarks (T-125): cheap, flat-toned meshes that read through the glass shell. Looks: art/reference/landmarks/sauce_A.jpg and rings_A.jpg,
and the floating Plorzod's shop on the right of sauce_A for the tunnel 1 landmark.

Drop-in scale rule (same as the T-121 placeholders, which scale the engine sphere of radius 50 cm by Radius_cm / 50):
every mesh here is 1 m across in Blender = 100 cm in Unreal, with its PIVOT at the centre of the bounding sphere (radius 50 cm = 0.5 m).
  SM_Landmark_RedGas       puffy red/orange gas cloud with four floating diner saucers; bounding radius 50 cm. Tag Landmark_RedGas.
  SM_Landmark_RingedGiant  banded gas giant (BODY radius 50 cm, like the placeholder sphere) tilted 20 deg, with three ring bands out to 135 cm, pepperoni rocks and ice
                           shards in the ring plane; pivot = centre of the giant body. Tag Landmark_RingedGiant. Ring plane is tilted 20 deg about X (no need to flatten the actor).
  SM_Landmark_Plorzod      floating Plorzod's shop island with a round mascot sign; bounding radius 50 cm. Tag Landmark_Plorzod. Front (hatch, awning, sign) faces -Y, toward an approaching ship.
Cheap: 1-2k triangles each, 10-40 flat slots with NO lighting needed: every slot is emissive flat colour and the three tones per colour are baked into the geometry by
face direction (light from the upper front), so they read as flat cel shapes at any distance and in any light. No textures, no outlines, no readable words.
"""
import math
import os
import random
import sys

import bmesh
from mathutils import Matrix, Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m3_lib import *  # noqa: E402,F401,F403

clean_scene()
LIGHT = Vector((0.45, -0.55, 0.70)).normalized()

FAMS = {
    # name: (lit, mid, dark)
    "GasRed": ("#F0583A", "#D6402A", "#A92E22"), "GasOrange": ("#FF9A42", "#EE7B2C", "#C85E26"), "GasPale": ("#FFD08A", "#F5A85E", "#DB8346"),
    "GasDeep": ("#C23A2A", "#9E2C22", "#7A2220"),
    "DHull": ("#E6E2D2", "#BCB8A4", "#8E8A78"), "DRim": ("#F05A4A", "#D6392B", "#A82A20"), "DDome": ("#B6EAF4", "#8FD4E4", "#68B2C4"),
    "DSign": ("#FFE08A", "#F2C230", "#C9A026"), "DDark": ("#5A5A50", "#3E4B4C", "#2C3A3A"),
    "GCream": ("#FAEFC8", "#EFE0B0", "#CBBE92"), "GOchre": ("#F0C070", "#E0B060", "#B98C48"), "GOrange": ("#EAA060", "#D9894A", "#B26A36"),
    "GPale": ("#FFF6DC", "#F6EBC8", "#D2C8A4"), "GBrown": ("#C88848", "#B8763C", "#8E5A2E"),
    "RingA": ("#F6EAC0", "#E8D8A4", "#C4B684"), "RingB": ("#E8C888", "#D8B070", "#B08C54"), "RingC": ("#FAF2D6", "#EEE4C2", "#CCC4A4"),
    "Pep": ("#A8402E", "#7C2E22", "#561F18"), "PepLight": ("#C85A40", "#A8402E", "#7C2E22"), "Ice": ("#E6F8FC", "#BFE3EA", "#8CBCC8"),
    "Rock": ("#9A8A7A", "#7A6A5A", "#5B4E44"), "Grass": ("#8CAF7F", "#78996F", "#5E7F58"),
    "Teal": ("#58A09A", "#3F7F7A", "#2F6460"), "Cream": ("#F2E9C4", "#E4D9B2", "#BDB083"), "Red": ("#E85040", "#D6392B", "#A82A20"),
    "Yellow": ("#FFD860", "#F2C230", "#C9A026"), "Brown": ("#5A4034", "#3A2A22", "#2A1E18"), "Orange": ("#FF9444", "#EE7B22", "#C9611A"),
    "Crust": ("#E8A050", "#D9893A", "#B06A28"), "Cheese": ("#FFDC78", "#F2C65A", "#CCA444"), "Pepperoni": ("#DC4A3A", "#C8392B", "#9E2A20"),
    "Khaki": ("#A09A68", "#8A8456", "#6E6A44"), "Teeth": ("#FFFFFF", "#F4F1E8", "#D6D2C4"), "Cheek": ("#F29A64", "#E58A55", "#C06C40"),
    "ShopWall": ("#EFE5BC", "#E4D9B2", "#BDB083"), "ShopTeal": ("#58A09A", "#3F7F7A", "#2F6460"),
    "Glow": ("#FFE9A0", "#FFD76A", "#F2C230"),
}
for fam, cols in FAMS.items():
    for i, c in enumerate(cols):
        mat(f"M_LM_{fam}{i}", c, emit=1.0)


def retone(b, before):
    """Re-pick the tone (last digit of the slot name) of every face made since `before` from its normal, so the shapes read as 3-step cel."""
    for f in b.bm.faces:
        if f in before:
            continue
        f.normal_update()
        nm = b.slots[f.material_index]
        d = f.normal.dot(LIGHT)
        t = 0 if d > 0.30 else (1 if d > -0.15 else 2)
        f.material_index = b.slot(nm[:-1] + str(t))
        f.smooth = False


def with_tone(b, fn):
    before = set(b.bm.faces)
    fn()
    retone(b, before)


def blob(b, fam, c, r, flat=(1, 1, 1), subdiv=1, jitter=0.06, rng=None, rot=(0, 0, 0)):
    m = Matrix.Translation(c) @ Matrix.Rotation(rot[2], 4, "Z") @ Matrix.Diagonal((r * flat[0], r * flat[1], r * flat[2], 1.0))
    ret = bmesh.ops.create_icosphere(b.bm, subdivisions=subdiv, radius=1.0, matrix=m)
    vs = ret["verts"]
    if rng and jitter:
        for v in vs:
            v.co += Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-1, 1))) * r * jitter
    faces = {f for v in vs for f in v.link_faces}
    for f in faces:
        f.material_index = b.slot(f"M_LM_{fam}1")


def fit_unit(obj, normalise=True):
    me = obj.data
    pts = [v.co.copy() for v in me.vertices]
    lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    c = (lo + hi) / 2
    rad = max((p - c).length for p in pts)
    k = (50.0 / rad) if normalise else 1.0
    me.transform(Matrix.Scale(k, 4) @ Matrix.Translation(-c))
    me.transform(Matrix.Scale(0.01, 4))                       # 50 units -> 0.5 m
    return rad, k


objs = []

# ================================================================ red gas cloud with diner saucers
rng = random.Random(11)
b = B("SM_Landmark_RedGas")


def gas():
    parts = []
    # a lumpy toroidal bank of puffs, bigger toward the middle, three colours layered back to front
    for k in range(18):
        a = 2 * math.pi * k / 18 + rng.uniform(-0.12, 0.12)
        rr = rng.uniform(18, 32)
        z = rng.uniform(-14, 14)
        r = rng.uniform(11, 17)
        fam = ("GasRed", "GasOrange", "GasDeep", "GasRed", "GasOrange")[k % 5]
        blob(b, fam, (rr * math.cos(a), rr * math.sin(a), z), r, flat=(1.0, 1.0, 0.78), rng=rng)
    for k in range(7):                                   # core puffs
        a = 2 * math.pi * k / 7
        blob(b, ("GasDeep", "GasRed", "GasOrange")[k % 3], (8 * math.cos(a), 8 * math.sin(a), rng.uniform(-8, 10)), rng.uniform(13, 19), flat=(1, 1, 0.8), rng=rng)
    for k in range(8):                                   # pale lit crowns on top
        a = 2 * math.pi * k / 8 + 0.3
        blob(b, "GasPale", (22 * math.cos(a), 22 * math.sin(a), rng.uniform(10, 22)), rng.uniform(6, 9), flat=(1, 1, 0.7), rng=rng, subdiv=1)
    for k in range(5):                                   # a curling wisp arm trailing off
        t = k / 4
        blob(b, "GasOrange", (34 + 8 * t, -10 - 20 * t, 14 + 6 * t), 6.5 - 3.5 * t, flat=(1.4, 1.0, 0.8), rng=rng)


with_tone(b, gas)


def saucer(c, scale, yaw, tilt):
    def body():
        b.lathe([(-1.8, 0), (-1.8, 2.6), (-0.8, 6.8), (0.5, 7.2), (1.3, 5.0), (1.5, 0)], axis="Z", seg=10, smooth=False,
                mat=lambda i, j: "M_LM_DRim1" if i == 2 else "M_LM_DHull1")
        b.lathe([(1.3, 3.2), (2.8, 2.7), (4.0, 1.5), (4.6, 0)], axis="Z", seg=10, smooth=False, mat="M_LM_DDome1")
        b.box((0, 0, 5.8), (0.5, 0.5, 2.6), "M_LM_DDark1")
        b.box((0, 0, 7.6), (6.0, 0.8, 2.2), "M_LM_DSign1")                        # tiny diner sign on a post
        b.box((0, -0.5, 7.6), (4.0, 0.3, 0.8), "M_LM_DRim1")
        b.box((0, 0, -2.2), (3.6, 3.6, 0.8), "M_LM_DDark1")
    before = set(b.bm.verts)
    bf = set(b.bm.faces)
    body()
    new = [v for v in b.bm.verts if v not in before]
    bmesh.ops.transform(b.bm, matrix=Matrix.Translation(c) @ Matrix.Rotation(yaw, 4, "Z") @ Matrix.Rotation(tilt, 4, "X") @ Matrix.Scale(scale, 4), verts=new)
    retone(b, bf)


for (c, s, yw, tl) in (((30, -34, 26), 1.05, 0.5, 0.18), ((-36, -18, 20), 0.9, 2.4, -0.15), ((12, 36, 30), 0.95, 4.0, 0.12), ((-20, 28, -22), 0.8, 1.2, -0.2)):
    saucer(c, s, yw, tl)
gas_obj = b.build()
rad, k = fit_unit(gas_obj)
print("STUDIO: RedGas raw radius", round(rad, 1), "normalised by", round(k, 3))
objs.append(gas_obj)

# ================================================================ banded ringed giant (body radius 50 -> 0.5 m, rings out to 1.35 m)
rng = random.Random(5)
b = B("SM_Landmark_RingedGiant")
N = 16
BANDS = ["GCream", "GOchre", "GPale", "GOrange", "GCream", "GOchre", "GBrown", "GOchre", "GCream", "GPale", "GOrange", "GOchre", "GCream", "GOchre", "GPale", "GCream"]
prof = []
for kk in range(N + 1):
    th = math.pi * kk / N
    prof.append((-50.0 * math.cos(th), 50.0 * math.sin(th)))


def giant():
    b.lathe(prof, axis="Z", seg=20, smooth=False, mat=lambda i, j: f"M_LM_{BANDS[i % len(BANDS)]}1")
    # rings: three bands with gaps; thin flat annuli, both sides
    for (r0, r1, fam) in ((78, 96, "RingA"), (100, 118, "RingB"), (123, 135, "RingC")):
        b.lathe([(0.8, r1), (0.8, r0)], axis="Z", seg=40, smooth=False, mat=f"M_LM_{fam}1")
        b.lathe([(-0.8, r0), (-0.8, r1)], axis="Z", seg=40, smooth=False, mat=f"M_LM_{fam}1")
        b.lathe([(-0.8, r1), (0.8, r1)], axis="Z", seg=40, smooth=False, mat=f"M_LM_{fam}1")
    # pepperoni rocks (flat dark red-brown with a lighter top) and ice shards in the ring plane
    for k in range(26):
        a = rng.uniform(0, 2 * math.pi)
        rr = rng.uniform(80, 134)
        r = rng.uniform(2.2, 5.5)
        blob(b, "Pep" if k % 4 else "PepLight", (rr * math.cos(a), rr * math.sin(a), rng.uniform(-4, 4)), r, flat=(1, 1, 0.85), subdiv=1 if r > 4.2 else 0, jitter=0.2, rng=rng)
    for k in range(14):
        a = rng.uniform(0, 2 * math.pi)
        rr = rng.uniform(82, 136)
        blob(b, "Ice", (rr * math.cos(a), rr * math.sin(a), rng.uniform(-3, 3)), rng.uniform(1.8, 3.4), flat=(1.8, 0.8, 0.5), subdiv=0, jitter=0.1, rng=rng, rot=(0, 0, rng.uniform(0, 3)))
    for sx in (0.74, 1.0):                                 # a couple of bigger rocks hanging well off the ring plane
        blob(b, "Pep", (-95 * sx, 40 * sx, 12), 6.0, flat=(1, 1, 0.9), jitter=0.2, rng=rng)


before_v = set(b.bm.verts)
before_f = set(b.bm.faces)
giant()
new = [v for v in b.bm.verts if v not in before_v]
bmesh.ops.transform(b.bm, matrix=Matrix.Rotation(math.radians(-20), 4, "X"), verts=new)
retone(b, before_f)
gi = b.build()
gi.data.transform(Matrix.Scale(0.01, 4))                  # pivot stays at the body centre; body radius 0.5 m
objs.append(gi)

# ================================================================ Plorzod's floating shop island
rng = random.Random(9)
b = B("SM_Landmark_Plorzod")


def island():
    b.lathe([(-0.2, 40.0), (-3.0, 38.0), (-9.0, 31.0), (-16.0, 21.0), (-23.0, 10.0), (-28.0, 0.0)][::-1], axis="Z", seg=8, smooth=False, rot=0.2, mat="M_LM_Rock1")
    for v in b.bm.verts:
        if -27.5 < v.co.z < -0.5:
            v.co += Vector((rng.uniform(-2, 2), rng.uniform(-2, 2), rng.uniform(-1.5, 1.5)))
    b.prism(disc(41.0, 8), "XY", 1.4, "M_LM_Grass1", c=(0, 0, 0.1))
    for (tx, ty, th) in ((-30, 10, 8.0), (30, 14, 7.0), (22, -26, 6.0), (-24, -22, 7.0)):
        b.lathe([(2.0, 0.0), (2.0, 3.6), (2.0 + th * 0.5, 2.8), (2.0 + th, 0.0)], axis="Z", seg=6, c=(tx, ty, 0), smooth=False, mat="M_LM_Grass1")
    # the shop: cream box, teal band, striped awning, glow hatch, big round mascot sign on a pole
    b.box((-4, 0, 9), (36, 24, 18), "M_LM_ShopWall1")
    b.box((-4, 0, 17.5), (37, 25, 5), "M_LM_ShopTeal1")
    b.box((-4, 0, 19.4), (39, 27, 1.6), "M_LM_ShopTeal1")
    b.box((-4, -12.1, 7), (14, 0.5, 8), "M_LM_Glow1")
    for i in range(8):
        xc = -4 - 14 + 28 / 8 * (i + 0.5)
        m = "M_LM_Teal1" if i % 2 == 0 else "M_LM_Cream1"
        b.prism([(-12.0, 14.5), (-22.0, 11.0), (-22.0, 9.8), (-12.0, 13.2)], "YZ", 28 / 8, m, c=(xc, 0, 0))
    b.box((12, 0, 24), (1.6, 1.6, 12), "M_LM_Khaki1")
    for k in range(1):
        pass


def sign():
    def pz():
        r = 15.0
        board(b, disc(r, 18), -0.8, 0.8, "M_LM_Khaki1")
        board(b, disc(r * 0.92, 18), 0.0, 0.8, "M_LM_Crust1")
        board(b, disc(r * 0.8, 18), 0.8, 0.5, "M_LM_Cheese1")
        for (px, pz_, pr) in ((-0.5, 0.45, 0.14), (0.3, 0.6, 0.13), (0.55, -0.1, 0.14), (-0.55, -0.4, 0.13), (0.1, -0.62, 0.12)):
            board(b, disc(r * pr, 8), 1.3, 0.4, "M_LM_Pepperoni1", x=px * r, z=pz_ * r)
        for sx in (-1, 1):
            b.prism(arc_band(r * 0.15, r * 0.08, 20, 160, n=4), "XZ", 0.4, "M_LM_Brown1", c=(sx * r * 0.3, 1.9, r * 0.2))
        b.prism([(r * 0.5 * math.cos(math.radians(a)), -0.02 * r + r * 0.34 * math.sin(math.radians(a))) for a in range(180, 361, 30)], "XZ", 0.4, "M_LM_Brown1", c=(0, 1.9, 0))
    grouped(b, pz, Matrix.Translation((12, -13.5, 40)) @ Matrix.Rotation(math.radians(180 + 14), 4, "Z"))


with_tone(b, island)
sign()
before_f = set()
for f in b.bm.faces:                                     # retone everything (the sign too)
    pass
for f in b.bm.faces:
    f.normal_update()
    nm = b.slots[f.material_index]
    if nm[-1] in "012":
        t = 0 if f.normal.dot(LIGHT) > 0.30 else (1 if f.normal.dot(LIGHT) > -0.15 else 2)
        f.material_index = b.slot(nm[:-1] + str(t))
pl = b.build()
rad, k = fit_unit(pl)
print("STUDIO: Plorzod raw radius", round(rad, 1), "normalised by", round(k, 3))
objs.append(pl)

arrange(objs, gap=1.0, axis=0)
report(objs)
