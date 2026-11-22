"""Crust Bucket blockout (T-014). Rebuilds the whole asset from an empty scene.

Four separate objects, all with origin at (0,0,0) = base centre of the ship, so cosmetics can swap:
  SM_CrustBucket_Hull, SM_CrustBucket_Dome, SM_CrustBucket_Pilot, SM_CrustBucket_Topper
1 unit = 1 m, Z up, ship faces +Y. Hull 3.2 m across, dome 2.2 m wide.
"""
import math

import bmesh
import bpy
from mathutils import Vector

SEG = 72


def clear():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    for m in list(bpy.data.meshes):
        bpy.data.meshes.remove(m)


def mat(name, rgba):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.diffuse_color = rgba
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = rgba
    return m


def finish(name, bm, material, smooth=False):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    me.materials.append(material)
    for p in me.polygons:
        p.use_smooth = smooth
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def spin(bm, profile, seg=SEG):
    """Revolve (r, z) points around Z."""
    rings = []
    for r, z in profile:
        if r < 1e-6:
            rings.append([bm.verts.new((0, 0, z))])
        else:
            rings.append([bm.verts.new((r * math.cos(2 * math.pi * i / seg),
                                        r * math.sin(2 * math.pi * i / seg), z)) for i in range(seg)])
    for a, b in zip(rings, rings[1:]):
        for i in range(seg):
            j = (i + 1) % seg
            if len(a) == 1:
                bm.faces.new((a[0], b[j], b[i]))
            elif len(b) == 1:
                bm.faces.new((a[i], a[j], b[0]))
            else:
                bm.faces.new((a[i], a[j], b[j], b[i]))


def prism(bm, poly, y0, y1):
    """Extrude a polygon given as (x, z) points along Y from y0 to y1."""
    f = [bm.verts.new((x, y0, z)) for x, z in poly]
    b = [bm.verts.new((x, y1, z)) for x, z in poly]
    bm.faces.new(f[::-1])
    bm.faces.new(b)
    n = len(poly)
    for i in range(n):
        j = (i + 1) % n
        bm.faces.new((f[i], f[j], b[j], b[i]))


def box(bm, c, s):
    r = bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=s, verts=r["verts"])
    bmesh.ops.translate(bm, vec=c, verts=r["verts"])
    return r["verts"]


def sphere(bm, c, s, u=12, v=8):
    r = bmesh.ops.create_uvsphere(bm, u_segments=u, v_segments=v, radius=1.0)
    bmesh.ops.scale(bm, vec=s, verts=r["verts"])
    bmesh.ops.translate(bm, vec=c, verts=r["verts"])
    return r["verts"]


# ---------------------------------------------------------------- hull
def build_hull(material):
    bm = bmesh.new()
    prof = [(0.0, 0.0), (0.60, 0.0), (0.70, 0.05),            # flat thruster plate + lip
            (1.00, 0.12), (1.35, 0.20), (1.55, 0.30),           # shallow underside sweep to rim
            (1.60, 0.38), (1.55, 0.46),                         # soft rounded rim
            (1.35, 0.54), (1.10, 0.62), (0.95, 0.66),           # gentle upper slope
            (0.0, 0.66)]                                        # deck
    spin(bm, prof)
    # dents: pull verts inward around a few spots (deterministic): (angle, z, angular width, depth)
    dents = [(math.radians(30), 0.36, 0.28, 0.07), (math.radians(160), 0.40, 0.30, 0.06),
             (math.radians(250), 0.32, 0.30, 0.08), (math.radians(-70), 0.44, 0.25, 0.06)]
    for v in bm.verts:
        r = math.hypot(v.co.x, v.co.y)
        if r < 1.2 or v.co.z < 0.15:
            continue
        ang = math.atan2(v.co.y, v.co.x)
        for a, z, wid, depth in dents:
            da = math.atan2(math.sin(ang - a), math.cos(ang - a))
            w = math.exp(-(da / wid) ** 2 - ((v.co.z - z) / 0.13) ** 2)
            d = Vector((v.co.x, v.co.y, 0)).normalized()
            v.co.x -= d.x * depth * w
            v.co.y -= d.y * depth * w
    # small rear thrusters (-Y) as part of the hull
    for sx in (-0.55, 0.55):
        box(bm, (sx, -1.50, 0.30), (0.34, 0.30, 0.20))
    return finish("SM_CrustBucket_Hull", bm, material, True)


# ---------------------------------------------------------------- dome
def build_dome(material):
    bm = bmesh.new()
    R, H, base, steps = 1.10, 1.20, 0.50, 9
    prof = [(R * math.cos(math.pi / 2 * t / steps), base + H * math.sin(math.pi / 2 * t / steps))
            for t in range(steps + 1)]
    prof[-1] = (0.0, base + H)
    spin(bm, prof)
    return finish("SM_CrustBucket_Dome", bm, material, True)


