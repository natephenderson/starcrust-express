"""Crust Bucket textured pass (T-144, pilot for the textured-asset pass).

  python tools/blender/run.py art/scripts/SM_CrustBucket_Textured.py --blend art/source/SM_CrustBucket_Textured.blend

Rebuilds the model from scratch (runs SM_CrustBucket.py unchanged: same meshes, names, slots, pivots, scale), then:
  1. UV unwraps SM_CrustBucket_Hull and SM_CrustBucket_Topper (smart project, one atlas each, uniform texel density).
  2. Bakes helper maps with Cycles, headless: object-space position, normal, material id, ambient occlusion, bevel edge.
  3. Paints the texture set in numpy from those maps:
       base colour = the flat slot palette, with a faint hand-painted tonal wobble
       ink lines   = panel seams, trim rings, rivet rows, hatch + vent outlines, sticker borders and glyphs, scratch ticks,
                     dent outlines, plus every hard mesh edge (>= 50 deg) drawn into UV space (thruster collars, topper
                     frame, emblem, seat, yoke ...). Dark olive-black, ~0.03 m wide = about 2 px at gameplay distance.
       light edge wear, grime in the creases and low on the hull, baked AO (partial)
  4. Writes PNGs to art/export/textured/:
       T_CrustBucket_Hull_D.png / T_CrustBucket_Topper_D.png          painted base colour (everything above, AO included)
       T_CrustBucket_Hull_Detail.png / T_CrustBucket_Topper_Detail.png  the same painting as a MULTIPLY map (white = no change):
                                                                       ink + glyphs + grime + AO, no wear (it brightens)
The unwrapped meshes are exported by art/scripts/SM_CrustBucket_Textured_export.py.
"""
import math
import os
import runpy
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
TEX_DIR = os.path.join(ROOT, "art", "export", "textured")
os.makedirs(TEX_DIR, exist_ok=True)

INK = np.array([0x1F, 0x1C, 0x0E], np.float32) / 255.0      # dark olive-black
INK_W = {"SM_CrustBucket_Hull": 0.057, "SM_CrustBucket_Topper": 0.036}   # metres: ~2 px at gameplay distance
RES = {"SM_CrustBucket_Hull": 2048, "SM_CrustBucket_Topper": 1024}
EDGE_ANGLE = math.radians(50)


# ============================================================ small numpy helpers
def lin2srgb(c):
    c = np.asarray(c, np.float32)
    return np.where(c <= 0.0031308, c * 12.92, 1.055 * np.power(np.maximum(c, 0), 1 / 2.4) - 0.055)


def smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


def cov(dist, halfw, feather):
    """Anti-aliased line coverage from a distance field (metres)."""
    return np.clip((halfw - dist) / feather + 0.5, 0, 1)


def hash3(ix, iy, iz, seed):
    h = (ix * 374761393 + iy * 668265263 + iz * 2147483647 + seed * 1274126177) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    h ^= h >> 16
    return (h & 0xFFFF).astype(np.float32) / 65535.0


def vnoise(P, freq, seed):
    p = P * freq
    i = np.floor(p).astype(np.int64)
    f = (p - i).astype(np.float32)
    f = f * f * (3 - 2 * f)
    out = 0
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                w = (f[:, 0] if dx else 1 - f[:, 0]) * (f[:, 1] if dy else 1 - f[:, 1]) * (f[:, 2] if dz else 1 - f[:, 2])
                out = out + w * hash3(i[:, 0] + dx, i[:, 1] + dy, i[:, 2] + dz, seed)
    return out


def fbm(P, freq, seed, octaves=3):
    tot, amp, norm = 0, 1.0, 0
    for o in range(octaves):
        tot = tot + amp * vnoise(P, freq * (2 ** o), seed + o * 17)
        norm += amp
        amp *= 0.5
    return tot / norm


def seg_dist(P, A, B):
    A, B = np.array(A, np.float32), np.array(B, np.float32)
    d = B - A
    t = np.clip(((P - A) @ d) / float(d @ d), 0, 1)
    return np.linalg.norm(P - (A + t[:, None] * d), axis=1)


