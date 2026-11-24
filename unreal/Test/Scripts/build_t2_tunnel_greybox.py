"""Builds /Game/Maps/T2_TunnelGreybox headless (T-048): one winding warp tunnel, about 2 minutes at cruise.

The tunnel is generated from a heading and pitch profile (cm, +X at the start, Z up), sampled every 100 m into the ATunnelTrack control points
with a radius profile of 50 to 75 m (100 to 150 m across). The track builds its own shell from those points. Around it: a galaxy skybox
(M_Skybox from M1), a few planets and nebulae outside the shell, a PlayerStart at the tunnel start and the drop ring at the exit.
Run: python tools/unreal/run_python.py unreal/Test/Scripts/build_t2_tunnel_greybox.py --render
"""
import math

import unreal

MAP = "/Game/Maps/T2_TunnelGreybox"
ZDIR = "/Game/Art/T2"
SPACING = 10000.0          # control point spacing (cm)
POINTS = 67                # 66 spans = 660,000 cm = 120 s at 5500 cm/s

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary


# ------------------------------------------------------------------ materials
def make_material(name, translucent, color, opacity=None):
    path = f"{ZDIR}/{name}"
    if EAL.does_asset_exist(path):
        return unreal.load_asset(path)
    m = AT.create_asset(name, ZDIR, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    if translucent:
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    col = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -400, 0)
    col.set_editor_property("parameter_name", "Color")
    col.set_editor_property("default_value", color)
    MEL.connect_material_property(col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    if translucent:
        op = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -400, 200)
        op.set_editor_property("parameter_name", "Opacity")
        op.set_editor_property("default_value", opacity)
        MEL.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
    MEL.recompile_material(m)
    EAL.save_asset(path)
    return m


EAL.make_directory(ZDIR)
make_material("M_TunnelShell", True, unreal.LinearColor(0.25, 0.55, 1.0, 1.0), 0.25)
make_material("M_TunnelMarking", False, unreal.LinearColor(0.57, 0.86, 0.94, 1.0))


# ------------------------------------------------------------------ the path
# (start index, end index, total turn in degrees, positive = left). Straights in between.
TURNS = [(6, 16, 110.0), (22, 30, -80.0), (34, 46, 160.0), (50, 58, -100.0), (60, 66, 70.0)]


def heading_rate(i):
    """Degrees of heading change per span at span i (smooth bump over each turn, so the tunnel has no kinks)."""
    r = 0.0
    for a, b, deg in TURNS:
        if a <= i < b:
            x = (i - a + 0.5) / (b - a)
            r += deg * 2.0 * math.sin(math.pi * x) ** 2 / (b - a)   # integrates to deg over the span range
    return r


pts = []
x = y = z = 0.0
heading = 0.0
for i in range(POINTS):
    pts.append((x, y, z))
    heading += math.radians(heading_rate(i))
    pitch = math.radians(7.0 * math.sin(2.0 * math.pi * i / 30.0))
    x += SPACING * math.cos(pitch) * math.cos(heading)
    y += SPACING * math.cos(pitch) * math.sin(heading)
    z += SPACING * math.sin(pitch)

total_turn = sum(abs(d) for _, _, d in TURNS)
unreal.log(f"T2 path: {len(pts)} points, turning {total_turn:.0f} deg, net heading {math.degrees(heading):.0f} deg")

# Self-clearance: parts of the tunnel far apart along its length must stay apart by more than two radii.
worst = 1.0e12
for i in range(len(pts)):
    for j in range(i + 5, len(pts)):
        worst = min(worst, math.dist(pts[i], pts[j]))
unreal.log(f"T2 path: closest approach of non-adjacent points {worst / 100.0:.0f} m")
assert worst > 2 * 7500 + 3000, "tunnel crosses itself"

# Radius profile (distance along the tunnel, radius): 50 to 75 m, wide in the bends, narrow on the straights.
PROFILE = [(0, 6500), (60000, 6000), (160000, 7200), (220000, 5500), (300000, 6800), (340000, 5200), (460000, 7400),
           (500000, 5600), (580000, 7000), (660000, 6000)]

# ------------------------------------------------------------------ level
EAL.make_directory("/Game/Maps")
if EAL.does_asset_exist(MAP):
    les.load_level(MAP)
    for old_actor in eas.get_all_level_actors():
        eas.destroy_actor(old_actor)