# ---------------------------------------------------------------- pilot (Pip, seated, faces +Y)
def build_pilot(material):
    bm = bmesh.new()
    z0, y = 0.66, -0.12
    box(bm, (0, y - 0.18, z0 + 0.30), (0.62, 0.14, 0.60))           # seat back
    box(bm, (0, y + 0.02, z0 + 0.09), (0.50, 0.46, 0.18))           # seat / hips
    box(bm, (0, y, z0 + 0.42), (0.46, 0.30, 0.46))                  # baggy torso (oversized uniform)
    for sx in (-1, 1):
        box(bm, (sx * 0.12, y + 0.30, z0 + 0.22), (0.15, 0.42, 0.14))   # thighs
        box(bm, (sx * 0.12, y + 0.50, z0 + 0.09), (0.13, 0.13, 0.28))   # shins
        box(bm, (sx * 0.28, y + 0.22, z0 + 0.52), (0.12, 0.40, 0.12))   # arms reaching forward
    sphere(bm, (0, y + 0.02, z0 + 0.82), (0.19, 0.19, 0.19))        # head
    helm = sphere(bm, (0, y, z0 + 0.86), (0.235, 0.235, 0.235), 14, 8)  # helmet shell
    for v in helm:
        v.co.z = max(v.co.z, z0 + 0.80)
    box(bm, (0, y + 0.225, z0 + 0.84), (0.30, 0.08, 0.14))          # visor slab (pizza-slice visor later)
    box(bm, (0.03, y, z0 + 1.12), (0.26, 0.15, 0.10))               # paper hat clipped on top
    for v in bm.verts:   # Pip is small and wiry: scale about his seat point
        v.co.x *= 0.75
        v.co.y = y + (v.co.y - y) * 0.75
        v.co.z = z0 + (v.co.z - z0) * 0.75
    return finish("SM_CrustBucket_Pilot", bm, material)


# ---------------------------------------------------------------- topper (pizza-delivery roof sign)
def build_topper(material):
    bm = bmesh.new()
    zb = 1.67   # dome apex is at 1.70; plinth sinks slightly into it
    prism(bm, [(-0.30, zb - 0.06), (0.30, zb - 0.06), (0.24, zb + 0.10), (-0.24, zb + 0.10)], -0.17, 0.17)  # plinth
    zs = zb + 0.10
    # light box: gabled pentagon, 1.3 m wide, 0.40 m deep
    prism(bm, [(-0.65, zs), (0.65, zs), (0.65, zs + 0.38), (0.0, zs + 0.56), (-0.65, zs + 0.38)], -0.20, 0.20)
    # raised pizza-slice emblem on front (+Y) and back (-Y), tip down
    tri = [(-0.27, zs + 0.43), (0.27, zs + 0.43), (0.0, zs + 0.07)]
    prism(bm, tri, 0.20, 0.24)
    prism(bm, tri, -0.24, -0.20)
    for v in bm.verts:   # 25 percent smaller than the first pass
        v.co.x *= 0.75
        v.co.y *= 0.75
        v.co.z = zb + (v.co.z - zb) * 0.75
    return finish("SM_CrustBucket_Topper", bm, material)


def main():
    clear()
    m_hull = mat("M_CrustBucket_Hull", (0.95, 0.38, 0.10, 1))
    m_dome = mat("M_CrustBucket_Dome", (0.55, 0.80, 0.95, 0.35))
    m_pilot = mat("M_CrustBucket_Pilot", (0.85, 0.15, 0.10, 1))
    m_top = mat("M_CrustBucket_Topper", (1.0, 0.85, 0.10, 1))
    objs = [build_hull(m_hull), build_dome(m_dome), build_pilot(m_pilot), build_topper(m_top)]
    for o in (objs[0], objs[3]):
        bev = o.modifiers.new("Bevel", "BEVEL")
        bev.width = 0.02
        bev.segments = 1
        bev.limit_method = "ANGLE"
    dg = bpy.context.evaluated_depsgraph_get()
    total = 0
    for o in objs:
        me = o.evaluated_get(dg).to_mesh()
        n = sum(len(p.vertices) - 2 for p in me.polygons)
        print(f"STUDIO: {o.name} tris={n}")
        total += n
    print(f"STUDIO: TOTAL tris={total}")
    zs = [(o.matrix_world @ Vector(c)).z for o in objs for c in o.bound_box]
    print("STUDIO: height", max(zs), "min z", min(zs))


main()