def seg_dist_2d(px, py, a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    L2 = dx * dx + dy * dy
    t = np.clip(((px - a[0]) * dx + (py - a[1]) * dy) / max(L2, 1e-9), 0, 1)
    return np.hypot(px - (a[0] + t * dx), py - (a[1] + t * dy))


def wrap(a):
    return (a + math.pi) % (2 * math.pi) - math.pi


def dilate(img, valid, iters=16):
    """Fill invalid texels from valid neighbours (UV padding so mips/filtering never bleed background)."""
    img = img.copy()
    valid = valid.copy()
    for _ in range(iters):
        if valid.all():
            break
        acc = np.zeros_like(img)
        cnt = np.zeros(valid.shape, np.float32)
        for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (1, -1), (-1, 1), (-1, -1)):
            v = np.roll(valid, (dy, dx), (0, 1))
            acc += np.roll(img, (dy, dx), (0, 1)) * v[..., None]
            cnt += v
        fill = (~valid) & (cnt > 0)
        img[fill] = acc[fill] / cnt[fill][:, None]
        valid |= fill
    return img


def blur(a, valid, n=2):
    """Masked box blur for noisy AO (only valid texels contribute)."""
    a = a * valid
    w = valid.astype(np.float32)
    for _ in range(n):
        a = sum(np.roll(a, s, ax) for ax in (0, 1) for s in (-1, 0, 1)) / 6.0 * 2 / 2.0
        w = sum(np.roll(w, s, ax) for ax in (0, 1) for s in (-1, 0, 1)) / 6.0 * 2 / 2.0
    return np.where(w > 1e-4, a / np.maximum(w, 1e-4), 0)


# ============================================================ UV unwrap
def unwrap(obj):
    for o in bpy.context.scene.objects:
        o.select_set(False)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    if not obj.data.uv_layers:
        obj.data.uv_layers.new(name="UVMap")
    bpy.ops.uv.smart_project(angle_limit=math.radians(40), island_margin=0.006, area_weight=0.0,
                             correct_aspect=True, scale_to_bounds=True)
    bpy.ops.object.mode_set(mode="OBJECT")
    obj.select_set(False)


# ============================================================ Cycles helper bakes
def tmp_material(name, color_builder):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    em = nt.nodes.new("ShaderNodeEmission")
    nt.links.new(em.outputs[0], out.inputs[0])
    color_builder(nt, em)
    return m


def bake_with(obj, mats, img, bake_type, samples=1, margin=0):
    """Swap the object's slots to `mats` (one per slot), add the target image node, bake, restore."""
    sc = bpy.context.scene
    sc.cycles.samples = samples
    sc.render.bake.margin = margin
    sc.render.bake.use_clear = True
    orig = [s.material for s in obj.material_slots]
    for s, m in zip(obj.material_slots, mats):
        s.material = m
        tn = m.node_tree.nodes.new("ShaderNodeTexImage")
        tn.image = img
        m.node_tree.nodes.active = tn
        tn.select = True
    for o in sc.objects:
        o.select_set(False)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.bake(type=bake_type)
    for s, m in zip(obj.material_slots, orig):
        s.material = m
    obj.select_set(False)
    arr = np.empty(img.size[0] * img.size[1] * 4, np.float32)
    img.pixels.foreach_get(arr)
    return arr.reshape(img.size[1], img.size[0], 4)


def new_img(name, n):
    im = bpy.data.images.new(name, n, n, alpha=True, float_buffer=True)
    im.generated_color = (0, 0, 0, 0)
    im.colorspace_settings.name = "Non-Color"
    return im


