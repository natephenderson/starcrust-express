"""Render review images of a .blend headless (front, three-quarter, side), for the Director.

  python tools/blender/run.py tools/blender/render_preview.py --blend art/source/SM_Crate.blend --no-save
      -- work/T-012/previews/SM_Crate

Writes <prefix>_front.png, <prefix>_three_quarter.png, <prefix>_side.png (1024x1024).
"""
import math
import os
import sys

import bpy
from mathutils import Vector

args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
prefix = os.path.abspath(args[0]) if args else os.path.join(os.getcwd(), "work", "previews",
                                                             os.path.splitext(os.path.basename(bpy.data.filepath))[0] or "preview")
os.makedirs(os.path.dirname(prefix), exist_ok=True)

scene = bpy.context.scene
meshes = [o for o in scene.objects if o.type in {"MESH", "CURVE", "SURFACE", "META", "FONT"} and not o.hide_render]
if not meshes:
    raise RuntimeError("Nothing to render: the scene has no visible meshes.")

corners = [o.matrix_world @ Vector(c) for o in meshes for c in o.bound_box]
lo = Vector((min(c.x for c in corners), min(c.y for c in corners), min(c.z for c in corners)))
hi = Vector((max(c.x for c in corners), max(c.y for c in corners), max(c.z for c in corners)))
center, radius = (lo + hi) / 2, max((hi - lo).length / 2, 0.01)

# Engine: EEVEE if available (material colours), else Workbench. STUDIO_PREVIEW_ENGINE=CYCLES overrides.
for engine in ([os.environ["STUDIO_PREVIEW_ENGINE"]] if os.environ.get("STUDIO_PREVIEW_ENGINE") else []) + \
        ["BLENDER_EEVEE_NEXT", "BLENDER_EEVEE", "BLENDER_WORKBENCH"]:
    try:
        scene.render.engine = engine
        break
    except TypeError:
        continue
if scene.render.engine == "BLENDER_WORKBENCH":
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "MATERIAL"
scene.render.resolution_x = scene.render.resolution_y = 1024
if scene.render.engine == "CYCLES":
    scene.cycles.samples = int(os.environ.get("STUDIO_PREVIEW_SAMPLES", "64"))
scene.render.film_transparent = False
scene.render.image_settings.file_format = "PNG"

# Temporary camera and lights, removed afterwards so the .blend is untouched.
temp = []
cam_data = bpy.data.cameras.new("StudioPreviewCam")
cam_data.lens = 50
cam = bpy.data.objects.new("StudioPreviewCam", cam_data)
scene.collection.objects.link(cam)
temp.append(cam)
for name, rot, energy in (("Key", (math.radians(50), 0, math.radians(35)), 4.0),
                          ("Fill", (math.radians(60), 0, math.radians(-120)), 1.5)):
    ld = bpy.data.lights.new(f"StudioPreview{name}", "SUN")
    ld.energy = energy
    lo_ = bpy.data.objects.new(f"StudioPreview{name}", ld)
    lo_.rotation_euler = rot
    scene.collection.objects.link(lo_)
    temp.append(lo_)
if scene.world is None:
    scene.world = bpy.data.worlds.new("StudioPreviewWorld")
old_camera = scene.camera
scene.camera = cam

# Blender: -Y is the front (assets face +Y in the studio convention, so the camera sits on +Y looking back).
views = {"front": (0, 1, 0.15), "three_quarter": (0.8, 0.9, 0.45), "side": (1, 0, 0.15)}
fov = cam_data.angle
dist = radius / math.sin(fov / 2) * 1.1
for name, d in views.items():
    direction = Vector(d).normalized()
    cam.location = center + direction * dist
    cam.rotation_euler = (center - cam.location).to_track_quat("-Z", "Y").to_euler()
    scene.render.filepath = f"{prefix}_{name}.png"
    bpy.ops.render.render(write_still=True)
    print("STUDIO: rendered", scene.render.filepath)

scene.camera = old_camera
for o in temp:
    data = o.data
    bpy.data.objects.remove(o, do_unlink=True)
    if isinstance(data, bpy.types.Camera):
        bpy.data.cameras.remove(data)
    elif isinstance(data, bpy.types.Light):
        bpy.data.lights.remove(data)
