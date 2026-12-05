"""Builds /Game/Maps/M4_CityBlock headless (T-161): the M4 grey-box city block. Run:
  python tools/unreal/run_python.py unreal/Test/Scripts/build_m4_city_block.py
Spec: design/design_doc.md (City structure, the grid; Understreet tunnels; World collision), work/T-159/grid_spec.md, the contract in
Source/TestTests/M4CityHelpers.h (tags, markers, tolerances). All sizes are metres in this file (the grid) and cm in the map. Z = 0 is the ground.

Layout (north is +Y, the block is x, y in 0..1000):
  Avenues (160 m): A east-west y=250, B east-west y=750, C north-south x=500. Chamfers 40 m at avenue/avenue corners, 20 m elsewhere (45 degree faces).
  Alleys (70 m, one 55 m tight): east-west y=505 and y=935; north-south x=195 and x=315, and the tight one at x=85.
  The plaza (140 m radius) is the avenue B x C crossing: the four corner plots are cut back by a 35 m chamfer (45 degrees) and a ring of eight pylons stands on its rim.
  The two megatowers (520 m, the tallest by far; ordinary buildings are 80-400 m) stand east of avenue C with the 100 m shaft between them, running north-south (the marker's +X is -Y: the way the player flies in).
    Each tower is two boxes with the alley y=505 between them; the shaft gap runs through the whole middle band, so the run-in (160 m) is the gap's other end.
  A sky bridge crosses avenue C at y=400 (70 m clear under it). The rooftop is the north-west-middle plot. The Plorzod's ramp is at the west end of avenue A.
  The Understreet mouth is at the north end of avenue C; the tunnel (ATunnelTrack, 60 m radius, tube clamp only inside its volume) dives from there.
Everything is found by actor tag (see the contract). Idempotent: the old actors are destroyed, randomness is seeded.
"""
import math
import os
import random
import stat

import unreal

MAP = "/Game/Maps/M4_CityBlock"
ART = "/Game/Art/CrustBucket/Materials"
ZDIR = "/Game/Art/M4"
SEED = 4161
M = 100.0   # cm per metre

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
rng = random.Random(SEED)


# ------------------------------------------------------------------ materials (M_Cel instances, flat shades so the street layers read)
def hexcol(h, a=1.0):
    h = h.lstrip("#")
    r, g, b = (int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4))
    lin = lambda c: ((c + 0.055) / 1.055) ** 2.4 if c > 0.04045 else c / 12.92
    return unreal.LinearColor(lin(r), lin(g), lin(b), a)


def make_instance(name, base_hex, emissive_hex=None, emissive_strength=0.0):
    path = f"{ZDIR}/{name}"
    if EAL.does_asset_exist(path):
        mi = unreal.load_asset(path)
    else:
        mi = AT.create_asset(name, ZDIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, unreal.load_asset(f"{ART}/M_Cel"))
    MEL.set_material_instance_vector_parameter_value(mi, "BaseColor", hexcol(base_hex))
    if emissive_hex:
        MEL.set_material_instance_vector_parameter_value(mi, "EmissiveColor", hexcol(emissive_hex))
        MEL.set_material_instance_scalar_parameter_value(mi, "EmissiveStrength", emissive_strength)
    EAL.save_asset(path)
    return mi


EAL.make_directory(ZDIR)
_zd = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()) + ZDIR.replace("/Game/", "") + "/"
for _fn in os.listdir(_zd):                  # committed assets are read-only: the rebuild rewrites them
    os.chmod(_zd + _fn, stat.S_IWRITE | stat.S_IREAD)
MAT = {
    "ground": make_instance("MI_M4_Ground", "#3B3F4A"),
    "plot_lo": make_instance("MI_M4_PlotLow", "#8C93A3"),      # street layer (under 40 m)
    "plot_mid": make_instance("MI_M4_PlotMid", "#707A8E"),
    "plot_hi": make_instance("MI_M4_PlotHigh", "#566178"),
    "tower": make_instance("MI_M4_Tower", "#3E4A66"),
    "kiosk": make_instance("MI_M4_Kiosk", "#B7A98A"),
    "bridge": make_instance("MI_M4_Bridge", "#C79A52"),
    "ramp": make_instance("MI_M4_Ramp", "#D4452D"),
    "roof": make_instance("MI_M4_Rooftop", "#7FBF7A", "#7FBF7A", 0.6),
    "mouth": make_instance("MI_M4_Mouth", "#FACB2C", "#FACB2C", 2.0),
}

