"""T-121: dresses a built tunnel with the T-120 art kit: sky dome, glass shell slices, sign kit along the walls, and the outside landmark.
Used by build_t2_tunnel_greybox.py and build_m3_tunnels.py after track.rebuild(). Deterministic (seeded random.Random per tunnel) and idempotent: both build scripts destroy
every actor of the level first, so a re-run produces the same actors.
Signs are instanced (one ATunnelDressing actor, one instanced component per kit mesh) and every candidate is checked here against the same rules Test.M3Dress checks:
outside the flight corridor (five lane centres + ship radius + camera swing / height + clearance) and hugging the wall.
"""
import math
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
SIGNS_PER_100M = 11.0      # target density (test minimum is 5)
KIT_R = 6000.0             # SM_Tunnel_Shell reference radius
MOUNT = 0.975              # sign mount radius as a share of the tube radius
CULL_END_CM = 90000.0
BILLBOARDS = ["SM_Billboard_Plorzod_A", "SM_Billboard_Plorzod_B", "SM_Billboard_Plorzod_C"]
WEIGHTS = [("SM_Sign_Banner_A", 2), ("SM_Sign_Banner_B", 2), ("SM_Sign_Banner_C", 2), ("SM_Sign_Shop_A", 2), ("SM_Sign_Shop_B", 2), ("SM_Sign_Shop_C", 2),
           ("SM_Sign_Star", 2), ("SM_Billboard_Plorzod_A", 1.2), ("SM_Billboard_Plorzod_B", 1.2), ("SM_Billboard_Plorzod_C", 1.2), ("SM_Kiosk", 0.8)]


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
def ensure_instancing_usage():
    """The toon masters must be flagged 'Used with Instanced Static Meshes', or the instanced signs render black."""
    for path in (CEL, CEL + "_Glass"):
        m = unreal.load_asset(path)
        if m is not None:
            MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
            MEL.recompile_material(m)
            EAL.save_asset(path)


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
    EAL.save_asset(glass_path)
    EAL.save_asset(seam_path)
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
    EAL.save_asset(path)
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


def sign_transform(T, kit, name, d, theta, tilt):
    """Placement of a sign on the wall at ring angle theta (0 = right wall, 90 degrees = ceiling), face turned inward and a little toward the oncoming ship."""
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
        lx = hi[0] if i & 1 else lo[0]
        ly = hi[1] if i & 2 else lo[1]
        lz = hi[2] if i & 4 else lo[2]
        corners.append(add(pos, add(add(mul(x, lx), mul(y, ly)), mul(z, lz))))
    ctr = add(pos, add(add(mul(x, (lo[0] + hi[0]) / 2), mul(y, (lo[1] + hi[1]) / 2)), mul(z, (lo[2] + hi[2]) / 2)))
    reach = max(length(sub(p, ctr)) for p in corners)
    return pos, (x, y, z), corners, ctr, reach, (hi[0] - lo[0], hi[2] - lo[2])


REJ = {"wall": 0, "overlap": 0, "corridor": 0, "ok": 0}


def try_sign(T, kit, name, d, theta, tilt, placed):
    pos, (x, y, z), corners, ctr, reach, (w, h) = sign_transform(T, kit, name, d, theta, tilt)
    k = T.idx(T.near(ctr))
    c, f, r, u, R, _ = T.fr[k]
    for p in corners:   # hugging the wall: nothing pokes out through the shell
        rel = sub(p, c)
        if length(sub(rel, mul(f, dot(rel, f)))) > R + 260.0:
            REJ["wall"] += 1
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
    return unreal.Transform(vec(pos), rot, unreal.Vector(1, 1, 1)), (ctr, rad), (x, y, z), rot


