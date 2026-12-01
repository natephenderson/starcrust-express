"""Export the textured Crust Bucket meshes (with UVs) to art/export/textured/ via tools/blender/export_fbx.py (T-144).

  python tools/blender/run.py art/scripts/SM_CrustBucket_Textured_export.py --blend art/source/SM_CrustBucket_Textured.blend --no-save
One FBX per object, origin 0,0,0 shared, same as the untextured export (art/scripts/T016_export.py).
"""
import os
import runpy
import sys

import bpy

game = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(bpy.data.filepath))))
exporter = os.path.join(game, "tools", "blender", "export_fbx.py")
sc = bpy.context.scene
names = ["SM_CrustBucket_Hull", "SM_CrustBucket_Dome", "SM_CrustBucket_Topper", "SM_Pip_Seated"]
objs = {n: bpy.data.objects[n] for n in names}
for n in names:
    for o in objs.values():
        if o.name in sc.collection.objects:
            sc.collection.objects.unlink(o)
    sc.collection.objects.link(objs[n])
    sys.argv = [sys.argv[0], "--", os.path.join(game, "art", "export", "textured", n + ".fbx")]
    runpy.run_path(exporter, run_name="__main__")
for o in objs.values():
    if o.name not in sc.collection.objects:
        sc.collection.objects.link(o)
