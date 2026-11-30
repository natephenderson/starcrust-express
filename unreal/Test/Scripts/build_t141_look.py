"""T-141: the look-dev rendering pass, assets. Re-runnable (graphs are rebuilt in place so every reference stays valid).
  - M_Cel (opaque toon master): crisp two-tone shadow with a tinted shadow. Params: ShadowBandSharpness, ShadowThreshold, ShadowTint (+ the old BaseColor, EmissiveColor, EmissiveStrength, LightDir).
  - M_PP_Outline (/Game/Art/M3): the ink material. One post-process: depth + normal edge detection for the environment (EnvLineWeight px), the custom-stencil
    silhouette for vehicles (VehicleLineWeight px), and a cheap depth-based crease AO. Instance: MI_PP_Ink (what the maps carry).
Run: python tools/unreal/run_python.py unreal/Test/Scripts/build_t141_look.py
"""
import os
import stat

import unreal

MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary


def hexcol(h, a=1.0):
    h = h.lstrip("#")
    r, g, b = (int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4))
    lin = lambda c: ((c + 0.055) / 1.055) ** 2.4 if c > 0.04045 else c / 12.92
    return unreal.LinearColor(lin(r), lin(g), lin(b), a)


def unlock(asset_path):
    """Assets are read-only in git: clear the flag before saving."""
    f = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()) + asset_path.replace("/Game/", "") + ".uasset"
    if os.path.exists(f):
        os.chmod(f, stat.S_IWRITE | stat.S_IREAD)


