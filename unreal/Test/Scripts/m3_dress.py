"""T-121: dresses a built tunnel with the T-120 art kit: sky dome, glass shell slices, sign kit along the walls, and the outside landmark.
Used by build_t2_tunnel_greybox.py and build_m3_tunnels.py after track.rebuild(). Deterministic (seeded random.Random per tunnel) and idempotent: both build scripts destroy
every actor of the level first, so a re-run produces the same actors.
Signs are instanced (one ATunnelDressing actor, one instanced component per kit mesh) and every candidate is checked here against the same rules Test.M3Dress checks:
outside the flight corridor (five lane centres + ship radius + camera swing / height + clearance) and hugging the wall.
"""
import math
import os
import random

import unreal

M3DIR = "/Game/Art/M3"
ZDIR = "/Game/Art/T2"
CEL = "/Game/Art/CrustBucket/Materials/M_Cel"
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()

STEP = 250.0
SEEDS = {"t2": 1201, "sauce": 1202, "rings": 1203}
SIGNS_PER_100M = 6.0       # target density (T-127 rules: 4 to 8 per 100 m, in clusters with bare gaps)
BAND_DEG = 22.0            # sign centres stay within this many degrees of the horizon (side walls only; the test allows 45)
CORNER_DEG = 52.0          # and every box corner within this (the test allows 60)
BILLBOARD_SCALE = 1.5      # billboards are larger and fewer
BILLBOARD_EVERY_CM = 70000.0
CLUSTER_CM = (8000.0, 16000.0)
GAP_CM = (9000.0, 16000.0)
KIT_R = 6000.0             # SM_Tunnel_Shell reference radius
MOUNT = 0.975              # sign mount radius as a share of the tube radius
CULL_END_CM = 90000.0
BILLBOARDS = ["SM_Billboard_Plorzod_A", "SM_Billboard_Plorzod_B", "SM_Billboard_Plorzod_C"]
# T-132: sign colourways (art/reference/signs/frameB_even_mix.jpg): warm (no override) / Teal / DarkTeal / Purple, evenly mixed along the tunnel.
COLOURWAYS = ["Warm", "Teal", "DarkTeal", "Purple"]
SIGN_ROLES = ["Red", "RedDark", "Orange", "OrangeDark", "Yellow", "YellowDark", "Body", "BodyDark"]   # art/scripts/sign_variants.py
WEIGHTS = [("SM_Sign_Banner_A", 2), ("SM_Sign_Banner_B", 2), ("SM_Sign_Banner_C", 2), ("SM_Sign_Shop_A", 2), ("SM_Sign_Shop_B", 2), ("SM_Sign_Shop_C", 2),
           ("SM_Sign_Star", 2), ("SM_Kiosk", 0.8)]


# ------------------------------------------------------------------ vectors as tuples
def add(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def mul(a, s): return (a[0] * s, a[1] * s, a[2] * s)
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def length(a): return math.sqrt(dot(a, a))
def norm(a):
    l = length(a) or 1.0
    return (a[0] / l, a[1] / l, a[2] / l)
def tup(v): return (v.x, v.y, v.z)
def vec(t): return unreal.Vector(t[0], t[1], t[2])


# ------------------------------------------------------------------ materials
def save_asset(path):
    """Saves an asset unless its file is read-only (committed assets are): the in-memory edit is all a build needs, and a refused save would fail the whole run."""
    f = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()) + path.replace("/Game/", "") + ".uasset"
    if os.path.exists(f) and not os.access(f, os.W_OK):
        return
    EAL.save_asset(path)


def ensure_instancing_usage():
    """The toon masters must be flagged 'Used with Instanced Static Meshes', or the instanced signs render black."""
    for path in (CEL, CEL + "_Glass"):
        m = unreal.load_asset(path)
        if m is not None:
            MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
            MEL.recompile_material(m)
            save_asset(path)


