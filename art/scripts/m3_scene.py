"""Preview scene helpers for the M3 set pieces and landmarks (T-123/124/125). Preview-only: nothing here is exported.

Run from a preview script inside `python tools/blender/run.py <script> --blend <any.blend> --no-save -- <args>`.
Builds a short straight stretch of the T-120 tunnel kit (ribs, shell, deck, lane markings, rails) with the sky dome, drops the
Crust Bucket (and Enforcers) in with an inverted-hull outline, and renders with Eevee at a small size. All materials are swapped in
memory for flat unlit colour ("flat") or a hard 3-step toon ramp ("toon"); the game builds its own cel materials from the FBX slots.
"""
import math
import os
import sys

import bpy
from mathutils import Matrix, Vector

SRC = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "source")
R = 60.0


def _clear(nt):
    for n in list(nt.nodes):
        nt.nodes.remove(n)


def restyle_materials(mode="flat", only=None):
    """Swap every material for a preview version (in memory). Glass (alpha < 1) becomes mostly transparent."""
    for m in bpy.data.materials:
        if only is not None and m not in only:
            continue
        if m.name.startswith("PREV_") or not m.use_nodes:
            continue
        pb = m.node_tree.nodes.get("Principled BSDF")
        base = tuple(m.diffuse_color)
        emissive = bool(pb and pb.inputs["Emission Strength"].default_value > 0)
        nt = m.node_tree
        _clear(nt)
        out = nt.nodes.new("ShaderNodeOutputMaterial")
        if emissive or mode == "flat":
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
        if base[3] < 1.0:
            tr = nt.nodes.new("ShaderNodeBsdfTransparent")
            mx = nt.nodes.new("ShaderNodeMixShader")
            mx.inputs[0].default_value = min(0.9, max(0.25, base[3] * 2.5)) if base[3] < 0.5 else 0.5
            nt.links.new(tr.outputs[0], mx.inputs[1])
            nt.links.new(shader, mx.inputs[2])
            shader = mx.outputs[0]
            m.use_backface_culling = False
            for attr, val in (("blend_method", "BLEND"), ("surface_render_method", "BLENDED")):
                try:
                    setattr(m, attr, val)
                except Exception:
                    pass
        nt.links.new(shader, out.inputs["Surface"])


