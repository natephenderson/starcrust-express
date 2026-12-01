"""T-144 preview renders: toon-ish EEVEE render of the Crust Bucket, textured or flat, from a named view.

  python tools/blender/run.py art/scripts/T144_previews.py --blend art/source/SM_CrustBucket_Textured.blend --no-save -- <out.png> <tex|flat> <front34|rear34|game|uv>

Preview-only: the toon ramp and inverted-hull outline here approximate the game's cel material; they are not assets.
"""
import math
import os
import sys

import bpy
from mathutils import Vector

out, mode, view = sys.argv[sys.argv.index("--") + 1:][:3]
TEX = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "export", "textured")
sc = bpy.context.scene
for e in ("BLENDER_EEVEE_NEXT", "BLENDER_EEVEE"):
    try:
        sc.render.engine = e
        break
    except TypeError:
        pass
sc.view_settings.view_transform = "Standard"
sc.render.film_transparent = False
if view == "game":
    sc.render.resolution_x, sc.render.resolution_y = 1920, 1080
else:
    sc.render.resolution_x, sc.render.resolution_y = 1200, 900
sc.render.image_settings.file_format = "PNG"
try:
    sc.eevee.taa_render_samples = 32
except Exception:
    pass


def toon_mat(name, base_builder, emit=False):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    o = nt.nodes.new("ShaderNodeOutputMaterial")
    base = base_builder(nt)
    if emit:
        em = nt.nodes.new("ShaderNodeEmission")
        nt.links.new(base, em.inputs["Color"])
        nt.links.new(em.outputs[0], o.inputs[0])
        return m
    d = nt.nodes.new("ShaderNodeBsdfDiffuse")
    s2r = nt.nodes.new("ShaderNodeShaderToRGB")
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.interpolation = "CONSTANT"
    ramp.color_ramp.elements[0].color = (0.62, 0.62, 0.62, 1)
    ramp.color_ramp.elements[1].position = 0.38
    ramp.color_ramp.elements[1].color = (0.82, 0.82, 0.82, 1)
    e3 = ramp.color_ramp.elements.new(0.72)
    e3.color = (1, 1, 1, 1)
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    mix.blend_type = "MULTIPLY"
    mix.inputs[0].default_value = 1.0
    em = nt.nodes.new("ShaderNodeEmission")
    nt.links.new(d.outputs[0], s2r.inputs[0])
    nt.links.new(s2r.outputs[0], ramp.inputs[0])
    nt.links.new(ramp.outputs[0], mix.inputs[6])
    nt.links.new(base, mix.inputs[7])
    nt.links.new(mix.outputs[2], em.inputs["Color"])
    nt.links.new(em.outputs[0], o.inputs[0])
    return m


def tex_base(path):
    def b(nt):
        t = nt.nodes.new("ShaderNodeTexImage")
        t.image = bpy.data.images.load(path)
        t.image.colorspace_settings.name = "sRGB"
        t.interpolation = "Linear"
        return t.outputs["Color"]
    return b


def flat_base(rgba):
    def b(nt):
        n = nt.nodes.new("ShaderNodeRGB")
        n.outputs[0].default_value = rgba
        return n.outputs[0]
    return b


ink_mat = bpy.data.materials.new("ink")
ink_mat.use_nodes = True
ink_mat.node_tree.nodes.clear()
_o = ink_mat.node_tree.nodes.new("ShaderNodeOutputMaterial")
_e = ink_mat.node_tree.nodes.new("ShaderNodeEmission")
_e.inputs["Color"].default_value = (0.012, 0.009, 0.006, 1)
ink_mat.node_tree.links.new(_e.outputs[0], _o.inputs[0])
ink_mat.use_backface_culling = True