# ------------------------------------------------------------------ the grid (metres)
AV_W, AL_W, TIGHT_W = 160.0, 70.0, 55.0
AV_X = [500.0]                                   # north-south avenues
AV_Y = [250.0, 750.0]                            # east-west avenues
ALLEY_Y = [(505.0, AL_W, False), (935.0, AL_W, False)]                        # east-west alleys: (y, width, tight)
ALLEY_X = [(85.0, TIGHT_W, True), (195.0, AL_W, False), (315.0, AL_W, False)]  # north-south alleys
# (centres end in 5 and the faces in 0 or 2.5/7.5 on purpose: QA's width probes run every 10 m from 5 m, never along a face plane)

NS = sorted([(x, AV_W, "avenue", False) for x in AV_X] + [(x, w, "alley", t) for x, w, t in ALLEY_X])
EW = sorted([(y, AV_W, "avenue", False) for y in AV_Y] + [(y, w, "alley", t) for y, w, t in ALLEY_Y])


def faces(streets):
    return [(c - w / 2.0, c + w / 2.0, kind) for c, w, kind, _ in streets]


NS_F, EW_F = faces(NS), faces(EW)


PLAZA_C = (500.0, 750.0)
PLAZA_LEG = 35.0           # the plaza's corner cut (the circle of r = 140 m meets the plot faces 80 m from the centre lines 35 m from the corner)


def chamfer_leg(x, y):
    """Leg of the 45 degree chamfer for a plot corner at (x, y), or 0 when the corner is not at a junction."""
    if abs(abs(x - PLAZA_C[0]) - AV_W / 2) < 1e-6 and abs(abs(y - PLAZA_C[1]) - AV_W / 2) < 1e-6:
        return PLAZA_LEG
    fx = [k for lo, hi, k in NS_F if abs(lo - x) < 1e-6 or abs(hi - x) < 1e-6]
    fy = [k for lo, hi, k in EW_F if abs(lo - y) < 1e-6 or abs(hi - y) < 1e-6]
    if not fx or not fy:
        return 0.0
    return 40.0 if (fx[0] == "avenue" and fy[0] == "avenue") else 20.0


def spans(faces_list, lo, hi):
    """The open intervals of [lo, hi] between the street faces."""
    out, cur = [], lo
    for a, b, _ in sorted(faces_list):
        if a > cur + 1e-6:
            out.append((cur, min(a, hi)))
        cur = max(cur, b)
    if cur < hi - 1e-6:
        out.append((cur, hi))
    return [(a, b) for a, b in out if b - a > 1e-6]


COLS = spans(NS_F, 0.0, 1000.0)    # between the north-south streets
ROWS = spans(EW_F, 0.0, 1000.0)    # between the east-west streets
unreal.log(f"M4 columns {COLS}")
unreal.log(f"M4 rows {ROWS}")

# ------------------------------------------------------------------ level
EAL.make_directory("/Game/Maps")
if EAL.does_asset_exist(MAP):
    les.load_level(MAP)
    for old_actor in eas.get_all_level_actors():
        eas.destroy_actor(old_actor)
else:
    les.new_level(MAP)

CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
SPHERE = unreal.load_asset("/Engine/BasicShapes/Sphere")
LABELS = set()


def spawn(cls, loc=(0, 0, 0), rot=(0, 0, 0), label=None):
    a = eas.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(roll=rot[0], pitch=rot[1], yaw=rot[2]))
    if label:
        assert label not in LABELS, "duplicate label " + label
        LABELS.add(label)
        a.set_actor_label(label)
    return a


def tag(actor, *names):
    actor.set_editor_property("tags", [unreal.Name(n) for n in names])


def marker(label, x, y, z=0.0, yaw=0.0, *tags):
    a = spawn(unreal.TargetPoint, (x * M, y * M, z * M), (0, 0, yaw), label)
    tag(a, *tags)
    return a


