"""Builds the two M3 greybox tunnels headless (T-102): /Game/Maps/M3_SauceNebulaBypass (Medium) and /Game/Maps/M3_PepperoniRingsLoop (Hard).
Same method as build_t2_tunnel_greybox.py: the path, traffic, gates and Enforcer encounters come from Scripts/m3_layout.py (pure Python, checked on its own);
this script turns them into a map: ATunnelTrack with the control points and radius profile, the drop ring, a PlayerStart, the galaxy skybox and the
outside landmarks as placeholder shapes (Sauce: red gas haze and puffs; Rings: a ringed gas giant, ring debris, two moons). The look materials of the
tunnel itself are the committed /Game/Art/T2 assets (build_t2_tunnel_greybox.py makes them).
Run: python tools/unreal/run_python.py unreal/Test/Scripts/build_m3_tunnels.py          (both maps)
Env: M3_ONLY=sauce|rings builds one. The map files are read-only in git: the flag is cleared before saving.
"""
import math
import os
import re
import stat
import sys

import unreal

try:
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
except NameError:
    sys.path.insert(0, os.path.join(unreal.Paths.project_dir(), "Scripts"))
import m3_layout as M
import outline_volume

ZDIR = "/Game/Art/T2"
M3DIR = "/Game/Art/M3"
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
SPHERE = unreal.load_asset("/Engine/BasicShapes/Sphere")


def hexcol(h, a=1.0):
    h = h.lstrip("#")
    r, g, b = (int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4))
    lin = lambda c: ((c + 0.055) / 1.055) ** 2.4 if c > 0.04045 else c / 12.92
    return unreal.LinearColor(lin(r), lin(g), lin(b), a)


# ------------------------------------------------------------------ placeholder landmark materials (translucent unlit, Color + Opacity)
def translucent_base():
    path = f"{M3DIR}/M_M3Translucent"
    if EAL.does_asset_exist(path):
        return unreal.load_asset(path)
    EAL.make_directory(M3DIR)
    m = AT.create_asset("M_M3Translucent", M3DIR, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    col = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -400, 0)
    col.set_editor_property("parameter_name", "Color")
    col.set_editor_property("default_value", unreal.LinearColor(1.0, 0.1, 0.05, 1.0))
    MEL.connect_material_property(col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    op = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -400, 200)
    op.set_editor_property("parameter_name", "Opacity")
    op.set_editor_property("default_value", 0.2)
    MEL.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
    MEL.recompile_material(m)
    EAL.save_asset(path)
    return m


def translucent_instance(name, hex_colour, opacity):
    path = f"{M3DIR}/{name}"
    mi = unreal.load_asset(path) if EAL.does_asset_exist(path) else AT.create_asset(name, M3DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, translucent_base())
    MEL.set_material_instance_vector_parameter_value(mi, "Color", hexcol(hex_colour))
    MEL.set_material_instance_scalar_parameter_value(mi, "Opacity", opacity)
    EAL.save_asset(path)
    return mi


# ------------------------------------------------------------------ helpers
def unlock(map_path):
    f = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()) + map_path.replace("/Game/", "") + ".umap"
    if os.path.exists(f):
        os.chmod(f, stat.S_IWRITE | stat.S_IREAD)


def spawn(cls, loc=(0, 0, 0), rot=(0, 0, 0), label=None):
    a = eas.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(rot[2], rot[1], rot[0]))
    if label:
        a.set_actor_label(label)
    return a


def shape(label, loc, radius_cm, mat, flat=None):
    """A decoration sphere (no collision), optionally flattened to a disc of the given height (cm)."""
    a = spawn(unreal.StaticMeshActor, loc, label=label)
    c = a.static_mesh_component
    c.set_static_mesh(SPHERE)
    s = radius_cm / 50.0
    a.set_actor_scale3d(unreal.Vector(s, s, (flat / 100.0) if flat else s))
    c.set_material(0, mat)
    c.set_collision_profile_name("NoCollision")
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    c.set_editor_property("generate_overlap_events", False)
    c.set_cast_shadow(False)
    return a


ENUM_T = {"SMALL_DEBRIS": unreal.TrafficType.SMALL_DEBRIS, "CIVILIAN": unreal.TrafficType.CIVILIAN, "MEDIUM_ASTEROID": unreal.TrafficType.MEDIUM_ASTEROID,
          "CARGO": unreal.TrafficType.CARGO, "LARGE_ASTEROID": unreal.TrafficType.LARGE_ASTEROID, "STAR_CRUISER": unreal.TrafficType.STAR_CRUISER,
          "ENFORCER": unreal.TrafficType.ENFORCER}