def fix_shell_glass():
    """SM_Tunnel_Shell must read as toon and the glass must be see-through: the importer makes both slots opaque tunnel-lit instances, so re-parent the glass slot's
    instance to the translucent toon master M_Cel_Glass and the seam slot's to the opaque toon master M_Cel (Test.M3Dress.Kit wants toon masters on the shell)."""
    glass_path, seam_path = f"{M3DIR}/Materials/MI_Tun2_Glass", f"{M3DIR}/Materials/MI_Tun2_Seam"
    glass, seam = unreal.load_asset(glass_path), unreal.load_asset(seam_path)
    cel, cel_glass = unreal.load_asset(CEL), unreal.load_asset(CEL + "_Glass")
    if not (glass and seam and cel and cel_glass):
        unreal.log_warning("m3_dress: shell materials missing")
        return None
    seam_col = hexcol("#7C8742")   # the kit's olive seam lines
    MEL.set_material_instance_parent(seam, cel)
    MEL.set_material_instance_vector_parameter_value(seam, "BaseColor", seam_col)
    MEL.set_material_instance_vector_parameter_value(seam, "EmissiveColor", unreal.LinearColor(0, 0, 0, 1))
    MEL.set_material_instance_scalar_parameter_value(seam, "EmissiveStrength", 0.0)
    MEL.set_material_instance_parent(glass, cel_glass)
    MEL.set_material_instance_vector_parameter_value(glass, "BaseColor", hexcol("#BFE9E4"))
    MEL.set_material_instance_scalar_parameter_value(glass, "Opacity", 0.14)
    save_asset(glass_path)
    save_asset(seam_path)
    return glass


def hexcol(h):
    h = h.lstrip("#")
    r, g, b = (int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4))
    lin = lambda c: ((c + 0.055) / 1.055) ** 2.4 if c > 0.04045 else c / 12.92
    return unreal.LinearColor(lin(r), lin(g), lin(b), 1.0)