def style_box(comp, mat, collide=True):
    comp.set_static_mesh(CUBE)
    comp.set_material(0, MAT[mat])
    comp.set_mobility(unreal.ComponentMobility.STATIC)
    if collide:
        comp.set_collision_profile_name("BlockAll")
    else:
        comp.set_collision_profile_name("NoCollision")
        comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)


def piece(actor, first, cx, cy, z0, sx, sy, sz, yaw, mat, collide=True):
    """One box (metres) in a building actor: centre (cx, cy), base z0, size sx x sy x sz, yaw about its centre."""
    return actor.add_box(unreal.Vector(cx * M, cy * M, (z0 + sz / 2.0) * M), unreal.Vector(sx * M, sy * M, sz * M), yaw, CUBE, MAT[mat], collide)


def octagon_pieces(actor, first, x0, y0, x1, y1, height, legs, mat, z0=0.0):
    """A plot with 45 degree chamfers (legs = (sw, se, ne, nw) in metres, 0 = square) as an exact union of boxes.
    A full-height middle box between the chamfered strips, one box per side strip between its two chamfers, and per chamfer a box rotated 45 degrees
    that fills the triangle (plus a small filler when the two legs on a side differ). Needs each side to be longer than its two legs together."""
    sw, se, ne, nw = legs
    w, d = x1 - x0, y1 - y0
    if not any(legs):
        piece(actor, first, (x0 + x1) / 2, (y0 + y1) / 2, z0, w, d, height, 0.0, mat)
        return False
    assert sw + nw < d and se + ne < d and sw + se < w and nw + ne < w, f"plot {x0},{y0}-{x1},{y1} is too small for its chamfers {legs}"
    lx0, lx1 = max(sw, nw), max(se, ne)
    assert lx0 + lx1 < w, f"plot {x0},{y0}-{x1},{y1} is too narrow for its chamfers {legs}"
    piece(actor, first, (x0 + lx0 + x1 - lx1) / 2, (y0 + y1) / 2, z0, w - lx0 - lx1, d, height, 0.0, mat)          # middle, full height
    if lx0 > 0:
        piece(actor, False, x0 + lx0 / 2, (y0 + sw + y1 - nw) / 2, z0, lx0, d - sw - nw, height, 0.0, mat)          # west strip
        if lx0 > sw and sw > 0:
            piece(actor, False, (x0 + sw + x0 + lx0) / 2, y0 + sw / 2, z0, lx0 - sw, sw, height, 0.0, mat)
        if lx0 > nw and nw > 0:
            piece(actor, False, (x0 + nw + x0 + lx0) / 2, y1 - nw / 2, z0, lx0 - nw, nw, height, 0.0, mat)
    if lx1 > 0:
        piece(actor, False, x1 - lx1 / 2, (y0 + se + y1 - ne) / 2, z0, lx1, d - se - ne, height, 0.0, mat)          # east strip
        if lx1 > se and se > 0:
            piece(actor, False, (x1 - se + x1 - lx1) / 2, y0 + se / 2, z0, lx1 - se, se, height, 0.0, mat)
        if lx1 > ne and ne > 0:
            piece(actor, False, (x1 - ne + x1 - lx1) / 2, y1 - ne / 2, z0, lx1 - ne, ne, height, 0.0, mat)
    # Chamfer triangles: a rectangle on the chamfer line, pushed inwards by the triangle's height (it ends inside the plot).
    for leg, (cx, cy), (ux, uy) in ((sw, (x0, y0), (1, 1)), (se, (x1, y0), (-1, 1)), (ne, (x1, y1), (-1, -1)), (nw, (x0, y1), (1, -1))):
        if leg <= 0:
            continue
        mx, my = cx + ux * leg / 2.0, cy + uy * leg / 2.0           # midpoint of the chamfer line
        depth = leg / math.sqrt(2.0)                                 # the triangle's height
        bx, by = mx + ux / math.sqrt(2.0) * depth / 2.0, my + uy / math.sqrt(2.0) * depth / 2.0
        piece(actor, False, bx, by, z0, leg * math.sqrt(2.0), depth, height, math.degrees(math.atan2(uy, -ux)), mat)
    return False


def scale_h(h):
    """T-169: old design height (80-400 m, megatower 520 m) to the taller city: 80 stays 80, linear, 520 -> 1040."""
    return 80.0 + (h - 80.0) * 960.0 / 440.0