ENUM_L = {"CENTRE": unreal.TunnelLane.CENTRE, "LEFT": unreal.TunnelLane.LEFT, "RIGHT": unreal.TunnelLane.RIGHT, "TOP": unreal.TunnelLane.TOP, "BOTTOM": unreal.TunnelLane.BOTTOM}


def make_placement(it):
    p = unreal.TunnelTrafficPlacement()
    p.set_editor_property("type", ENUM_T[it["type"]])
    p.set_editor_property("distance_cm", it["d"])
    p.set_editor_property("lane", ENUM_L[it["lane"]])
    p.set_editor_property("speed_cm_per_sec", it["speed"])
    p.set_editor_property("drift_amplitude_cm", it["amp"])
    p.set_editor_property("drift_period_sec", 5.0)
    p.set_editor_property("drift_dir", unreal.Vector2D(1.0, 0.0) if it["lane"] in ("TOP", "BOTTOM", "CENTRE") else unreal.Vector2D(0.0, 1.0))
    return p


def place_encounters(track, encounters):
    length = track.get_length_cm()
    for frac, entry, side, saucers, cruisers in encounters:
        enc = spawn(unreal.EnforcerEncounter, (0, 0, 0), label=f"Encounter_{entry}_{int(frac * 100)}")
        wave = unreal.EnforcerWave()
        wave.set_editor_property("saucers", saucers)
        wave.set_editor_property("cruisers", cruisers)
        wave.set_editor_property("entry", getattr(unreal.EncounterEntry, entry))
        wave.set_editor_property("side", getattr(unreal.EncounterSide, side))
        wave.set_editor_property("spawn_delay_sec", 0.4)
        enc.set_editor_property("distance_cm", length * frac)
        enc.set_editor_property("wave", wave)
        enc.snap_to_track()


def build_map(key, map_path, spec, pts, layout, encounters, difficulty, landmarks):
    unreal.log(f"M3 {spec['name']}: {len(pts)} points, {len(layout.items)} placements, {len(layout.gates)} gates")
    EAL.make_directory("/Game/Maps")
    unlock(map_path)
    if EAL.does_asset_exist(map_path):
        les.load_level(map_path)
        for old in eas.get_all_level_actors():
            eas.destroy_actor(old)
    else:
        les.new_level(map_path)

    # Galaxy: the T2 procedural skybox sphere, centred on the tunnel.
    cx = sum(p[0] for p in pts) / len(pts)
    cy = sum(p[1] for p in pts) / len(pts)
    cz = sum(p[2] for p in pts) / len(pts)
    sky = spawn(unreal.StaticMeshActor, (cx, cy, cz), label="Skybox")
    sky.static_mesh_component.set_static_mesh(SPHERE)
    sky.set_actor_scale3d(unreal.Vector(40000, 40000, 40000))
    sky.static_mesh_component.set_material(0, unreal.load_asset(f"{ZDIR}/M_T2Sky"))
    sky.static_mesh_component.set_collision_profile_name("NoCollision")
    sky.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    sky.static_mesh_component.set_editor_property("generate_overlap_events", False)
    sky.static_mesh_component.set_cast_shadow(False)
    landmarks(pts, spec)

    # The tunnel.
    track = spawn(unreal.TunnelTrack, (0, 0, 0), label="Tunnel")
    track.set_editor_property("control_points", [unreal.Vector(*p) for p in pts])
    keys = []
    for d, r in spec["profile"]:
        k = unreal.TunnelRadiusKey()
        k.set_editor_property("distance_cm", d)
        k.set_editor_property("radius_cm", r)
        keys.append(k)
    track.set_editor_property("radius_profile", keys)
    track.set_editor_property("auto_start_run", True)
    track.set_editor_property("shell_opacity", 0.25)
    track.set_editor_property("traffic_placements", [make_placement(i) for i in layout.items])
    track.set_editor_property("patrol_placements", [])
    gates = []
    for g in layout.gates:
        ox, oy = M.LANES[g["lane"]]
        assert math.hypot(ox + g["off"][0], oy + g["off"][1]) + 900 + 300 < layout.radius_at(g["d"]), g
        gp = unreal.TunnelGatePlacement()
        gp.set_editor_property("distance_cm", g["d"])
        gp.set_editor_property("lane", ENUM_L[g["lane"]])
        gp.set_editor_property("offset_cm", unreal.Vector2D(*g["off"]))
        gates.append(gp)
    track.set_editor_property("gate_placements", gates)

    # Rating: Medium / Hard fare, the customer is rolled per launch from the tunnel's roster, thresholds calibrated with the autopilot (m3_layout.STAR_THRESHOLDS).
    track.set_editor_property("difficulty", difficulty)
    track.set_editor_property("customer_type", unreal.CustomerType.NONE)
    track.set_editor_property("pick_customer_from_roster", True)
    track.set_editor_property("low_time_warn_sec", 10.0)
    track.set_editor_property("star_thresholds", [float(v) for v in M.STAR_THRESHOLDS[key]])
    tuning = track.get_editor_property("score_tuning")
    for k, v in M.SCORE_TUNING.items():
        tuning.set_editor_property(re.sub(r"(?<!^)(?=[A-Z])", "_", k).lower(), float(v))
    track.set_editor_property("score_tuning", tuning)
    track.set_editor_property("minor_rib_thickness_r", 0.10)
    track.set_editor_property("minor_rib_depth_r", 0.07)
    track.set_editor_property("major_rib_thickness_r", 0.14)
    track.set_editor_property("major_rib_depth_r", 0.10)
    track.set_editor_property("rail_glow", 0.5)

    ring = spawn(unreal.TunnelDropRing, (0, 0, 0), label="DropRing")
    track.set_editor_property("drop_ring", ring)
    track.rebuild()
    st = track.get_start_transform()
    start = spawn(unreal.PlayerStart, (st.translation.x, st.translation.y, st.translation.z), label="JunctionStart")
    start.set_actor_rotation(st.rotation.rotator(), False)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.load_class(None, "/Script/Test.CrustBucketGameMode"))
    place_encounters(track, encounters)
    unreal.log(f"M3 {spec['name']}: length {track.get_length_cm():.0f} cm, par {track.get_par_seconds():.1f} s, timer {track.get_timer_seconds():.1f} s")
    outline_volume.ensure(eas)   # T-119: the vehicle outline (custom stencil post-process), unbound
    les.save_current_level()
    unreal.log(f"M3 {map_path} saved")


