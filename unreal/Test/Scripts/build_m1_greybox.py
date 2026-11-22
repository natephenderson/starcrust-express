"""Builds /Game/Maps/M1_Greybox headless: the M1 delivery zone.

Layout (cm, +X is the flight direction, Z up, everything in the Z=0 plane):
  Dock (0,0) -> drop zone (150000,0).
  Asteroid field between x=30000..110000 blocks the direct line.
  Safe route: south around the field (two waypoints), about 61 s at cruise.
  Warp route: pick up the charge at WarpEntry (30000,40000), warp 80000 cm along +X through the gap in the
  field to WarpExit (110000,40000), then cruise to the drop zone.
Tags: Dock (PlayerStart), Route_Safe_NN, Route_Warp_NN, WarpEntry, WarpExit (TargetPoints).
Run: python tools/unreal/run_python.py unreal/Test/Scripts/build_m1_greybox.py --render
"""
import math
import os
import random

import unreal

MAP = "/Game/Maps/M1_Greybox"
ART = "/Game/Art/CrustBucket/Materials"
ZDIR = "/Game/Art/M1"
CRUISE = 3000.0
GRACE = 10.0

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary


def hexcol(h, a=1.0):
    h = h.lstrip("#")
    r, g, b = (int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4))
    lin = lambda c: ((c + 0.055) / 1.055) ** 2.4 if c > 0.04045 else c / 12.92
    return unreal.LinearColor(lin(r), lin(g), lin(b), a)


# ------------------------------------------------------------------ materials
EAL.make_directory(ZDIR)


def make_instance(name, parent_path, base_hex, emissive_hex=None, emissive_strength=0.0, opacity=None):
    path = f"{ZDIR}/{name}"
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    mi = AT.create_asset(name, ZDIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, unreal.load_asset(parent_path))
    MEL.set_material_instance_vector_parameter_value(mi, "BaseColor", hexcol(base_hex))
    if emissive_hex:
        MEL.set_material_instance_vector_parameter_value(mi, "EmissiveColor", hexcol(emissive_hex))
        MEL.set_material_instance_scalar_parameter_value(mi, "EmissiveStrength", emissive_strength)
    if opacity is not None:
        MEL.set_material_instance_scalar_parameter_value(mi, "Opacity", opacity)
    EAL.save_asset(path)
    return mi


CEL = f"{ART}/M_Cel"
GLASS = f"{ART}/M_Cel_Glass"
mi_rock = [make_instance("MI_Asteroid_Red", CEL, "#C84226"),
           make_instance("MI_Asteroid_Orange", CEL, "#DB570E"),
           make_instance("MI_Asteroid_Rust", CEL, "#8A3A12")]
mi_pickup = make_instance("MI_WarpPickup", CEL, "#91DCEF", "#91DCEF", 1.5)
make_instance("MI_WarpTrail", CEL, "#91DCEF", "#91DCEF", 2.0)
mi_zone = make_instance("MI_DropZone", GLASS, "#FACB2C", opacity=0.30)

# Skybox: unlit inward-facing sphere, purple gradient (#4C2482 top to #86379A bottom) with hard-edged stars.
sky_path = f"{ZDIR}/M_Skybox"
if EAL.does_asset_exist(sky_path):
    EAL.delete_asset(sky_path)
sky = AT.create_asset("M_Skybox", ZDIR, unreal.Material, unreal.MaterialFactoryNew())
sky.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
sky.set_editor_property("two_sided", True)


