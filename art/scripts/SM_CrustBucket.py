"""Crust Bucket game-ready model (T-016). Rebuilds the whole asset from an empty scene.

Four separate objects, all with origin (0,0,0) = centre of the ship's base, transforms applied, so they line
up when placed at 0,0,0 in Unreal and cosmetics can be swapped:
  SM_CrustBucket_Hull    saucer hull + recessed cockpit well + bucket seat + control yoke + 2 rear thrusters
  SM_CrustBucket_Dome    glass dome (separate mesh)
  SM_CrustBucket_Topper  yellow light-box roof sign with a pizza-slice emblem front and back (no text)
  SM_Pip_Seated          Pip sitting in the seat, hands on the yoke (static pose; rig later)
1 unit = 1 m, Z up, ship faces +Y (thrusters at -Y). Flat palette colours as material slots, no textures.
"""
import math

import bmesh
import bpy
from mathutils import Matrix, Vector

SEG = 64


# ---------------------------------------------------------------- materials (palette from docs/art-style.md)
def lin(c):
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def hexcol(h, a=1.0):
    h = h.lstrip("#")
    return tuple(lin(int(h[i:i + 2], 16) / 255) for i in (0, 2, 4)) + (a,)


MATS = {}


def mat(name, hexv, alpha=1.0, emit=0.0, rough=0.9):
    col = hexcol(hexv, alpha)
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.diffuse_color = col
    m.use_nodes = True
    b = m.node_tree.nodes.get("Principled BSDF")
    b.inputs["Base Color"].default_value = col
    b.inputs["Roughness"].default_value = rough
    if alpha < 1.0:
        b.inputs["Alpha"].default_value = alpha
        try:
            m.blend_method = "BLEND"
        except Exception:
            pass
    if emit > 0:
        b.inputs["Emission Color"].default_value = col
        b.inputs["Emission Strength"].default_value = emit
    MATS[name] = m
    return m


def make_materials():
    mat("M_CrustBucket_Hull", "#F39A1E")
    mat("M_CrustBucket_HullShade", "#E97C1B")
    mat("M_CrustBucket_HullTrim", "#DB570E")
    mat("M_CrustBucket_Interior", "#5B2A4A")
    mat("M_CrustBucket_Seat", "#F2DDA0")
    mat("M_CrustBucket_Stick", "#4A3A5C")
    mat("M_CrustBucket_ThrusterBody", "#4A3A5C")
    mat("M_CrustBucket_ThrusterGlow", "#FAEAAF", emit=4.0)
    mat("M_CrustBucket_Dome", "#91DCEF", alpha=0.35, rough=0.1)
    mat("M_CrustBucket_DomeRim", "#E97C1B")
    mat("M_CrustBucket_Topper", "#FACB2C", emit=1.5)
    mat("M_CrustBucket_TopperFrame", "#DB570E")
    mat("M_CrustBucket_EmblemRed", "#C84226")
    mat("M_CrustBucket_EmblemCheese", "#F39A1E")
    mat("M_Pip_Uniform", "#DE663B")
    mat("M_Pip_UniformRed", "#C84226")
    mat("M_Pip_Helmet", "#C84226")
    mat("M_Pip_Visor", "#26304A", rough=0.2)
    mat("M_Pip_VisorSlice", "#FACB2C")
    mat("M_Pip_Skin", "#E8B98A")
    mat("M_Pip_Paper", "#FFF1D0")


