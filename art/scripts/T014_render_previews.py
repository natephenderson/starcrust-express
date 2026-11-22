"""Workbench clay + colour-ID previews of the Crust Bucket blockout (T-014), 1216x832, grey background.

  python tools/blender/run.py art/scripts/T014_render_previews.py --blend art/source/SM_CrustBucket_Blockout.blend --no-save -- work/T-014/previews

Workbench has no transparency, so the glass dome is composited afterwards: a flat-ID pass finds where the
dome is the front-most surface, and a tint is blended there over the dome-less render (pilot shows through).
"""
import math
import os
import sys

import bpy
import numpy as np
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Vector

out = os.path.abspath(sys.argv[sys.argv.index("--") + 1])
os.makedirs(out, exist_ok=True)
sc = bpy.context.scene
W, H = 1216, 832
sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = W, H, 100
sc.render.engine = "BLENDER_WORKBENCH"
sc.render.film_transparent = False
sc.view_settings.view_transform = "Standard"
sc.render.image_settings.file_format = "PNG"
sc.render.image_settings.color_mode = "RGB"
sh = sc.display.shading
if sc.world is None:
    sc.world = bpy.data.worlds.new("W")
sc.world.color = (0.214, 0.214, 0.214)

obj = {n: bpy.data.objects["SM_CrustBucket_" + n] for n in ("Hull", "Dome", "Pilot", "Topper")}
orig = {n: tuple(o.active_material.diffuse_color) for n, o in obj.items()}

cam_d = bpy.data.cameras.new("PrevCam")
cam_d.lens = 50
cam = bpy.data.objects.new("PrevCam", cam_d)
sc.collection.objects.link(cam)
sc.camera = cam

pts = [o.matrix_world @ Vector(c) for o in obj.values() for c in o.bound_box]
lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
ctr = (lo + hi) / 2


def place(az, el):
    """az: degrees from +Y (front) toward +X; el: degrees above horizon. Fits the ship with ~9% margin."""
    d = Vector((math.sin(math.radians(az)) * math.cos(math.radians(el)),
                math.cos(math.radians(az)) * math.cos(math.radians(el)),
                math.sin(math.radians(el))))
    for dist in np.arange(14.0, 3.0, -0.05):
        cam.location = ctr + d * dist
        cam.rotation_euler = (ctr - cam.location).to_track_quat("-Z", "Y").to_euler()
        bpy.context.view_layer.update()
        vs = [world_to_camera_view(sc, cam, p) for p in pts]
        if (min(v.x for v in vs) < 0.04 or max(v.x for v in vs) > 0.96
                or min(v.y for v in vs) < 0.05 or max(v.y for v in vs) > 0.95):
            cam.location = ctr + d * (dist + 0.05)
            bpy.context.view_layer.update()
            break


def render(path, hide=(), aa=True):
    for n, o in obj.items():
        o.hide_render = n in hide
    sc.display.render_aa = "FXAA" if aa else "OFF"
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)
    img = bpy.data.images.load(path, check_existing=False)
    a = np.array(img.pixels[:], dtype=np.float32).reshape(H, W, 4)[:, :, :3]
    bpy.data.images.remove(img)
    return a


def setup(light):
    sh.light = light
    sh.color_type = "MATERIAL"
    sh.show_object_outline = light == "STUDIO"
    sh.show_cavity = light == "STUDIO"
    sh.show_shadows = light == "STUDIO"
    sh.background_type = "WORLD"


def mask_pass():
    for n, o in obj.items():
        o.active_material.diffuse_color = (1, 0, 0, 1) if n == "Dome" else (0, 0, 1, 1)
    setup("FLAT")
    a = render(os.path.join(out, "_mask.png"), aa=False)
    return (a[:, :, 0] > 0.8) & (a[:, :, 2] < 0.2)


def save(arr, path):
    img = bpy.data.images.new("tmp", W, H, alpha=False)
    rgba = np.ones((H, W, 4), dtype=np.float32)
    rgba[:, :, :3] = arr
    img.pixels = rgba.ravel().tolist()
    img.filepath_raw = path
    img.file_format = "PNG"
    img.save()
    bpy.data.images.remove(img)


CLAY = {"Hull": (0.78, 0.76, 0.73, 1), "Dome": (0.80, 0.86, 0.92, 1),
        "Pilot": (0.62, 0.60, 0.58, 1), "Topper": (0.90, 0.89, 0.86, 1)}
COL = {"Hull": (1.0, 0.45, 0.06, 1), "Dome": (0.55, 0.80, 0.95, 1),
       "Pilot": (1.0, 0.08, 0.04, 1), "Topper": (1.0, 0.95, 0.08, 1)}
views = [("front", 0, 6), ("three_quarter", 38, 9), ("rear_chase", 180, 22)]
jobs = [(v, "clay") for v in views] + [(views[1], "color")]

for (name, az, el), kind in jobs:
    place(az, el)
    mask = mask_pass()
    tbl = CLAY if kind == "clay" else COL
    for n, o in obj.items():
        o.active_material.diffuse_color = tbl[n]
    setup("STUDIO")
    base = render(os.path.join(out, "_base.png"), hide=("Dome",))
    dome = render(os.path.join(out, "_dome.png"), hide=("Hull", "Pilot", "Topper"))
    tint = np.array((0.80, 0.90, 1.0) if kind == "clay" else (0.45, 0.78, 1.0))
    glass = 0.5 * tint + 0.5 * dome
    alpha = 0.30 if kind == "clay" else 0.30
    res = np.where(mask[:, :, None], base * (1 - alpha) + glass * alpha, base)
    fn = f"CrustBucket_{name}" + ("" if kind == "clay" else "_colorID")
    save(res, os.path.join(out, fn + ".png"))
    for n, o in obj.items():
        o.active_material.diffuse_color = orig[n]
    print("STUDIO: wrote", fn)

for f in ("_mask.png", "_base.png", "_dome.png"):
    try:
        os.remove(os.path.join(out, f))
    except OSError:
        pass
