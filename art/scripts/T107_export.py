"""Export the T-107 objects of one .blend as separate FBX files (one per object, origin at 0,0,0).

  python tools/blender/run.py art/scripts/T107_export.py --blend art/source/SM_Traffic.blend --no-save -- SM_Civilian SM_Cargo_Hull ...

Uses tools/blender/export_fbx.py for every file. The kit-sheet layout in the .blend is undone while exporting.
"""
import os
import runpy
import sys

import bpy

game = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(bpy.data.filepath))))
exporter = os.path.join(game, "tools", "blender", "export_fbx.py")
names = sys.argv[sys.argv.index("--") + 1:]
sc = bpy.context.scene
objs = {n: bpy.data.objects[n] for n in names}
locs = {n: o.location.copy() for n, o in objs.items()}
for n in names:
    for o in list(sc.collection.objects):
        sc.collection.objects.unlink(o)
    sc.collection.objects.link(objs[n])
    objs[n].location = (0, 0, 0)
    sys.argv = [sys.argv[0], "--", os.path.join(game, "art", "export", n + ".fbx")]
    runpy.run_path(exporter, run_name="__main__")
for n, o in objs.items():
    o.location = locs[n]
    if o.name not in sc.collection.objects:
        sc.collection.objects.link(o)
