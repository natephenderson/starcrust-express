"""Scrap chunks (T-107): three small glowing metal pieces that pop out of kills (AScrapChunk). Each fits a 1 m cube (the
greybox cube is scaled 0.7 to 1.8 by value, so scale these the same way), pivot at the centre, 1 unit = 1 m. Steel body,
gold glowing core, readable at a glance while it spins towards the ship.
  SM_Scrap_Plate  bent hull plate with a glowing seam
  SM_Scrap_Nut    hex nut
  SM_Scrap_Gear   8-tooth cog
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from t107_lib import *  # noqa: E402,F401,F403

clean_scene()
mat("M_Scrap_Steel", "#9FB0C8")
mat("M_Scrap_SteelDark", "#5F6F8C")
mat("M_Scrap_Gold", "#FFC93A", emit=3.0)
objs = []

b = B("SM_Scrap_Plate")
b.box((0, 0, 0), (0.9, 0.7, 0.14), "M_Scrap_Steel", rot=(8, -6, 20))
b.box((0.18, 0.15, 0.12), (0.55, 0.5, 0.12), "M_Scrap_SteelDark", rot=(-10, 14, 55))
b.box((-0.2, -0.1, 0.02), (0.5, 0.12, 0.1), "M_Scrap_Gold", rot=(0, 0, 20))
b.box((0.05, -0.25, 0.1), (0.14, 0.14, 0.14), "M_Scrap_Gold", rot=(30, 20, 10))
objs.append(b.build())

b = B("SM_Scrap_Nut")
b.lathe([(-0.2, 0), (-0.2, 0.28), (-0.2, 0.5), (0.2, 0.5), (0.2, 0.28), (0.2, 0)], axis="Z", seg=6, mat=lambda i, j: "M_Scrap_Steel", smooth=False)
b.lathe([(-0.21, 0), (-0.21, 0.28), (0.21, 0.28), (0.21, 0)], axis="Z", seg=12, mat="M_Scrap_Gold", smooth=False)
objs[-1:] = objs[-1:]
objs.append(b.build())

b = B("SM_Scrap_Gear")
b.lathe([(-0.12, 0), (-0.12, 0.34), (0.12, 0.34), (0.12, 0)], axis="Y", seg=16, mat="M_Scrap_Steel", smooth=False)
for k in range(8):
    a = 2 * math.pi * k / 8
    b.box((math.cos(a) * 0.4, 0, math.sin(a) * 0.4), (0.2, 0.24, 0.2), "M_Scrap_SteelDark", rot=(0, -math.degrees(a), 0))
b.lathe([(-0.14, 0), (-0.14, 0.17), (0.14, 0.17), (0.14, 0)], axis="Y", seg=10, mat="M_Scrap_Gold", smooth=False)
objs.append(b.build())

arrange([[o] for o in objs], gap=1.0, axis=0)
for o in objs:
    print("STUDIO:", o.name, tri_count(o), "tris")