# ---------------------------------------------------------------- geometry helpers
class Builder:
    """A bmesh plus a list of material slots; every shape is added with a slot name."""

    def __init__(self, name, slots):
        self.name, self.slots, self.bm = name, slots, bmesh.new()

    def idx(self, m):
        return self.slots.index(m)

    def tag(self, before, m):
        i = self.idx(m)
        for f in self.bm.faces:
            if f not in before:
                f.material_index = i

    def snap(self):
        return set(self.bm.faces)

    def finish(self, smooth=True):
        bm = self.bm
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        me = bpy.data.meshes.new(self.name)
        bm.to_mesh(me)
        bm.free()
        for s in self.slots:
            me.materials.append(MATS[s])
        for p in me.polygons:
            p.use_smooth = smooth
        ob = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(ob)
        return ob

    # -- shapes
    def spin(self, profile, bands, seg=SEG):
        """Revolve (r, z) points about Z; bands[i] is the material for the band between ring i and i+1."""
        bm = self.bm
        rings = []
        for r, z in profile:
            if r < 1e-6:
                rings.append([bm.verts.new((0, 0, z))])
            else:
                rings.append([bm.verts.new((r * math.cos(2 * math.pi * i / seg),
                                            r * math.sin(2 * math.pi * i / seg), z)) for i in range(seg)])
        for k, (a, b) in enumerate(zip(rings, rings[1:])):
            before = self.snap()
            for i in range(seg):
                j = (i + 1) % seg
                if len(a) == 1:
                    bm.faces.new((a[0], b[j], b[i]))
                elif len(b) == 1:
                    bm.faces.new((a[i], a[j], b[0]))
                else:
                    bm.faces.new((a[i], a[j], b[j], b[i]))
            self.tag(before, bands[k])

    def prism(self, poly, y0, y1, m):
        """Polygon of (x, z) points extruded along Y from y0 to y1."""
        before, bm = self.snap(), self.bm
        f = [bm.verts.new((x, y0, z)) for x, z in poly]
        b = [bm.verts.new((x, y1, z)) for x, z in poly]
        bm.faces.new(f[::-1])
        bm.faces.new(b)
        for i in range(len(poly)):
            j = (i + 1) % len(poly)
            bm.faces.new((f[i], f[j], b[j], b[i]))
        self.tag(before, m)

    def prism_x(self, poly, x0, x1, m):
        """Polygon of (y, z) points extruded along X from x0 to x1."""
        before, bm = self.snap(), self.bm
        f = [bm.verts.new((x0, y, z)) for y, z in poly]
        b = [bm.verts.new((x1, y, z)) for y, z in poly]
        bm.faces.new(f)
        bm.faces.new(b[::-1])
        for i in range(len(poly)):
            j = (i + 1) % len(poly)
            bm.faces.new((f[j], f[i], b[i], b[j]))
        self.tag(before, m)

    def box(self, c, s, m):
        before = self.snap()
        r = bmesh.ops.create_cube(self.bm, size=1.0)
        bmesh.ops.scale(self.bm, vec=s, verts=r["verts"])
        bmesh.ops.translate(self.bm, vec=c, verts=r["verts"])
        self.tag(before, m)

    def sphere(self, c, s, m, u=10, v=7, clip_z=None):
        before = self.snap()
        r = bmesh.ops.create_uvsphere(self.bm, u_segments=u, v_segments=v, radius=1.0)
        bmesh.ops.scale(self.bm, vec=s, verts=r["verts"])
        bmesh.ops.translate(self.bm, vec=c, verts=r["verts"])
        if clip_z is not None:   # keep only the part above clip_z (open bottom)
            geom = list(r["verts"]) + list({e for vv in r["verts"] for e in vv.link_edges}) + \
                list({f for vv in r["verts"] for f in vv.link_faces})
            bmesh.ops.bisect_plane(self.bm, geom=geom, plane_co=(0, 0, clip_z), plane_no=(0, 0, 1),
                                   clear_inner=True)
        self.tag(before, m)

    def cyl(self, p0, p1, r0, r1, m, seg=12, caps=True):
        """Tapered cylinder from p0 to p1."""
        before = self.snap()
        p0, p1 = Vector(p0), Vector(p1)
        d = p1 - p0
        rot = Vector((0, 0, 1)).rotation_difference(d.normalized()).to_matrix().to_4x4()
        mtx = Matrix.Translation((p0 + p1) / 2) @ rot
        bmesh.ops.create_cone(self.bm, cap_ends=caps, cap_tris=False, segments=seg, radius1=r0, radius2=r1,
                              depth=d.length, matrix=mtx)
        self.tag(before, m)

    def limb(self, p0, p1, r0, r1, m, seg=8, ends=False):
        self.cyl(p0, p1, r0, r1, m, seg)
        if ends:
            self.sphere(p0, (r0,) * 3, m, 8, 6)
            self.sphere(p1, (r1,) * 3, m, 8, 6)

    def arc_shell(self, r_in, r_out, a0, a1, z0, z1, m, n=10):
        """Closed curved plate (a bucket-seat back): angles in degrees about Z."""
        bm, before = self.bm, self.snap()
        angs = [math.radians(a0 + (a1 - a0) * i / n) for i in range(n + 1)]
        ring = lambda r, z: [bm.verts.new((r * math.cos(a), r * math.sin(a), z)) for a in angs]
        oB, oT, iB, iT = ring(r_out, z0), ring(r_out, z1), ring(r_in, z0), ring(r_in, z1)
        for i in range(n):
            bm.faces.new((oB[i], oB[i + 1], oT[i + 1], oT[i]))
            bm.faces.new((iB[i + 1], iB[i], iT[i], iT[i + 1]))
            bm.faces.new((oT[i], oT[i + 1], iT[i + 1], iT[i]))
            bm.faces.new((oB[i + 1], oB[i], iB[i], iB[i + 1]))
        bm.faces.new((oB[0], oT[0], iT[0], iB[0]))
        bm.faces.new((oB[n], iB[n], iT[n], oT[n]))
        self.tag(before, m)


