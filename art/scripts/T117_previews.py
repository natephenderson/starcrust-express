"""Cel-look previews for the T-117 restyle: flat palette colours, hard shade steps, Freestyle outlines, sage background.

  python tools/blender/run.py art/scripts/T117_previews.py --blend art/source/X.blend --no-save -- <out dir> name=objA+objB@az,el[,dist[,lens[,hideObj+hideObj]]] ...

az: degrees from +Y (front) toward +X; el: degrees above the horizon. The objects share the origin; everything else is hidden.
Materials are swapped for toon versions in memory only (the .blend is not saved). 1200x896 like the concept images.
"""
import math
import os
import sys

import bpy
from mathutils import Vector

args = sys.argv[sys.argv.index("--") + 1:]
out = os.path.abspath(args[0])
os.makedirs(out, exist_ok=True)
sc = bpy.context.scene
sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = 1200, 896, 100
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
        mx.inputs[0].default_value = 0.3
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
w.node_tree.nodes["Background"].inputs[0].default_value = (0.26, 0.38, 0.27, 1)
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


cam_d = bpy.data.cameras.new("Cam")
cam = bpy.data.objects.new("Cam", cam_d)
sc.collection.objects.link(cam)
sc.camera = cam
allmesh = [o for o in sc.objects if o.type == "MESH"]
for it in args[1:]:
    name, rest = it.split("=")
    objs, view = rest.split("@")
    group = [bpy.data.objects[n] for n in objs.split("+")]
    v = view.split(",")
    az, el = float(v[0]), float(v[1])
    fit = float(v[2]) if len(v) > 2 else 1.0
    lens = float(v[3]) if len(v) > 3 else 50
    hide = [bpy.data.objects[n] for n in v[4].split("+")] if len(v) > 4 else []
    for o in allmesh:
        o.hide_render = o not in group or o in hide
        if o in group:
            o.location = (0, 0, 0)
    bpy.context.view_layer.update()
    pts = [o.matrix_world @ Vector(c) for o in group if o not in hide for c in o.bound_box]
    lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    c, r = (lo + hi) / 2, (hi - lo).length / 2
    cam_d.lens = lens
    dist = r / math.sin(min(cam_d.angle_x, cam_d.angle_y) / 2) * 0.62 * fit
    d = Vector((math.sin(math.radians(az)) * math.cos(math.radians(el)),
                math.cos(math.radians(az)) * math.cos(math.radians(el)), math.sin(math.radians(el))))
    cam.location = c + d * dist
    cam.rotation_euler = (c - cam.location).to_track_quat("-Z", "Y").to_euler()
    sc.render.filepath = os.path.join(out, name + ".png")
    bpy.ops.render.render(write_still=True)
    print("STUDIO: wrote", sc.render.filepath)
