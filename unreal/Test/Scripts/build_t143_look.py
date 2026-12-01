"""T-143: the performance pass, assets. Re-runnable.
  1. Lit toon: M_Cel and M_TunnelLit become Default Lit with a black base colour, no specular and full roughness. Their emissive two-tone toon term is unchanged (so the look stays the
     T-141 look), but a lit surface writes its world normal into the GBuffer, which the ink pass needs for crease lines.
  2. M_PP_Outline (the ink pass, instance MI_PP_Ink): adds normal-angle crease lines (CreaseAngleDeg, GBuffer normal on), colour-edge lines (ColorEdgeThreshold) and the toon ramp
     (ToonRampSteps, ToonRampStrength). Crease and colour-edge lines use the environment line weight (thinner than the vehicle silhouette).
  3. Cull distances on the set pieces of the three tunnel maps (LDMaxDrawDistance), then saves the maps.
  4. LODs (auto reduced) on the exit tower and the three landmarks.
Run: python tools/unreal/run_python.py unreal/Test/Scripts/build_t143_look.py
"""
import os
import stat

import unreal

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


def hexcol(h, a=1.0):
    h = h.lstrip("#")
    r, g, b = (int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4))
    lin = lambda c: ((c + 0.055) / 1.055) ** 2.4 if c > 0.04045 else c / 12.92
    return unreal.LinearColor(lin(r), lin(g), lin(b), a)


def unlock(asset_path, ext=".uasset"):
    f = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()) + asset_path.replace("/Game/", "") + ext
    if os.path.exists(f):
        os.chmod(f, stat.S_IWRITE | stat.S_IREAD)