def elliptic(bld, c, rx, ry, z0, z1, m, seg=14):
    """Elliptical cylinder (belts, collars)."""
    before = bld.snap()
    r = bmesh.ops.create_cone(bld.bm, cap_ends=True, cap_tris=False, segments=seg, radius1=1, radius2=1,
                              depth=z1 - z0)
    bmesh.ops.scale(bld.bm, vec=(rx, ry, 1), verts=r["verts"])
    bmesh.ops.translate(bld.bm, vec=(c[0], c[1], (z0 + z1) / 2), verts=r["verts"])
    bld.tag(before, m)


# ---------------------------------------------------------------- hull
DENTS = [  # (angle deg, z, angular width, depth, z width)
    (30, 0.46, 0.30, 0.11, 0.12), (100, 0.52, 0.26, 0.09, 0.10), (165, 0.45, 0.30, 0.11, 0.12),
    (-125, 0.46, 0.26, 0.11, 0.12), (-55, 0.43, 0.28, 0.11, 0.12), (-5, 0.56, 0.22, 0.08, 0.09)]


def dent_weight(x, y, z):
    ang = math.atan2(y, x)
    best = 0.0
    for a, zc, wid, depth, zw in DENTS:
        da = math.atan2(math.sin(ang - math.radians(a)), math.cos(ang - math.radians(a)))
        best = max(best, math.exp(-(da / wid) ** 2 - ((z - zc) / zw) ** 2))
    return best


def surf_r(z, prof):
    """Outer-skin radius of the upper side of the hull at height z (rim and upper slope)."""
    pts = [p for p in prof if p[1] >= 0.34 and p[0] >= 0.98]
    pts = sorted(pts, key=lambda p: p[1])
    for (r0, z0), (r1, z1) in zip(pts, pts[1:]):
        if z0 <= z <= z1:
            return r0 + (r1 - r0) * (z - z0) / (z1 - z0)
    return pts[-1][0]


