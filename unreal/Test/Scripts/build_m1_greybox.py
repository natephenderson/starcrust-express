"""Builds /Game/Maps/M1_Greybox headless: the M1 delivery zone, laid out in full 3D (T-027).

Layout data lives in m1_layout.py (cm, +X is the general flight direction, Z up). Four Plorzod's shops (hatch-ring blockouts), four customers,
an AOrderDirector with four authored orders, rock clusters and belts at three heights, and Warp Drive pickups on every leg.
Order 0 (Shop_Crater -> Cust_Pennant) keeps the benchmark routes: a rock cluster blocks the direct line, the safe route goes around it,
and the warp shortcut flies 80 m straight through it.
Tags: Dock (PlayerStart), Route_Safe_NN, Route_Warp_NN, WarpEntry, WarpExit (TargetPoints), Hazard (rocks), PowerUp (landmarks no, pickups are AWarpPickup).
Run: python tools/unreal/run_python.py unreal/Test/Scripts/build_m1_greybox.py --render
"""
import math
import os
import random

import sys

import unreal

sys.path.insert(0, os.path.join(unreal.Paths.project_dir(), "Scripts"))
import m1_layout as L  # noqa: E402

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
        mi = unreal.load_asset(path)   # reuse: deleting then re-creating in the same session fails ("already exists")
    else:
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
make_instance("MI_ShopFrame", CEL, "#DB570E")
make_instance("MI_ShopLit", CEL, "#FACB2C", "#FACB2C", 3.0)
make_instance("MI_ShopDim", CEL, "#3A2A55")
make_instance("MI_RingLit", CEL, "#D8321E", "#FF7A1A", 3.0)   # pepperoni red with a melted-cheese glow
make_instance("MI_RingDim", CEL, "#4A2A3A")
make_instance("MI_CrispyTrail", CEL, "#FF8A1A", "#FFB02E", 2.5)
mi_moon = make_instance("MI_Moon", CEL, "#EDE3C7")
mi_nebula = make_instance("MI_Nebula", CEL, "#C0397A", "#C0397A", 1.2)

# Skybox: unlit inward-facing sphere, purple gradient (#4C2482 top to #86379A bottom) with hard-edged stars.
sky_path = f"{ZDIR}/M_Skybox"
if EAL.does_asset_exist(sky_path):
    sky = unreal.load_asset(sky_path)
else:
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
EAL.make_directory("/Game/Maps")
if EAL.does_asset_exist(MAP):
    # Rebuild in place: deleting then re-creating a map in the same session fails, so load it and clear its actors.
    les.load_level(MAP)
    for old_actor in eas.get_all_level_actors():
        eas.destroy_actor(old_actor)
else:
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
s.set_editor_property("auto_exposure_bias", float(os.environ.get("EXPOSURE_BIAS", "9.2")))
s.set_editor_property("override_bloom_intensity", True)
s.set_editor_property("bloom_intensity", 0.0)
ppv.set_editor_property("settings", s)

# ------------------------------------------------------------------ layout (m1_layout.py)
specs = L.order_specs()
print("ROUTE safe_cm", L.SAFE_LEN, "safe_s", L.SAFE_SEC, "warp_s", L.WARP_SEC_TOTAL, "timer", L.TIMER0)


def vec(p):
    return unreal.Vector(*p)


def rot_facing(f):
    """Rotator whose forward vector is f."""
    return (0.0, math.degrees(math.asin(f[2])), math.degrees(math.atan2(f[1], f[0])))


start = spawn(unreal.PlayerStart, L.DOCK, (0, 0, 0), "DockStart")
tag(start, "Dock")

# Shops: hatch faces the way the ship should cross it.
normals = L.hatch_normals()
for sid, loc in L.SHOPS.items():
    shop = spawn(unreal.PlorzodShop, loc, rot_facing(normals[sid]), sid)
    shop.set_editor_property("shop_id", unreal.Name(sid))
    shop.set_editor_property("hatch_radius_cm", 2000.0)

