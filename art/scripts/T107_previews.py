"""Preview renders for the T-107 assets (headless, run with --no-save).

  python tools/blender/run.py art/scripts/T107_previews.py --blend art/source/X.blend --no-save -- <out prefix> name=objA+objB ... [tunnel]

Each name=objs item is shown alone at the origin from three views (<prefix>_<name>_3q|rear|side.png). "tunnel" renders
the kit tiled into a straight tube (inside view, like r2_frame1_straight) plus an outside overview.
"""
import math
import os
import sys

import bpy
from mathutils import Vector

args = sys.argv[sys.argv.index("--") + 1:]
prefix = os.path.abspath(args[0])
items = args[1:]
os.makedirs(os.path.dirname(prefix), exist_ok=True)
scene = bpy.context.scene
for eng in ("BLENDER_EEVEE_NEXT", "BLENDER_EEVEE", "BLENDER_WORKBENCH"):
    try:
        scene.render.engine = eng
        break
    except TypeError:
        pass
scene.render.resolution_x = scene.render.resolution_y = 900
scene.render.image_settings.file_format = "PNG"
scene.view_settings.view_transform = "Standard"
if scene.world is None:
    scene.world = bpy.data.worlds.new("W")
scene.world.use_nodes = True
bg = scene.world.node_tree.nodes["Background"]
bg.inputs[0].default_value = (0.09, 0.04, 0.2, 1)
bg.inputs[1].default_value = 1.0

cam_d = bpy.data.cameras.new("PCam")
cam = bpy.data.objects.new("PCam", cam_d)
scene.collection.objects.link(cam)
scene.camera = cam
for n, rot, en in (("K", (math.radians(55), 0, math.radians(35)), 3.5), ("F", (math.radians(60), 0, math.radians(-130)), 1.6),
                   ("U", (math.radians(-120), 0, math.radians(20)), 0.8)):
    ld = bpy.data.lights.new("P" + n, "SUN")
    ld.energy = en
    lo = bpy.data.objects.new("P" + n, ld)
    lo.rotation_euler = rot
    scene.collection.objects.link(lo)
lights = [o for o in scene.objects if o.type == "LIGHT"]


def bounds(objs):
    pts = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
    lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    return (lo + hi) / 2, (hi - lo).length / 2


def shoot(path):
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    print("STUDIO: rendered", path)


def look(cam_obj, target):
    cam_obj.rotation_euler = (target - cam_obj.location).to_track_quat("-Z", "Y").to_euler()


allmesh = [o for o in scene.objects if o.type == "MESH"]
for it in items:
    if it == "tunnel":
        base = {o.name: o for o in allmesh}
        made = []

        def inst(name, loc, rz=0.0):
            o = bpy.data.objects.new(name + "_i", base[name].data)
            o.location = loc
            o.rotation_euler = (0, math.radians(rz), 0)
            scene.collection.objects.link(o)
            made.append(o)
        for o in allmesh:
            o.hide_render = True
        N = 14
        for k in range(N):
            inst("SM_Tunnel_Deck", (0, k * 30, 0))
            inst("SM_Tunnel_LaneMarking", (0, k * 30, 0))
            inst("SM_Tunnel_RibMajor" if k % 3 == 0 else "SM_Tunnel_Rib", (0, k * 30, 0))
            inst("SM_Tunnel_Rib", (0, k * 30 + 15, 0)) if k % 3 else None
            for a in range(6):
                inst("SM_Tunnel_Rail", (0, k * 30, 0), a * 60)
        cam_d.lens = 24
        cam.location = (0, -30, -22)
        look(cam, Vector((0, 200, -8)))
        shoot(f"{prefix}_tunnel_inside.png")
        cam_d.lens = 50
        cam.location = (300, -150, 120)
        look(cam, Vector((0, 150, 0)))
        shoot(f"{prefix}_tunnel_outside.png")
        for o in made:
            bpy.data.objects.remove(o, do_unlink=True)
        for o in allmesh:
            o.hide_render = False
        continue
    name, objs = it.split("=")
    group = [bpy.data.objects[n] for n in objs.split("+")]
    for o in allmesh:
        o.hide_render = o not in group
    saved = [(o, o.location.copy()) for o in group]
    for o in group:
        o.location = (0, 0, 0)
    bpy.context.view_layer.update()
    c, r = bounds(group)
    cam_d.lens = 50
    dist = r / math.sin(cam_d.angle / 2) * 0.8
    for vn, d in (("3q", (0.8, 0.9, 0.45)), ("rear", (0.45, -1.0, 0.4)), ("side", (1, 0, 0.12))):
        cam.location = c + Vector(d).normalized() * dist
        look(cam, c)
        shoot(f"{prefix}_{name}_{vn}.png")
    for o, l in saved:
        o.location = l
for o in allmesh:
    o.hide_render = False