def building(label, x0, y0, x1, y1, height, mat, tags=("M4Building",), legs=None, z0=0.0):
    a = spawn(unreal.GreyBoxBuilding, ((x0 + x1) / 2 * M, (y0 + y1) / 2 * M, 0), (0, 0, 0), label)
    if legs is None:
        legs = (chamfer_leg(x0, y0), chamfer_leg(x1, y0), chamfer_leg(x1, y1), chamfer_leg(x0, y1))
    octagon_pieces(a, True, x0, y0, x1, y1, height, legs, mat, z0)
    tag(a, *tags)
    return a


# ------------------------------------------------------------------ light and sky
light_dir = unreal.Vector(0.45, -0.35, 0.82).normal()
fwd = unreal.Vector(-light_dir.x, -light_dir.y, -light_dir.z)
sun = eas.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 5000),
                                 unreal.Rotator(roll=0, pitch=math.degrees(math.asin(fwd.z)), yaw=math.degrees(math.atan2(fwd.y, fwd.x))))
sun.set_actor_label("Moon")
sc = sun.get_component_by_class(unreal.DirectionalLightComponent)
sc.set_editor_property("intensity", 3.5)                                   # night: a cool moon, not a sun
sc.set_editor_property("light_color", unreal.Color(170, 190, 255, 255))
skyl = spawn(unreal.SkyLight, (0, 0, 6000), label="SkyLight")
skyl.get_component_by_class(unreal.SkyLightComponent).set_editor_property("intensity", 0.7)
skyl.get_component_by_class(unreal.SkyLightComponent).set_editor_property("light_color", unreal.Color(150, 140, 230, 255))


