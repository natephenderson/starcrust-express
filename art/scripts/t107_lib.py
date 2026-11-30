"""Shared low-poly modelling helpers for the T-107 M3 art pass (tunnel kit, traffic, Enforcers, boost gate, scrap).

Imported by the art/scripts/SM_*.py build scripts. Conventions (same as SM_CrustBucket.py): 1 unit = 1 m, Z up,
ships face +Y, transforms baked into the mesh, flat palette colours as material slots (no textures).
Lathe profiles run bottom pole -> out -> up -> top pole (counter-clockwise in the (axial, radius) half plane) so
that the faces point outwards.
"""
import math
import os
import sys

import bmesh
import bpy
from mathutils import Euler, Matrix, Vector


def lin(c):
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def hexcol(h, a=1.0):
    h = h.lstrip("#")
    return tuple(lin(int(h[i:i + 2], 16) / 255) for i in (0, 2, 4)) + (a,)


MATS = {}


def mat(name, hexv, emit=0.0, alpha=1.0):
    """Flat toon-friendly material (Unreal rebuilds it as the cel master instance). emit > 0 = glowing."""
    col = hexcol(hexv, alpha)
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.diffuse_color = col
    m.use_nodes = True
    b = m.node_tree.nodes.get("Principled BSDF")
    b.inputs["Base Color"].default_value = col
    b.inputs["Roughness"].default_value = 1.0
    for k in ("Specular IOR Level", "Specular"):
        if k in b.inputs:
            b.inputs[k].default_value = 0.0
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


def clean_scene():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    for coll in (bpy.data.meshes, bpy.data.materials):
        for d in list(coll):
            coll.remove(d)


def tri_count(obj):
    return sum(len(p.vertices) - 2 for p in obj.data.polygons)