def bake_maps(obj, n):
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.use_denoising = False
    sc.view_settings.view_transform = "Standard"
    if sc.world is None:
        sc.world = bpy.data.worlds.new("W")
    nslots = len(obj.material_slots)

    def pos_b(nt, em):
        g = nt.nodes.new("ShaderNodeNewGeometry")
        a = nt.nodes.new("ShaderNodeVectorMath")
        a.operation = "ADD"
        a.inputs[1].default_value = (8, 8, 8)
        nt.links.new(g.outputs["Position"], a.inputs[0])
        nt.links.new(a.outputs[0], em.inputs["Color"])

    def nrm_b(nt, em):
        g = nt.nodes.new("ShaderNodeNewGeometry")
        a = nt.nodes.new("ShaderNodeVectorMath")
        a.operation = "ADD"
        a.inputs[1].default_value = (2, 2, 2)
        nt.links.new(g.outputs["Normal"], a.inputs[0])
        nt.links.new(a.outputs[0], em.inputs["Color"])

    def edge_b(nt, em):
        g = nt.nodes.new("ShaderNodeNewGeometry")
        bv = nt.nodes.new("ShaderNodeBevel")
        bv.inputs["Radius"].default_value = 0.035
        bv.samples = 12
        d = nt.nodes.new("ShaderNodeVectorMath")
        d.operation = "DOT_PRODUCT"
        nt.links.new(bv.outputs[0], d.inputs[0])
        nt.links.new(g.outputs["Normal"], d.inputs[1])
        s = nt.nodes.new("ShaderNodeMath")
        s.operation = "SUBTRACT"
        s.inputs[0].default_value = 1.0
        nt.links.new(d.outputs["Value"], s.inputs[1])
        nt.links.new(s.outputs[0], em.inputs["Color"])

    def plain(name, fn):
        return [tmp_material(f"tmp_{name}{i}", fn) for i in range(nslots)]

    def id_mats():
        out = []
        for i in range(nslots):
            def b(nt, em, i=i):
                em.inputs["Color"].default_value = (i + 1, 0, 0, 1)
            out.append(tmp_material(f"tmp_id{i}", b))
        return out

    maps = {}
    maps["id"] = bake_with(obj, id_mats(), new_img("bk_id", n), "EMIT")[..., 0]
    maps["pos"] = bake_with(obj, plain("pos", pos_b), new_img("bk_pos", n), "EMIT")[..., :3] - 8.0
    maps["nrm"] = bake_with(obj, plain("nrm", nrm_b), new_img("bk_nrm", n), "EMIT")[..., :3] - 2.0
    maps["edge"] = bake_with(obj, plain("edge", edge_b), new_img("bk_edge", n), "EMIT", samples=4)[..., 0]
    sc.world.light_settings.distance = 0.7
    ao = bake_with(obj, plain("ao", pos_b), new_img("bk_ao", n), "AO", samples=96)
    maps["ao"] = ao[..., :3].mean(axis=2)
    return maps


# ============================================================ UV-space edge raster (hard mesh edges -> ink)
def raster_edges(obj, n, w_px, thresh=EDGE_ANGLE):
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    uvl = bm.loops.layers.uv.active
    mask = np.zeros((n, n), np.float32)
    r = w_px / 2.0
    segs = 0
    for e in bm.edges:
        if len(e.link_faces) != 2:
            continue
        if e.calc_face_angle(0.0) < thresh:
            continue
        for f in e.link_faces:
            for l in f.loops:
                if l.edge is e:
                    a = l[uvl].uv * n
                    b = l.link_loop_next[uvl].uv * n
                    x0, x1 = int(max(min(a.x, b.x) - r - 2, 0)), int(min(max(a.x, b.x) + r + 2, n - 1))
                    y0, y1 = int(max(min(a.y, b.y) - r - 2, 0)), int(min(max(a.y, b.y) + r + 2, n - 1))
                    if x1 <= x0 or y1 <= y0:
                        continue
                    yy, xx = np.mgrid[y0:y1 + 1, x0:x1 + 1].astype(np.float32)
                    d = seg_dist_2d(xx + 0.5, yy + 0.5, (a.x, a.y), (b.x, b.y))
                    c = np.clip(r + 0.5 - d, 0, 1)
                    mask[y0:y1 + 1, x0:x1 + 1] = np.maximum(mask[y0:y1 + 1, x0:x1 + 1], c)
                    segs += 1
    bm.free()
    print(f"STUDIO: {obj.name} hard-edge segments drawn: {segs}")
    return mask


# ============================================================ glyph strokes for the stickers (alien script look)
GLYPHS = [
    [(0.1, 0.5, 0.9, 0.5)], [(0.5, 0.1, 0.5, 0.9)], [(0.1, 0.1, 0.1, 0.9), (0.1, 0.9, 0.9, 0.9)],
    [(0.1, 0.1, 0.9, 0.1), (0.9, 0.1, 0.9, 0.9), (0.9, 0.9, 0.5, 0.9)], [(0.1, 0.2, 0.9, 0.2), (0.1, 0.7, 0.9, 0.7)],
    [(0.1, 0.1, 0.1, 0.9), (0.1, 0.5, 0.9, 0.5), (0.9, 0.5, 0.9, 0.9)], [(0.1, 0.9, 0.5, 0.1), (0.5, 0.1, 0.9, 0.9)],
    [(0.1, 0.1, 0.9, 0.1), (0.5, 0.1, 0.5, 0.9)], [(0.15, 0.15, 0.85, 0.15), (0.15, 0.15, 0.15, 0.85), (0.15, 0.85, 0.85, 0.85),
                                                  (0.85, 0.85, 0.85, 0.4)],
]


