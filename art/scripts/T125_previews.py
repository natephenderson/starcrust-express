"""T-125 previews: the three landmarks seen through the glass shell of a tunnel stretch (chase camera), plus close-ups.

  python tools/blender/run.py art/scripts/T125_previews.py --no-save -- <out prefix>
Mesh scale rule used here is the game's: scale = Radius_cm / 50 on a 100 cm mesh (so 1 Blender unit of mesh = Radius*2 m).
"""
import math
import os
import sys

import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m3_scene import Preview, sheet_view  # noqa: E402

prefix = os.path.abspath(sys.argv[sys.argv.index("--") + 1])
R = 60.0
ZD = -0.58 * R


def T(x, y, z):
    return Matrix.Translation((x, y, z))


def scene(sky=True):
    pv = Preview(mode="flat")
    pv.load("SM_Landmarks.blend")
    pv.tunnel(n=14, start=-1, sky=sky)
    pv.ship(Vector((0, 10, ZD + 7.0)), scale=2.0)
    return pv


def chase(pv, name):
    sp = Vector((0, 10, ZD + 7.0))
    pv.render(prefix + "_" + name + ".png", sp + Vector((0, -34, 14)), sp + Vector((0, 150, 6)), lens=20)


# red gas: a bank of cloud either side and above (radius 180 m each, scale 3.6 per... mesh is 1 m, so scale = 2 * radius_m)
pv = scene(sky=False)
pv.sc.world.node_tree.nodes["Background"].inputs[0].default_value = (0.50, 0.68, 0.69, 1)
big = []
for (x, y, z, r, rot) in ((-190, 150, 30, 160, 0.3), (210, 230, -20, 190, 2.0), (-30, 380, 150, 170, 1.0), (170, 70, 120, 120, 3.5), (-170, 20, -60, 110, 0.9), (-40, 160, 250, 140, 2.4)):
    big.append(pv.inst("SM_Landmark_RedGas", T(x, y, z) @ Matrix.Rotation(rot, 4, "Z"), scale=2 * r))
chase(pv, "redgas")
sheet_view(pv, [big[0]], 20, 14, fit=0.8, lens=40, path=prefix + "_redgas_close.png", res=(1100, 800))

pv = scene()
gi = pv.inst("SM_Landmark_RingedGiant", T(60, 520, 190), scale=2 * 330)
chase(pv, "giant")
sheet_view(pv, [gi], 15, 10, fit=0.75, lens=40, path=prefix + "_giant_close.png", res=(1200, 800))

pv = scene()
pl = pv.inst("SM_Landmark_Plorzod", T(120, 190, 5) @ Matrix.Rotation(math.radians(-18), 4, "Z"), scale=2 * 70)
chase(pv, "plorzod")
sheet_view(pv, [pl], 195, 12, fit=0.8, lens=40, path=prefix + "_plorzod_close.png", res=(1100, 800))
