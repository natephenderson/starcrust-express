"""Export Blender objects as an Unreal-ready FBX.

Headless (the studio's normal way):
  python tools/blender/run.py tools/blender/export_fbx.py --blend art/source/SM_Crate.blend --no-save -- art/export/SM_Crate.fbx
Inside an open Blender, exports the selection, named after the active object:
  exec(open(r"<game>/tools/blender/export_fbx.py").read())
"""
import os
import sys

import bpy


def target_path() -> str:
    if "--" in sys.argv:
        args = sys.argv[sys.argv.index("--") + 1:]
        if args:
            return os.path.abspath(args[0])
    blend = bpy.data.filepath
    if not blend:
        raise RuntimeError("Save the .blend inside art/source/ first, or pass an output path.")
    game = os.path.dirname(os.path.dirname(os.path.dirname(blend)))  # art/source/x.blend -> game root
    obj = bpy.context.view_layer.objects.active
    name = obj.name if obj else os.path.splitext(os.path.basename(blend))[0]
    return os.path.join(game, "art", "export", f"{name}.fbx")


def main():
    out = target_path()
    os.makedirs(os.path.dirname(out), exist_ok=True)
    background = bpy.app.background
    has_armature = any(o.type == "ARMATURE" for o in bpy.context.scene.objects)
    bpy.ops.export_scene.fbx(
        filepath=out,
        use_selection=not background,  # in a terminal run, export the whole file
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_UNITS",
        axis_forward="-Z",
        axis_up="Y",
        mesh_smooth_type="FACE",
        use_tspace=True,
        add_leaf_bones=False,
        bake_anim=has_armature,
        bake_anim_use_all_actions=has_armature,
        path_mode="COPY",
        embed_textures=False,
    )
    tris = sum(
        sum(len(p.vertices) - 2 for p in o.data.polygons)
        for o in bpy.context.scene.objects if o.type == "MESH"
    )
    print(f"Exported {out}  (~{tris} triangles)")


main()