def glyph_field(u, v, w, h, seed, stroke):
    """Rows of pseudo-script strokes in sticker-local coords (u along width, v along height); returns coverage."""
    cell = 0.068
    nx, ny = max(int((w - 0.07) / cell), 1), max(int((h - 0.05) / cell), 1)
    ox, oy = -nx * cell / 2, -ny * cell / 2
    gu, gv = (u - ox) / cell, (v - oy) / cell
    ci, cj = np.floor(gu).astype(np.int64), np.floor(gv).astype(np.int64)
    inside = (ci >= 0) & (ci < nx) & (cj >= 0) & (cj < ny)
    fu, fv = gu - ci, gv - cj
    hsel = (hash3(ci, cj, np.zeros_like(ci), seed) * 40).astype(np.int64)
    out = np.zeros(u.shape, np.float32)
    for gi, strokes in enumerate(GLYPHS):
        sel = inside & (hsel % 11 == gi)
        if not sel.any():
            continue
        for (ax, ay, bx, by) in strokes:
            dd = seg_dist_2d(fu[sel], fv[sel], (ax, ay), (bx, by)) * cell
            out[sel] = np.maximum(out[sel], cov(dd, stroke / 2, 0.003))
    return out


# ============================================================ painting
def srgb_slot_colors(obj):
    cols = []
    for s in obj.material_slots:
        c = np.array(s.material.diffuse_color[:3], np.float32)
        cols.append(lin2srgb(c))
    return np.array(cols, np.float32)


