"""T-120 preview: a chase-camera render of a (gently bending) tunnel section dressed with the sign kit, inside the sky dome.

  python tools/blender/run.py art/scripts/T120_previews.py --blend art/source/SM_TunnelKit.blend --no-save -- <out prefix> [kit]

Writes <prefix>_chase.png. With "kit" also writes <prefix>_signs.png (the sign kit laid out as a sheet) and <prefix>_sky.png.
Preview-only: the ship comes from art/source/SM_CrustBucket.blend with an inverted-hull outline added here (the game does it with a post-process).
"""
import math
import os
import sys

import bpy
from mathutils import Matrix, Vector

args = sys.argv[sys.argv.index("--") + 1:]
prefix = os.path.abspath(args[0])
kit_sheet = "kit" in args[1:]
os.makedirs(os.path.dirname(prefix), exist_ok=True)
SRC = os.path.dirname(bpy.data.filepath)
scene = bpy.context.scene
R = 60.0


def load(blend, only=None):
    got = []
    with bpy.data.libraries.load(os.path.join(SRC, blend), link=False) as (src, dst):
        dst.objects = [n for n in src.objects if (only is None or only(n))]
    for o in dst.objects:
        if o:
            got.append(o)
    return got


signs = load("SM_SignKit.blend")
sky = load("SM_Sky.blend")
ship = load("SM_CrustBucket.blend", lambda n: n.startswith("SM_CrustBucket") or n.startswith("SM_Pip"))
base = {o.name: o for o in bpy.data.objects}
for o in signs + sky + ship:
    if o.name not in scene.collection.objects:
        scene.collection.objects.link(o)
for o in list(base.values()):
    o.hide_render = True
    o.hide_viewport = True

for eng in ("BLENDER_EEVEE_NEXT", "BLENDER_EEVEE", "BLENDER_WORKBENCH"):
    try:
        scene.render.engine = eng
        break
    except TypeError:
        pass
scene.render.image_settings.file_format = "PNG"
scene.view_settings.view_transform = "Standard"
scene.render.resolution_x, scene.render.resolution_y = 1376, 768
if scene.world is None:
    scene.world = bpy.data.worlds.new("W")
scene.world.use_nodes = True
bg = scene.world.node_tree.nodes["Background"]
bg.inputs[0].default_value = (0.8, 0.85, 0.8, 1)
bg.inputs[1].default_value = 1.0
for n, rot, en in (("K", (math.radians(50), 0, math.radians(30)), 2.2), ("F", (math.radians(65), 0, math.radians(-140)), 1.0)):
    ld = bpy.data.lights.new("P" + n, "SUN")
    ld.energy = en
    lo = bpy.data.objects.new("P" + n, ld)
    lo.rotation_euler = rot
    scene.collection.objects.link(lo)

made = []


sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sign_variants import COLOURWAYS, variant_name  # noqa: E402

with bpy.data.libraries.load(os.path.join(SRC, "SM_SignVariants.blend"), link=False) as (_s, _d):
    _d.materials = list(_s.materials)


def inst(name, mw, cw=None):
    me = base[name].data
    if cw and not name.startswith("SM_Billboard"):
        me = me.copy()
        for i, m in enumerate(me.materials):
            role = m.name[len("M_Sign_"):]
            v = bpy.data.materials.get(variant_name(cw, role))
            if v:
                me.materials[i] = v
    o = bpy.data.objects.new(name + "_i", me)
    o.matrix_world = mw
    scene.collection.objects.link(o)
    made.append(o)
    return o


def unlit(o):
    """Preview only: show the sky as flat unlit colour, like the game's sky material."""
    for s in o.material_slots:
        m = s.material
        nt = m.node_tree
        for n in list(nt.nodes):
            nt.nodes.remove(n)
        em = nt.nodes.new("ShaderNodeEmission")
        em.inputs[0].default_value = m.diffuse_color
        out = nt.nodes.new("ShaderNodeOutputMaterial")
        nt.links.new(em.outputs[0], out.inputs[0])


# the glass panels need a real translucent preview material
gl = bpy.data.materials.get("M_Tun2_Glass")
seam = bpy.data.materials.get("M_Tun2_Seam")
for m in (gl, seam):
    if m:
        m.blend_method = "BLEND"
        m.use_backface_culling = False
        try:
            m.surface_render_method = "BLENDED"
        except Exception:
            pass

N = 22
YAW = math.radians(2.6)
frames = []
pos, yaw = Vector((0, 0, 0)), 0.0
for k in range(N + 6):
    frames.append((pos.copy(), yaw))
    pos = pos + Matrix.Rotation(yaw, 3, "Z") @ Vector((0, 30, 0))
    yaw += YAW


def seg_mat(k, dy=0.0):
    p, y = frames[k]
    return Matrix.Translation(p) @ Matrix.Rotation(y, 4, "Z") @ Matrix.Translation((0, dy, 0))


for k in range(len(frames)):
    inst("SM_Tunnel_Deck", seg_mat(k))
    inst("SM_Tunnel_LaneMarking", seg_mat(k))
    inst("SM_Tunnel_Shell", seg_mat(k))
    inst("SM_Tunnel_RibMajor" if k % 3 == 0 else "SM_Tunnel_Rib", seg_mat(k))
    pass
    for a in range(0, 360, 60):
        inst("SM_Tunnel_Rail", seg_mat(k) @ Matrix.Rotation(math.radians(a + 30), 4, "Y"))