def build_hull():
    slots = ["M_CrustBucket_Hull", "M_CrustBucket_HullShade", "M_CrustBucket_HullTrim", "M_CrustBucket_Interior",
             "M_CrustBucket_Seat", "M_CrustBucket_Stick", "M_CrustBucket_ThrusterBody", "M_CrustBucket_ThrusterGlow"]
    b = Builder("SM_CrustBucket_Hull", slots)
    H, S, T, I = slots[0], slots[1], slots[2], slots[3]
    prof = [(0.0, 0.0), (0.60, 0.0), (0.72, 0.04),                       # flat underside plate
            (1.00, 0.10), (1.20, 0.15), (1.38, 0.20), (1.52, 0.27),      # belly sweep
            (1.59, 0.34), (1.60, 0.40), (1.57, 0.46),                    # rim
            (1.45, 0.52), (1.30, 0.57), (1.15, 0.61), (0.98, 0.65),      # upper slope
            (0.80, 0.665), (0.70, 0.675),                                # deck
            (0.66, 0.66), (0.645, 0.50), (0.60, 0.36), (0.52, 0.28), (0.0, 0.28)]   # recessed cockpit well
    bands = [S, S, S, S, S, S, T, T, T, H, H, H, H, H, H, T, I, I, I, I]
    b.spin(prof, bands)
    # dents: pull outer-skin verts inward, and paint the dent cores deep orange so they read in flat colour
    for v in b.bm.verts:
        r = math.hypot(v.co.x, v.co.y)
        if r < 1.1 or v.co.z < 0.12:
            continue
        w = dent_weight(v.co.x, v.co.y, v.co.z)
        d = Vector((v.co.x, v.co.y, 0)).normalized()
        dep = max(x[3] for x in DENTS)
        v.co.x -= d.x * dep * w * 1.0
        v.co.y -= d.y * dep * w * 1.0
        v.co.z -= 0.03 * w
    for a, zc, wid, depth, zw in DENTS:   # dent crater patches (smooth outlines, deep orange)
        ang = math.radians(a)
        rr = surf_r(zc, prof) - depth * 0.85 + 0.012
        n = Vector((math.cos(ang), math.sin(ang), 0))
        t = Vector((-math.sin(ang), math.cos(ang), 0))
        mtx = Matrix(((t.x, 0, n.x, n.x * rr), (t.y, 0, n.y, n.y * rr), (0, 1, 0, zc), (0, 0, 0, 1)))
        before = b.snap()
        sp = bmesh.ops.create_uvsphere(b.bm, u_segments=10, v_segments=6, radius=1.0)
        bmesh.ops.scale(b.bm, vec=(wid * rr * 0.62, zw * 0.62, 0.035), verts=sp["verts"])
        bmesh.ops.transform(b.bm, matrix=mtx, verts=sp["verts"])
        b.tag(before, T)
    # cockpit: seat (bucket), control yoke, all inside the well
    seat, stick = "M_CrustBucket_Seat", "M_CrustBucket_Stick"
    b.cyl((0, -0.04, 0.28), (0, -0.04, 0.37), 0.26, 0.24, seat, 16)                 # seat pedestal
    b.sphere((0, -0.04, 0.37), (0.27, 0.27, 0.085), seat, 16, 8)                    # chunky cushion
    b.arc_shell(0.25, 0.34, 215, 325, 0.28, 1.00, seat, 14)                         # bucket back with bolsters
    b.sphere((0, -0.30, 0.98), (0.27, 0.10, 0.10), seat, 12, 7)          # rounded headrest
    b.cyl((0, 0.48, 0.28), (0, 0.48, 0.36), 0.10, 0.06, stick, 10)                   # yoke base
    b.limb((0, 0.48, 0.34), (0, 0.44, 0.82), 0.028, 0.028, stick, 8, ends=False)     # yoke shaft
    b.limb((-0.27, 0.44, 0.82), (0.27, 0.44, 0.82), 0.03, 0.03, stick, 8)            # yoke bar
    # rear thrusters
    for sx in (-0.60, 0.60):
        b.box((sx * 0.97, -1.38, 0.34), (0.13, 0.34, 0.12), "M_CrustBucket_ThrusterBody")   # pylon
        b.cyl((sx, -1.25, 0.32), (sx, -1.64, 0.32), 0.22, 0.22, "M_CrustBucket_ThrusterBody", 14)
        b.cyl((sx, -1.64, 0.32), (sx, -1.84, 0.32), 0.22, 0.29, "M_CrustBucket_ThrusterBody", 14)
        b.cyl((sx, -1.835, 0.32), (sx, -1.86, 0.32), 0.20, 0.20, "M_CrustBucket_ThrusterGlow", 14)
    return b.finish(True)