def N(cls, x=0, y=0, **props):
    e = MEL.create_material_expression(sky, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def C(a, b, to="", frm=""):
    MEL.connect_material_expressions(a, frm, b, to)


wp = N(unreal.MaterialExpressionWorldPosition, -1400, 0)
op = N(unreal.MaterialExpressionObjectPositionWS, -1400, 120)
sub = N(unreal.MaterialExpressionSubtract, -1200, 0)
C(wp, sub, "A")
C(op, sub, "B")
dirn = N(unreal.MaterialExpressionNormalize, -1000, 0)
C(sub, dirn)
mask_z = N(unreal.MaterialExpressionComponentMask, -800, 0, r=False, g=False, b=True, a=False)
C(dirn, mask_z)
t = N(unreal.MaterialExpressionSaturate, -400, 0)
half = N(unreal.MaterialExpressionMultiply, -600, 0, const_b=0.5)
C(mask_z, half, "A")
plus = N(unreal.MaterialExpressionAdd, -500, 0, const_b=0.5)
C(half, plus, "A")
C(plus, t)
top = N(unreal.MaterialExpressionVectorParameter, -400, 140, parameter_name="TopColor", default_value=hexcol("#4C2482"))
bot = N(unreal.MaterialExpressionVectorParameter, -400, 280, parameter_name="BottomColor", default_value=hexcol("#86379A"))
grad = N(unreal.MaterialExpressionLinearInterpolate, -200, 0)
C(bot, grad, "A")
C(top, grad, "B")
C(t, grad, "Alpha")
# Stars: hashed 3D cells of the view direction, hard-edged dots (Custom HLSL).
star = N(unreal.MaterialExpressionCustom, -400, 300)
star.set_editor_property("code", """
float total = 0.0;
for (int k = 0; k < 2; k++)
{
    float scale = (k == 0) ? 70.0 : 150.0;
    float3 q = Dir * scale;
    float3 cell = floor(q);
    float h = frac(sin(dot(cell, float3(12.9898, 78.233, 45.164))) * 43758.5453);
    float3 f = frac(q) - 0.5;
    float keep = (k == 0) ? 0.93 : 0.96;
    total += step(keep, h) * step(length(f), (k == 0) ? 0.30 : 0.22);
}
return saturate(total);
""")
star.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
ci = unreal.CustomInput()
ci.set_editor_property("input_name", "Dir")
star.set_editor_property("inputs", [ci])
C(dirn, star, "Dir")
star_col = N(unreal.MaterialExpressionMultiply, -200, 300)
white = N(unreal.MaterialExpressionConstant3Vector, -400, 400, constant=unreal.LinearColor(1.0, 0.95, 0.8, 1))
C(star, star_col, "A")
C(white, star_col, "B")
total = N(unreal.MaterialExpressionAdd, 0, 100)
C(grad, total, "A")
C(star_col, total, "B")
MEL.connect_material_property(total, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(sky)
EAL.save_asset(sky_path)

# ------------------------------------------------------------------ level
if EAL.does_asset_exist(MAP):
    EAL.delete_asset(MAP)
EAL.make_directory("/Game/Maps")
les.new_level(MAP)


def spawn(cls, loc=(0, 0, 0), rot=(0, 0, 0), label=None):
    a = eas.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(roll=rot[0], pitch=rot[1], yaw=rot[2]))
    if label:
        a.set_actor_label(label)
    return a


def tag(actor, *names):
    actor.set_editor_property("tags", [unreal.Name(n) for n in names])


sphere = unreal.load_asset("/Engine/BasicShapes/Sphere")

# Lighting: the sun matches the LightDir parameter of M_Cel (direction towards the light).
light_dir = unreal.Vector(0.45, -0.35, 0.82).normal()
fwd = unreal.Vector(-light_dir.x, -light_dir.y, -light_dir.z)
sun_rot = unreal.Rotator(roll=0, pitch=math.degrees(math.asin(fwd.z)), yaw=math.degrees(math.atan2(fwd.y, fwd.x)))
sun = eas.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 5000), sun_rot)
sun.set_actor_label("Sun")
sc = sun.get_component_by_class(unreal.DirectionalLightComponent)
sc.set_editor_property("intensity", 6.0)
sc.set_editor_property("light_color", unreal.Color(255, 244, 224, 255))
skyl = spawn(unreal.SkyLight, (0, 0, 6000), label="SkyLight")
slc = skyl.get_component_by_class(unreal.SkyLightComponent)
slc.set_editor_property("intensity", 1.0)
pass

# Space skybox sphere (inside-out via two-sided unlit material).
skybox = spawn(unreal.StaticMeshActor, (75000, 20000, 0), label="Skybox")
skybox.static_mesh_component.set_static_mesh(sphere)
skybox.set_actor_scale3d(unreal.Vector(16000, 16000, 16000))
skybox.static_mesh_component.set_material(0, unreal.load_asset(sky_path))
skybox.static_mesh_component.set_collision_profile_name("NoCollision")
skybox.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
skybox.static_mesh_component.set_editor_property("generate_overlap_events", False)
skybox.static_mesh_component.set_cast_shadow(False)

# Outline + fixed exposure.
ppv = spawn(unreal.PostProcessVolume, (0, 0, 0), label="OutlineVolume")
ppv.set_editor_property("unbound", True)
s = ppv.get_editor_property("settings")
wb = s.get_editor_property("weighted_blendables")
wb.set_editor_property("array", [unreal.WeightedBlendable(weight=1.0, object=unreal.load_asset(f"{ART}/M_PP_Outline"))])
s.set_editor_property("weighted_blendables", wb)
s.set_editor_property("override_auto_exposure_method", True)
s.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
s.set_editor_property("override_auto_exposure_bias", True)
s.set_editor_property("auto_exposure_bias", float(os.environ.get("EXPOSURE_BIAS", "-10.0")))
s.set_editor_property("override_bloom_intensity", True)
s.set_editor_property("bloom_intensity", 0.0)
ppv.set_editor_property("settings", s)