# ------------------------------------------------------------------ outside landmarks (placeholder shapes)
def sauce_landmarks(pts, spec):
    """Thick red gas: a faint red haze sphere round the whole tunnel (the camera sits inside it) and orange-red puffs drifting outside the shell."""
    cx = sum(p[0] for p in pts) / len(pts)
    cy = sum(p[1] for p in pts) / len(pts)
    cz = sum(p[2] for p in pts) / len(pts)
    ext = max(math.dist((cx, cy, cz), p) for p in pts)
    haze = translucent_instance("MI_M3_SauceHaze", "#E02A1C", 0.16)
    puff = translucent_instance("MI_M3_SaucePuff", "#FF6A2B", 0.5)
    shape("RedGasHaze", (cx, cy, cz), ext + 30000.0, haze)
    for k in range(14):
        i = (k * 5 + 3) % len(pts)
        p, q = pts[i], pts[min(i + 1, len(pts) - 1)]
        ang = math.atan2(q[1] - p[1], q[0] - p[0]) + (1 if k % 2 == 0 else -1) * math.pi / 2
        radius = 9000.0 + 3000.0 * (k % 4)
        dist = 8000.0 + radius
        while True:
            pos = (p[0] + math.cos(ang) * dist, p[1] + math.sin(ang) * dist, p[2] + (4000.0 if k % 3 else -4000.0))
            if min(math.dist(pos, c) for c in pts) > radius + 7500.0 + 3000.0:
                break
            dist += 3000.0
        shape(f"GasPuff_{k}", pos, radius, puff)
    # The customer's floating nightclub ahead of the exit bay: a placeholder shape.
    end, prev = pts[-1], pts[-2]
    fx, fy = end[0] - prev[0], end[1] - prev[1]
    fl = math.hypot(fx, fy) or 1.0
    shape("Nightclub", (end[0] + fx / fl * 40000.0, end[1] + fy / fl * 40000.0, end[2] + 4000.0), 6000.0, unreal.load_asset(f"{ZDIR}/MI_T2_Nebula"))