# Customers.
for cid, loc in L.CUSTOMERS.items():
    zone = spawn(unreal.DeliveryDropZone, loc, label=cid)
    zone.set_editor_property("customer_id", unreal.Name(cid))
    zone.set_editor_property("auto_start_fare", 0)
    zone.get_editor_property("trigger").set_editor_property("box_extent", unreal.Vector(2500, 2500, 2500))
    marker = zone.get_editor_property("marker")
    marker.set_static_mesh(sphere)
    marker.set_relative_scale3d(unreal.Vector(50, 50, 50))
    marker.set_visibility(True)
    marker.set_material(0, mi_zone)

# Director: the authored shift.
director = spawn(unreal.OrderDirector, (0, 0, 8000), label="OrderDirector")
orders = []
for sid, cid, fare, timer_sec, par in specs:
    o = unreal.OrderSpec()
    o.set_editor_property("shop_id", unreal.Name(sid))
    o.set_editor_property("customer_id", unreal.Name(cid))
    o.set_editor_property("fare", fare)
    o.set_editor_property("timer_sec", timer_sec)
    o.set_editor_property("pickup_par_sec", par)
    orders.append(o)
director.set_editor_property("orders", orders)

# Warp Drive pickups (power-ups).
for name, loc in L.pickups():
    pickup = spawn(unreal.WarpPickup, loc, label=name)
    pickup.get_editor_property("trigger").set_editor_property("sphere_radius", 800.0)
    pm = pickup.get_editor_property("mesh")
    pm.set_relative_scale3d(unreal.Vector(5, 5, 5))
    pm.set_material(0, mi_pickup)

# Pepperoni Rings: chains along the order legs in all three height bands.
for name, loc, f in L.rings():
    spawn(unreal.PepperoniRing, loc, rot_facing(f), name)

# Route waypoints for order 0 (shop hatch -> customer).
for i, p in enumerate(L.SAFE):
    tag(spawn(unreal.TargetPoint, p, label=f"Route_Safe_{i:02d}"), f"Route_Safe_{i:02d}")
w0 = spawn(unreal.TargetPoint, L.WARP_ENTRY, label="Route_Warp_00")
tag(w0, "Route_Warp_00", "WarpEntry")
w1 = spawn(unreal.TargetPoint, L.WARP_EXIT, label="Route_Warp_01")
tag(w1, "Route_Warp_01", "WarpExit")

# Hazards: rock cluster across order 0's line, plus belts at three heights.
rng = random.Random(4242)
rocks = L.hazards()
for i, (c, r) in enumerate(rocks):
    a = spawn(unreal.StaticMeshActor, c, (rng.uniform(0, 360), rng.uniform(0, 360), rng.uniform(0, 360)), f"Asteroid_{i:02d}")
    a.static_mesh_component.set_static_mesh(sphere)
    d = r * 2.0 / 100.0
    a.set_actor_scale3d(unreal.Vector(d * rng.uniform(0.85, 1.15), d * rng.uniform(0.85, 1.15), d * rng.uniform(0.85, 1.15)))
    a.static_mesh_component.set_material(0, mi_rock[i % 3])
    a.static_mesh_component.set_mobility(unreal.ComponentMobility.STATIC)
    a.static_mesh_component.set_collision_profile_name("BlockAll")
    a.tags = [unreal.Name("Hazard")]

# Landmarks so up and down read in motion: a big moon far above, a glowing nebula far below. Decorative, no collision.
for name, loc, size, mat in (("Landmark_Moon", (150000, -120000, 160000), 60000, mi_moon), ("Landmark_Nebula", (200000, 250000, -150000), 70000, mi_nebula)):
    lm = spawn(unreal.StaticMeshActor, loc, label=name)
    lm.static_mesh_component.set_static_mesh(sphere)
    lm.set_actor_scale3d(unreal.Vector(size / 50.0, size / 50.0, size / 50.0))
    lm.static_mesh_component.set_material(0, mat)
    lm.static_mesh_component.set_collision_profile_name("NoCollision")
    lm.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    lm.static_mesh_component.set_cast_shadow(False)

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property("default_game_mode", unreal.load_class(None, "/Script/Test.CrustBucketGameMode"))

print("SAVE", les.save_current_level())
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
print("M1_GREYBOX saved, asteroids", len(rocks))