def paint_hull(g, obj, M, n):
    ids = np.rint(M["id"]).astype(np.int32)
    valid = ids > 0
    vi = np.flatnonzero(valid.ravel())
    P = M["pos"].reshape(-1, 3)[vi].astype(np.float32)
    Nn = M["nrm"].reshape(-1, 3)[vi].astype(np.float32)
    ID = ids.ravel()[vi] - 1
    AO = np.clip(M["ao"].ravel()[vi], 0, 1)
    EDGE = np.clip(M["edge"].ravel()[vi], 0, 1)
    X, Y, Z = P[:, 0], P[:, 1], P[:, 2]
    R = np.hypot(X, Y)
    TH = np.arctan2(Y, X)
    pal = srgb_slot_colors(obj)
    base = pal[ID].copy()
    W = INK_W[obj.name]
    area = sum(p.area for p in obj.data.polygons)
    dens = math.sqrt(valid.sum() / area)             # texels per metre
    fe = 1.1 / dens                                  # AA feather (m)
    print(f"STUDIO: hull texel density ~{dens:.0f} px/m, ink {W * dens:.1f} px, feather {fe * 1000:.1f} mm")
    HULLB = np.isin(ID, (0, 1, 2))                   # Hull, HullShade, HullTrim slots
    H_, S_, T_, SEAT, STICK, TB, TG, TR, SP, SG, DECK = 0, 1, 2, 4, 5, 6, 7, 8, 9, 10, 11
    n1 = fbm(P, 2.2, 3)
    n2 = fbm(P, 7.0, 11)
    n3 = fbm(P, 28.0, 23, 2)

    # ---- painted tonal wobble (hand-painted feel): big soft patches + brush-dab variation, kept within about +-6%
    var = 1.0 + 0.17 * (n1 - 0.5) + 0.10 * (n2 - 0.5) + 0.04 * (n3 - 0.5)
    topness = np.clip(Nn[:, 2], 0, 1)
    var = var + 0.015 * topness * HULLB
    col = base * var[:, None]
    ink = np.zeros(len(P), np.float32)
    acc_cols = []     # (coverage, colour) painted over the base, in order
    wob = (n2 - 0.5) * 0.012
    wvar = 0.82 + 0.36 * n1

    # ---- dents
    DENTS = g["DENTS"]
    dent_cov = np.zeros(len(P), np.float32)
    dent_inner = np.zeros(len(P), np.float32)
    in_dent = np.zeros(len(P), bool)
    for a, zc, wid, depth, zw in DENTS:
        ang = math.radians(a)
        da = wrap(TH - ang)
        rr = g["surf_r"](zc, g["PROF"]) - depth * 0.85 + 0.012
        t = da * R
        aT, bZ = wid * rr * 0.62, zw * 0.62
        e = np.sqrt((t / aT) ** 2 + ((Z - zc) / bZ) ** 2)
        near = (ID == T_) & (e < 1.7) & (R > 1.1)
        in_dent |= near
        dist_edge = np.abs(e - 1.0) * (aT + bZ) / 2
        dent_cov = np.maximum(dent_cov, np.where(near, cov(dist_edge + wob, W * 0.45, fe), 0))
        dent_inner = np.maximum(dent_inner, np.where(near, smooth(0.78, 0.55, e), 0))
    # inner lighter blob (concept: two-tone dent)
    col = col + (np.array([0.93, 0.50, 0.12], np.float32) - col) * (dent_inner * 0.55)[:, None]
    ink = np.maximum(ink, dent_cov)

    # ---- radial panel seams on the sides/slope (8 seams, skip the dent patches)
    seam_th = np.radians(15 + 45 * np.arange(8))
    dd = np.min(np.abs(wrap(TH[:, None] - seam_th[None, :])), axis=1)
    sd, sidx = None, None
    sgn = wrap(TH[:, None] - seam_th[None, :])
    kmin = np.argmin(np.abs(sgn), axis=1)
    sgn_d = sgn[np.arange(len(P)), kmin] * R         # signed arc distance to nearest seam
    skin = HULLB & (R > 1.25) & (Z > 0.275) & (Z < 0.665) & (~in_dent) & (Nn[:, 2] > -0.2)
    seam = np.where(skin, cov(np.abs(sgn_d + wob), W * 0.5 * wvar, fe), 0)
    # panel lip highlight just beside each seam
    lip = np.where(skin, cov(np.abs(sgn_d - 0.032 + wob), W * 0.2, fe), 0) * (1 - seam)
    ink = np.maximum(ink, seam)
    acc_cols.append((lip * 0.55, np.array([1.0, 0.72, 0.30], np.float32)))

    # ---- trim rings on the outer skin (profile points in the r-z plane)
    for (r0, z0, wf) in ((1.90, 0.27, 1.0), (1.97, 0.46, 1.0), (1.99, 0.34, 0.55), (1.55, 0.575, 0.6), (1.20, 0.10, 0.55)):
        dr = np.hypot(R - r0, Z - z0)
        ink = np.maximum(ink, np.where(HULLB & (R > 0.95), cov(dr + wob, W * 0.5 * wf * wvar, fe), 0))
    # underside plate edge + small centre ring
    for r0 in (0.60, 0.75):
        dr = np.hypot(R - r0, Z - (0.0 if r0 < 0.65 else 0.04))
        ink = np.maximum(ink, np.where(HULLB, cov(dr, W * 0.45, fe), 0))

    # ---- rivets flanking each seam on the rim band, plus a row on the collar ring
    riv = np.zeros(len(P), np.float32)
    hi_riv = np.zeros(len(P), np.float32)
    for (zr, rr_) in ((0.40, 2.0), (0.575, 1.55)):
        for st in seam_th:
            for off in (-0.06, 0.06) if zr < 0.5 else (-0.10, 0.10):
                th = st + off / rr_
                cx, cy = rr_ * math.cos(th), rr_ * math.sin(th)
                d = np.sqrt((X - cx) ** 2 + (Y - cy) ** 2 + (Z - zr) ** 2)
                riv = np.maximum(riv, np.where(HULLB & (~in_dent), cov(d, 0.022, fe), 0))
                dh = np.sqrt((X - cx) ** 2 + (Y - cy) ** 2 + (Z - zr - 0.009) ** 2)
                hi_riv = np.maximum(hi_riv, np.where(HULLB & (~in_dent), cov(dh, 0.008, fe), 0))
    ink = np.maximum(ink, riv)
    acc_cols.append((hi_riv * (1 - 0.0), np.array([1.0, 0.82, 0.45], np.float32)))

    # ---- rear vent hatch (between the thrusters) and a round bolt hatch
    th_h = -math.pi / 2
    a_ = wrap(TH - th_h) * R
    onrear = HULLB & (Z > 0.45) & (R > 1.35) & (R < 2.0) & (Nn[:, 2] > 0.2) & (Y < 0)
    hatch_in = onrear & (np.abs(a_) < 0.33) & (R > 1.52) & (R < 1.86)
    box_d = np.maximum(np.abs(a_) - 0.33, np.maximum(1.52 - R, R - 1.86))        # <0 inside
    hatch_edge = onrear & (np.abs(box_d) < 0.2)
    ink = np.maximum(ink, np.where(hatch_edge, cov(np.abs(box_d), W * 0.5, fe), 0))
    col = np.where(hatch_in[:, None], col * np.array([0.90, 0.86, 0.80], np.float32), col)
    for rs in (1.61, 1.69, 1.77):
        sl = onrear & (np.abs(a_) < 0.27)
        ink = np.maximum(ink, np.where(sl, cov(np.abs(R - rs), W * 0.34, fe), 0))
    bth = math.radians(50)
    rb = g["surf_r"](0.52, g["PROF"])
    bc = np.array([rb * math.cos(bth), rb * math.sin(bth), 0.52])
    bd = np.linalg.norm(P - bc, axis=1)
    bolt = HULLB & (R > 1.4) & (Nn[:, 2] > 0.1)
    ink = np.maximum(ink, np.where(bolt, np.maximum(cov(np.abs(bd - 0.085), W * 0.5, fe), cov(bd, 0.024, fe)), 0))
    col = np.where((bolt & (bd < 0.085))[:, None], col * 0.9, col)

    # ---- scratch ticks (short ink strokes, little clusters of 2-3, like the concept)
    rng = np.random.default_rng(144)
    for k in range(22):
        th = rng.uniform(-math.pi, math.pi)
        zc = rng.uniform(0.32, 0.56)
        rs = g["surf_r"](zc, g["PROF"])
        if abs(wrap(th - th_h)) < 0.32:
            continue
        tdir = np.array([-math.sin(th), math.cos(th), 0.0])
        ang = rng.uniform(-0.6, 0.9)
        d3 = tdir * math.cos(ang) + np.array([0, 0, math.sin(ang)])
        ctr = np.array([rs * math.cos(th), rs * math.sin(th), zc])
        for j in range(int(rng.integers(2, 4))):
            off = tdir * (j - 0.5) * 0.045 + np.array([0, 0, 0.012 * j])
            A = ctr + off - d3 * 0.05
            B = ctr + off + d3 * 0.05 * rng.uniform(0.7, 1.4)
            dist = seg_dist(P, A, B)
            ink = np.maximum(ink, np.where(HULLB & (~in_dent) & (R > 1.6), 0.9 * cov(dist, W * 0.36, fe), 0))

    # ---- stickers: border, glyphs, shade
    glyph_col = {"M_CrustBucket_StickerPurple": np.array([0.27, 0.15, 0.50], np.float32),
                 "M_CrustBucket_StickerGreen": np.array([0.14, 0.38, 0.14], np.float32)}
    for si, st_ in enumerate(g["STICKERS"]):
        slot = [x.material.name for x in obj.material_slots].index(st_["slot"])
        ctr, t, sv, nv = (np.array(st_[k_], np.float32) for k_ in ("center", "t", "s", "n"))
        w, h = st_["w"], st_["h"]
        u = (P - ctr) @ t
        v = (P - ctr) @ sv
        nd = (P - ctr) @ nv
        sel = (ID == slot) & (np.abs(u) < w / 2 + 0.06) & (np.abs(v) < h / 2 + 0.06) & (np.abs(nd) < 0.08)
        bdist = np.minimum(w / 2 - np.abs(u), h / 2 - np.abs(v))        # <0 on the sides/outside
        ink = np.maximum(ink, np.where(sel, np.clip((W * 0.62 - bdist) / fe + 0.5, 0, 1), 0))
        gl = glyph_field(u, v, w, h, 5 + si, 0.018)
        acc_cols.append((np.where(sel, gl * (bdist > W * 0.8), 0), glyph_col[st_["slot"]]))
        col = np.where(sel[:, None], col * (0.96 + 0.07 * n2[:, None]), col)

    # ---- thruster longitudinal panel lines (3 per barrel) + collar ring marks
    tilt = g["THR_TILT"]
    k = g["THR_SCALE"]
    uax = np.array([0, -math.cos(tilt), math.sin(tilt)])
    for sx in (-g["THR_X"], g["THR_X"]):
        P0 = np.array([sx, g["THR_Y"], g["THR_Z"]])
        vv = P - P0
        dax = vv @ uax
        rad = vv - dax[:, None] * uax
        rl = np.linalg.norm(rad, axis=1)
        e1 = np.array([1.0, 0, 0])
        e2 = np.cross(uax, e1)
        phi = np.arctan2(rad @ e2, rad @ e1)
        sel = ID == TB
        sel &= (rl < 0.5 * k) & (np.abs(P[:, 0] - sx) < 0.5 * k) & (dax > 0.0) & (dax < 1.52 * g["THR_LEN"])
        for ph in (math.radians(75), math.radians(195), math.radians(315)):
            d_ = np.abs(wrap(phi - ph)) * rl
            ink = np.maximum(ink, np.where(sel, cov(d_ + wob * 0.5, W * 0.45, fe), 0))
        ink = np.maximum(ink, np.where(sel, cov(np.abs(dax - 0.45 * g["THR_LEN"]) + wob, W * 0.45, fe), 0))
        gl_ = (ID == TG) & (np.abs(P[:, 0] - sx) < 0.5 * k)
        ink = np.maximum(ink, np.where(gl_, cov(np.abs(rl - 0.31 * k), W * 0.4, fe), 0))

    # ---- hard mesh edges drawn in UV space are added later (texture space); here: wear + grime
    convex = EDGE * smooth(0.72, 0.95, AO)
    chip = smooth(0.45, 0.62, fbm(P, 38.0, 99, 2))
    wear = np.clip(convex * 9.0, 0, 1) * (0.45 + 0.55 * chip) * (HULLB | np.isin(ID, (TB, TR)))
    wear = np.clip(wear, 0, 1) * (1 - ink)
    grime_amt = np.clip(1.55 * (1 - AO) + 0.30 * (n1 - 0.45) + 0.55 * smooth(0.28, 0.0, Z) +
                        0.35 * smooth(0.35, 0.0, Z) * n2, 0, 1)
    grime_amt = grime_amt * np.where(np.isin(ID, (3, 4, 5, 11)), 0.5, 1.0)
    return dict(valid=valid, vi=vi, col=col, ink=ink, acc=acc_cols, wear=wear, grime=grime_amt, ao=AO, dens=dens, ID=ID, P=P,
                Nn=Nn)