# Route geometry.
DOCK = (0.0, 0.0, 0.0)
DROP = (150000.0, 0.0, 0.0)
ENTRY = (30000.0, 40000.0, 0.0)
EXIT = (110000.0, 40000.0, 0.0)
SAFE = [(45000.0, -40000.0, 0.0), (115000.0, -40000.0, 0.0)]


def length(pts):
    return sum(math.dist(pts[i - 1], pts[i]) for i in range(1, len(pts)))


safe_len = length([DOCK] + SAFE + [DROP])
timer = safe_len / CRUISE + GRACE
print("ROUTE safe_cm", safe_len, "safe_s", safe_len / CRUISE, "timer", timer,
      "warp_s", (length([DOCK, ENTRY]) + length([EXIT, DROP])) / CRUISE + 1.2)

start = spawn(unreal.PlayerStart, DOCK, (0, 0, 0), "DockStart")
tag(start, "Dock")

zone = spawn(unreal.DeliveryDropZone, DROP, label="DropZone")
zone.set_editor_property("auto_start_fare", 100)
zone.set_editor_property("auto_start_timer_sec", timer)
zone.get_editor_property("trigger").set_editor_property("box_extent", unreal.Vector(2500, 2500, 2500))
marker = zone.get_editor_property("marker")
marker.set_static_mesh(sphere)
marker.set_relative_scale3d(unreal.Vector(50, 50, 50))
marker.set_visibility(True)
marker.set_material(0, mi_zone)

pickup = spawn(unreal.WarpPickup, ENTRY, label="WarpPickup")
pickup.get_editor_property("trigger").set_editor_property("sphere_radius", 800.0)
pm = pickup.get_editor_property("mesh")
pm.set_relative_scale3d(unreal.Vector(5, 5, 5))
pm.set_material(0, mi_pickup)

for i, p in enumerate(SAFE):
    tag(spawn(unreal.TargetPoint, p, label=f"Route_Safe_{i:02d}"), f"Route_Safe_{i:02d}")
w0 = spawn(unreal.TargetPoint, ENTRY, label="Route_Warp_00")
tag(w0, "Route_Warp_00", "WarpEntry")
w1 = spawn(unreal.TargetPoint, EXIT, label="Route_Warp_01")
tag(w1, "Route_Warp_01", "WarpExit")

# Asteroid field: three big blockers on the direct line, then scattered rocks, keeping the warp corridor (y=40000, 7000 wide) clear.
rng = random.Random(1337)
rocks = [((52000, 0, 0), 5200), ((76000, 3000, 0), 6200), ((100000, -3000, 0), 5200)]
tries = 0
while len(rocks) < 34 and tries < 4000:
    tries += 1
    x, y, z = rng.uniform(36000, 105000), rng.uniform(-24000, 72000), rng.uniform(-4000, 4000)
    r = rng.uniform(1800, 4200)
    if math.hypot(y - 40000, z) < r + 3800:
        continue
    if any(math.dist((x, y, z), c) < r + cr + 1500 for c, cr in rocks):
        continue
    rocks.append(((x, y, z), r))
for i, (c, r) in enumerate(rocks):
    a = spawn(unreal.StaticMeshActor, c, (rng.uniform(0, 360), rng.uniform(0, 360), rng.uniform(0, 360)), f"Asteroid_{i:02d}")
    a.static_mesh_component.set_static_mesh(sphere)
    d = r * 2.0 / 100.0
    a.set_actor_scale3d(unreal.Vector(d * rng.uniform(0.85, 1.15), d * rng.uniform(0.85, 1.15), d * rng.uniform(0.85, 1.15)))
    a.static_mesh_component.set_material(0, mi_rock[i % 3])
    a.static_mesh_component.set_mobility(unreal.ComponentMobility.STATIC)
    a.static_mesh_component.set_collision_profile_name("BlockAll")
    a.tags = [unreal.Name("Hazard")]

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property("default_game_mode", unreal.load_class(None, "/Script/Test.CrustBucketGameMode"))

print("SAVE", les.save_current_level())
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
print("M1_GREYBOX saved, asteroids", len(rocks))