# ---------------------------------------------------------------- dome
def build_dome():
    slots = ["M_CrustBucket_Dome", "M_CrustBucket_DomeRim"]
    b = Builder("SM_CrustBucket_Dome", slots)
    R, base, Hh, steps = 1.10, 0.58, 1.12, 8
    prof = [(R * math.cos(math.pi / 2 * t / steps), base + Hh * math.sin(math.pi / 2 * t / steps))
            for t in range(steps + 1)]
    prof[-1] = (0.0, base + Hh)
    b.spin(prof, [slots[0]] * steps, 40)
    # thin collar ring where the glass meets the hull
    b.spin([(R + 0.03, base - 0.03), (R + 0.03, base + 0.07), (R - 0.02, base + 0.07), (R - 0.02, base - 0.03),
            (R + 0.03, base - 0.03)], [slots[1]] * 4, 40)
    return b.finish(True)


# ---------------------------------------------------------------- topper
def build_topper():
    slots = ["M_CrustBucket_Topper", "M_CrustBucket_TopperFrame", "M_CrustBucket_EmblemRed",
             "M_CrustBucket_EmblemCheese"]
    b = Builder("SM_CrustBucket_Topper", slots)
    Y, F, R, C = slots
    zb = 1.67   # dome apex 1.70; plinth sinks slightly into it
    b.prism([(-0.30, zb - 0.06), (0.30, zb - 0.06), (0.24, zb + 0.10), (-0.24, zb + 0.10)], -0.17, 0.17, F)
    zs = zb + 0.10
    b.prism([(-0.65, zs), (0.65, zs), (0.65, zs + 0.38), (0, zs + 0.56), (-0.65, zs + 0.38)], -0.20, 0.20, F)
    panel = [(-0.58, zs + 0.05), (0.58, zs + 0.05), (0.58, zs + 0.35), (0, zs + 0.50), (-0.58, zs + 0.35)]
    for ya, yb in ((0.19, 0.215), (-0.215, -0.19)):                 # glowing front and back panels
        b.prism(panel, ya, yb, Y)
    for sgn in (1, -1):   # pizza-slice emblem, tip down; layered outward on each face
        def lay(a, c):
            return (a, c) if sgn > 0 else (-c, -a)
        y = lambda d: sgn * d
        b.prism([(-0.30, zs + 0.44), (0.30, zs + 0.44), (0, zs + 0.06)], *lay(0.21, 0.235), R)       # red outline
        b.prism([(-0.24, zs + 0.40), (0.24, zs + 0.40), (0, zs + 0.12)], *lay(0.235, 0.255), C)      # cheese
        b.prism([(-0.30, zs + 0.38), (0.30, zs + 0.38), (0.30, zs + 0.45), (-0.30, zs + 0.45)],
                *lay(0.235, 0.265), F)                                                                # crust
        for px, pz in ((-0.08, zs + 0.31), (0.08, zs + 0.27), (0.0, zs + 0.19)):                      # pepperoni
            b.cyl((px, y(0.255), pz), (px, y(0.28), pz), 0.045, 0.045, R, 10)
    for v in b.bm.verts:   # same 0.75 scale as the approved blockout
        v.co.x *= 0.75
        v.co.y *= 0.75
        v.co.z = zb + (v.co.z - zb) * 0.75
    return b.finish(False)