def place_signs(T, kit, key):
    rng = random.Random(SEEDS[key])
    L = T.L
    want = int(L / 10000.0 * SIGNS_PER_100M)
    placed, out = {}, {}
    state = {"count": 0, "mism": 0}

    def commit(name, res, d):
        xform, cr, axes, rot = res
        placed.setdefault(int(d // 2500), []).append(cr)
        out.setdefault(name, []).append(xform)
        state["count"] += 1
        if length(sub(tup(rot.get_forward_vector()), axes[0])) > 0.01:
            state["mism"] += 1

    # arrows on the bends: the outer wall, facing the lanes, every 45 m while the tunnel is turning
    arrows = 0
    d = 2000.0
    while d < L - 2000.0:
        k = T.idx(d)
        turn = dot(sub(T.fr[T.idx(d + 1500)][1], T.fr[T.idx(d - 1500)][1]), T.fr[k][2])   # > 0: turning right
        if abs(turn) > 0.03:
            name = "SM_Sign_Arrow_R" if turn > 0 else "SM_Sign_Arrow_L"
            if abs(turn) > 0.14:
                name = "SM_Sign_Arrow_Bent"
            base = math.pi if turn > 0 else 0.0   # outer wall
            for off in (0.0, 0.35, -0.35, 0.7, -0.7):
                th = base + off * (1 if rng.random() < 0.5 else -1)
                dd = d + rng.uniform(-400, 400)
                res = try_sign(T, kit, name, dd, th, rng.uniform(0.1, 0.4), placed)
                if res:
                    commit(name, res, dd)
                    arrows += 1
                    break
        d += 4500.0
    names = [n for n, _ in WEIGHTS]
    wts = [w for _, w in WEIGHTS]
    for slot in range(want):   # one stratum of the spline per sign, a few attempts each, so the density is even
        for _attempt in range(8):
            d = (slot + rng.random()) * L / want
            theta = rng.uniform(-math.pi, math.pi)
            if -2.2 < theta < -0.95:   # not on the road
                continue
            name = rng.choices(names, wts)[0]
            res = try_sign(T, kit, name, d, theta, rng.uniform(0.0, 0.5), placed)
            if res:
                commit(name, res, d)
                break
    # make sure every billboard design and the kiosk show up at least a few times
    for name in BILLBOARDS + ["SM_Kiosk"]:
        need = 3 - len(out.get(name, []))
        for _ in range(max(0, need) * 40):
            if need <= 0:
                break
            d = rng.uniform(1500, L - 1500)
            res = try_sign(T, kit, name, d, rng.choice([0.0, math.pi, 0.5, math.pi - 0.5]) + rng.uniform(-0.2, 0.2), rng.uniform(0.0, 0.5), placed)
            if res:
                commit(name, res, d)
                need -= 1
    n = state["count"]
    unreal.log(f"M3 dress rejects {REJ}")
    unreal.log(f"M3 dress {key}: {n} signs ({arrows} arrows) in {L / 100:.0f} m = {n / (L / 10000.0):.1f} per 100 m; axis mismatches {state['mism']}; "
               + ", ".join(f"{k.replace('SM_', '')}:{len(v)}" for k, v in sorted(out.items())))
    return out


# ------------------------------------------------------------------ shell, sky, landmarks
def shell_transforms(T, kit):
    _m, (lo, hi) = kit.get("SM_Tunnel_Shell")
    bc = ((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2)
    out = []
    for j in range(int(math.ceil(T.L / 3000.0))):
        d = min(1500.0 + 3000.0 * j, T.L)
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


def landmark_plorzod(pts):
    """Plorzod's planet: a big cheese-yellow ball with pepperoni dots and a grin of teeth on the side that faces the tunnel."""
    cheese = cel_instance("MI_M3_LM_Cheese", "#F2C14E")
    pep = cel_instance("MI_M3_LM_Pepperoni", "#C2352B")
    teeth = cel_instance("MI_M3_LM_Teeth", "#FFF3D6")
    R = 20000.0
    pos = away_from_path(pts, 0.5, 1, R, 12000.0)
    sphere_actor("Landmark_Plorzod", "Landmark_Plorzod", pos, R, cheese)
    near = min(pts, key=lambda c: math.dist(pos, c))
    toward = norm(sub(near, pos))
    side = norm(cross(toward, (0, 0, 1)))
    for k, (a, b, r) in enumerate([(-0.45, 0.45, 2600), (0.5, 0.5, 3000), (-0.1, 0.1, 2200), (0.35, -0.25, 2800), (-0.5, -0.35, 2400)]):
        p = add(pos, mul(norm(add(add(toward, mul(side, a)), (0, 0, b))), R * 0.985))
        sphere_actor(f"Landmark_Plorzod_Dot_{k}", "Landmark_Plorzod", p, r, pep, scale3=(r / 50.0, r / 50.0, r / 50.0 * 0.25))
    for k in range(7):
        a = (k - 3) * 0.17
        p = add(pos, mul(norm(add(add(toward, mul(side, a)), (0, 0, -0.35 - 0.02 * abs(k - 3)))), R * 0.99))
        sphere_actor(f"Landmark_Plorzod_Tooth_{k}", "Landmark_Plorzod", p, 1300, teeth)
    return pos


def landmark_redgas(pts):
    """Red Gas: a cluster of big red and orange cel spheres (glowing) on one side of the Sauce tunnel."""
    cols = [cel_instance("MI_M3_LM_GasRed", "#D12B1E", "#FF3A1F", 0.8), cel_instance("MI_M3_LM_GasOrange", "#F26A1B", "#FF8A2A", 0.8), cel_instance("MI_M3_LM_GasDeep", "#9E1C14", "#C42418", 0.6)]
    centre = away_from_path(pts, 0.42, 1, 15000.0, 15000.0)
    sphere_actor("Landmark_RedGas", "Landmark_RedGas", centre, 15000.0, cols[0])
    rng = random.Random(77)
    for k in range(9):
        r = rng.uniform(6000.0, 12000.0)
        ang = rng.uniform(0, 2 * math.pi)
        p = (centre[0] + math.cos(ang) * 17000.0 * rng.uniform(0.7, 1.3), centre[1] + math.sin(ang) * 17000.0 * rng.uniform(0.7, 1.3), centre[2] + rng.uniform(-9000.0, 9000.0))
        if min(math.dist(p, c) for c in pts) < r + 7500.0 + 8000.0:
            continue
        sphere_actor(f"Landmark_RedGas_Puff_{k}", "Landmark_RedGas", p, r, cols[1 + k % 2])
    return centre


def landmark_ringed_giant(pts):
    """Ringed Giant: banded planet on the coil axis, a flat ring disc and a few rocks (the older GasGiant / RingDisc shapes stay as the bulk of the ring)."""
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
    R = max(6000.0, min(26000.0, (min(rad) - 7500.0 - 6000.0) / 1.8))   # the ring (1.8 R) stays clear of the tube too
    cream = cel_instance("MI_M3_LM_GiantCream", "#EBCB9A")
    tan = cel_instance("MI_M3_LM_GiantTan", "#C98B52")
    rust = cel_instance("MI_M3_LM_GiantRust", "#9C5A3A")
    ringmat = cel_instance("MI_M3_LM_Ring", "#F2D9A0")
    rock = cel_instance("MI_M3_LM_Rock", "#8A7767")
    sphere_actor("Landmark_RingedGiant", "Landmark_RingedGiant", (cx, cy, plane_z), R, cream)
    for k, (dz, m) in enumerate([(0.45, tan), (-0.1, rust), (-0.5, tan)]):   # latitude bands: thin flattened shells a hair wider than the ball
        rr = R * math.sqrt(max(0.05, 1.0 - dz * dz)) * 1.004
        sphere_actor(f"Landmark_RingedGiant_Band_{k}", "Landmark_RingedGiant", (cx, cy, plane_z + dz * R), rr, m, scale3=(rr / 50.0, rr / 50.0, R * 0.17 / 50.0))
    sphere_actor("Landmark_RingedGiant_Ring", "Landmark_RingedGiant", (cx, cy, plane_z), R * 1.8, ringmat, flat=R * 0.02)
    rng = random.Random(91)
    placed = 0
    for _ in range(200):
        if placed >= 8:
            break
        a = rng.uniform(0, 2 * math.pi)
        rr = rng.uniform(R * 1.25, R * 1.7)
        p = (cx + math.cos(a) * rr, cy + math.sin(a) * rr, plane_z + rng.uniform(-600, 600))
        s = rng.uniform(900, 2200)
        if min(math.dist(p, c) for c in pts) < s + 7500.0 + 3000.0:
            continue
        sphere_actor(f"Landmark_RingedGiant_Rock_{placed}", "Landmark_RingedGiant", p, s, rock)
        placed += 1
    return (cx, cy, plane_z)


def dress(track, pts, key):
    """key = t2 | sauce | rings. Call after track.rebuild() (the frame table needs the sampled spline)."""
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
    dressing.add_mesh_instances(shell_mesh, shell_transforms(T, kit), 0.0, shell_mats)
    placements = place_signs(T, kit, key)
    for name in sorted(placements):
        dressing.add_mesh_instances(kit.get(name)[0], placements[name], CULL_END_CM, [])
    lm = {"t2": landmark_plorzod, "sauce": landmark_redgas, "rings": landmark_ringed_giant}[key](pts)
    dl = track.get_closest_distance_along_tunnel(vec(lm))
    unreal.log(f"M3 dress {key}: landmark centre {tuple(round(c) for c in lm)} nearest path distance {dl / 100:.0f} m, {length(sub(lm, T.fr[T.idx(dl)][0])) / 100:.0f} m off the centre line")