def node(mat, cls, x=0, y=0, **props):
    e = MEL.create_material_expression(mat, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


# ------------------------------------------------------------------------------------------------ M_Cel
CEL = "/Game/Art/CrustBucket/Materials/M_Cel"
cel = unreal.load_asset(CEL)
unlock(CEL)
# delete_all_material_expressions asserts on M_Cel (rooted expression), so the old graph is kept: its parameter nodes are reused, the old banding nodes are orphaned.
existing = {}
seen = []
stack = [MEL.get_material_property_input_node(cel, unreal.MaterialProperty.MP_EMISSIVE_COLOR)]
while stack:
    e = stack.pop()
    if e is None or e in seen:
        continue
    seen.append(e)
    if hasattr(e, "get_editor_property") and isinstance(e, (unreal.MaterialExpressionScalarParameter, unreal.MaterialExpressionVectorParameter)):
        existing[str(e.get_editor_property("parameter_name"))] = e
    elif isinstance(e, unreal.MaterialExpressionPixelNormalWS):
        existing["__normal"] = e
    stack += list(MEL.get_inputs_for_material_expression(cel, e))
cel.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
n = lambda cls, i, **p: node(cel, cls, -1400 + (i % 6) * 200, 900 + (i // 6) * 170, **p)
code = """
float ndl = dot(normalize(N), normalize(L));
float t = ndl * 0.5 + 0.5;
float lit = saturate((t - Threshold) * Sharp + 0.5);
float3 shade = lerp(Tint, float3(1.0, 1.0, 1.0), lit);
return Base * shade + Glow;
"""
top = MEL.get_material_property_input_node(cel, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
fresh = not isinstance(top, unreal.MaterialExpressionCustom)
if not fresh:
    cu = top
    cu.set_editor_property("code", code)
    for k in ("ShadowThreshold", "ShadowBandSharpness", "ShadowTint"):
        pass
else:
    cu = n(unreal.MaterialExpressionCustom, 0)
    cu.set_editor_property("code", code)
    cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    cu.set_editor_property("description", "ToonTwoTone")
    ins = []
    for nm in ["N", "L", "Threshold", "Sharp", "Tint", "Base", "Glow"]:
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", nm)
        ins.append(ci)
    cu.set_editor_property("inputs", ins)
nrm = existing.get("__normal") or n(unreal.MaterialExpressionPixelNormalWS, 1)
ld = existing["LightDir"]
th = existing.get("ShadowThreshold") or n(unreal.MaterialExpressionScalarParameter, 3, parameter_name="ShadowThreshold", default_value=0.46)
sh = existing.get("ShadowBandSharpness") or n(unreal.MaterialExpressionScalarParameter, 4, parameter_name="ShadowBandSharpness", default_value=60.0)
tint = existing.get("ShadowTint") or n(unreal.MaterialExpressionVectorParameter, 5, parameter_name="ShadowTint", default_value=hexcol("#8DB0A8"))
tint.set_editor_property("default_value", hexcol("#8DB0A8"))
base = existing["BaseColor"]
if fresh:
    glow = n(unreal.MaterialExpressionMultiply, 9)
    MEL.connect_material_expressions(existing["EmissiveColor"], "", glow, "A")
    MEL.connect_material_expressions(existing["EmissiveStrength"], "", glow, "B")
    for src, pin in [(nrm, "N"), (ld, "L"), (th, "Threshold"), (sh, "Sharp"), (tint, "Tint"), (base, "Base"), (glow, "Glow")]:
        MEL.connect_material_expressions(src, "", cu, pin)
MEL.connect_material_property(cu, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
# Orphaned parameter nodes of the old banding graph (and of earlier runs) cannot be deleted from M_Cel (that asserts): rename them so they never shadow a live parameter.
live = set()
stack = [cu]
while stack:
    e = stack.pop()
    if e is None or e.get_path_name() in live:
        continue
    live.add(e.get_path_name())
    stack += list(MEL.get_inputs_for_material_expression(cel, e))
k_ = 0
for e in MEL.get_material_expressions(cel):
    if isinstance(e, (unreal.MaterialExpressionScalarParameter, unreal.MaterialExpressionVectorParameter)) and e.get_path_name() not in live:
        k_ += 1
        e.set_editor_property("parameter_name", f"Unused_{k_}")
MEL.recompile_material(cel)
EAL.save_asset(CEL)
unreal.log("M_Cel rebuilt")

# ------------------------------------------------------------------------------------------------ ink material
DIR = "/Game/Art/M3"
NAME = "M_PP_Outline"
path = f"{DIR}/{NAME}"
mat = unreal.load_asset(path)
unlock(path)
MEL.delete_all_material_expressions(mat)
mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
mat.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)

# SceneTexture ids (MaterialSceneTextureId.h): SceneDepth 1, WorldNormal 8, CustomDepth 13, CustomStencil 25.
INK = r"""
float2 inv = View.ViewSizeAndInvSize.zw * (View.ViewSizeAndInvSize.y / 1080.0);
float d0 = SceneTextureLookup(UV, 1, false).r;
float3 n0 = normalize(SceneTextureLookup(UV, 8, false).rgb * 2.0 - 1.0);
if (dot(n0, n0) < 0.1) { n0 = float3(0, 0, 1); }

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

// ---- environment: depth + normal edges, thin, faded with distance
float2 ep = inv * EnvLine;
float2 offs[4] = { float2(ep.x, 0), float2(-ep.x, 0), float2(0, ep.y), float2(0, -ep.y) };
float dn[4]; float3 nn[4];
float dsum = 0.0; float nmax = 0.0;
[unroll]
for (int k = 0; k < 4; k++)
{
    float2 u = UV + offs[k];
    dn[k] = SceneTextureLookup(u, 1, false).r;
    nn[k] = normalize(SceneTextureLookup(u, 8, false).rgb * 2.0 - 1.0);
    nmax = max(nmax, 1.0 - saturate(dot(n0, nn[k])));
}
// second difference of INVERSE depth: exactly 0 on any flat surface (even at grazing angles, no banding on the deck), large at a step or a crease
float i0 = 1.0 / max(d0, 1.0);
float lapX = abs(1.0 / max(dn[0], 1.0) + 1.0 / max(dn[1], 1.0) - 2.0 * i0);
float lapY = abs(1.0 / max(dn[2], 1.0) + 1.0 / max(dn[3], 1.0) - 2.0 * i0);
float lap = max(lapX, lapY) / i0;
float thr = DepthThreshold * (1.0 + d0 / 25000.0);
float dEdge = smoothstep(thr, thr * 3.0, lap);
// The GBuffer normal is not written for unlit toon surfaces (Substrate), so it only joins when UseGBufferNormal > 0; creases come from the inverse depth above.
float nEdge = UseGBufferNormal * saturate((nmax - NormalThreshold) * 8.0);
float fade = 1.0 - smoothstep(FadeStart, FadeEnd, d0);
float eedge = saturate(max(dEdge, nEdge)) * fade * (1.0 - vedge);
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

float3 col = SceneColor.rgb;
if (Debug > 0.5 && Debug < 1.5) { return n0 * 0.5 + 0.5; }
if (Debug > 1.5 && Debug < 2.5) { return float3(dEdge, nEdge, 0); }
if (Debug > 2.5) { return frac(d0 / 10000.0); }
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
         "DepthThreshold", "NormalThreshold", "FadeStart", "FadeEnd", "EnvStrength", "AORadius", "AOStrength", "AOTint", "Debug", "UseGBufferNormal"]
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
    MEL.connect_material_expressions(e, "", cu, pin) if cls not in (unreal.MaterialExpressionScreenPosition, unreal.MaterialExpressionSceneTexture) else None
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
src(S, "NormalThreshold", parameter_name="NormalThreshold", default_value=0.12)
src(S, "FadeStart", parameter_name="FadeStart", default_value=14000.0)
src(S, "FadeEnd", parameter_name="FadeEnd", default_value=65000.0)
src(S, "EnvStrength", parameter_name="EnvStrength", default_value=0.9)
src(S, "AORadius", parameter_name="AORadius", default_value=10.0)
src(S, "AOStrength", parameter_name="AOStrength", default_value=0.5)
src(S, "UseGBufferNormal", parameter_name="UseGBufferNormal", default_value=0.0)
src(S, "Debug", parameter_name="Debug", default_value=0.0)
src(V, "AOTint", parameter_name="AOTint", default_value=hexcol("#5A7B73"))
MEL.connect_material_property(cu, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(mat)
EAL.save_asset(path)

INST = f"{DIR}/MI_PP_Ink"
mi = unreal.load_asset(INST) if EAL.does_asset_exist(INST) else AT.create_asset("MI_PP_Ink", DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
MEL.set_material_instance_parent(mi, mat)
MEL.set_material_instance_scalar_parameter_value(mi, "EnvLineWeight", 2.0)
MEL.set_material_instance_scalar_parameter_value(mi, "VehicleLineWeight", 2.6)
EAL.save_asset(INST)
MEL.set_material_instance_scalar_parameter_value(mi, "Debug", float(os.environ.get("INK_DEBUG", "0")))
EAL.save_asset(INST)
unreal.log("M_PP_Outline (ink) + MI_PP_Ink built")

# The sky dome and its clouds are M_Cel instances: they are flat backdrops, so no tinted shadow band across them (planets and moon keep it).
# Deeper, less washed teal sky (concept frame 1: about #6C9EA2).
SKY_TEAL = {"MI_Sky_Low": "#6E888B", "MI_Sky_Mid": "#688489", "MI_Sky_Top": "#627E85"}
for nm in ["MI_Sky_Low", "MI_Sky_Mid", "MI_Sky_Top", "MI_Sky_Cloud", "MI_Sky_CloudShade"]:
    p = f"/Game/Art/M3/Materials/{nm}"
    unlock(p)
    sm = unreal.load_asset(p)
    MEL.set_material_instance_vector_parameter_value(sm, "ShadowTint", unreal.LinearColor(1, 1, 1, 1))
    if nm in SKY_TEAL:
        MEL.set_material_instance_vector_parameter_value(sm, "BaseColor", hexcol(SKY_TEAL[nm]))
    EAL.save_asset(p)
unreal.log("sky instances updated")

# ------------------------------------------------------------------------------------------------ tunnel structure (ribs, rails, deck): the same two-tone toon shadow
# M_TunnelLit is unlit flat colour; its lit colour (Color * Glow) gets the toon term before the haze. Edited in place (its graph is kept; one Custom node is inserted).
TL = "/Game/Art/T2/M_TunnelLit"
tl = unreal.load_asset(TL)
unlock(TL)
mix = MEL.get_material_property_input_node(tl, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
if mix is not None and isinstance(mix, unreal.MaterialExpressionLinearInterpolate):
    lit_in = MEL.get_inputs_for_material_expression(tl, mix)[0]
    already = isinstance(lit_in, unreal.MaterialExpressionCustom)
    if already:
        for e_ in MEL.get_inputs_for_material_expression(tl, lit_in):
            if isinstance(e_, unreal.MaterialExpressionVectorParameter) and str(e_.get_editor_property("parameter_name")) == "ShadowTint":
                e_.set_editor_property("default_value", hexcol("#9FB0A8"))
        MEL.recompile_material(tl)
        EAL.save_asset(TL)
    else:
        t2 = lambda cls, x, y, **p: node(tl, cls, x, y, **p)
        code2 = """
float ndl = dot(normalize(N), normalize(L));
float t = ndl * 0.5 + 0.5;
float lit = saturate((t - Threshold) * Sharp + 0.5);
return Col * lerp(Tint, float3(1.0, 1.0, 1.0), lit);
"""
        c2 = t2(unreal.MaterialExpressionCustom, -500, 700)
        c2.set_editor_property("code", code2)
        c2.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        c2.set_editor_property("description", "ToonTwoToneEnv")
        ins2 = []
        for nm in ["Col", "N", "L", "Threshold", "Sharp", "Tint"]:
            ci = unreal.CustomInput()
            ci.set_editor_property("input_name", nm)
            ins2.append(ci)
        c2.set_editor_property("inputs", ins2)
        nrm2 = t2(unreal.MaterialExpressionPixelNormalWS, -900, 700)
        ld2 = t2(unreal.MaterialExpressionVectorParameter, -900, 800, parameter_name="LightDir", default_value=unreal.LinearColor(0.45, -0.35, 0.82, 0))
        th2 = t2(unreal.MaterialExpressionScalarParameter, -900, 900, parameter_name="ShadowThreshold", default_value=0.46)
        sh2 = t2(unreal.MaterialExpressionScalarParameter, -900, 1000, parameter_name="ShadowBandSharpness", default_value=60.0)
        ti2 = t2(unreal.MaterialExpressionVectorParameter, -900, 1100, parameter_name="ShadowTint", default_value=hexcol("#9FB0A8"))
        MEL.connect_material_expressions(lit_in, "", c2, "Col")
        for src_, pin in [(nrm2, "N"), (ld2, "L"), (th2, "Threshold"), (sh2, "Sharp"), (ti2, "Tint")]:
            MEL.connect_material_expressions(src_, "", c2, pin)
        MEL.connect_material_expressions(c2, "", mix, "A")
        MEL.recompile_material(tl)
        EAL.save_asset(TL)
        unreal.log("M_TunnelLit toon shading added")
else:
    unreal.log_warning("M_TunnelLit emissive is not the haze lerp; toon shading skipped")