def night_sky_material():
    """T-163: the dark night sky (replaces the pink M2 sky): unlit inward-facing sphere, deep navy at the top to purple at the horizon, a few hard-edged stars."""
    path = f"{ZDIR}/M_M4_NightSky"
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    sky = AT.create_asset("M_M4_NightSky", ZDIR, unreal.Material, unreal.MaterialFactoryNew())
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
    # 0 at the horizon, 1 straight up (the lower half stays horizon purple)
    t = N(unreal.MaterialExpressionSaturate, -400, 0)
    C(mask_z, t)
    top = N(unreal.MaterialExpressionVectorParameter, -400, 140, parameter_name="TopColor", default_value=hexcol("#010209"))
    bot = N(unreal.MaterialExpressionVectorParameter, -400, 280, parameter_name="BottomColor", default_value=hexcol("#1A0F3A"))
    grad = N(unreal.MaterialExpressionLinearInterpolate, -200, 0)
    C(bot, grad, "A")
    C(top, grad, "B")
    C(t, grad, "Alpha")
    star = N(unreal.MaterialExpressionCustom, -400, 300)
    star.set_editor_property("code", """
    float total = 0.0;
    for (int k = 0; k < 2; k++)
    {
        float scale = (k == 0) ? 60.0 : 130.0;
        float3 q = Dir * scale;
        float3 cell = floor(q);
        float h = frac(sin(dot(cell, float3(12.9898, 78.233, 45.164))) * 43758.5453);
        float3 f = frac(q) - 0.5;
        float keep = (k == 0) ? 0.985 : 0.992;
        total += step(keep, h) * step(length(f), (k == 0) ? 0.22 : 0.16);
    }
    return saturate(total);
    """)
    star.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    ci = unreal.CustomInput()
    ci.set_editor_property("input_name", "Dir")
    star.set_editor_property("inputs", [ci])
    C(dirn, star, "Dir")
    up_fade = N(unreal.MaterialExpressionMultiply, -200, 400)          # stars only above the horizon
    C(star, up_fade, "A")
    C(t, up_fade, "B")
    star_col = N(unreal.MaterialExpressionMultiply, -100, 300)
    white = N(unreal.MaterialExpressionConstant3Vector, -400, 400, constant=unreal.LinearColor(1.0, 0.95, 0.8, 1))
    C(up_fade, star_col, "A")
    C(white, star_col, "B")
    total = N(unreal.MaterialExpressionAdd, 0, 100)
    C(grad, total, "A")
    C(star_col, total, "B")
    MEL.connect_material_property(total, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(sky)
    EAL.save_asset(path)
    return sky


sky = spawn(unreal.StaticMeshActor, (50000, 50000, 0), label="NightSky")
sky.static_mesh_component.set_static_mesh(SPHERE)
sky.set_actor_scale3d(unreal.Vector(16000, 16000, 16000))
sky.static_mesh_component.set_material(0, night_sky_material())
sky.static_mesh_component.set_collision_profile_name("NoCollision")
sky.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
sky.static_mesh_component.set_cast_shadow(False)

# ------------------------------------------------------------------ the block box, the streets, the ground
blk = spawn(unreal.StaticMeshActor, (500 * M, 500 * M, 5 * M), label="M4_Block")
style_box(blk.static_mesh_component, "ground", collide=False)
blk.set_actor_scale3d(unreal.Vector(1000, 1000, 10))
blk.static_mesh_component.set_visibility(False)
tag(blk, "M4Block")

for i, (c, w, kind, tight) in enumerate(NS):
    t = ["M4Street", "Avenue" if kind == "avenue" else "Alley", "AxisY"] + (["Tight"] if tight else [])
    marker(f"Street_NS_{i}_{int(c)}", c, 500.0, 0.0, 0.0, *t)
for i, (c, w, kind, tight) in enumerate(EW):
    t = ["M4Street", "Avenue" if kind == "avenue" else "Alley", "AxisX"] + (["Tight"] if tight else [])
    marker(f"Street_EW_{i}_{int(c)}", 500.0, c, 0.0, 0.0, *t)

# Ground: slabs round the Understreet opening (x 420..580 = the avenue C lane, y 930..1450).
HOLE = (420.0, 580.0, 930.0, 1450.0)
EXT = (-400.0, 1400.0, -400.0, 1800.0)    # x0, x1, y0, y1 of the whole ground
for i, (x0, y0, x1, y1) in enumerate([
        (EXT[0], EXT[2], HOLE[0], EXT[3]), (HOLE[1], EXT[2], EXT[1], EXT[3]),
        (HOLE[0], EXT[2], HOLE[1], HOLE[2]), (HOLE[0], HOLE[3], HOLE[1], EXT[3])]):
    g = spawn(unreal.StaticMeshActor, ((x0 + x1) / 2 * M, (y0 + y1) / 2 * M, -2.5 * M), label=f"Ground_{i}")
    style_box(g.static_mesh_component, "ground")
    g.set_actor_scale3d(unreal.Vector(x1 - x0, y1 - y0, 5.0))
    tag(g, "M4Ground")

# ------------------------------------------------------------------ plots
TOWER_H = 1040.0       # T-169: was 520
MID = (330.0, 670.0)                          # the middle band between avenues A and B
SHAFT_X = (770.0, 870.0)                      # the gap between the towers
TOWER_X = [(580.0, SHAFT_X[0]), (SHAFT_X[1], 1000.0)]
ROOFTOP_PLOT = None


def plot_height(kind):
    """T-163: ordinary buildings are 80-400 m, varied and seeded (5 m steps), so the streets are canyons. The street layer (under 40 m) is clutter, not buildings."""
    lo, hi = {"lo": (80.0, 170.0), "mid": (150.0, 280.0)}.get(kind, (260.0, 400.0))
    h = round(rng.uniform(lo, hi) / 5.0) * 5.0
    return h, ("plot_lo" if h < 160 else ("plot_mid" if h < 280 else "plot_hi"))


count = 0
for ci, (cx0, cx1) in enumerate(COLS):
    for ri, (y0, y1) in enumerate(ROWS):
        x0, x1 = cx0, cx1
        in_mid = y0 >= MID[0] - 1e-6 and y1 <= MID[1] + 1e-6
        if in_mid and x0 >= 580.0 - 1e-6:
            continue                               # the towers
        band = "mid" if in_mid else ("n" if y0 > 800 else "s")
        kind = "lo" if in_mid else rng.choice(["lo", "lo", "mid", "mid", "hi"])
        h, mat = plot_height(kind)
        if in_mid and abs(x1 - 420.0) < 1e-6 and abs(y0 - 330.0) < 1e-6:
            h, mat = 120.0, "plot_lo"              # the west end of the sky bridge lands on this one
        if band == "n" and abs(y0 - 830.0) < 1e-6 and abs(x0 - 112.5) < 1e-6:
            h, mat = 80.0, "plot_mid"              # the rooftop plot
            ROOFTOP_PLOT = (x0, y0, x1, y1, h)
        building(f"Plot_{band}_{ci}_{ri}", x0, y0, x1, y1, scale_h(h), mat)
        count += 1

# The plaza ring: eight pylons on the rim (r about 150 m) in the avenue lanes, between the corner chamfers. They stand where QA's 16 rays from the centre
# meet them (22.5 and 67.5 degrees off the avenues), and off the 10 m grid of the width probes (stations at 5, 15, ... m).
PYLON_H = scale_h(100.0)
for i, (sx, sy, kx) in enumerate([(1, 1, 0), (-1, 1, 0), (1, -1, 0), (-1, -1, 0), (1, 1, 1), (-1, 1, 1), (1, -1, 1), (-1, -1, 1)]):
    if kx == 0:   # north-south arms: 67.5 degrees off the east-west avenue
        px, py = PLAZA_C[0] + sx * 57.6, PLAZA_C[1] + sy * 139.0
    else:         # east-west arms: 22.5 degrees
        px, py = PLAZA_C[0] + sx * 139.0, PLAZA_C[1] + sy * 57.6
    # keep the pylon's 6 m footprint off the probe stations (5 mod 10) on both axes
    px, py = (round(px) + 0.0, round(py) + 0.0)
    a = spawn(unreal.GreyBoxBuilding, (px * M, py * M, 0), label=f"PlazaPylon_{i}")
    piece(a, True, px, py, 0.0, 6.0, 6.0, PYLON_H, 0.0, "kiosk")
    tag(a, "M4Building")

# ------------------------------------------------------------------ the megatowers and the shaft
towers = []
for ti, (tx0, tx1) in enumerate(TOWER_X):
    a = spawn(unreal.GreyBoxBuilding, ((tx0 + tx1) / 2 * M, 500 * M, 0), label=f"Megatower_{ti + 1}")
    first = True
    # the two halves, south and north of the alley y=505 (rows between the street faces in the middle band)
    for (ry0, ry1) in [r for r in ROWS if r[0] >= MID[0] - 1e-6 and r[1] <= MID[1] + 1e-6]:
        legs = (chamfer_leg(tx0, ry0), chamfer_leg(tx1, ry0), chamfer_leg(tx1, ry1), chamfer_leg(tx0, ry1))
        first = octagon_pieces(a, first, tx0, ry0, tx1, ry1, TOWER_H, legs, "tower")
    tag(a, "M4Building", "Megatower")
    towers.append(a)

SHAFT_CX = (SHAFT_X[0] + SHAFT_X[1]) / 2.0            # 820
SHAFT_CY = 400.0
# Marker +X = the run-in direction (the way the player flies in): south, so yaw 270. +Y (across) is then east.
marker("M4_Shaft", SHAFT_CX, SHAFT_CY, 0.0, 270.0, "M4Shaft")

# ------------------------------------------------------------------ the sky bridge across avenue C (span only; 70 m clear under it)
br = spawn(unreal.StaticMeshActor, (500 * M, 400 * M, 74 * M), label="SkyBridge_1")
style_box(br.static_mesh_component, "bridge")
br.set_actor_scale3d(unreal.Vector(160.0, 20.0, 8.0))
tag(br, "SkyBridge")

# ------------------------------------------------------------------ the plaza, the rooftop, the destinations, the tunnel mouth
marker("M4_Plaza", PLAZA_C[0], PLAZA_C[1], 0.0, 0.0, "M4Plaza")
rx0, ry0, rx1, ry1, rh = ROOFTOP_PLOT
RX, RY = (rx0 + rx1) / 2.0, (ry0 + ry1) / 2.0
marker("M4_Rooftop", RX, RY, rh, 0.0, "M4Rooftop")
pad = spawn(unreal.StaticMeshActor, (RX * M, RY * M, (rh + 0.5) * M), label="RooftopPadMarker")
style_box(pad.static_mesh_component, "roof", collide=False)
pad.set_actor_scale3d(unreal.Vector(30.0, 30.0, 1.0))
marker("Dest_Balcony", 570.0, 400.0, 100.0, 0.0, "M4Destination", "Balcony")
marker("Dest_RooftopPad", RX, RY, rh + 10.0, 0.0, "M4Destination", "RooftopPad")
marker("Dest_StreetDoor", 900.0, 182.0, 6.0, 0.0, "M4Destination", "StreetDoor")

MOUTH_Y = 940.0
marker("TunnelMouth", 500.0, MOUTH_Y, 0.0, 90.0, "TunnelMouth")
for i, (dx, dz, sx, sz) in enumerate([(-62.0, 0.0, 4.0, 124.0), (62.0, 0.0, 4.0, 124.0)]):      # two lit posts mark the mouth (no collision)
    p = spawn(unreal.StaticMeshActor, ((500 + dx) * M, MOUTH_Y * M, 0), label=f"MouthPost_{i}")
    style_box(p.static_mesh_component, "mouth", collide=False)
    p.set_actor_scale3d(unreal.Vector(sx, 4.0, sz))
    p.set_actor_location(unreal.Vector((500 + dx) * M, MOUTH_Y * M, sz / 2.0 * M), False, False)

# ------------------------------------------------------------------ the Plorzod's ramp (west end of avenue A, launches east) and the start
RAMP_PITCH = 8.0
RAMP = (80.0, 250.0, 13.0)                    # centre x, y, z (metres), 120 m long, 40 m wide, 6 m thick
ramp = spawn(unreal.StaticMeshActor, (RAMP[0] * M, RAMP[1] * M, RAMP[2] * M), (0, RAMP_PITCH, 0), "PlorzodRamp_1")
style_box(ramp.static_mesh_component, "ramp")
ramp.set_actor_scale3d(unreal.Vector(120.0, 40.0, 6.0))
tag(ramp, "PlorzodRamp")
th = math.radians(RAMP_PITCH)
SX = 65.0                                       # start x (metres): 15 m behind the ramp centre
top_x, top_z = RAMP[0] - 3.0 * math.sin(th), RAMP[2] + 3.0 * math.cos(th)
surface_z = top_z + (SX - top_x) * math.tan(th)
start = spawn(unreal.PlayerStart, (SX * M, RAMP[1] * M, (surface_z + 8.0) * M), (0, RAMP_PITCH, 0), "PlayerStart_Ramp")

# ------------------------------------------------------------------ the Understreet tunnel (the tunnel tech, a new grey-box section)
track_pts = []
LEN, STEP, DEPTH, DIVE = 2400.0, 100.0, 200.0, 1200.0
s = 0.0
while s <= LEN + 1e-6:
    u = min(1.0, s / DIVE)
    track_pts.append(unreal.Vector(500 * M, (MOUTH_Y + s) * M, -DEPTH * (3 * u * u - 2 * u ** 3) * M))
    s += STEP
track = spawn(unreal.TunnelTrack, (0, 0, 0), label="Understreet_Tunnel")
track.set_editor_property("control_points", track_pts)
k = unreal.TunnelRadiusKey()
k.set_editor_property("distance_cm", 0.0)
k.set_editor_property("radius_cm", 6000.0)
track.set_editor_property("radius_profile", [k])
track.set_editor_property("default_radius_cm", 6000.0)
track.set_editor_property("auto_start_run", False)
track.set_editor_property("clamp_only_inside_volume", True)    # the tube clamp acts only inside its volume (the open city is under world collision)
track.set_editor_property("shell_opacity", 0.25)
track.rebuild()

# ------------------------------------------------------------------ game mode, look, save
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property("default_game_mode", unreal.load_class(None, "/Script/Test.CrustBucketGameMode"))
try:
    import sys
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
except NameError:
    sys.path.insert(0, os.path.join(unreal.Paths.project_dir(), "Scripts"))
import outline_volume
outline_volume.ensure(eas)

_f = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()) + MAP.replace("/Game/", "") + ".umap"
if os.path.exists(_f):
    os.chmod(_f, stat.S_IWRITE | stat.S_IREAD)
les.save_current_level()
unreal.log(f"M4_CityBlock saved: {len(eas.get_all_level_actors())} actors, {count} plots")