class B:
    """Builds one mesh object out of boxes, lathes, prisms and swept sections."""

    def __init__(self, name):
        self.name = name
        self.bm = bmesh.new()
        self.slots = []

    def slot(self, m):
        if m not in self.slots:
            self.slots.append(m)
        return self.slots.index(m)

    def _face(self, verts, m, smooth=False, rev=False):
        vs = []
        for v in verts:
            if not vs or vs[-1] is not v:
                vs.append(v)
        if len(vs) > 1 and vs[0] is vs[-1]:
            vs.pop()
        if len(vs) < 3:
            return None
        if rev:
            vs.reverse()
        try:
            f = self.bm.faces.new(vs)
        except ValueError:
            return None
        f.material_index = self.slot(m)
        f.smooth = smooth
        return f

    @staticmethod
    def _p(u, v, a, axis, c):
        if axis == "Z":
            p = (u, v, a)
        elif axis == "Y":
            p = (u, a, v)
        else:
            p = (a, u, v)
        return Vector((p[0] + c[0], p[1] + c[1], p[2] + c[2]))

    def lathe(self, prof, axis="Z", seg=24, c=(0, 0, 0), e=(1.0, 1.0), mat="", smooth=True, closed=False, rot=0.0):
        """prof: [(axial, radius)]; e scales the two radial axes (ellipses); mat: name or fn(edge_i, seg_j)."""
        rings = []
        for a, r in prof:
            if abs(r) < 1e-6:
                v = self.bm.verts.new(self._p(0, 0, a, axis, c))
                rings.append([v] * seg)
            else:
                ring = []
                for j in range(seg):
                    t = 2 * math.pi * j / seg + rot
                    ring.append(self.bm.verts.new(self._p(r * math.cos(t) * e[0], r * math.sin(t) * e[1], a, axis, c)))
                rings.append(ring)
        n = len(prof)
        for i in range(n if closed else n - 1):
            r0, r1 = rings[i], rings[(i + 1) % n]
            for j in range(seg):
                j2 = (j + 1) % seg
                m = mat(i, j) if callable(mat) else mat
                if m is None:
                    continue
                self._face([r0[j], r0[j2], r1[j2], r1[j]], m, smooth, rev=(axis == "Y"))

    def box(self, c, s, mat, rot=(0, 0, 0), smooth=False):
        M = Matrix.Translation(c) @ Euler([math.radians(x) for x in rot], "XYZ").to_matrix().to_4x4() @ \
            Matrix.Diagonal((s[0], s[1], s[2], 1.0))
        ret = bmesh.ops.create_cube(self.bm, size=1.0, matrix=M)
        faces = {f for v in ret["verts"] for f in v.link_faces}
        for f in faces:
            f.material_index = self.slot(mat)
            f.smooth = smooth

    def prism(self, pts, plane, thick, mat, c=(0, 0, 0), smooth=False, rot_y=0.0):
        """Polygon outline pts extruded +-thick/2. plane 'XY' (thick along Z), 'YZ' (along X), 'XZ' (along Y)."""
        def m3(u, v, w):
            return {"XY": (u, v, w), "YZ": (w, u, v), "XZ": (u, w, v)}[plane]
        lo, hi = [], []
        for u, v in pts:
            a = m3(u, v, -thick / 2)
            b = m3(u, v, thick / 2)
            lo.append(self.bm.verts.new((a[0] + c[0], a[1] + c[1], a[2] + c[2])))
            hi.append(self.bm.verts.new((b[0] + c[0], b[1] + c[1], b[2] + c[2])))
        faces = []
        n = len(pts)
        faces.append(self._face(lo, mat, smooth))
        faces.append(self._face(hi, mat, smooth))
        for i in range(n):
            j = (i + 1) % n
            faces.append(self._face([lo[i], lo[j], hi[j], hi[i]], mat, smooth))
        bmesh.ops.recalc_face_normals(self.bm, faces=[f for f in faces if f])
        if rot_y:
            bmesh.ops.transform(self.bm, matrix=Matrix.Rotation(math.radians(rot_y), 4, "Y"), verts=lo + hi)

    def sweep(self, pts, y0, y1, n, mat, c=(0, 0, 0), caps=True):
        """Cross-section pts (x, z) swept along +Y in n slices. mat: name or fn(edge_i, slice_k)."""
        ys = [y0 + (y1 - y0) * k / n for k in range(n + 1)]
        rings = [[self.bm.verts.new((x + c[0], y + c[1], z + c[2])) for x, z in pts] for y in ys]
        faces = []
        m_ = len(pts)
        for k in range(n):
            for i in range(m_):
                j = (i + 1) % m_
                m = mat(i, k) if callable(mat) else mat
                faces.append(self._face([rings[k][i], rings[k][j], rings[k + 1][j], rings[k + 1][i]], m))
        if caps:
            cm = mat(0, 0) if callable(mat) else mat
            faces.append(self._face(rings[0], cm))
            faces.append(self._face(rings[-1], cm))
        bmesh.ops.recalc_face_normals(self.bm, faces=[f for f in faces if f])

    def build(self):
        big = [f for f in self.bm.faces if len(f.verts) > 4]
        if big:
            bmesh.ops.triangulate(self.bm, faces=big)
        me = bpy.data.meshes.new(self.name)
        self.bm.to_mesh(me)
        self.bm.free()
        for m in self.slots:
            me.materials.append(MATS[m])
        o = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(o)
        return o


def arrange(groups, gap=3.0, axis=0):
    """Lay groups (lists of objects that share one origin) out in a row so the .blend reads as a kit sheet.
    Only object locations move; the export script puts every object back at 0,0,0 before writing its FBX."""
    pos = 0.0
    for g in groups:
        g = g if isinstance(g, (list, tuple)) else [g]
        pts = [(o.matrix_world @ Vector(c))[axis] for o in g for c in o.bound_box]
        lo, hi = min(pts), max(pts)
        for o in g:
            loc = list(o.location)
            loc[axis] = pos - lo
            o.location = loc
        pos += (hi - lo) + gap