def wall_mat(k, dy, phi, tilt=52.0, rw=R - 0.4):
    """Sign pivot on the wall at angle phi (0 = right wall, 90 = top) in segment k, face turned toward the oncoming camera."""
    ph = math.radians(phi)
    n_in = Vector((-math.cos(ph), 0, -math.sin(ph)))
    u = Vector((-math.sin(ph), 0, math.cos(ph)))
    if u.z < 0:
        u = -u
    a = math.radians(tilt)
    yv = (n_in * math.cos(a) + Vector((0, -1, 0)) * math.sin(a)).normalized()
    zv = (u - yv * u.dot(yv)).normalized()
    xv = yv.cross(zv)
    m = Matrix(((xv.x, yv.x, zv.x, rw * math.cos(ph)), (xv.y, yv.y, zv.y, dy), (xv.z, yv.z, zv.z, rw * math.sin(ph)), (0, 0, 0, 1)))
    return seg_mat(k) @ m


DRESS = [
    (2, 6, 180, "SM_Billboard_Plorzod_A", 52), (3, 4, -6, "SM_Sign_Banner_A", 52), (3, 22, 168, "SM_Sign_Banner_C", 48),
    (4, 8, 8, "SM_Sign_Arrow_L", 50), (4, 20, 196, "SM_Sign_Shop_A", 55), (5, 3, 30, "SM_Sign_Star", 50), (5, 16, 176, "SM_Sign_Banner_B", 52),
    (6, 6, -36, "SM_Kiosk", 40), (6, 22, 190, "SM_Sign_Arrow_R", 52), (7, 4, 12, "SM_Billboard_Plorzod_B", 52), (7, 20, 170, "SM_Sign_Arrow_Bent", 52),
    (8, 8, -4, "SM_Sign_Shop_B", 55), (8, 22, 186, "SM_Billboard_Plorzod_C", 52), (9, 6, 160, "SM_Sign_Shop_C", 55), (9, 20, 22, "SM_Sign_Banner_B", 50),
    (10, 8, 190, "SM_Sign_Banner_A", 52), (10, 22, -2, "SM_Sign_Arrow_L", 50), (11, 10, 14, "SM_Billboard_Plorzod_A", 52),
    (12, 4, 184, "SM_Sign_Star", 50), (12, 18, 10, "SM_Sign_Shop_C", 55), (13, 8, 176, "SM_Sign_Banner_C", 52),
    (14, 12, 8, "SM_Sign_Banner_C", 52), (15, 6, 188, "SM_Billboard_Plorzod_B", 52), (16, 10, 6, "SM_Sign_Shop_A", 55),
]
CYC = [None, "Teal", "Purple", "DarkTeal"]
for i, (k, dy, phi, name, tilt) in enumerate(DRESS):
    inst(name, wall_mat(k, dy, phi, tilt), CYC[i % 4])

# sky dome around the ship's start
sk = inst("SM_Sky_Dome", Matrix.Translation((0, 120, 0)))
unlit(sk)

# the ship: Crust Bucket parts, offset up so it sits on the road, with an inverted-hull outline
ship_objs = [o for o in ship if o.name.startswith("SM_CrustBucket")]
outl = bpy.data.materials.new("PREV_Outline")
outl.use_nodes = True
nt = outl.node_tree
for n in list(nt.nodes):
    nt.nodes.remove(n)
em = nt.nodes.new("ShaderNodeEmission")
em.inputs[0].default_value = (0.01, 0.005, 0.015, 1)
out = nt.nodes.new("ShaderNodeOutputMaterial")
nt.links.new(em.outputs[0], out.inputs[0])
outl.use_backface_culling = True
SHIP_P = frames[1][0] + Vector((0, 12, -0.58 * R + 7.0))
for o in ship_objs:
    s = inst(o.name, Matrix.Translation(SHIP_P) @ Matrix.Scale(2.0, 4))
    s.data = o.data
    sol = s.modifiers.new("outline", "SOLIDIFY")
    sol.thickness = 0.3
    sol.offset = 1.0
    sol.use_flip_normals = True
    sol.material_offset = len(s.data.materials)
    s.data.materials.append(outl)

# chase camera
cam_d = bpy.data.cameras.new("Cam")
cam_d.lens = 20
cam_d.clip_end = 20000
cam = bpy.data.objects.new("Cam", cam_d)
scene.collection.objects.link(cam)
scene.camera = cam
cam.location = SHIP_P + Vector((0, -34, 14))
cam.rotation_euler = ((SHIP_P + Vector((0, 150, 6))) - cam.location).to_track_quat("-Z", "Y").to_euler()
scene.render.filepath = prefix + "_tunnel_mix.png"
bpy.ops.render.render(write_still=True)
print("STUDIO: rendered", scene.render.filepath)

if kit_sheet:
    for o in made:
        o.hide_render = True
    cam_d.lens = 50
    names = sorted(n for n in base if n.startswith(("SM_Sign_", "SM_Billboard_", "SM_Kiosk")) and not n.endswith("_Variants"))
    ws = {n: max(v[0] for v in base[n].bound_box) - min(v[0] for v in base[n].bound_box) for n in names}
    tot = sum(ws.values()) + 6 * len(names)
    cam_d.lens = 35
    cam_d.clip_end = 10000
    scene.render.resolution_x, scene.render.resolution_y = 2400, 700
    for cw in [None] + list(COLOURWAYS):
        for o in made:
            o.hide_render = True
        x = -tot / 2
        for n in names:
            s_ = inst(n, Matrix.Translation((x + ws[n] / 2, 0, 0)), cw)
            x += ws[n] + 6
        cam.location = (0, 520, 0)
        cam.rotation_euler = (math.radians(90), 0, math.radians(180))
        scene.render.filepath = prefix + "_row_" + (cw or "Warm") + ".png"
        bpy.ops.render.render(write_still=True)
