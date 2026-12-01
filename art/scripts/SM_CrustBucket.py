"""Crust Bucket game-ready model (T-016, restyled in T-117 to art/reference/crust_bucket/bucket_front34|rear34).
Rebuilds the whole asset from an empty scene.

T-117 changes vs T-016: faceted flat-shaded low-poly (36 segments, no smooth shading), pizza-slice topper is now a tilted
rounded road-sign on a stem (yellow front, red-orange back, slice emblem both sides), thrusters have a stepped barrel and a red rim,
seat/interior recoloured to the concept's grey seat and blue-grey cockpit, flat paint-patch stickers on the rim, and
Pip is rebuilt in his original design (orange jacket, cargo pants, orange visor goggles, headset, dark skin, no helmet).
Same objects, names, scale (saucer 4.0 m across (T-144 r2; was 3.2 m), base at z=0, faces +Y), pivots and material-slot names as T-016.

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

SEG = 36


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
    mat("M_CrustBucket_Interior", "#4F6F86")
    mat("M_CrustBucket_Seat", "#9A9478")
    mat("M_CrustBucket_Deck", "#8FB4C4")
    mat("M_CrustBucket_Stick", "#3E4B4C")
    mat("M_CrustBucket_ThrusterBody", "#EE8A1C")
    mat("M_CrustBucket_ThrusterRim", "#D6392B")
    mat("M_CrustBucket_StickerPurple", "#9A7FC8")
    mat("M_CrustBucket_StickerGreen", "#8FD27A")
    mat("M_CrustBucket_ThrusterGlow", "#FFC060", emit=4.0)
    mat("M_CrustBucket_Dome", "#A8E6F6", alpha=0.22, rough=0.1)   # clear light-blue glass
    mat("M_CrustBucket_DomeRim", "#E97C1B")
    mat("M_CrustBucket_Topper", "#FACB2C", emit=1.5)
    mat("M_CrustBucket_TopperBack", "#D6542A")
    mat("M_CrustBucket_TopperFrame", "#C8381F")
    mat("M_CrustBucket_EmblemRed", "#C84226")
    mat("M_CrustBucket_EmblemCheese", "#F39A1E")
    mat("M_Pip_Uniform", "#EE6A1E")         # orange Plorzod's jacket and cargo pants
    mat("M_Pip_UniformRed", "#C9501A")      # darker orange: belt, boots, straps, pockets
    mat("M_Pip_Helmet", "#2B1E1A")          # hair (slot name kept from T-016)
    mat("M_Pip_Visor", "#FF9A2E", emit=0.4)  # orange visor goggles
    mat("M_Pip_VisorSlice", "#F4F1E8")      # white reflective stripes
    mat("M_Pip_Skin", "#9A6440")            # darker skin
    mat("M_Pip_Paper", "#EDE6D2")           # gloves
    mat("M_Pip_Black", "#26222A")           # undershirt, belt, headset mic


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
DENTS = [  # (angle deg, z, angular width, depth, z width)   T-144 r2: one big concept-style dent + one small
    (172.5, 0.42, 0.30, 0.13, 0.24), (352.5, 0.44, 0.20, 0.08, 0.10)]

# T-144 r2: sticker decals sit flat on the upper slope: (azimuth deg, radius on slope m, width m, length along slope m, slot)
STICKER_DEFS = ((127.5, 1.62, 0.95, 0.46, "M_CrustBucket_StickerPurple"),
                (82.5, 1.68, 0.50, 0.30, "M_CrustBucket_StickerGreen"),
                (217.5, 1.62, 0.55, 0.32, "M_CrustBucket_StickerGreen"),
                (37.5, 1.68, 0.50, 0.30, "M_CrustBucket_StickerPurple"))
STICKERS = []     # filled by build_hull: dict(center, t, s, n, w, h, slot) for the texture painter
PROF = []         # saucer profile (r, z), filled by build_hull
THR_SCALE = 1.10  # T-144 r2: thruster radius 1.1x
THR_LEN = 1.15    # and length 1.15x
THR_X, THR_Y, THR_Z, THR_TILT = 0.95, -1.30, 0.42, math.radians(12)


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
             "M_CrustBucket_Seat", "M_CrustBucket_Stick", "M_CrustBucket_ThrusterBody", "M_CrustBucket_ThrusterGlow",
             "M_CrustBucket_ThrusterRim", "M_CrustBucket_StickerPurple", "M_CrustBucket_StickerGreen", "M_CrustBucket_Deck"]
    b = Builder("SM_CrustBucket_Hull", slots)
    H, S, T, I = slots[0], slots[1], slots[2], slots[3]
    D = "M_CrustBucket_Deck"
    # T-144 r2: saucer widened from 3.2 m to 4.0 m across (concept saucer:dome ratio ~1.8); dome, cockpit well and deck lip unchanged
    prof = [(0.0, 0.0), (0.60, 0.0), (0.75, 0.04),                       # flat underside plate
            (1.20, 0.10), (1.55, 0.155), (1.78, 0.21), (1.90, 0.27),     # belly sweep
            (1.99, 0.34), (2.00, 0.40), (1.97, 0.46),                    # rim
            (1.80, 0.53), (1.55, 0.575), (1.32, 0.60), (1.12, 0.615),    # upper slope
            (0.90, 0.655), (0.70, 0.675),                                # deck
            (0.66, 0.66), (0.645, 0.50), (0.60, 0.36), (0.52, 0.28), (0.0, 0.28)]   # recessed cockpit well
    PROF[:] = prof
    bands = [S, S, S, S, S, S, T, T, T, H, H, H, H, D, D, T, I, I, I, I]   # deck inside the dome is pale blue like the concept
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
    # rear thrusters: big chunky barrels (about 0.7 m across), angled ~12 degrees up, stepped collar, red rim, glow
    TB, TR, TG = "M_CrustBucket_ThrusterBody", "M_CrustBucket_ThrusterRim", "M_CrustBucket_ThrusterGlow"
    tilt = THR_TILT
    k = THR_SCALE
    u = Vector((0, -math.cos(tilt), math.sin(tilt)))
    for sx in (-THR_X, THR_X):
        P0 = Vector((sx, THR_Y, THR_Z))
        pt = lambda d: tuple(P0 + u * (d * THR_LEN))
        b.cyl(pt(0.0), pt(0.85), 0.30 * k, 0.34 * k, TB, 12)                           # barrel
        b.cyl(pt(0.85), pt(0.98), 0.42 * k, 0.42 * k, "M_CrustBucket_HullShade", 12)   # collar step
        b.cyl(pt(0.98), pt(1.38), 0.34 * k, 0.42 * k, TB, 12)                          # flare
        b.cyl(pt(1.38), pt(1.50), 0.46 * k, 0.46 * k, TR, 12)                          # red rim
        b.cyl(pt(1.495), pt(1.51), 0.33 * k, 0.33 * k, TG, 12)                         # exhaust glow
    # decals: flat plates lying on the upper slope (concept: big glyph stickers), tilted to the slope
    STICKERS.clear()
    up = [(1.97, 0.46), (1.80, 0.53), (1.55, 0.575), (1.32, 0.60)]

    def slope_z(r):
        for (r0, z0), (r1, z1) in zip(up, up[1:]):
            if r1 <= r <= r0:
                return z0 + (z1 - z0) * (r0 - r) / (r0 - r1)
        return up[-1][1]
    for ang, rc, w, h, m in STICKER_DEFS:
        c = math.radians(ang)
        er = Vector((math.cos(c), math.sin(c), 0))
        z0, z1 = slope_z(rc + 0.15), slope_z(rc - 0.15)
        sv = (er * -0.30 + Vector((0, 0, z1 - z0))).normalized()          # up the slope (towards the dome)
        t = Vector((-math.sin(c), math.cos(c), 0))
        n = t.cross(sv).normalized()
        if n.z < 0:
            n = -n
        ctr = er * rc + Vector((0, 0, slope_z(rc)))
        before = b.snap()
        basis = Matrix(((n.x, t.x, sv.x, 0), (n.y, t.y, sv.y, 0), (n.z, t.z, sv.z, 0), (0, 0, 0, 1)))
        bmesh.ops.create_cube(b.bm, size=1.0, matrix=Matrix.Translation(ctr + n * 0.012) @ basis @ Matrix.Diagonal((0.05, w, h, 1.0)))
        b.tag(before, m)
        STICKERS.append(dict(center=tuple(ctr + n * 0.012), t=tuple(t), s=tuple(sv), n=tuple(n), w=w, h=h, slot=m, ang=ang))
    return b.finish(False)


# ---------------------------------------------------------------- dome
def build_dome():
    slots = ["M_CrustBucket_Dome", "M_CrustBucket_DomeRim"]
    b = Builder("SM_CrustBucket_Dome", slots)
    R, base, Hh, steps = 1.10, 0.58, 1.12, 8
    prof = [(R * math.cos(math.pi / 2 * t / steps), base + Hh * math.sin(math.pi / 2 * t / steps))
            for t in range(steps + 1)]
    prof[-1] = (0.0, base + Hh)
    b.spin(prof, [slots[0]] * steps, 24)
    # thin collar ring where the glass meets the hull
    b.spin([(R + 0.03, base - 0.03), (R + 0.03, base + 0.07), (R - 0.02, base + 0.07), (R - 0.02, base - 0.03),
            (R + 0.03, base - 0.03)], [slots[1]] * 4, 24)
    return b.finish(False)


# ---------------------------------------------------------------- topper (pizza-slice road sign on a stem)
def oct_pts(cx, cz, hw, hh, c):
    return [(cx - hw + c, cz - hh), (cx + hw - c, cz - hh), (cx + hw, cz - hh + c), (cx + hw, cz + hh - c),
            (cx + hw - c, cz + hh), (cx - hw + c, cz + hh), (cx - hw, cz + hh - c), (cx - hw, cz - hh + c)]


def build_topper():
    slots = ["M_CrustBucket_Topper", "M_CrustBucket_TopperFrame", "M_CrustBucket_EmblemRed",
             "M_CrustBucket_EmblemCheese", "M_CrustBucket_TopperBack", "M_CrustBucket_HullShade"]
    b = Builder("SM_CrustBucket_Topper", slots)
    Y, F, R, C, BK, O = slots
    zb = 1.68   # dome apex 1.70; the stem sinks slightly into it
    b.cyl((0, 0, zb - 0.02), (0, 0, zb + 0.07), 0.15, 0.11, O, 10)         # base plinth
    b.cyl((0, 0, zb + 0.05), (0, 0, zb + 0.30), 0.045, 0.045, O, 8)        # stem
    zc = zb + 0.52                                                          # sign centre height
    b.prism(oct_pts(0, zc, 0.43, 0.25, 0.09), -0.07, 0.07, F)               # frame (red)
    b.prism(oct_pts(0, zc, 0.38, 0.20, 0.07), 0.07, 0.085, Y)               # front panel (yellow, glows)
    b.prism(oct_pts(0, zc, 0.38, 0.20, 0.07), -0.085, -0.07, BK)            # back panel (red-orange)
    for sgn in (1, -1):   # pizza slice, tip down, layered outward on each face
        def lay(a, c):
            return (a, c) if sgn > 0 else (-c, -a)
        y = lambda d: sgn * d
        b.prism([(-0.17, zc + 0.12), (0.17, zc + 0.12), (0, zc - 0.17)], *lay(0.085, 0.095), R)          # red outline
        b.prism([(-0.13, zc + 0.09), (0.13, zc + 0.09), (0, zc - 0.12)], *lay(0.095, 0.105), C)          # cheese
        b.prism([(-0.19, zc + 0.10), (0.19, zc + 0.10), (0.19, zc + 0.15), (-0.19, zc + 0.15)], *lay(0.095, 0.11), F)   # crust
        for px, pz in ((-0.05, zc + 0.03), (0.05, zc + 0.0), (0.0, zc - 0.07)):                          # pepperoni
            b.cyl((px, y(0.10), pz), (px, y(0.115), pz), 0.025, 0.025, R, 8)
    return b.finish(False)


# ---------------------------------------------------------------- Pip, seated, facing +Y (original design, house rendering)
def build_pip():
    slots = ["M_Pip_Uniform", "M_Pip_UniformRed", "M_Pip_Helmet", "M_Pip_Visor", "M_Pip_VisorSlice",
             "M_Pip_Skin", "M_Pip_Paper", "M_Pip_Black"]
    b = Builder("SM_Pip_Seated", slots)
    U, R, HR, V, W, SK, G, BL = slots     # jacket/pants, darker orange, hair, goggle lens, white stripe, skin, gloves, black
    b.cyl((0, -0.02, 0.58), (0, -0.02, 0.76), 0.20, 0.20, BL, 12)
    b.sphere((0, 0.0, 0.50), (0.26, 0.22, 0.15), U, 12, 8)                 # baggy hips / pants top
    elliptic(b, (0, -0.01), 0.225, 0.19, 0.60, 0.66, BL, 12)               # black belt
    b.sphere((0, -0.02, 0.86), (0.27, 0.21, 0.20), U, 14, 9)               # rounded jacket torso
    b.sphere((0, -0.17, 0.98), (0.17, 0.10, 0.12), U, 10, 7)               # bunched hood at the back of the neck
    elliptic(b, (0, -0.01), 0.17, 0.15, 0.97, 1.05, U, 12)                 # collar
    for sx in (-1, 1):
        b.box((sx * 0.12, 0.195, 0.88), (0.045, 0.02, 0.2), W)             # white chest stripes
        b.sphere((sx * 0.25, -0.03, 0.95), (0.11, 0.11, 0.10), U, 10, 7)   # soft round shoulder
        b.limb((sx * 0.25, -0.03, 0.95), (sx * 0.33, 0.08, 0.77), 0.10, 0.095, U, 10)    # upper arm
        b.sphere((sx * 0.33, 0.08, 0.77), (0.10, 0.10, 0.10), U, 8, 6)     # elbow
        b.limb((sx * 0.33, 0.08, 0.77), (sx * 0.20, 0.33, 0.83), 0.095, 0.08, U, 10)     # forearm
        b.box((sx * 0.37, 0.06, 0.86), (0.025, 0.09, 0.16), W)             # sleeve stripe
        b.sphere((sx * 0.20, 0.34, 0.83), (0.09, 0.07, 0.09), R, 8, 6)     # knit cuff
        b.sphere((sx * 0.14, 0.42, 0.83), (0.085, 0.085, 0.085), G, 8, 6)  # glove on the yoke bar
        b.limb((sx * 0.14, 0.0, 0.52), (sx * 0.15, 0.36, 0.58), 0.14, 0.12, U, 10)         # baggy thigh
        b.sphere((sx * 0.15, 0.36, 0.58), (0.12, 0.12, 0.12), U, 8, 6)     # knee
        b.limb((sx * 0.15, 0.36, 0.58), (sx * 0.15, 0.44, 0.40), 0.12, 0.10, U, 10)        # shin
        b.box((sx * 0.22, 0.20, 0.64), (0.08, 0.15, 0.12), R)              # cargo pocket on the thigh
        b.cyl((sx * 0.15, 0.44, 0.42), (sx * 0.15, 0.45, 0.36), 0.105, 0.105, R, 10)       # ankle cuff
        b.box((sx * 0.15, 0.53, 0.33), (0.17, 0.30, 0.13), R)              # boot
        b.box((sx * 0.15, 0.55, 0.265), (0.18, 0.32, 0.04), BL)            # sole
    # human head: bigger darker-skin face, short rounded dark hair, orange goggles over the eyes, headset with mic
    HZ = 1.28
    b.cyl((0, 0.0, 1.0), (0, 0.0, 1.12), 0.075, 0.075, SK, 8)              # neck
    b.sphere((0, 0.0, HZ), (0.215, 0.20, 0.235), SK, 12, 9)                # head
    b.sphere((0, 0.19, HZ - 0.05), (0.045, 0.05, 0.06), SK, 6, 4)          # nose
    b.sphere((0, 0.185, HZ - 0.14), (0.05, 0.02, 0.012), BL, 6, 4)         # smile
    for sx in (-1, 1):
        b.sphere((sx * 0.215, 0.0, HZ - 0.02), (0.035, 0.05, 0.07), SK, 6, 4)   # ears
    b.sphere((0, -0.035, HZ + 0.035), (0.225, 0.215, 0.235), HR, 12, 9, clip_z=HZ + 0.075)   # short rounded hair cap, forehead left clear
    b.sphere((0, -0.19, HZ + 0.02), (0.15, 0.06, 0.12), HR, 8, 6)          # hair at the back
    b.sphere((0, 0.135, HZ + 0.03), (0.215, 0.085, 0.075), R, 12, 6)       # goggle frame (orange) across the eyes
    for sx in (-1, 1):
        b.sphere((sx * 0.09, 0.2, HZ + 0.03), (0.085, 0.04, 0.065), V, 10, 6)   # orange lenses
        b.cyl((sx * 0.225, 0.0, HZ - 0.04), (sx * 0.285, 0.0, HZ - 0.04), 0.095, 0.095, R, 10)   # headset ear cups
        b.cyl((sx * 0.285, 0.0, HZ - 0.04), (sx * 0.30, 0.0, HZ - 0.04), 0.07, 0.07, BL, 10)
    for sx in (-1, 1):   # orange headband hugging the hair
        b.limb((sx * 0.235, 0.0, HZ + 0.03), (sx * 0.17, 0.0, HZ + 0.19), 0.02, 0.02, R, 6)
        b.limb((sx * 0.17, 0.0, HZ + 0.19), (0.0, 0.0, HZ + 0.265), 0.02, 0.02, R, 6)
    b.limb((0.30, 0.0, HZ - 0.10), (0.15, 0.2, HZ - 0.15), 0.013, 0.013, BL, 6)     # mic boom
    b.sphere((0.14, 0.205, HZ - 0.155), (0.032, 0.032, 0.032), BL, 6, 4)
    return b.finish(False)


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