else:
    les.new_level(MAP)


def spawn(cls, loc=(0, 0, 0), rot=(0, 0, 0), label=None):
    a = eas.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(rot[2], rot[1], rot[0]))
    if label:
        a.set_actor_label(label)
    return a


# Galaxy: the M1 skybox sphere (gradient with stars), centred on the tunnel and big enough to hold all of it.
cx = sum(p[0] for p in pts) / len(pts)
cy = sum(p[1] for p in pts) / len(pts)
sphere = unreal.load_asset("/Engine/BasicShapes/Sphere")
sky = spawn(unreal.StaticMeshActor, (cx, cy, 0), label="Skybox")
sky.static_mesh_component.set_static_mesh(sphere)
sky.set_actor_scale3d(unreal.Vector(40000, 40000, 40000))
sky.static_mesh_component.set_material(0, unreal.load_asset("/Game/Art/M1/M_Skybox"))
sky.static_mesh_component.set_collision_profile_name("NoCollision")
sky.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
sky.static_mesh_component.set_editor_property("generate_overlap_events", False)
sky.static_mesh_component.set_cast_shadow(False)

# Planets and nebulae outside the shell (decoration only, no collision), at a distance so they read through the transparent tube.
moon_mat = unreal.load_asset("/Game/Art/M1/MI_Moon")
neb_mat = unreal.load_asset("/Game/Art/M1/MI_Nebula")
decor = [(1, 14000, 0), (-1, 22000, 1), (1, 9000, 0), (-1, 30000, 1), (1, 12000, 0), (-1, 18000, 0), (1, 26000, 1), (-1, 10000, 0)]
for k, (side, radius, kind) in enumerate(decor):
    i = (k * 8 + 5) % len(pts)
    p = pts[i]
    q = pts[min(i + 1, len(pts) - 1)]
    ang = math.atan2(q[1] - p[1], q[0] - p[0]) + side * math.pi / 2
    dist = 45000.0 + radius
    while True:   # keep clear of every part of the tunnel (radius 75 m at most) plus a margin
        pos = (p[0] + math.cos(ang) * dist, p[1] + math.sin(ang) * dist, p[2] + side * 15000)
        if min(math.dist(pos, c) for c in pts) > radius + 7500 + 25000:
            break
        dist += 10000.0
    a = spawn(unreal.StaticMeshActor, pos, label=f"Decor_{k}")
    a.static_mesh_component.set_static_mesh(sphere)
    a.set_actor_scale3d(unreal.Vector(radius / 50.0, radius / 50.0, radius / 50.0))
    a.static_mesh_component.set_material(0, neb_mat if kind else moon_mat)
    a.static_mesh_component.set_collision_profile_name("NoCollision")
    a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    a.static_mesh_component.set_cast_shadow(False)

# The tunnel.
track = spawn(unreal.TunnelTrack, (0, 0, 0), label="Tunnel")
track.set_editor_property("control_points", [unreal.Vector(*p) for p in pts])
keys = []
for d, r in PROFILE:
    k = unreal.TunnelRadiusKey()
    k.set_editor_property("distance_cm", d)
    k.set_editor_property("radius_cm", r)
    keys.append(k)
track.set_editor_property("radius_profile", keys)
track.set_editor_property("auto_start_run", True)
track.set_editor_property("shell_opacity", 0.25)
ring = spawn(unreal.TunnelDropRing, (0, 0, 0), label="DropRing")
track.set_editor_property("drop_ring", ring)
track.rebuild()

# Start: the PlayerStart is the track's first frame.
st = track.get_start_transform()
start = spawn(unreal.PlayerStart, (st.translation.x, st.translation.y, st.translation.z), label="JunctionStart")
start.set_actor_rotation(st.rotation.rotator(), False)

length = track.get_length_cm()
unreal.log(f"T2 tunnel: length {length:.0f} cm, par {track.get_par_seconds():.1f} s, timer {track.get_timer_seconds():.1f} s")

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
gm = unreal.load_class(None, "/Script/Test.CrustBucketGameMode")
world.get_world_settings().set_editor_property("default_game_mode", gm)

les.save_current_level()
unreal.log("T2_TunnelGreybox saved")