def rings_landmarks(pts, spec):
    """A ringed gas giant on the coil axis with a translucent ring disc and ring debris outside the shell, two moons, the resort ahead of the exit."""
    n = len(pts)
    plane_z = pts[int(0.45 * (n - 1))][2]
    body = pts[12:82]
    centres = []   # centre of curvature of each coil span: the average is the axis the tunnel coils round
    for i in range(12, 82):
        h = math.atan2(pts[i + 1][1] - pts[i][1], pts[i + 1][0] - pts[i][0])
        h2 = math.atan2(pts[i + 2][1] - pts[i + 1][1], pts[i + 2][0] - pts[i + 1][0])
        dh = (h2 - h + math.pi) % (2.0 * math.pi) - math.pi
        r = 10000.0 / dh
        centres.append((pts[i][0] - math.sin(h) * r, pts[i][1] + math.cos(h) * r))
    cx = sum(c[0] for c in centres) / len(centres)
    cy = sum(c[1] for c in centres) / len(centres)
    rad = [math.hypot(p[0] - cx, p[1] - cy) for p in body]
    tube = 7500.0
    giant_r = max(8000.0, min(30000.0, min(rad) - tube - 8000.0))
    unreal.log(f"M3 rings: coil axis ({cx:.0f}, {cy:.0f}), nearest path {min(rad):.0f} cm, giant radius {giant_r:.0f} cm")
    cream = unreal.load_asset(f"{ZDIR}/MI_T2_PlanetCream")
    teal = unreal.load_asset(f"{ZDIR}/MI_T2_PlanetTeal")
    shape("GasGiant", (cx, cy, plane_z), giant_r, cream)
    ring_out = max(rad) + 16000.0
    ring_in = giant_r * 1.5
    shape("RingDisc", (cx, cy, plane_z), ring_out, translucent_instance("MI_M3_RingDisc", "#F2C77A", 0.14), flat=6.0)
    import random
    rng = random.Random(7)
    placed = 0
    for _ in range(600):
        if placed >= 90:
            break
        a = rng.uniform(0.0, 2.0 * math.pi)
        r = rng.uniform(ring_in, ring_out)
        pos = (cx + math.cos(a) * r, cy + math.sin(a) * r, plane_z + rng.uniform(-900.0, 900.0))
        size = rng.uniform(500.0, 2200.0)
        if min(math.dist(pos, c) for c in pts) < tube + size + 2500.0:
            continue
        shape(f"RingDebris_{placed}", pos, size, cream if placed % 3 else teal)
        placed += 1
    for k, (u, side) in enumerate([(0.25, 1), (0.65, -1)]):   # two moons (and their shadows would darken the pinches)
        i = int(u * (n - 1))
        p, q = pts[i], pts[i + 1]
        ang = math.atan2(q[1] - p[1], q[0] - p[0]) + side * math.pi / 2
        radius = 7000.0
        dist = 20000.0
        while True:
            pos = (p[0] + math.cos(ang) * dist, p[1] + math.sin(ang) * dist, p[2] + 6000.0)
            if min(math.dist(pos, c) for c in pts) > radius + tube + 6000.0 and math.hypot(pos[0] - cx, pos[1] - cy) > giant_r * 1.5 + radius:
                break
            dist += 4000.0
        shape(f"Moon_{k}", pos, radius, teal if k else cream)
    end, prev = pts[-1], pts[-2]
    fx, fy = end[0] - prev[0], end[1] - prev[1]
    fl = math.hypot(fx, fy) or 1.0
    shape("Resort", (end[0] + fx / fl * 40000.0, end[1] + fy / fl * 40000.0, end[2] + 4000.0), 6000.0, unreal.load_asset(f"{ZDIR}/MI_T2_Nebula"))


# ------------------------------------------------------------------ build
only = os.environ.get("M3_ONLY", "")
if only in ("", "sauce"):
    sp = M.sauce_path()
    assert M.closest_approach(sp) > 2 * 7500 + 3000, "Sauce crosses itself"
    build_map("sauce", "/Game/Maps/M3_SauceNebulaBypass", M.SAUCE, sp, M.build_sauce(), M.SAUCE_ENCOUNTERS, unreal.TunnelDifficulty.MEDIUM, sauce_landmarks)
if only in ("", "rings"):
    rp = M.rings_path()
    assert M.closest_approach(rp) > 2 * 7500 + 3000, "Rings crosses itself"
    build_map("rings", "/Game/Maps/M3_PepperoniRingsLoop", M.RINGS, rp, M.build_rings(), M.RINGS_ENCOUNTERS, unreal.TunnelDifficulty.HARD, rings_landmarks)
unreal.log("M3 tunnels built")