# ---------------------------------------------------------------- Pip, seated, facing +Y
def build_pip():
    slots = ["M_Pip_Uniform", "M_Pip_UniformRed", "M_Pip_Helmet", "M_Pip_Visor", "M_Pip_VisorSlice",
             "M_Pip_Skin", "M_Pip_Paper"]
    b = Builder("SM_Pip_Seated", slots)
    U, R, Hm, V, VS, SK, P = slots
    b.sphere((0, 0.0, 0.50), (0.25, 0.21, 0.13), U)                      # hips
    b.sphere((0, -0.03, 0.75), (0.28, 0.21, 0.28), U, 12, 8)            # baggy torso (uniform one size too big)
    elliptic(b, (0, -0.01), 0.27, 0.21, 0.60, 0.65, R)                   # red belt
    b.sphere((0, 0.0, 1.00), (0.16, 0.14, 0.06), R, 12, 6)               # collar
    b.box((0.11, 0.175, 0.82), (0.10, 0.02, 0.055), P)                   # name tag
    for sx in (-1, 1):
        b.sphere((sx * 0.27, -0.03, 0.92), (0.12, 0.12, 0.12), U)                              # shoulder
        b.limb((sx * 0.27, -0.03, 0.92), (sx * 0.32, 0.08, 0.76), 0.095, 0.085, U)             # upper arm
        b.limb((sx * 0.32, 0.08, 0.76), (sx * 0.19, 0.35, 0.83), 0.085, 0.075, U)              # forearm
        b.sphere((sx * 0.32, 0.08, 0.76), (0.09, 0.09, 0.09), U, 8, 6)                           # elbow
        b.sphere((sx * 0.185, 0.36, 0.83), (0.085, 0.07, 0.085), R, 10, 7)                      # cuff
        b.sphere((sx * 0.14, 0.43, 0.83), (0.085, 0.08, 0.085), P, 10, 7)                       # glove on yoke bar
        b.limb((sx * 0.13, 0.0, 0.50), (sx * 0.14, 0.34, 0.54), 0.115, 0.10, U)                 # thigh
        b.limb((sx * 0.14, 0.34, 0.54), (sx * 0.14, 0.42, 0.36), 0.10, 0.08, U)                 # shin
        b.sphere((sx * 0.14, 0.34, 0.54), (0.10, 0.10, 0.10), U, 8, 6)                           # knee
        b.sphere((sx * 0.14, 0.47, 0.335), (0.095, 0.15, 0.065), R, 12, 7)                      # boot
    b.sphere((0, 0.0, 1.13), (0.17, 0.17, 0.17), SK, 10, 7)              # head
    b.sphere((0, -0.01, 1.16), (0.25, 0.25, 0.25), Hm, 14, 9, clip_z=1.08)   # helmet shell
    elliptic(b, (0, -0.01), 0.245, 0.245, 1.06, 1.10, U, 14)             # helmet rim
    b.sphere((0, 0.12, 1.14), (0.195, 0.14, 0.115), V, 12, 8)            # visor
    b.prism([(-0.05, 1.19), (0.05, 1.19), (0, 1.09)], 0.245, 0.27, VS)   # pizza-slice on the visor
    b.prism([(-0.16, 1.37), (0.16, 1.37), (0.16, 1.42), (0.0, 1.58), (-0.16, 1.42)], -0.09, 0.09, P)   # paper hat
    b.prism([(-0.17, 1.36), (0.17, 1.36), (0.17, 1.39), (-0.17, 1.39)], -0.10, 0.10, R)  # hat band
    return b.finish(True)


def main():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    for m in list(bpy.data.meshes):
        bpy.data.meshes.remove(m)
    make_materials()
    objs = [build_hull(), build_dome(), build_topper(), build_pip()]
    dg = bpy.context.evaluated_depsgraph_get()
    total = 0
    for o in objs:
        n = sum(len(p.vertices) - 2 for p in o.data.polygons)
        print(f"STUDIO: {o.name} tris={n}")
        total += n
    print(f"STUDIO: TOTAL tris={total}")
    zs = [c[2] for o in objs for c in o.bound_box]
    print("STUDIO: z range", min(zs), max(zs))


main()