def node(mat, cls, x=0, y=0, **props):
    e = MEL.create_material_expression(mat, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


# ------------------------------------------------------------------------------------------------ 1. lit toon
LIT_SPEC = []


def make_lit(path):
    m = unreal.load_asset(path)
    unlock(path)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    if MEL.get_material_property_input_node(m, unreal.MaterialProperty.MP_BASE_COLOR) is None:
        MEL.connect_material_property(node(m, unreal.MaterialExpressionConstant3Vector, -1600, -400, constant=unreal.LinearColor(0, 0, 0, 1)), "", unreal.MaterialProperty.MP_BASE_COLOR)
    if MEL.get_material_property_input_node(m, unreal.MaterialProperty.MP_SPECULAR) is None:
        MEL.connect_material_property(node(m, unreal.MaterialExpressionConstant, -1600, -300, r=0.0), "", unreal.MaterialProperty.MP_SPECULAR)
    if MEL.get_material_property_input_node(m, unreal.MaterialProperty.MP_ROUGHNESS) is None:
        MEL.connect_material_property(node(m, unreal.MaterialExpressionConstant, -1600, -200, r=1.0), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(m)
    EAL.save_asset(path)
    unreal.log("LIT " + path)


for p in ["/Game/Art/CrustBucket/Materials/M_Cel", "/Game/Art/T2/M_TunnelLit"]:
    make_lit(p)

# every other opaque UNLIT toon master under /Game/Art (name M_Toon* / M_Cel*): reported, then made lit too
ar = unreal.AssetRegistryHelpers.get_asset_registry()
for ad in ar.get_assets_by_path("/Game/Art", recursive=True):
    n = str(ad.asset_name)
    if str(ad.asset_class_path.asset_name) == "Material" and (n.startswith("M_Toon") or n.startswith("M_Cel")):
        m = ad.get_asset()
        unreal.log(f"TOON MASTER {n} shading={m.get_editor_property('shading_model')} blend={m.get_editor_property('blend_mode')}")
        if m.get_editor_property("blend_mode") == unreal.BlendMode.BLEND_OPAQUE and m.get_editor_property("shading_model") == unreal.MaterialShadingModel.MSM_UNLIT:
            make_lit(str(ad.object_path).split(".")[0])

# ------------------------------------------------------------------------------------------------ 2. ink pass: creases, colour edges, ramp
DIR = "/Game/Art/M3"
path = f"{DIR}/M_PP_Outline"
mat = unreal.load_asset(path)
unlock(path)
MEL.delete_all_material_expressions(mat)
mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
mat.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)

# SceneTexture ids: SceneDepth 1, WorldNormal 8, CustomDepth 13, PostProcessInput0 14, CustomStencil 25.
INK = r"""
float2 inv = View.ViewSizeAndInvSize.zw * (View.ViewSizeAndInvSize.y / 1080.0);
float d0 = SceneTextureLookup(UV, 1, false).r;
float3 nraw = SceneTextureLookup(UV, 8, false).rgb * 2.0 - 1.0;
float hasN = dot(nraw, nraw) > 0.1 ? 1.0 : 0.0;
float3 n0 = hasN > 0.5 ? normalize(nraw) : float3(0, 0, 1);
float3 c0 = SceneColor.rgb;

// ---- vehicles: silhouette from the custom stencil, drawn outside the model (visible pixels only)
float cs = SceneTextureLookup(UV, 25, false).r;
float ccd = SceneTextureLookup(UV, 13, false).r;
bool centreVeh = cs > 0.5 && ccd <= d0 * 1.01 + 2.0;
float vhits = 0.0;
if (!centreVeh)
{
    float2 vp = inv * VehicleLine;
    [unroll]
    for (int i = 0; i < 12; i++)
    {
        float a = 0.5235988 * i;
        float2 uv2 = UV + float2(cos(a), sin(a)) * vp;
        float st = SceneTextureLookup(uv2, 25, false).r;
        float cd = SceneTextureLookup(uv2, 13, false).r;
        float sd = SceneTextureLookup(uv2, 1, false).r;
        vhits += (st > 0.5 && cd <= sd * 1.01 + 2.0) ? 1.0 : 0.0;
    }
}
float vedge = saturate(vhits * 0.6);

// ---- environment and model detail: depth steps, normal creases and colour edges, thin, faded with distance
float2 ep = inv * EnvLine;
float2 offs[4] = { float2(ep.x, 0), float2(-ep.x, 0), float2(0, ep.y), float2(0, -ep.y) };
float dn[4];
float dsum = 0.0; float nmax = 0.0; float cmax = 0.0;
[unroll]
for (int k = 0; k < 4; k++)
{
    float2 u = UV + offs[k];
    dn[k] = SceneTextureLookup(u, 1, false).r;
    float3 nk = SceneTextureLookup(u, 8, false).rgb * 2.0 - 1.0;
    // a neighbour without a GBuffer normal (sky, unlit) does not make a crease: the depth step covers silhouettes
    float nok = dot(nk, nk) > 0.1 ? 1.0 : 0.0;
    nmax = max(nmax, nok * (1.0 - saturate(dot(n0, normalize(nk)))));
    float3 ck = SceneTextureLookup(u, 14, false).rgb;
    float3 dc = abs(c0 - ck);
    cmax = max(cmax, dc.r + dc.g + dc.b);
}
// second difference of INVERSE depth: exactly 0 on any flat surface (even at grazing angles, no banding on the deck), large at a step or a crease
float i0 = 1.0 / max(d0, 1.0);
float lapX = abs(1.0 / max(dn[0], 1.0) + 1.0 / max(dn[1], 1.0) - 2.0 * i0);
float lapY = abs(1.0 / max(dn[2], 1.0) + 1.0 / max(dn[3], 1.0) - 2.0 * i0);
float lap = max(lapX, lapY) / i0;
float thr = DepthThreshold * (1.0 + d0 / 25000.0);
float dEdge = smoothstep(thr, thr * 3.0, lap);
// crease: the normals of neighbouring pixels differ by more than CreaseAngleDeg (1 - cos)
float creaseT = 1.0 - cos(radians(CreaseAngleDeg));
float nEdge = UseGBufferNormal * smoothstep(creaseT, creaseT * 1.6 + 0.01, nmax);
// colour edge: the scene colour jumps by more than ColorEdgeThreshold (sum of the channel differences); not across a soft gradient
float cEdge = smoothstep(ColorEdgeThreshold, ColorEdgeThreshold * 1.4, cmax) * ColorEdgeStrength;
float fade = 1.0 - smoothstep(FadeStart, FadeEnd, d0);
float eedge = saturate(max(max(dEdge, nEdge), cEdge)) * fade * (1.0 - vedge);
float isSky = step(FadeEnd * 2.0, d0);
eedge *= 1.0 - isSky;

// ---- crease AO from depth: neighbours clearly in front of this pixel within a short range darken it
float ao = 0.0;
float rpx = AORadius * (View.ViewSizeAndInvSize.y / 1080.0);
[unroll]
for (int j = 0; j < 8; j++)
{
    float a = 0.7853982 * j + 0.3;
    float2 u = UV + float2(cos(a), sin(a)) * View.ViewSizeAndInvSize.zw * rpx;
    float dj = SceneTextureLookup(u, 1, false).r;
    float diff = d0 - dj;
    ao += saturate(diff / max(d0 * 0.02, 1.0)) * (1.0 - saturate(diff / max(d0 * 0.25, 50.0)));
}
ao = saturate(ao / 8.0) * AOStrength * fade * (1.0 - isSky);

float3 col = c0;
if (Debug > 0.5 && Debug < 1.5) { return n0 * 0.5 + 0.5; }
if (Debug > 1.5 && Debug < 2.5) { return float3(dEdge, nEdge, cEdge); }
if (Debug > 2.5) { return frac(d0 / 10000.0); }
// ---- toon ramp: the brightness of the lit scene is stepped into ToonRampSteps bands (hue kept), blended by ToonRampStrength
float lum = dot(col, float3(0.299, 0.587, 0.114));
float stepped = floor(lum * ToonRampSteps + 0.5) / ToonRampSteps;
col = lerp(col, col * (stepped / max(lum, 0.001)), ToonRampStrength * hasN * (1.0 - isSky));   // only lit toon surfaces (they write a GBuffer normal), never the sky or the glass
col = lerp(col, col * AOTint.rgb, ao);
col = lerp(col, InkColor.rgb, saturate(eedge * EnvStrength));
col = lerp(col, InkColor.rgb, vedge);
return col;
"""

cu = node(mat, unreal.MaterialExpressionCustom, 0, 0)
cu.set_editor_property("code", INK)
cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
cu.set_editor_property("description", "InkLines")
names = ["UV", "SceneColor", "NormalDummy", "StencilDummy", "CustomDepthDummy", "SceneDepthDummy", "EnvLine", "VehicleLine", "InkColor",
         "DepthThreshold", "FadeStart", "FadeEnd", "EnvStrength", "AORadius", "AOStrength", "AOTint", "Debug", "UseGBufferNormal",
         "CreaseAngleDeg", "ColorEdgeThreshold", "ColorEdgeStrength", "ToonRampSteps", "ToonRampStrength"]
ins = []
for nm in names:
    ci = unreal.CustomInput()
    ci.set_editor_property("input_name", nm)
    ins.append(ci)
cu.set_editor_property("inputs", ins)
Y = [-300]


def src(cls, pin, **props):
    Y[0] += 140
    e = node(mat, cls, -700, Y[0], **props)
    MEL.connect_material_expressions(e, "", cu, pin)
    return e


sp = node(mat, unreal.MaterialExpressionScreenPosition, -700, -300)
MEL.connect_material_expressions(sp, "ViewportUV", cu, "UV")
for tex, pin in [(unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0, "SceneColor"), (unreal.SceneTextureId.PPI_WORLD_NORMAL, "NormalDummy"),
                 (unreal.SceneTextureId.PPI_CUSTOM_STENCIL, "StencilDummy"), (unreal.SceneTextureId.PPI_CUSTOM_DEPTH, "CustomDepthDummy"),
                 (unreal.SceneTextureId.PPI_SCENE_DEPTH, "SceneDepthDummy")]:
    Y[0] += 140
    e = node(mat, unreal.MaterialExpressionSceneTexture, -700, Y[0], scene_texture_id=tex)
    MEL.connect_material_expressions(e, "Color", cu, pin)
S = unreal.MaterialExpressionScalarParameter
V = unreal.MaterialExpressionVectorParameter
src(S, "EnvLine", parameter_name="EnvLineWeight", default_value=2.0)
src(S, "VehicleLine", parameter_name="VehicleLineWeight", default_value=2.6)
src(V, "InkColor", parameter_name="InkColor", default_value=hexcol("#14170A"))
src(S, "DepthThreshold", parameter_name="DepthThreshold", default_value=0.006)
src(S, "FadeStart", parameter_name="FadeStart", default_value=14000.0)
src(S, "FadeEnd", parameter_name="FadeEnd", default_value=65000.0)
src(S, "EnvStrength", parameter_name="EnvStrength", default_value=0.9)
src(S, "AORadius", parameter_name="AORadius", default_value=10.0)
src(S, "AOStrength", parameter_name="AOStrength", default_value=0.5)
src(S, "UseGBufferNormal", parameter_name="UseGBufferNormal", default_value=1.0)
src(S, "Debug", parameter_name="Debug", default_value=0.0)
src(V, "AOTint", parameter_name="AOTint", default_value=hexcol("#5A7B73"))
src(S, "CreaseAngleDeg", parameter_name="CreaseAngleDeg", default_value=float(os.environ.get("INK_CREASE", "28")))
src(S, "ColorEdgeThreshold", parameter_name="ColorEdgeThreshold", default_value=float(os.environ.get("INK_COLOR", "0.7")))
src(S, "ColorEdgeStrength", parameter_name="ColorEdgeStrength", default_value=float(os.environ.get("INK_COLOR_STRENGTH", "0.8")))
src(S, "ToonRampSteps", parameter_name="ToonRampSteps", default_value=float(os.environ.get("INK_RAMP_STEPS", "6")))
src(S, "ToonRampStrength", parameter_name="ToonRampStrength", default_value=float(os.environ.get("INK_RAMP_STRENGTH", "0.5")))
MEL.connect_material_property(cu, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(mat)
EAL.save_asset(path)

INST = f"{DIR}/MI_PP_Ink"
unlock(INST)
mi = unreal.load_asset(INST)
MEL.set_material_instance_parent(mi, mat)
MEL.set_material_instance_scalar_parameter_value(mi, "EnvLineWeight", 2.0)
MEL.set_material_instance_scalar_parameter_value(mi, "VehicleLineWeight", 2.6)
MEL.set_material_instance_scalar_parameter_value(mi, "UseGBufferNormal", 1.0)   # T-141 left an override of 0 here
MEL.set_material_instance_scalar_parameter_value(mi, "Debug", float(os.environ.get("INK_DEBUG", "0")))
EAL.save_asset(INST)
unreal.log("T143 ink material built")

# ------------------------------------------------------------------------------------------------ 3. cull distances of the set pieces, per map (cm)
TUNNELS = ["/Game/Maps/T2_TunnelGreybox", "/Game/Maps/M3_SauceNebulaBypass", "/Game/Maps/M3_PepperoniRingsLoop"]
CULL = {"SM_ExitBay_Tower": 350000.0, "SM_ExitBay_DropRing": 300000.0, "SM_ExitBay_Pad": 250000.0, "SM_ExitBay_CustomerCapsule": 250000.0,
        "SM_Junction_Shop": 200000.0, "SM_Junction_LaunchRamp": 200000.0, "SM_Junction_KerbLight": 120000.0,
        "SM_Police_Gantry": 150000.0, "SM_Police_Garage": 150000.0, "SM_Stakeout_Alcove": 150000.0, "SM_Stakeout_Billboard": 150000.0,
        "SM_OnRamp_SideTube": 150000.0, "SM_Roadblock_Barrier": 150000.0, "SM_Roadblock_Cone": 120000.0, "SM_Roadblock_Slots": 120000.0}
for m in TUNNELS:
    unlock(m, ".umap")
    les.load_level(m)
    n = 0
    for a in eas.get_all_level_actors():
        if not isinstance(a, unreal.StaticMeshActor):
            continue
        c = a.static_mesh_component
        sm = c.get_editor_property("static_mesh")
        if sm is not None and str(sm.get_name()) in CULL:
            c.set_editor_property("ld_max_draw_distance", CULL[str(sm.get_name())])
            n += 1
    les.save_current_level()
    unreal.log(f"CULL set on {n} set pieces in {m}")

# 4. LODs need a full editor (GEditor): see build_t143_lods.py
unreal.log("T143 look done")
