"""Builds /Game/Maps/T2_TunnelGreybox headless (T-048, authored and tuned in T-061): Cheddar Reach Run, one winding warp tunnel of about 68 s at cruise (11000 cm/s; retuned for round 2 in T-077).

The tunnel is generated from a heading and pitch profile (cm, +X at the start, Z up), sampled every 100 m into the ATunnelTrack control points
with a radius profile of 60 to 74 m (120 to 148 m across). The track builds its own shell from those points. Path, traffic, patrol Enforcers and
gate chains come from Scripts/t2_layout.py (pure Python); the rating tunables and the look values for this map are set at the end of this script. Around it: a galaxy skybox
(procedural M_T2Sky: approved magenta nebula palette, planets, stars), a few planets and nebulae outside the shell, a PlayerStart at the tunnel start and the drop ring at the exit.
Run: python tools/unreal/run_python.py unreal/Test/Scripts/build_t2_tunnel_greybox.py --render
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
import t2_layout as L
import outline_volume

MAP = "/Game/Maps/T2_TunnelGreybox"
ZDIR = "/Game/Art/T2"
SPACING = L.SPACING        # control point spacing (cm)
POINTS = L.POINTS          # 75 spans = 750,000 cm = 68 s at 11000 cm/s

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
make_material("M_TunnelMarking", False, unreal.LinearColor(0.57, 0.86, 0.94, 1.0))
make_material("M_TrafficColour", False, unreal.LinearColor(0.8, 0.8, 0.8, 1.0))   # per-object Color set by ATrafficObject (T-050)


def make_stripe_material(name):
    """Red-and-white diagonal stripes with a warning pulse, for avoid-only traffic (T-050). Unlit."""
    path = f"{ZDIR}/{name}"
    if EAL.does_asset_exist(path):
        return unreal.load_asset(path)
    m = AT.create_asset(name, ZDIR, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)

    def node(cls, x, y):
        return MEL.create_material_expression(m, cls, x, y)

    def link(a, b, pin=""):
        MEL.connect_material_expressions(a, "", b, pin)

    uv = node(unreal.MaterialExpressionTextureCoordinate, -1400, 0)
    maskr = node(unreal.MaterialExpressionComponentMask, -1200, -60)
    maskr.set_editor_property("r", True)
    maskg = node(unreal.MaterialExpressionComponentMask, -1200, 60)
    maskg.set_editor_property("g", True)
    link(uv, maskr)
    link(uv, maskg)
    add = node(unreal.MaterialExpressionAdd, -1000, 0)
    link(maskr, add, "A")
    link(maskg, add, "B")
    scale = node(unreal.MaterialExpressionMultiply, -800, 0)
    link(add, scale, "A")
    scale.set_editor_property("const_b", 14.0)
    frac = node(unreal.MaterialExpressionFrac, -600, 0)
    link(scale, frac)
    dbl = node(unreal.MaterialExpressionMultiply, -450, 0)
    link(frac, dbl, "A")
    dbl.set_editor_property("const_b", 2.0)
    flo = node(unreal.MaterialExpressionFloor, -300, 0)
    link(dbl, flo)
    red = node(unreal.MaterialExpressionConstant3Vector, -300, -200)
    red.set_editor_property("constant", unreal.LinearColor(1.0, 0.05, 0.05, 1.0))
    white = node(unreal.MaterialExpressionConstant3Vector, -300, -100)
    white.set_editor_property("constant", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    lerp = node(unreal.MaterialExpressionLinearInterpolate, -100, -100)
    link(red, lerp, "A")
    link(white, lerp, "B")
    link(flo, lerp, "Alpha")
    # Warning pulse: brightness 0.8 + 0.25 * sin(time * 2 pi * 1.5)
    t = node(unreal.MaterialExpressionTime, -600, 300)
    tm = node(unreal.MaterialExpressionMultiply, -450, 300)
    link(t, tm, "A")
    tm.set_editor_property("const_b", 1.5)
    sine = node(unreal.MaterialExpressionSine, -300, 300)
    link(tm, sine)
    amp = node(unreal.MaterialExpressionMultiply, -150, 300)
    link(sine, amp, "A")
    amp.set_editor_property("const_b", 0.25)
    base = node(unreal.MaterialExpressionAdd, 0, 300)
    link(amp, base, "A")
    base.set_editor_property("const_b", 0.8)
    out = node(unreal.MaterialExpressionMultiply, 150, 0)
    link(lerp, out, "A")
    link(base, out, "B")
    MEL.connect_material_property(out, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    EAL.save_asset(path)
    return m


make_stripe_material("M_TrafficStripe")


# ------------------------------------------------------------------ T-068 warp tunnel look materials (approved concept r2_*, README colours)
def hexcol(h, a=1.0):
    h = h.lstrip("#")
    r, g, b = (int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4))
    lin = lambda c: ((c + 0.055) / 1.055) ** 2.4 if c > 0.04045 else c / 12.92
    return unreal.LinearColor(lin(r), lin(g), lin(b), a)


def hlsl_col(h):
    c = hexcol(h)
    return f"float3({c.r:.5f},{c.g:.5f},{c.b:.5f})"


def fresh_material(name, translucent=False):
    """Loads or creates the material and clears its graph, so the script reproduces the look every run."""
    path = f"{ZDIR}/{name}"
    if EAL.does_asset_exist(path):
        m = unreal.load_asset(path)
        MEL.delete_all_material_expressions(m)
    else:
        m = AT.create_asset(name, ZDIR, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT if translucent else unreal.BlendMode.BLEND_OPAQUE)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    return m, path


def node(m, cls, x=0, y=0, **props):
    e = MEL.create_material_expression(m, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def link(a, b, to="", frm=""):
    MEL.connect_material_expressions(a, frm, b, to)


def hazed_colour(m):
    """Colour * Glow, blended toward HazeColor by saturate(PixelDepth / HazeDistance) * HazeStrength. Returns the final node."""
    col = node(m, unreal.MaterialExpressionVectorParameter, -900, -200, parameter_name="Color", default_value=unreal.LinearColor(1, 1, 1, 1))
    glow = node(m, unreal.MaterialExpressionScalarParameter, -900, -60, parameter_name="Glow", default_value=1.0)
    lit = node(m, unreal.MaterialExpressionMultiply, -700, -150)
    link(col, lit, "A")
    link(glow, lit, "B")
    haze_col = node(m, unreal.MaterialExpressionVectorParameter, -900, 60, parameter_name="HazeColor", default_value=hexcol("#FFBEDC"))
    haze_str = node(m, unreal.MaterialExpressionScalarParameter, -900, 200, parameter_name="HazeStrength", default_value=0.55)
    haze_dist = node(m, unreal.MaterialExpressionScalarParameter, -900, 320, parameter_name="HazeDistance", default_value=240000.0)
    depth = node(m, unreal.MaterialExpressionPixelDepth, -900, 440)
    div = node(m, unreal.MaterialExpressionDivide, -700, 380)
    link(depth, div, "A")
    link(haze_dist, div, "B")
    sat = node(m, unreal.MaterialExpressionSaturate, -550, 380)
    link(div, sat)
    amt = node(m, unreal.MaterialExpressionMultiply, -400, 380)
    link(sat, amt, "A")
    link(haze_str, amt, "B")
    mix = node(m, unreal.MaterialExpressionLinearInterpolate, -200, 0)
    link(lit, mix, "A")
    link(haze_col, mix, "B")
    link(amt, mix, "Alpha")
    return mix


def build_lit_material():
    m, path = fresh_material("M_TunnelLit")
    MEL.connect_material_property(hazed_colour(m), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    EAL.save_asset(path)


def build_shell_material():
    m, path = fresh_material("M_TunnelShell", translucent=True)
    MEL.connect_material_property(hazed_colour(m), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    op = node(m, unreal.MaterialExpressionScalarParameter, -700, 600, parameter_name="Opacity", default_value=0.25)
    boost = node(m, unreal.MaterialExpressionScalarParameter, -700, 760, parameter_name="FresnelBoost", default_value=0.1)
    fres = node(m, unreal.MaterialExpressionFresnel, -700, 900, exponent=6.0, base_reflect_fraction=0.0)
    fb = node(m, unreal.MaterialExpressionMultiply, -450, 820)
    link(fres, fb, "A")
    link(boost, fb, "B")
    total = node(m, unreal.MaterialExpressionAdd, -250, 700)
    link(op, total, "A")
    link(fb, total, "B")
    sat = node(m, unreal.MaterialExpressionSaturate, -100, 700)
    link(total, sat)
    MEL.connect_material_property(sat, "", unreal.MaterialProperty.MP_OPACITY)
    MEL.recompile_material(m)
    EAL.save_asset(path)


def build_sky_material():
    """Procedural galaxy: dark starfield bands, magenta nebula clouds, cream/teal/pink planets, hard-edged stars (palette from the approved r2_sky plates)."""
    m, path = fresh_material("M_T2Sky")
    wp = node(m, unreal.MaterialExpressionWorldPosition, -1400, 0)
    op = node(m, unreal.MaterialExpressionObjectPositionWS, -1400, 120)
    sub = node(m, unreal.MaterialExpressionSubtract, -1200, 0)
    link(wp, sub, "A")
    link(op, sub, "B")
    dirn = node(m, unreal.MaterialExpressionNormalize, -1000, 0)
    link(sub, dirn)
    code = f"""
    float3 bg = {hlsl_col('#130A20')};
    float3 bg2 = {hlsl_col('#20132E')};
    // two value-noise fields (5 octaves) for cloud presence and colour
    float n1 = 0.0; float n2 = 0.0;
    for (int fld = 0; fld < 2; fld++)
    {{
        float amp = 0.5; float tot = 0.0;
        float3 q = Dir * (fld == 0 ? 2.1 : 3.7) + float3(3.1, 1.7, 5.3) * (fld + 1);
        for (int o = 0; o < 5; o++)
        {{
            float3 i0 = floor(q); float3 f = frac(q); f = f * f * (3.0 - 2.0 * f);
            float v = 0.0;
            for (int c = 0; c < 8; c++)
            {{
                float3 o3 = float3(c & 1, (c >> 1) & 1, (c >> 2) & 1);
                float3 cell = i0 + o3;
                float hv = frac(sin(dot(cell, float3(12.9898, 78.233, 45.164))) * 43758.5453);
                float3 w = lerp(1.0 - f, f, o3);
                v += hv * w.x * w.y * w.z;
            }}
            tot += v * amp; amp *= 0.5; q = q * 2.03 + 11.7;
        }}
        if (fld == 0) n1 = tot; else n2 = tot;
    }}
    // dark starfield bands between the clouds
    float band = smoothstep(-0.35, 0.25, sin(Dir.z * 5.0 + n2 * 4.0));
    float cloud = smoothstep(0.30, 0.60, n1) * band;
    float3 cloudCol = lerp({hlsl_col('#5D1853')}, {hlsl_col('#972274')}, smoothstep(0.35, 0.6, n2));
    cloudCol = lerp(cloudCol, {hlsl_col('#D9399D')}, smoothstep(0.55, 0.8, n2) * smoothstep(0.55, 0.9, n1));
    cloudCol = lerp(cloudCol, {hlsl_col('#E361B0')}, smoothstep(0.7, 0.9, n1 * n2 * 1.6));
    float3 col = lerp(lerp(bg, bg2, n2), cloudCol, cloud);
    // planets: one jittered disc per cell of the direction grid
    float3 pq = Dir * 2.6;
    for (int pz = 0; pz < 1; pz++)
    {{
        float3 cell = floor(pq);
        float h1 = frac(sin(dot(cell, float3(127.1, 311.7, 74.7))) * 43758.5453);
        float h2 = frac(sin(dot(cell, float3(269.5, 183.3, 246.1))) * 43758.5453);
        float h3 = frac(sin(dot(cell, float3(113.5, 271.9, 124.6))) * 43758.5453);
        float h4 = frac(sin(dot(cell, float3(419.2, 371.9, 33.3))) * 43758.5453);
        float3 centre = cell + 0.25 + 0.5 * float3(h1, h2, h3);
        float r = 0.10 + 0.10 * h4;
        float3 d = pq - centre;
        float dist = length(d);
        if (h4 > 0.35 && dist < r)
        {{
            float3 pc = lerp({hlsl_col('#EAC6B9')}, {hlsl_col('#6CB8BA')}, step(0.5, h1));
            pc = lerp(pc, {hlsl_col('#E361B0')}, step(0.85, h2));
            float shade = 0.45 + 0.55 * saturate(dot(normalize(d), normalize(float3(-0.5, 0.4, 0.75))));
            col = pc * shade;
        }}
    }}
    // stars
    float stars = 0.0;
    for (int k = 0; k < 2; k++)
    {{
        float scale = (k == 0) ? 70.0 : 150.0;
        float3 q = Dir * scale;
        float3 cell = floor(q);
        float h = frac(sin(dot(cell, float3(12.9898, 78.233, 45.164))) * 43758.5453);
        float3 f = frac(q) - 0.5;
        float keep = (k == 0) ? 0.93 : 0.96;
        stars += step(keep, h) * step(length(f), (k == 0) ? 0.18 : 0.13);
    }}
    col = lerp(col, float3(1.0, 1.0, 1.0), saturate(stars));
    return col;
    """
    cust = node(m, unreal.MaterialExpressionCustom, -600, 0)
    cust.set_editor_property("code", code)
    cust.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    ci = unreal.CustomInput()
    ci.set_editor_property("input_name", "Dir")
    cust.set_editor_property("inputs", [ci])
    link(dirn, cust, "Dir")
    MEL.connect_material_property(cust, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    EAL.save_asset(path)


def make_planet_instance(name, base_hex, emissive_hex=None, strength=0.0):
    path = f"{ZDIR}/{name}"
    mi = unreal.load_asset(path) if EAL.does_asset_exist(path) else AT.create_asset(name, ZDIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, unreal.load_asset("/Game/Art/CrustBucket/Materials/M_Cel"))
    MEL.set_material_instance_vector_parameter_value(mi, "BaseColor", hexcol(base_hex))
    if emissive_hex:
        MEL.set_material_instance_vector_parameter_value(mi, "EmissiveColor", hexcol(emissive_hex))
        MEL.set_material_instance_scalar_parameter_value(mi, "EmissiveStrength", strength)
    EAL.save_asset(path)
    return mi


# The look materials are rebuilt only when missing (or with T2_REBUILD_MATERIALS=1): they are committed assets and the rebuild is the slow part.
if os.environ.get("T2_REBUILD_MATERIALS") == "1" or not EAL.does_asset_exist(f"{ZDIR}/M_TunnelLit"):
    build_lit_material()
    build_shell_material()
    build_sky_material()
PLANETS = [unreal.load_asset(f"{ZDIR}/MI_T2_PlanetCream"), unreal.load_asset(f"{ZDIR}/MI_T2_PlanetTeal"), unreal.load_asset(f"{ZDIR}/MI_T2_Nebula")]
if os.environ.get("T2_REBUILD_MATERIALS") == "1" or not all(PLANETS):
    PLANETS = [make_planet_instance("MI_T2_PlanetCream", "#EAC6B9"), make_planet_instance("MI_T2_PlanetTeal", "#6CB8BA"),
               make_planet_instance("MI_T2_Nebula", "#D9399D", "#D9399D", 1.2)]


# ------------------------------------------------------------------ the path
TURNS = L.TURNS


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

# Radius profile (distance along the tunnel, radius): wide in the bends, narrow on the straights.
PROFILE = L.PROFILE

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
sky.static_mesh_component.set_material(0, unreal.load_asset(f"{ZDIR}/M_T2Sky"))
sky.static_mesh_component.set_collision_profile_name("NoCollision")
sky.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
sky.static_mesh_component.set_editor_property("generate_overlap_events", False)
sky.static_mesh_component.set_cast_shadow(False)

# Planets and nebulae outside the shell (decoration only, no collision), at a distance so they read through the transparent tube.
moon_mats = [PLANETS[0], PLANETS[1]]
neb_mat = PLANETS[2]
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
    a.static_mesh_component.set_material(0, neb_mat if kind else moon_mats[k % 2])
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
track.set_editor_property("shell_opacity", 0.25)   # look tunables (T-068) keep their class defaults: see TunnelTrack.h, category Look
# ------------------------------------------------------------------ traffic, obstacles, patrol Enforcers and gates (T-061: planned in t2_layout.py)
plan_raw, patrol_raw, gate_raw = L.build()
plan, dropped = L.finish(plan_raw, patrol_raw, gate_raw)
for d in dropped:
    unreal.log(f"T2 layout dropped {d}")
enum_t = {"SMALL_DEBRIS": unreal.TrafficType.SMALL_DEBRIS, "CIVILIAN": unreal.TrafficType.CIVILIAN, "MEDIUM_ASTEROID": unreal.TrafficType.MEDIUM_ASTEROID,
          "CARGO": unreal.TrafficType.CARGO, "LARGE_ASTEROID": unreal.TrafficType.LARGE_ASTEROID, "STAR_CRUISER": unreal.TrafficType.STAR_CRUISER,
          "ENFORCER": unreal.TrafficType.ENFORCER}
enum_l = {"CENTRE": unreal.TunnelLane.CENTRE, "LEFT": unreal.TunnelLane.LEFT, "RIGHT": unreal.TunnelLane.RIGHT, "TOP": unreal.TunnelLane.TOP, "BOTTOM": unreal.TunnelLane.BOTTOM}


def make_placement(it):
    p = unreal.TunnelTrafficPlacement()
    p.set_editor_property("type", enum_t[it["type"]])
    p.set_editor_property("distance_cm", it["d"])
    p.set_editor_property("lane", enum_l[it["lane"]])
    p.set_editor_property("speed_cm_per_sec", it["speed"])
    p.set_editor_property("drift_amplitude_cm", it["amp"])
    p.set_editor_property("drift_period_sec", 5.0)
    # Drift across the lane: sideways for the top, bottom and centre lanes, up and down for the side lanes.
    p.set_editor_property("drift_dir", unreal.Vector2D(1.0, 0.0) if it["lane"] in ("TOP", "BOTTOM", "CENTRE") else unreal.Vector2D(0.0, 1.0))
    return p


track.set_editor_property("traffic_placements", [make_placement(i) for i in plan if not i["patrol"]])
track.set_editor_property("patrol_placements", [make_placement(i) for i in plan if i["patrol"]])
unreal.log(f"T2 traffic: {L.stats(plan, gate_raw)}")

enum_gate_l = enum_l
gates = []
for g in gate_raw:
    ox, oy = L.LANES[g["lane"]]
    # The 18 m hoop (radius 900, T-077) must fit inside the shell too.
    assert math.hypot(ox + g["off"][0], oy + g["off"][1]) + 900 + 300 < L.radius_at(g["d"]), g
    gp = unreal.TunnelGatePlacement()
    gp.set_editor_property("distance_cm", g["d"])
    gp.set_editor_property("lane", enum_l[g["lane"]])
    gp.set_editor_property("offset_cm", unreal.Vector2D(*g["off"]))
    gates.append(gp)
track.set_editor_property("gate_placements", gates)
unreal.log(f"T2 gates: {len(gates)}")

# ------------------------------------------------------------------ rating and look tuning for this map (T-061)
# Class defaults stay as the tests pin them; this map overrides them per instance. Numbers and how they were found: work/T-061/handoff.md.
track.set_editor_property("difficulty", unreal.TunnelDifficulty.EASY)
track.set_editor_property("customer_type", unreal.CustomerType.NONE)   # T-077: neutral for this playtest, so heat and ships hit count (the Story Bible's Hangry Hordes would ignore them)
track.set_editor_property("low_time_warn_sec", 10.0)
track.set_editor_property("star_thresholds", [float(v) for v in L.STAR_THRESHOLDS])
tuning = track.get_editor_property("score_tuning")
for k, v in L.SCORE_TUNING.items():
    tuning.set_editor_property(re.sub(r"(?<!^)(?=[A-Z])", "_", k).lower(), float(v))
track.set_editor_property("score_tuning", tuning)
# Look: thicker ribs (about 0.1 R), dimmer rails.
track.set_editor_property("minor_rib_thickness_r", 0.10)
track.set_editor_property("minor_rib_depth_r", 0.07)
track.set_editor_property("major_rib_thickness_r", 0.14)
track.set_editor_property("major_rib_depth_r", 0.10)
track.set_editor_property("rail_glow", 0.5)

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

# Enforcer encounters (T-093): the same four waves Scripts/place_t2_encounters.py places, so a rebuild keeps them.
for frac, entry, side, saucers, cruisers in L.ENCOUNTERS:
    enc = spawn(unreal.EnforcerEncounter, (0, 0, 0), label=f"Encounter_{entry}")
    wave = unreal.EnforcerWave()
    wave.set_editor_property("saucers", saucers)
    wave.set_editor_property("cruisers", cruisers)
    wave.set_editor_property("entry", getattr(unreal.EncounterEntry, entry))
    wave.set_editor_property("side", getattr(unreal.EncounterSide, side))
    wave.set_editor_property("spawn_delay_sec", 0.4)
    enc.set_editor_property("distance_cm", length * frac)
    enc.set_editor_property("wave", wave)
    enc.snap_to_track()

_f = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()) + MAP.replace("/Game/", "") + ".umap"
if os.path.exists(_f):
    os.chmod(_f, stat.S_IWRITE | stat.S_IREAD)   # the map file is read-only in git
outline_volume.ensure(eas)   # T-119: the vehicle outline (custom stencil post-process), unbound
les.save_current_level()
unreal.log("T2_TunnelGreybox saved")