def paint_topper(g, obj, M, n):
    ids = np.rint(M["id"]).astype(np.int32)
    valid = ids > 0
    vi = np.flatnonzero(valid.ravel())
    P = M["pos"].reshape(-1, 3)[vi].astype(np.float32)
    Nn = M["nrm"].reshape(-1, 3)[vi].astype(np.float32)
    ID = ids.ravel()[vi] - 1
    AO = np.clip(M["ao"].ravel()[vi], 0, 1)
    EDGE = np.clip(M["edge"].ravel()[vi], 0, 1)
    pal = srgb_slot_colors(obj)
    area = sum(p.area for p in obj.data.polygons)
    dens = math.sqrt(valid.sum() / area)
    W = INK_W[obj.name]
    fe = 1.1 / dens
    print(f"STUDIO: topper texel density ~{dens:.0f} px/m")
    n1 = fbm(P, 3.0, 5)
    n2 = fbm(P, 12.0, 9)
    var = 1.0 + 0.10 * (n1 - 0.5) + 0.06 * (n2 - 0.5)
    col = pal[ID] * var[:, None]
    ink = np.zeros(len(P), np.float32)
    # sign front: inner bevel line just inside the yellow panel (lit-sign tube look) and a sheen streak
    X, Y, Z = P[:, 0], P[:, 1], P[:, 2]
    zc = 1.68 + 0.52
    yel = ID == 0
    # panel inset border (rounded octagon-ish): distance to the panel rim, using the octagon extents
    hw, hh, c = 0.38, 0.20, 0.07
    qx, qy = np.abs(X) - (hw - c), np.abs(Z - zc) - (hh - c)
    box = np.maximum(np.abs(X) - hw, np.abs(Z - zc) - hh)
    ink = np.maximum(ink, np.where(yel & (np.abs(Y) > 0.0), cov(np.abs(box + 0.045), W * 0.35, fe) * 0.55, 0))
    # sheen streak (white-ish stroke top-left of the panel)
    sheen = np.where(yel & (Y > 0), cov(seg_dist_2d(X, Z, (-0.28, zc + 0.125), (-0.13, zc + 0.125)), 0.012, fe), 0)
    acc = [(sheen * 0.8, np.array([1.0, 0.95, 0.65], np.float32))]
    # plinth rings (collar), stem ring
    for zr, wf in ((1.68 + 0.07, 1.0), (1.68 + 0.04, 0.5)):
        ink = np.maximum(ink, np.where((np.hypot(X, Y) < 0.2) & (Z < 1.80), cov(np.abs(Z - zr), W * 0.4 * wf, fe), 0))
    convex = EDGE * smooth(0.72, 0.95, AO)
    wear = np.clip(convex * 5.0, 0, 1) * (0.3 + 0.7 * smooth(0.45, 0.62, fbm(P, 40.0, 77, 2)))
    grime = np.clip(1.3 * (1 - AO) + 0.25 * (n1 - 0.5), 0, 1) * 0.8
    return dict(valid=valid, vi=vi, col=col, ink=ink, acc=acc, wear=wear, grime=grime, ao=AO, dens=dens, ID=ID, P=P, Nn=Nn)


