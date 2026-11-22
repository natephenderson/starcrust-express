"""Cel-look previews of the Crust Bucket (T-016): flat palette colours, 3 hard shade steps, Freestyle outlines.

  python tools/blender/run.py art/scripts/T016_render_previews.py --blend art/source/SM_CrustBucket.blend --no-save -- work/T-016/previews

Materials are swapped for toon versions in memory only (the .blend is not saved). 1216x832.
"""
import math
import os
import sys

import bpy
from mathutils import Vector

out = os.path.abspath(sys.argv[sys.argv.index("--") + 1])
os.makedirs(out, exist_ok=True)
sc = bpy.context.scene
sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = 1216, 832, 100
for eng in ("BLENDER_EEVEE_NEXT", "BLENDER_EEVEE"):
    try:
        sc.render.engine = eng
        break
    except TypeError:
        pass
sc.view_settings.view_transform = "Standard"
sc.render.image_settings.file_format = "PNG"
try:
    sc.eevee.taa_render_samples = 32
except Exception:
    pass

# ---- toon materials
for m in bpy.data.materials:
    base = tuple(m.diffuse_color)
    emissive = m.node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].default_value > 0
    nt = m.node_tree
    nt.nodes.clear()
    out_n = nt.nodes.new("ShaderNodeOutputMaterial")
    if emissive:
        e = nt.nodes.new("ShaderNodeEmission")
        e.inputs["Color"].default_value = base
        e.inputs["Strength"].default_value = 1.0
        shader = e.outputs[0]
    else:
        d = nt.nodes.new("ShaderNodeBsdfDiffuse")
        s2r = nt.nodes.new("ShaderNodeShaderToRGB")
        ramp = nt.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.interpolation = "CONSTANT"
        ramp.color_ramp.elements[0].position = 0.0
        ramp.color_ramp.elements[0].color = (0.55, 0.55, 0.62, 1)
        ramp.color_ramp.elements[1].position = 0.28
        ramp.color_ramp.elements[1].color = (0.80, 0.80, 0.84, 1)
        e3 = ramp.color_ramp.elements.new(0.55)
        e3.color = (1, 1, 1, 1)
        mix = nt.nodes.new("ShaderNodeMix")
        mix.data_type = "RGBA"
        mix.blend_type = "MULTIPLY"
        mix.inputs[0].default_value = 1.0
        mix.inputs[6].default_value = base
        em = nt.nodes.new("ShaderNodeEmission")
        nt.links.new(d.outputs[0], s2r.inputs[0])
        nt.links.new(s2r.outputs[0], ramp.inputs[0])
        nt.links.new(ramp.outputs[0], mix.inputs[7])
        nt.links.new(mix.outputs[2], em.inputs[0])
        shader = em.outputs[0]
    if base[3] < 1.0:   # glass: flat tinted, mostly see-through
        tr = nt.nodes.new("ShaderNodeBsdfTransparent")
        mx = nt.nodes.new("ShaderNodeMixShader")
        mx.inputs[0].default_value = 0.13
        nt.links.new(tr.outputs[0], mx.inputs[1])
        nt.links.new(shader, mx.inputs[2])
        shader = mx.outputs[0]
        for attr, val in (("blend_method", "BLEND"), ("surface_render_method", "BLENDED")):
            try:
                setattr(m, attr, val)
            except Exception:
                pass
    nt.links.new(shader, out_n.inputs["Surface"])

# ---- world, outlines
w = bpy.data.worlds.new("Space")
w.use_nodes = True
w.node_tree.nodes["Background"].inputs[0].default_value = (0.09, 0.03, 0.22, 1)
sc.world = w
sun = bpy.data.objects.new("Sun", bpy.data.lights.new("Sun", "SUN"))
sun.rotation_euler = (math.radians(50), math.radians(10), math.radians(35))
sc.collection.objects.link(sun)

sc.render.use_freestyle = True
sc.render.line_thickness_mode = "ABSOLUTE"
sc.render.line_thickness = 2.5
vl = bpy.context.view_layer
vl.use_freestyle = True
ls = vl.freestyle_settings.linesets[0] if vl.freestyle_settings.linesets else vl.freestyle_settings.linesets.new("L")
ls.select_silhouette = ls.select_border = ls.select_crease = True
ls.select_material_boundary = True
ls.linestyle.color = (0.10, 0.06, 0.12)
ls.linestyle.thickness = 2.5

obj = {n: bpy.data.objects[n] for n in ("SM_CrustBucket_Hull", "SM_CrustBucket_Dome", "SM_CrustBucket_Topper",
                                        "SM_Pip_Seated")}
cam_d = bpy.data.cameras.new("Cam")
cam = bpy.data.objects.new("Cam", cam_d)
sc.collection.objects.link(cam)
sc.camera = cam


def shoot(name, az, el, target, dist, lens=50, hide=()):
    """az: degrees from +Y (front) toward +X; el: degrees above the horizon."""
    cam_d.lens = lens
    d = Vector((math.sin(math.radians(az)) * math.cos(math.radians(el)),
                math.cos(math.radians(az)) * math.cos(math.radians(el)), math.sin(math.radians(el))))
    cam.location = Vector(target) + d * dist
    cam.rotation_euler = (Vector(target) - cam.location).to_track_quat("-Z", "Y").to_euler()
    for n, o in obj.items():
        o.hide_render = n.split("_")[-1] in hide or n in hide
    sc.render.filepath = os.path.join(out, name + ".png")
    bpy.ops.render.render(write_still=True)
    print("STUDIO: wrote", sc.render.filepath)


ctr = (0, -0.05, 0.95)
shoot("CrustBucket_front", 0, 7, ctr, 6.2)
shoot("CrustBucket_three_quarter_hero", 38, 14, ctr, 6.2)
shoot("CrustBucket_rear_chase", 180, 22, ctr, 9.0, lens=70)
shoot("CrustBucket_rear_chase_low", 155, 12, ctr, 7.0, lens=60)
shoot("Pip_seat_closeup", 35, 22, (0, 0.05, 0.85), 3.2, hide=("Topper",))
shoot("Pip_seat_closeup_nodome", 40, 25, (0, 0.05, 0.85), 3.0, hide=("Dome", "Topper"))
shoot("Pip_seat_rear_nodome", 180, 20, (0, 0.0, 0.85), 3.2, hide=("Dome", "Topper"))
