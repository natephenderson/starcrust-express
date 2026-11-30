"""T-123 previews: Plorzod's junction (shop + launch ramp at a tunnel mouth) and the capsule-tower exit bay.

  python tools/blender/run.py art/scripts/T123_previews.py --blend art/source/SM_Junction.blend --no-save -- <out prefix> [junction|bay|detail]
Preview-only (flat unlit colours, Eevee, small sizes). Loads the finished kit blends from art/source/.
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
what = args[1:] or ["junction", "bay", "detail"]
R = 60.0
ZD = -0.58 * R


def Rz(d):
    return Matrix.Rotation(math.radians(d), 4, "Z")


def T(x, y, z):
    return Matrix.Translation((x, y, z))


if "junction" in what or "detail" in what:
    pv = Preview(mode="flat")
    pv.load("SM_Junction.blend")
    pv.tunnel(n=10, start=0)
    pv.ground(ZD - 0.2, "#78996F", 2400)
    ramp = pv.inst("SM_Junction_LaunchRamp", T(0, -100, ZD))
    shop = pv.inst("SM_Junction_Shop", T(-92, -62, ZD) @ Rz(-90))
    lights = [pv.inst("SM_Junction_KerbLight", T(sx * 52, -112 - i * 14, ZD)) for i in range(3) for sx in (-1, 1)]
    pv.ship(Vector((0, -66, ZD + 9.5)), scale=4.0)
    if "junction" in what:
        pv.render(prefix + "_junction.png", (10, -190, ZD + 36), (-10, -40, ZD + 34), lens=24)
    if "detail" in what:
        sheet_view(pv, [shop], 28, 14, fit=0.62, lens=40, path=prefix + "_shop.png", res=(1100, 800))
        sheet_view(pv, [ramp], 30, 22, fit=0.62, lens=40, path=prefix + "_ramp.png", res=(1100, 700))

if "bay" in what or "detail" in what:
    pv = Preview(mode="flat")
    pv.load("SM_ExitBay.blend")
    pv.tunnel(n=7, start=0)                       # tunnel from y = 0 to 210
    ring = pv.inst("SM_ExitBay_DropRing", T(0, 170, 0))
    pad = pv.inst("SM_ExitBay_Pad", T(0, 80, ZD + 0.05))
    tower = pv.inst("SM_ExitBay_Tower", T(0, 330, -22))
    cust = pv.inst("SM_ExitBay_CustomerCapsule", T(0, 330, -22))
    pv.ship(Vector((0, 70, ZD + 7.0)), scale=3.6)
    if "bay" in what:
        pv.render(prefix + "_exitbay.png", (0, 8, ZD + 34), (0, 330, -4), lens=26)
    if "detail" in what:
        sheet_view(pv, [tower, cust], 180, 8, fit=0.62, lens=40, path=prefix + "_tower_front.png", res=(1100, 1000))
        sheet_view(pv, [tower, cust], 215, 14, fit=0.62, lens=40, path=prefix + "_tower_34.png", res=(1100, 1000))
        sheet_view(pv, [ring, pad], 22, 14, fit=0.7, lens=40, path=prefix + "_ring.png", res=(1100, 900))
