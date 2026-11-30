"""T-124 previews: the four encounter set pieces in a chase-camera tunnel stretch, plus close-ups.

  python tools/blender/run.py art/scripts/T124_previews.py --no-save -- <out prefix> [police stakeout onramp roadblock detail]
Preview-only: flat unlit colours, Eevee, 1376x768. Loads art/source/SM_Encounters.blend and the T-120/T-107 kits.
"""
import math
import os
import sys

import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m3_scene import Preview, sheet_view  # noqa: E402

args = sys.argv[sys.argv.index("--") + 1:]
prefix = os.path.abspath(args[0])
what = args[1:] or ["police", "stakeout", "onramp", "roadblock", "detail"]
R = 60.0
ZD = -0.58 * R


def Rz(d):
    return Matrix.Rotation(math.radians(d), 4, "Z")


def T(x, y, z):
    return Matrix.Translation((x, y, z))


def wall(y, phi, tilt=40.0, rw=R - 0.4):
    ph = math.radians(phi)
    n_in = Vector((-math.cos(ph), 0, -math.sin(ph)))
    u = Vector((-math.sin(ph), 0, math.cos(ph)))
    if u.z < 0:
        u = -u
    a = math.radians(tilt)
    yv = (n_in * math.cos(a) + Vector((0, -1, 0)) * math.sin(a)).normalized()
    zv = (u - yv * u.dot(yv)).normalized()
    xv = yv.cross(zv)
    return Matrix(((xv.x, yv.x, zv.x, rw * math.cos(ph)), (xv.y, yv.y, zv.y, y), (xv.z, yv.z, zv.z, rw * math.sin(ph)), (0, 0, 0, 1)))


def base_scene():
    pv = Preview(mode="flat")
    pv.load("SM_Encounters.blend")
    pv.tunnel(n=14, start=-1)
    # the T-120 sign dressing the concepts share, a few pieces only
    pv.load("SM_SignKit.blend", lambda n: n in ("SM_Billboard_Plorzod_A", "SM_Sign_Banner_A", "SM_Sign_Arrow_L", "SM_Sign_Shop_A"))
    pv.inst("SM_Billboard_Plorzod_A", wall(10, 180, 52))
    pv.inst("SM_Sign_Banner_A", wall(30, -6, 52))
    pv.ship(Vector((0, 10, ZD + 7.0)), scale=2.0)
    return pv


def chase(pv, name):
    sp = Vector((0, 10, ZD + 7.0))
    pv.render(prefix + "_" + name + ".png", sp + Vector((0, -34, 14)), sp + Vector((0, 150, 6)), lens=20)


ENF_FACE = 180   # enforcers face the camera (-Y)
detail = "detail" in what

if "police" in what:
    pv = base_scene()
    g = pv.inst("SM_Police_Gantry", T(0, 140, 0))
    gar = pv.inst("SM_Police_Garage", wall(80, -14, 42))
    pv.enforcer("Patrol", Vector((36, 68, ZD + 5)), (0, 0, ENF_FACE + 12), 1.4)
    pv.enforcer("Patrol", Vector((24, 58, ZD + 5)), (0, 0, ENF_FACE + 6), 1.4)
    chase(pv, "police")
    if detail:
        sheet_view(pv, [g], 200, 8, fit=0.9, lens=30, path=prefix + "_gantry.png", res=(1200, 700))
        sheet_view(pv, [gar], 20, 10, fit=0.7, lens=40, path=prefix + "_garage.png", res=(1100, 800))

if "stakeout" in what:
    pv = base_scene()
    al = pv.inst("SM_Stakeout_Alcove", wall(85, -10, 42))
    bb = pv.inst("SM_Stakeout_Billboard", wall(105, 172, 44))
    pv.enforcer("Cruiser", Vector((50, 80, ZD + 22)), (0, 0, 180), 1.0)
    pv.enforcer("Cruiser", Vector((-30, 98, ZD + 26)), (0, 0, 175), 1.0)
    chase(pv, "stakeout")
    if detail:
        sheet_view(pv, [al], 20, 10, fit=0.7, lens=40, path=prefix + "_alcove.png", res=(1100, 800))
        sheet_view(pv, [bb], 30, 14, fit=0.7, lens=40, path=prefix + "_billboard.png", res=(1100, 800))

if "onramp" in what:
    pv = base_scene()
    st = pv.inst("SM_OnRamp_SideTube", T(0, 40, 0))
    pv.enforcer("Patrol", Vector((75, 34, ZD + 6)), (0, 0, 28), 1.5)
    sp = Vector((0, 10, ZD + 7.0))
    pv.render(prefix + "_onramp.png", sp + Vector((-24, -44, 26)), Vector((40, 100, ZD + 4)), lens=22)
    if detail:
        sheet_view(pv, [st], 150, 30, fit=0.85, lens=30, path=prefix + "_sidetube.png", res=(1200, 800))

if "roadblock" in what:
    pv = base_scene()
    y0 = 110
    bar = pv.inst("SM_Roadblock_Barrier", T(0, y0, 0))
    slots = pv.inst("SM_Roadblock_Slots", T(0, y0, 0))
    cones = [pv.inst("SM_Roadblock_Cone", T(-8 + i * 2.7, y0 - 4 - i * 0.2, ZD)) for i in range(9)]
    pv.enforcer("Cruiser", Vector((-3, y0, ZD + 7)), (0, 0, 180 + 28), 1.0)
    pv.enforcer("Cruiser", Vector((37, y0, ZD + 7)), (0, 0, 180 - 28), 1.0)
    chase(pv, "roadblock")
    if detail:
        sheet_view(pv, [bar, slots] + cones, 190, 24, fit=0.75, lens=30, path=prefix + "_roadblock_close.png", res=(1200, 700))