class Preview:
    def __init__(self, res=(1376, 768), samples=16, mode="flat", bg=(0.50, 0.68, 0.69, 1)):
        self.sc = bpy.context.scene
        self.mode = mode
        self.base = {}
        self.made = []
        sc = self.sc
        for eng in ("BLENDER_EEVEE_NEXT", "BLENDER_EEVEE"):
            try:
                sc.render.engine = eng
                break
            except TypeError:
                pass
        sc.render.image_settings.file_format = "PNG"
        sc.view_settings.view_transform = "Standard"
        sc.render.resolution_x, sc.render.resolution_y = res
        sc.render.resolution_percentage = 100
        for attr in ("taa_render_samples",):
            try:
                setattr(sc.eevee, attr, samples)
            except Exception:
                pass
        if sc.world is None:
            sc.world = bpy.data.worlds.new("W")
        sc.world.use_nodes = True
        b = sc.world.node_tree.nodes["Background"]
        b.inputs[0].default_value = bg
        b.inputs[1].default_value = 1.0
        for o in list(bpy.data.objects):
            bpy.data.objects.remove(o, do_unlink=True)
        sun = bpy.data.objects.new("Sun", bpy.data.lights.new("Sun", "SUN"))
        sun.rotation_euler = (math.radians(50), math.radians(10), math.radians(35))
        sc.collection.objects.link(sun)
        cam_d = bpy.data.cameras.new("Cam")
        cam_d.clip_end = 30000
        self.cam = bpy.data.objects.new("Cam", cam_d)
        sc.collection.objects.link(self.cam)
        sc.camera = self.cam

    # ---- loading
    def load(self, blend, pred=None):
        before = set(bpy.data.materials)
        with bpy.data.libraries.load(os.path.join(SRC, blend) if not os.path.isabs(blend) else blend, link=False) as (src, dst):
            dst.objects = [n for n in src.objects if pred is None or pred(n)]
        new_m = set(bpy.data.materials) - before
        restyle_materials(self.mode, only=new_m)
        for o in dst.objects:
            if o:
                self.base[o.name] = o
        return [o for o in dst.objects if o]

    def inst(self, name, mw, scale=None):
        src = self.base[name]
        o = bpy.data.objects.new(name + "_i", src.data)
        o.matrix_world = mw if scale is None else mw @ Matrix.Scale(scale, 4)
        self.sc.collection.objects.link(o)
        self.made.append(o)
        return o

    # ---- scene parts
    def tunnel(self, n=14, yaw=0.0, start=-1, sky=True, glass=True):
        for nm in ("SM_Tunnel_Deck", "SM_Tunnel_LaneMarking", "SM_Tunnel_Shell", "SM_Tunnel_Rib", "SM_Tunnel_RibMajor", "SM_Tunnel_Rail"):
            if nm not in self.base:
                self.load("SM_TunnelKit.blend", lambda x: x == nm)
        for nm in ("SM_Tunnel_Shell", "SM_Tunnel_Glass"):
            pass
        for m in (bpy.data.materials.get("M_Tun2_Glass"), bpy.data.materials.get("M_Tun2_Seam")):
            if m:
                m.use_backface_culling = False
        self.frames = []
        pos, ya = Vector((0, 0, 0)), 0.0
        for k in range(start, n):
            self.frames.append((pos.copy(), ya))
            pos = pos + Matrix.Rotation(ya, 3, "Z") @ Vector((0, 30, 0))
            ya += yaw
        # frame index i is segment start y = 30*i + 30*start for yaw == 0
        for i, (p, ya) in enumerate(self.frames):
            mw = Matrix.Translation(p) @ Matrix.Rotation(ya, 4, "Z")
            self.inst("SM_Tunnel_Deck", mw)
            self.inst("SM_Tunnel_LaneMarking", mw)
            if glass:
                self.inst("SM_Tunnel_Shell", mw)
            self.inst("SM_Tunnel_RibMajor" if (i + start) % 3 == 0 else "SM_Tunnel_Rib", mw)
            for a in range(0, 360, 60):
                self.inst("SM_Tunnel_Rail", mw @ Matrix.Rotation(math.radians(a + 30), 4, "Y"))
        if sky:
            if "SM_Sky_Dome" not in self.base:
                self.load("SM_Sky.blend", lambda x: x == "SM_Sky_Dome")
                restyle_materials("flat")
            self.inst("SM_Sky_Dome", Matrix.Translation((0, 120, 0)))

    def ship(self, loc, scale=2.0, rot_z=0.0):
        if "SM_CrustBucket_Hull" not in self.base:
            self.load("SM_CrustBucket.blend", lambda x: x.startswith("SM_CrustBucket") or x.startswith("SM_Pip"))
        for nm in [n for n in self.base if n.startswith(("SM_CrustBucket", "SM_Pip"))]:
            if nm == "SM_CrustBucket_Blockout":
                continue
            self.outlined(nm, Matrix.Translation(loc) @ Matrix.Rotation(math.radians(rot_z), 4, "Z"), scale)

    def enforcer(self, kind, loc, rot=(0, 0, 0), scale=1.0):
        name = "SM_Enforcer_" + kind
        if name not in self.base:
            self.load("SM_Enforcers.blend", lambda x: x == name)
        from mathutils import Euler
        mw = Matrix.Translation(loc) @ Euler([math.radians(a) for a in rot], "XYZ").to_matrix().to_4x4()
        return self.outlined(name, mw, scale)

    def outlined(self, name, mw, scale=1.0):
        outl = bpy.data.materials.get("PREV_Outline")
        if outl is None:
            outl = bpy.data.materials.new("PREV_Outline")
            outl.use_nodes = True
            nt = outl.node_tree
            _clear(nt)
            em = nt.nodes.new("ShaderNodeEmission")
            em.inputs[0].default_value = (0.01, 0.005, 0.015, 1)
            out = nt.nodes.new("ShaderNodeOutputMaterial")
            nt.links.new(em.outputs[0], out.inputs[0])
            outl.use_backface_culling = True
        src = self.base[name]
        me = src.data.copy()
        o = bpy.data.objects.new(name + "_o", me)
        o.matrix_world = mw @ Matrix.Scale(scale, 4)
        self.sc.collection.objects.link(o)
        sol = o.modifiers.new("outline", "SOLIDIFY")
        sol.thickness = 0.3 / max(scale, 0.01) * (1.0 if scale >= 1 else 1)
        sol.offset = 1.0
        sol.use_flip_normals = True
        sol.material_offset = len(me.materials)
        me.materials.append(outl)
        self.made.append(o)
        return o

    def ground(self, z, hexv="#78996F", size=1600.0, centre=(0, 0)):
        """A big flat unlit ground plane (preview only)."""
        from importlib import import_module
        col = tuple((int(hexv[i:i + 2], 16) / 255) ** 2.2 for i in (1, 3, 5)) + (1,)
        me = bpy.data.meshes.new("PREV_ground")
        me.from_pydata([(-size + centre[0], -size + centre[1], z), (size + centre[0], -size + centre[1], z),
                        (size + centre[0], size + centre[1], z), (-size + centre[0], size + centre[1], z)], [], [(0, 1, 2, 3)])
        m = bpy.data.materials.new("PREV_ground")
        m.use_nodes = True
        nt = m.node_tree
        _clear(nt)
        e = nt.nodes.new("ShaderNodeEmission")
        e.inputs[0].default_value = col
        out = nt.nodes.new("ShaderNodeOutputMaterial")
        nt.links.new(e.outputs[0], out.inputs[0])
        me.materials.append(m)
        o = bpy.data.objects.new("PREV_ground", me)
        self.sc.collection.objects.link(o)
        self.made.append(o)
        return o

    def hide_bases(self):
        for o in self.base.values():
            o.hide_render = True
            o.hide_viewport = True

    def render(self, path, loc, target, lens=20, res=None):
        self.hide_bases()
        if res:
            self.sc.render.resolution_x, self.sc.render.resolution_y = res
        self.cam.data.lens = lens
        self.cam.location = loc
        self.cam.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()
        os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
        self.sc.render.filepath = path
        bpy.ops.render.render(write_still=True)
        print("STUDIO: rendered", path)

    def only(self, objs):
        """Render only these (and nothing else), e.g. for a detail view of one asset."""
        keep = set(objs)
        for o in self.made:
            o.hide_render = o not in keep


def sheet_view(pv, objs, az, el, fit=1.0, lens=40, path="", res=None, centre_z=None):
    """Frame the given objects' bounds from a direction (az degrees from +Y toward +X, el above horizon) and render."""
    pv.hide_bases()
    for o in pv.made:
        o.hide_render = o not in objs
    bpy.context.view_layer.update()
    pts = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
    lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    c, r = (lo + hi) / 2, (hi - lo).length / 2
    if res:
        pv.sc.render.resolution_x, pv.sc.render.resolution_y = res
    pv.cam.data.lens = lens
    ang = min(pv.cam.data.angle_x, pv.cam.data.angle_y)
    dist = r / math.sin(ang / 2) * fit
    d = Vector((math.sin(math.radians(az)) * math.cos(math.radians(el)), math.cos(math.radians(az)) * math.cos(math.radians(el)), math.sin(math.radians(el))))
    pv.cam.location = c + d * dist
    pv.cam.rotation_euler = (c - pv.cam.location).to_track_quat("-Z", "Y").to_euler()
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    pv.sc.render.filepath = path
    bpy.ops.render.render(write_still=True)
    print("STUDIO: rendered", path)