def compose(obj, n, L, edge_mask, wear_col, ao_strength=0.6, grime_col=(0.40, 0.30, 0.18), grime_strength=0.75):
    """Layer order: base -> accents -> wear -> grime -> AO -> ink (always on top). Returns D and Detail (HxWx3 sRGB)."""
    vi, valid = L["vi"], L["valid"]
    col = L["col"].copy()
    for c_, k_ in L["acc"]:
        col = col + (k_ - col) * np.clip(c_, 0, 1)[:, None]
    # hard-edge ink raster (texture space), sampled at the valid texels
    ed = edge_mask.ravel()[vi]
    inkc = np.maximum(L["ink"], ed)
    col = col + (np.asarray(wear_col, np.float32) - col) * (np.clip(L["wear"], 0, 1) * 0.8)[:, None]
    gc = np.asarray(grime_col, np.float32)
    col = col * (1 - L["grime"][:, None] * grime_strength * (1 - gc))
    col = col * (1 - ao_strength + ao_strength * L["ao"])[:, None]
    # ink: slightly warm where it overlays orange so it never looks pure black
    col = col + (INK[None, :] - col) * np.clip(inkc, 0, 1)[:, None]
    img = np.zeros((n * n, 3), np.float32)
    img[vi] = np.clip(col, 0, 1)
    img = img.reshape(n, n, 3)
    return img


