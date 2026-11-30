"""Boost gate ring (T-107): a pizza 'Pepperoni Ring' with forward-pointing boost chevrons. Fly-through radius 9 m
(ABoostGate RadiusCm = 900; the ring tube is centred on r = 9 m, like the greybox ring segments). Axis = +Y (the flight
direction), Z up, pivot at the centre of the opening, 1 unit = 1 m. Overall 25 m across incl. chevrons, 2.3 m deep.
The mesh is built at the design radius; the greybox scales it by RadiusCm / design radius, do the same.
Emissive material slots (M_Gate_Cheese, M_Gate_Chevron) can be dimmed for the 'used' state, like the greybox does.
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from t107_lib import *  # noqa: E402,F401,F403

clean_scene()
mat("M_Gate_Cheese", "#FACB2C", emit=1.4)
mat("M_Gate_Pepperoni", "#C84226")
mat("M_Gate_PepperoniDark", "#8E2A16")
mat("M_Gate_Chevron", "#2FE6FF", emit=3.5)

R = 9.0
b = B("SM_BoostGate")
tube = [(0.0 + 0.95 * math.cos(2 * math.pi * k / 10), R + 0.95 * math.sin(2 * math.pi * k / 10)) for k in range(10)]
b.lathe([(a, r) for a, r in tube], axis="Y", seg=48, closed=True, mat="M_Gate_Cheese", smooth=True)
N = 12
for k in range(N):                                   # pepperoni slices on the ring's front face
    a = 2 * math.pi * (k + 0.5) / N
    cx, cz = R * math.cos(a), R * math.sin(a)
    b.lathe([(0.75, 0), (0.75, 1.2), (1.1, 1.15), (1.1, 0)], axis="Y", seg=14, c=(cx, 0, cz),
            mat=lambda i, j: "M_Gate_Pepperoni", smooth=False)
    for dx, dz in ((0.4, 0.25), (-0.35, 0.35), (0.0, -0.5)):   # darker spots
        b.lathe([(1.1, 0), (1.1, 0.2), (1.2, 0.2), (1.2, 0)], axis="Y", seg=6, c=(cx + dx, 0, cz + dz), mat="M_Gate_PepperoniDark", smooth=False)
for k in range(8):                                   # boost chevrons on the outside, pointing +Y
    ang = 360.0 * k / 8
    b.prism([(-1.0, 9.5), (-0.2, 9.5), (1.0, 10.9), (-0.2, 12.3), (-1.0, 12.3), (0.2, 10.9)], "YZ", 0.3, "M_Gate_Chevron", rot_y=ang)
obj = b.build()
print("STUDIO:", obj.name, tri_count(obj), "tris")
