"""T-130: teal / dark teal / purple colour variants of the T-120 sign kit, as material overrides.

SM_Sign_Variants is a tiny carrier mesh (one small swatch per variant material, 12 tris x slots) so the importer creates
MI_Sign_<Colourway>_<Role> instances without any importer change. Do not place it in the world. The sign meshes themselves
are untouched; the placement swaps slot M_Sign_<Role> for M_Sign_<Colourway>_<Role> with SetMaterial.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from t107_lib import *  # noqa: E402,F401,F403
from sign_variants import COLOURWAYS, variant_name  # noqa: E402

clean_scene()
b = B("SM_Sign_Variants")
x = 0.0
for cw, roles in COLOURWAYS.items():
    for role, hexv in roles.items():
        n = variant_name(cw, role)
        mat(n, hexv)
        b.box((x, 0, 0.5), (0.9, 0.1, 1.0), n)
        x += 1.0
    x += 1.0
o = b.build()
print("STUDIO:", o.name, tri_count(o), "tris,", len(o.data.materials), "slots")