def save_png(name, arr, n):
    im = bpy.data.images.new(name, n, n, alpha=False)
    im.colorspace_settings.name = "sRGB"
    rgba = np.ones((n, n, 4), np.float32)
    rgba[..., :3] = np.clip(arr, 0, 1)
    im.pixels.foreach_set(rgba.ravel())
    im.filepath_raw = os.path.join(TEX_DIR, name + ".png")
    im.file_format = "PNG"
    im.save()
    print("STUDIO: wrote", im.filepath_raw)
    return im


def main():
    g = runpy.run_path(os.path.join(HERE, "SM_CrustBucket.py"))
    objs = {o.name: o for o in bpy.data.objects}
    # keep the dome and Pip out of the bakes' way (glass would speckle the AO); Pip stays for cockpit AO on the hull
    for key, painter, wearcol in (("SM_CrustBucket_Hull", paint_hull, (1.0, 0.86, 0.52)),
                                  ("SM_CrustBucket_Topper", paint_topper, (1.0, 0.93, 0.62))):
        obj = objs[key]
        n = RES[key]
        unwrap(obj)
        for o in bpy.data.objects:
            o.hide_render = o.name in ("SM_CrustBucket_Dome",) or (key == "SM_CrustBucket_Topper" and o is not obj and o.name != "SM_CrustBucket_Dome")
        M = bake_maps(obj, n)
        for o in bpy.data.objects:
            o.hide_render = False
        # AO is noisy at this sample count; light masked blur on the valid texels
        valid = M["id"] > 0.5
        M["ao"] = blur(M["ao"], valid.astype(np.float32), 1)
        L = painter(g, obj, M, n)
        edge_mask = raster_edges(obj, n, INK_W[key] * L["dens"])
        D = compose(obj, n, L, edge_mask, wearcol)
        # multiply map: painted result relative to the flat slot colour (wear brightens -> clipped away at 1.0)
        vi = L["vi"]
        flat = np.zeros((n * n, 3), np.float32)
        flat[vi] = srgb_slot_colors(obj)[L["ID"]]
        Dflat = D.reshape(-1, 3)
        Det = np.clip(Dflat / np.maximum(flat, 0.04), 0, 1)
        Det = Det.reshape(n, n, 3)
        vmask = valid
        D = dilate(D, vmask, 16)
        Det = dilate(Det, vmask, 16)
        base_name = key.replace("SM_", "T_")
        save_png(base_name + "_D", D, n)
        save_png(base_name + "_Detail", Det, n)
        np.save(os.path.join(HERE, "..", "..", "work", "T-144", f"{key}_valid.npy"), vmask) if os.path.isdir(
            os.path.join(HERE, "..", "..", "work", "T-144")) else None
        print(f"STUDIO: {key} {n}x{n} textures written (tris={sum(len(p.vertices) - 2 for p in obj.data.polygons)})")
    for o in bpy.data.objects:
        if o.type == "MESH":
            o.select_set(False)
    # drop the temporary bake images/materials so the saved .blend is clean
    for m in list(bpy.data.materials):
        if m.name.startswith("tmp_"):
            bpy.data.materials.remove(m)
    for im in list(bpy.data.images):
        if im.name.startswith("bk_"):
            bpy.data.images.remove(im)


main()