def cel_instance(name, base_hex, emissive_hex=None, strength=0.0):
    """Opaque toon instance of M_Cel (the sign kit's master) for the placeholder landmarks."""
    path = f"{M3DIR}/Materials/{name}"
    mi = unreal.load_asset(path) if EAL.does_asset_exist(path) else AT.create_asset(name, f"{M3DIR}/Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, unreal.load_asset(CEL))
    MEL.set_material_instance_vector_parameter_value(mi, "BaseColor", hexcol(base_hex))
    MEL.set_material_instance_vector_parameter_value(mi, "EmissiveColor", hexcol(emissive_hex or "#000000"))
    MEL.set_material_instance_scalar_parameter_value(mi, "EmissiveStrength", strength)
    save_asset(path)
    return mi


# ------------------------------------------------------------------ the tunnel frame table
class Table:
    def __init__(self, track):
        self.track = track
        self.L = track.get_length_cm()
        self.n = int(self.L // STEP) + 2
        pawn = unreal.get_default_object(unreal.CrustBucketPawn)
        swing = pawn.get_editor_property("camera_swing_out")
        height = pawn.get_editor_property("camera_height_cm")
        slack = 160.0 + 100.0 + 60.0   # ship radius + the test's clearance + my own safety
        lat, up, down = slack + swing, slack + height, slack
        self.fr = []
        lanes = [unreal.TunnelLane.CENTRE, unreal.TunnelLane.LEFT, unreal.TunnelLane.RIGHT, unreal.TunnelLane.TOP, unreal.TunnelLane.BOTTOM]
        for k in range(self.n):
            d = min(k * STEP, self.L)
            c, f, r, u = (tup(x) for x in track.get_frame_vectors_at(d))
            rel = [sub(tup(track.get_lane_position(l, d)), c) for l in lanes]
            ls = [dot(p, r) for p in rel]
            us = [dot(p, u) for p in rel]
            rect = (min(ls) - lat, max(ls) + lat, min(us) - down, max(us) + up)
            self.fr.append((c, f, r, u, track.get_radius_at(d), rect))

    def idx(self, d):
        return max(0, min(self.n - 1, int(round(d / STEP))))

    def near(self, p):
        return self.track.get_closest_distance_along_tunnel(vec(p))

    def hits_corridor(self, corners, centre, reach):
        dc = self.near(centre)
        for k in range(max(0, int((dc - reach) / STEP)), min(self.n - 1, int((dc + reach) / STEP) + 1) + 1):
            c, f, r, u, _R, (a, b, lo, hi) = self.fr[k]
            xs, ls, us = [], [], []
            for p in corners:
                rel = sub(p, c)
                xs.append(dot(rel, f)); ls.append(dot(rel, r)); us.append(dot(rel, u))
            if min(xs) <= STEP and max(xs) >= -STEP and max(ls) >= a and min(ls) <= b and max(us) >= lo and min(us) <= hi:
                return True
        return False


# ------------------------------------------------------------------ the sign kit
class Kit:
    def __init__(self):
        self.mesh, self.box = {}, {}

    def get(self, name):
        if name not in self.mesh:
            m = unreal.load_asset(f"{M3DIR}/{name}")
            if m is None:
                raise RuntimeError(f"{name} is not imported: run unreal/Test/Scripts/import_m3_art.py first")
            bb = m.get_bounding_box()
            self.mesh[name] = m
            self.box[name] = (tup(bb.min), tup(bb.max))
        return self.mesh[name], self.box[name]


def sign_transform(T, kit, name, d, theta, tilt, sc=1.0):
    """Placement of a sign on the wall at ring angle theta (0 = right wall, pi = left wall), face turned inward and a little toward the oncoming ship, scaled by sc."""
    _m, (lo, hi) = kit.get(name)
    c, f, r, u, R, _rect = T.fr[T.idx(d)]
    ct, st = math.cos(theta), math.sin(theta)
    rhat = add(mul(r, ct), mul(u, st))
    that = add(mul(r, -st), mul(u, ct))
    zdir = that if dot(that, u) >= 0 else mul(that, -1)
    y = norm(add(mul(rhat, math.cos(tilt)), mul(f, math.sin(tilt))))   # local +Y points at the wall: the FBX signs extend toward -Y, their face looks inward
    z = norm(sub(zdir, mul(y, dot(zdir, y))))
    x = cross(y, z)
    pos = add(c, mul(rhat, R * MOUNT))
    corners = []
    for i in range(8):
        lx = (hi[0] if i & 1 else lo[0]) * sc
        ly = (hi[1] if i & 2 else lo[1]) * sc
        lz = (hi[2] if i & 4 else lo[2]) * sc
        corners.append(add(pos, add(add(mul(x, lx), mul(y, ly)), mul(z, lz))))
    ctr = add(pos, add(add(mul(x, (lo[0] + hi[0]) / 2 * sc), mul(y, (lo[1] + hi[1]) / 2 * sc)), mul(z, (lo[2] + hi[2]) / 2 * sc)))
    reach = max(length(sub(p, ctr)) for p in corners)
    return pos, (x, y, z), corners, ctr, reach, ((hi[0] - lo[0]) * sc, (hi[2] - lo[2]) * sc)


REJ = {"wall": 0, "overlap": 0, "corridor": 0, "band": 0, "ok": 0}


def elevation_deg(T, p):
    """The test's band measure: atan2(up, |right|) of a point in the tunnel frame at its nearest distance, in degrees."""
    k = T.idx(T.near(p))
    c, f, r, u, _R, _ = T.fr[k]
    rel = sub(p, c)
    return math.degrees(math.atan2(dot(rel, u), abs(dot(rel, r))))


def try_sign(T, kit, name, d, theta, tilt, placed, sc=1.0):
    pos, (x, y, z), corners, ctr, reach, (w, h) = sign_transform(T, kit, name, d, theta, tilt, sc)
    k = T.idx(T.near(ctr))
    c, f, r, u, R, _ = T.fr[k]
    for p in corners:   # hugging the wall: nothing pokes out through the shell
        rel = sub(p, c)
        if length(sub(rel, mul(f, dot(rel, f)))) > R + 260.0:
            REJ["wall"] += 1
            return None
    if abs(elevation_deg(T, ctr)) > BAND_DEG or any(abs(elevation_deg(T, p)) > CORNER_DEG for p in corners) or dot(z, u) < 0.7:   # side walls only, upright
        REJ["band"] += 1
        return None
    rad = 0.5 * max(w, h) * 0.8
    b = int(d // 2500)
    for (pc, pr) in placed.get(b, []) + placed.get(b - 1, []) + placed.get(b + 1, []):
        if length(sub(ctr, pc)) < (rad + pr) * 0.9:
            REJ["overlap"] += 1
            return None
    if T.hits_corridor(corners, ctr, reach):
        REJ["corridor"] += 1
        return None
    REJ["ok"] += 1
    rot = unreal.MathLibrary.make_rot_from_yz(vec(y), vec(z))
    return unreal.Transform(vec(pos), rot, unreal.Vector(sc, sc, sc)), (ctr, rad), (x, y, z), rot


def wall_theta(side, elev_deg):
    """Ring angle for the right (+1) or left (-1) wall at an elevation above the horizon."""
    e = math.radians(elev_deg)
    return e if side > 0 else math.pi - e


def _generate(T, kit, key, spacing, zone_list):
    rng = random.Random(SEEDS[key])
    L = T.L
    placed, out = {}, {}
    state = {"count": 0, "mism": 0, "boards": 0, "arrows": 0, "seq": []}
    names = [n for n, _ in WEIGHTS]
    wts = [w for _, w in WEIGHTS]

    def zoned(d, side):
        return any(a <= d <= b and (zs == 0.0 or zs == side) for a, b, zs in zone_list)

    def commit(name, res, d):
        xform, cr, axes, rot = res
        placed.setdefault(int(d // 2500), []).append(cr)
        out.setdefault(name, []).append(xform)
        state["seq"].append((name, len(out[name]) - 1))   # generation order = along the tunnel
        state["count"] += 1
        if length(sub(tup(rot.get_forward_vector()), axes[0])) > 0.01:
            state["mism"] += 1

    d = rng.uniform(5000.0, 12000.0)
    side = 1.0 if rng.random() < 0.5 else -1.0
    while d < L - 8000.0:   # a cluster of signs along the side walls, then a bare stretch
        end = min(L - 6000.0, d + rng.uniform(*CLUSTER_CM))
        first = True
        while d < end:
            side = -side if rng.random() < 0.7 else side
            if zoned(d, side):
                d += spacing
                continue
            turn = dot(sub(T.fr[T.idx(d + 1500)][1], T.fr[T.idx(d - 1500)][1]), T.fr[T.idx(d)][2])   # > 0: turning right
            board = first and d > state["boards"] * BILLBOARD_EVERY_CM - 30000.0
            for _attempt in range(6):
                th = wall_theta(side, rng.uniform(-BAND_DEG, BAND_DEG) * 0.8)
                tilt = rng.uniform(0.0, 0.5)
                if board:
                    name, sc = rng.choice(BILLBOARDS), BILLBOARD_SCALE
                elif abs(turn) > 0.03 and (side > 0) == (turn < 0) and rng.random() < 0.5:   # arrows face the outside of a bend
                    name, sc = ("SM_Sign_Arrow_Bent" if abs(turn) > 0.14 else ("SM_Sign_Arrow_R" if turn > 0 else "SM_Sign_Arrow_L")), 1.0
                else:
                    name, sc = rng.choices(names, wts)[0], 1.0
                res = try_sign(T, kit, name, d, th, tilt, placed, sc)
                if res:
                    commit(name, res, d)
                    if board:
                        state["boards"] += 1
                    if name.startswith("SM_Sign_Arrow"):
                        state["arrows"] += 1
                    first = False
                    break
            d += spacing * rng.uniform(0.6, 1.4)
        d = end + rng.uniform(*GAP_CM)
    return out, state


def assign_colourways(out, seq, key):
    """Splits the placements by colourway: {(mesh name, colourway): [transforms]}. Billboards stay Warm (the pizza colours). The other signs take the colourways in
    seeded shuffled rounds of four along the tunnel, so each is about a quarter and the mix is even with no long runs."""
    rng = random.Random(SEEDS[key] + 7000)
    by_cw, rnd, last = {}, [], None
    for name, i in seq:
        if name in BILLBOARDS:
            cw = "Warm"
        else:
            if not rnd:
                rnd = list(COLOURWAYS)
                rng.shuffle(rnd)
                if rnd[0] == last:   # no same colourway twice in a row across rounds
                    rnd.append(rnd.pop(0))
            cw = rnd.pop(0)
            last = cw
        by_cw.setdefault((name, cw), []).append(out[name][i])
    counts = {c: sum(len(v) for (n, k), v in by_cw.items() if k == c and n not in BILLBOARDS) for c in COLOURWAYS}
    unreal.log(f"M3 dress {key}: sign colourways {counts}")
    return by_cw


def sign_materials(mesh, colourway):
    """Material overrides for one sign mesh and colourway: only the 8 role slots M_Sign_<Role> take MI_Sign_<Colourway>_<Role>; Warm overrides nothing."""
    if colourway == "Warm":
        return []
    mats = []
    for sm in mesh.static_materials:
        slot = str(sm.material_slot_name)
        role = slot[len("M_Sign_"):] if slot.startswith("M_Sign_") else ""
        inst = unreal.load_asset(f"{M3DIR}/Materials/MI_Sign_{colourway}_{role}") if role in SIGN_ROLES else None
        mats.append(inst)
    return mats


def place_signs(T, kit, key, zone_list=()):
    L = T.L
    spacing = 1000.0
    for _ in range(8):   # tune the in-cluster spacing so the whole-tunnel density lands near the target
        for k in REJ:
            REJ[k] = 0
        out, state = _generate(T, kit, key, spacing, zone_list)
        per100 = state["count"] / (L / 10000.0)
        if 5.4 <= per100 <= 6.8:
            break
        spacing = max(300.0, min(4000.0, spacing * per100 / SIGNS_PER_100M))
    unreal.log(f"M3 dress rejects {REJ}")
    unreal.log(f"M3 dress {key}: {state['count']} signs ({state['arrows']} arrows, {state['boards']} billboards) in {L / 100:.0f} m = {per100:.1f} per 100 m; axis mismatches {state['mism']}; "
               + ", ".join(f"{k.replace('SM_', '')}:{len(v)}" for k, v in sorted(out.items())))
    return assign_colourways(out, state["seq"], key)


# ------------------------------------------------------------------ shell, sky, landmarks
def shell_transforms(T, kit, gaps=()):
    _m, (lo, hi) = kit.get("SM_Tunnel_Shell")
    bc = ((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2)
    out = []
    for j in range(int(math.ceil(T.L / 3000.0))):
        d = min(1500.0 + 3000.0 * j, T.L)
        if any(abs(d - g) < 4700.0 for g in gaps):   # the gap where a side tube joins the shell
            continue
        c, f, r, u, R, _ = T.fr[T.idx(d)]
        s = R / KIT_R
        x = cross(f, u)
        loc = sub(c, add(add(mul(x, bc[0] * s), mul(f, bc[1])), mul(u, bc[2] * s)))
        rot = unreal.MathLibrary.make_rot_from_yz(vec(f), vec(u))
        out.append(unreal.Transform(vec(loc), rot, unreal.Vector(s, 1.0, s)))
    return out


def no_collision(comp):
    comp.set_collision_profile_name("NoCollision")
    comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    comp.set_editor_property("generate_overlap_events", False)
    comp.set_cast_shadow(False)
    comp.set_render_custom_depth(False)


def place_sky(pts, kit):
    mesh, (lo, hi) = kit.get("SM_Sky_Dome")
    lo_p = (min(p[0] for p in pts), min(p[1] for p in pts), min(p[2] for p in pts))
    hi_p = (max(p[0] for p in pts), max(p[1] for p in pts), max(p[2] for p in pts))
    ctr = mul(add(lo_p, hi_p), 0.5)
    ext = max(length(sub(p, ctr)) for p in pts) + 15000.0
    radius = (hi[0] - lo[0]) / 2.0
    scale = max(1.0, ext / (radius * 0.97))
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, vec(ctr), unreal.Rotator(0, 0, 0))
    a.set_actor_label("SkyDome")
    a.static_mesh_component.set_static_mesh(mesh)
    a.set_actor_scale3d(unreal.Vector(scale, scale, scale))
    no_collision(a.static_mesh_component)
    unreal.log(f"M3 dress: sky dome scale {scale:.2f}, radius {radius * scale / 100:.0f} m")
    return ctr


def sphere_actor(label, tag, loc, radius, mat, flat=None, scale3=None):
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, vec(loc), unreal.Rotator(0, 0, 0))
    a.set_actor_label(label)
    if tag:
        a.tags = [tag]
    c = a.static_mesh_component
    c.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Sphere"))
    s = radius / 50.0
    a.set_actor_scale3d(unreal.Vector(*(scale3 if scale3 else (s, s, (flat / 100.0) if flat else s))))
    c.set_material(0, mat)
    no_collision(c)
    return a


def away_from_path(pts, frac, side, radius, extra):
    """A point beside the path at fraction frac (side = +1 left, -1 right of the heading), clear of every control point by radius + extra."""
    i = max(1, min(len(pts) - 2, int(frac * (len(pts) - 1))))
    p, q = pts[i], pts[i + 1]
    ang = math.atan2(q[1] - p[1], q[0] - p[0]) + side * math.pi / 2
    dist = 8000.0 + radius
    while True:
        pos = (p[0] + math.cos(ang) * dist, p[1] + math.sin(ang) * dist, p[2] + 3000.0)
        if min(math.dist(pos, c) for c in pts) > radius + 7500.0 + extra:
            return pos
        dist += 2000.0


def mesh_actor(label, tag, mesh_name, loc, radius_cm, kit, toward=None):
    """T-126: a final landmark mesh. The artist's meshes are 1 m across (bounding radius about 50 cm): scale = Radius_cm / 50. toward = a point the mesh's +Y (its face / front) turns to."""
    mesh, _b = kit.get(mesh_name)
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, vec(loc), unreal.Rotator(0, 0, 0))
    a.set_actor_label(label)
    a.tags = [tag]
    c = a.static_mesh_component
    c.set_static_mesh(mesh)
    if toward is not None:
        y = norm(sub(toward, loc))
        z = norm(sub((0, 0, 1), mul(y, y[2])))
        a.set_actor_rotation(unreal.MathLibrary.make_rot_from_yz(vec(y), vec(z)), False)
    s = radius_cm / 50.0
    a.set_actor_scale3d(unreal.Vector(s, s, s))
    no_collision(c)
    return a


def landmark_plorzod(pts, kit):
    """Plorzod's island with his shop and mascot sign, big beside the tunnel, its front turned to the nearest part of the path."""
    R = 26000.0
    pos = away_from_path(pts, 0.5, 1, R, 5000.0)
    near = min(pts, key=lambda c: math.dist(pos, c))
    mesh_actor("Landmark_Plorzod", "Landmark_Plorzod", "SM_Landmark_Plorzod", pos, R, kit, toward=near)
    return pos


def landmark_redgas(pts, kit):
    """Red Gas: one huge cloud beside the Sauce tunnel and a few more, smaller, drifting along it."""
    centre = away_from_path(pts, 0.42, 1, 24000.0, 6000.0)
    mesh_actor("Landmark_RedGas", "Landmark_RedGas", "SM_Landmark_RedGas", centre, 24000.0, kit, toward=min(pts, key=lambda c: math.dist(centre, c)))
    for k, (frac, side, radius) in enumerate([(0.12, -1, 15000.0), (0.72, -1, 17000.0), (0.9, 1, 14000.0)]):
        p = away_from_path(pts, frac, side, radius, 5000.0)
        mesh_actor(f"Landmark_RedGas_Cloud_{k}", "Landmark_RedGas", "SM_Landmark_RedGas", p, radius, kit, toward=min(pts, key=lambda c: math.dist(p, c)))
    return centre


def landmark_ringed_giant(pts, kit):
    """Ringed Giant on the coil axis: the tunnel coils round it. Body radius R, the rings reach 2.7 R: as big as the coil allows, so it reads big through the glass."""
    n = len(pts)
    plane_z = pts[int(0.45 * (n - 1))][2]
    centres = []
    for i in range(12, 82):
        h = math.atan2(pts[i + 1][1] - pts[i][1], pts[i + 1][0] - pts[i][0])
        h2 = math.atan2(pts[i + 2][1] - pts[i + 1][1], pts[i + 2][0] - pts[i + 1][0])
        dh = (h2 - h + math.pi) % (2.0 * math.pi) - math.pi
        r = 10000.0 / dh
        centres.append((pts[i][0] - math.sin(h) * r, pts[i][1] + math.cos(h) * r))
    cx = sum(c[0] for c in centres) / len(centres)
    cy = sum(c[1] for c in centres) / len(centres)
    rad = [math.hypot(p[0] - cx, p[1] - cy) for p in pts[12:82]]
    R = max(6000.0, min(26000.0, (min(rad) - 7500.0 + 2000.0) / 2.7))   # the outer ring edge just brushes the tube's near side where the tunnel dives through the ring plane (the design: ring-shadow pinches)
    mesh_actor("Landmark_RingedGiant", "Landmark_RingedGiant", "SM_Landmark_RingedGiant", (cx, cy, plane_z), R, kit)
    unreal.log(f"M3 dress rings: giant body radius {R:.0f} cm, ring reach {R * 2.7:.0f} cm, nearest path {min(rad):.0f} cm")
    return (cx, cy, plane_z)


def dress(track, pts, key):
    """key = t2 | sauce | rings. Call after track.rebuild() and after the encounters exist (the frame table needs the sampled spline, the set pieces need the encounters)."""
    import m3_place   # here, not at the top: m3_place imports this module
    ensure_instancing_usage()
    glass = fix_shell_glass()
    kit = Kit()
    T = Table(track)
    place_sky(pts, kit)
    dressing = eas.spawn_actor_from_class(unreal.TunnelDressing, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    dressing.set_actor_label("TunnelDressing")
    shell_mesh, _b = kit.get("SM_Tunnel_Shell")
    shell_mats = []
    for sm in shell_mesh.static_materials:
        shell_mats.append(glass if str(sm.material_slot_name) == "M_Tun2_Glass" and glass else sm.material_interface)
    gaps = m3_place.side_tube_distances(track)   # the shell has a gap where a side tube joins
    dressing.add_mesh_instances(shell_mesh, shell_transforms(T, kit, gaps), 0.0, shell_mats)
    placements = place_signs(T, kit, key, m3_place.zones(track))
    for name, colourway in sorted(placements):
        mesh = kit.get(name)[0]
        dressing.add_mesh_instances(mesh, placements[(name, colourway)], CULL_END_CM, sign_materials(mesh, colourway))
    m3_place.place_all(T, kit)
    lm = {"t2": landmark_plorzod, "sauce": landmark_redgas, "rings": landmark_ringed_giant}[key](pts, kit)
    dl = track.get_closest_distance_along_tunnel(vec(lm))
    unreal.log(f"M3 dress {key}: landmark centre {tuple(round(c) for c in lm)} nearest path distance {dl / 100:.0f} m, {length(sub(lm, T.fr[T.idx(dl)][0])) / 100:.0f} m off the centre line")