objs = {o.name: o for o in bpy.data.objects if o.type == "MESH"}
cache = {}
for o in list(objs.values()):
    if view == "uv":
        continue
    if o.name in ("SM_CrustBucket_Hull", "SM_CrustBucket_Topper") and mode == "tex":
        tm = toon_mat(o.name + "_tex", tex_base(os.path.join(TEX, o.name.replace("SM_", "T_") + "_D.png")))
        em = None
        for i, s in enumerate(o.material_slots):
            if s.material.name in ("M_CrustBucket_Dome",):
                continue
            if s.material.name == "M_CrustBucket_ThrusterGlow":
                s.material = toon_mat("glow_tex", tex_base(os.path.join(TEX, o.name.replace("SM_", "T_") + "_D.png")), emit=True)
            elif s.material.name in ("M_CrustBucket_Topper",):
                s.material = toon_mat("top_tex", tex_base(os.path.join(TEX, o.name.replace("SM_", "T_") + "_D.png")), emit=True)
            else:
                s.material = tm
    else:
        for s in o.material_slots:
            m = s.material
            if m.name in cache:
                s.material = cache[m.name]
                continue
            col = tuple(m.diffuse_color)
            if m.name == "M_CrustBucket_Dome":
                nm = toon_mat("dome_v", flat_base((0.55, 0.85, 0.95, 1)), emit=True)
                nm.blend_method = "BLEND"
                # translucent glass: mix emission with transparent
                nt = nm.node_tree
                tr = nt.nodes.new("ShaderNodeBsdfTransparent")
                mx = nt.nodes.new("ShaderNodeMixShader")
                mx.inputs[0].default_value = 0.3
                oo = [n for n in nt.nodes if n.type == "OUTPUT_MATERIAL"][0]
                ee = [n for n in nt.nodes if n.type == "EMISSION"][0]
                nt.links.new(tr.outputs[0], mx.inputs[1])
                nt.links.new(ee.outputs[0], mx.inputs[2])
                nt.links.new(mx.outputs[0], oo.inputs[0])
                cache[m.name] = nm
            else:
                emit = m.name in ("M_CrustBucket_ThrusterGlow", "M_CrustBucket_Topper", "M_Pip_Visor")
                cache[m.name] = toon_mat(m.name + "_v", flat_base(col), emit=emit)
            s.material = cache[m.name]

# inverted-hull outline for the opaque meshes
if view != "uv":
    for o in list(objs.values()):
        if o.name == "SM_CrustBucket_Dome":
            continue
        ol = o.copy()
        ol.data = o.data.copy()
        ol.name = o.name + "_ol"
        sc.collection.objects.link(ol)
        for i in range(len(ol.material_slots)):
            ol.material_slots[i].material = ink_mat
        md = ol.modifiers.new("ol", "SOLIDIFY")
        md.thickness = -0.02
        md.offset = 1.0
        md.use_flip_normals = True
        md.use_rim = False
        md.material_offset = 0

if sc.world is None:
    sc.world = bpy.data.worlds.new("W")
sc.world.use_nodes = True
bg = sc.world.node_tree.nodes["Background"]
bg.inputs["Color"].default_value = (0.27, 0.40, 0.27, 1)
bg.inputs["Strength"].default_value = 1.0
sun_d = bpy.data.lights.new("sun", "SUN")
sun_d.energy = 3.0
sun = bpy.data.objects.new("sun", sun_d)
sun.rotation_euler = (math.radians(50), math.radians(10), math.radians(-35))
sc.collection.objects.link(sun)

cd = bpy.data.cameras.new("cam")
cam = bpy.data.objects.new("cam", cd)
sc.collection.objects.link(cam)
sc.camera = cam
tgt = Vector((0, -0.1, 0.85))
if view == "front34":
    cd.lens = 70
    cam.location = tgt + Vector((-0.8, 0.9, 0.55)).normalized() * 14.0
elif view == "rear34":
    cd.lens = 70
    cam.location = tgt + Vector((-0.8, -0.9, 0.55)).normalized() * 14.0
elif view == "game":
    cd.lens = 18
    cam.location = Vector((0, -13.5, 3.6))
    tgt = Vector((0, 0, 1.2))
cam.rotation_euler = (tgt - cam.location).to_track_quat("-Z", "Y").to_euler()
sc.render.filepath = os.path.abspath(out)
os.makedirs(os.path.dirname(sc.render.filepath), exist_ok=True)
bpy.ops.render.render(write_still=True)
print("STUDIO: rendered", sc.render.filepath)
