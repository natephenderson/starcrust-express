"""T-119: builds /Game/Art/M3/M_PP_Outline, the vehicle outline post-process. Re-runnable (the graph is rebuilt).

A screen-space outline from the CUSTOM STENCIL mask: vehicles and Pip render custom depth with stencil >= 1 (C++), the tunnel track renders none, so only they are outlined.
A pixel is outline when it is not itself a visible vehicle pixel but a vehicle pixel lies within Thickness px of it (a silhouette drawn outside the model, never eating into the flat colour).
'Visible' means the custom depth is not behind the scene depth, so a vehicle hidden behind a rib or another ship is not outlined through it.
Parameters: Thickness (px at 1080p), OutlineColor.
Run: python tools/unreal/run_python.py unreal/Test/Scripts/build_m3_outline.py"""
import unreal

MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
DIR = "/Game/Art/M3"
NAME = "M_PP_Outline"

# Scene texture ids (MaterialSceneTextureId.h): SceneDepth 1, CustomDepth 13, CustomStencil 25.
CODE = """
float2 px = View.ViewSizeAndInvSize.zw * Thickness * (View.ViewSizeAndInvSize.y / 1080.0);
float centreStencil = SceneTextureLookup(UV, 25, false).r;
float centreCD = SceneTextureLookup(UV, 13, false).r;
float centreSD = SceneTextureLookup(UV, 1, false).r;
bool centreVehicle = centreStencil > 0.5 && centreCD <= centreSD * 1.01 + 2.0;
float hits = 0.0;
if (!centreVehicle)
{
    [unroll]
    for (int i = 0; i < 12; i++)
    {
        float a = 0.5235988 * i;
        float2 o = float2(cos(a), sin(a)) * px;
        float2 uv2 = UV + o;
        float st = SceneTextureLookup(uv2, 25, false).r;
        float cd = SceneTextureLookup(uv2, 13, false).r;
        float sd = SceneTextureLookup(uv2, 1, false).r;
        hits += (st > 0.5 && cd <= sd * 1.01 + 2.0) ? 1.0 : 0.0;
    }
}
float edge = saturate(hits * 0.6);
return lerp(SceneColor.rgb, OutlineColor.rgb, edge);
"""

path = f"{DIR}/{NAME}"
EAL.make_directory(DIR)
mat = unreal.load_asset(path) if EAL.does_asset_exist(path) else AT.create_asset(NAME, DIR, unreal.Material, unreal.MaterialFactoryNew())
MEL.delete_all_material_expressions(mat)
mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
mat.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)


def node(cls, x, y, **props):
    e = MEL.create_material_expression(mat, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def hexcol(h):
    h = h.lstrip("#")
    c = [int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    c = [((v + 0.055) / 1.055) ** 2.4 if v > 0.04045 else v / 12.92 for v in c]
    return unreal.LinearColor(c[0], c[1], c[2], 1.0)


cu = node(unreal.MaterialExpressionCustom, 0, 0)
cu.set_editor_property("code", CODE)
cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
cu.set_editor_property("description", "StencilOutline")
ins = []
for n in ["UV", "SceneColor", "StencilDummy", "CustomDepthDummy", "SceneDepthDummy", "Thickness", "OutlineColor"]:
    ci = unreal.CustomInput()
    ci.set_editor_property("input_name", n)
    ins.append(ci)
cu.set_editor_property("inputs", ins)
sp = node(unreal.MaterialExpressionScreenPosition, -700, -300)
sc = node(unreal.MaterialExpressionSceneTexture, -700, -150, scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
st = node(unreal.MaterialExpressionSceneTexture, -700, 0, scene_texture_id=unreal.SceneTextureId.PPI_CUSTOM_STENCIL)
cd = node(unreal.MaterialExpressionSceneTexture, -700, 150, scene_texture_id=unreal.SceneTextureId.PPI_CUSTOM_DEPTH)
sd = node(unreal.MaterialExpressionSceneTexture, -700, 300, scene_texture_id=unreal.SceneTextureId.PPI_SCENE_DEPTH)
th = node(unreal.MaterialExpressionScalarParameter, -700, 450, parameter_name="Thickness", default_value=2.6)
oc = node(unreal.MaterialExpressionVectorParameter, -700, 600, parameter_name="OutlineColor", default_value=hexcol("#1A1020"))
MEL.connect_material_expressions(sp, "ViewportUV", cu, "UV")
MEL.connect_material_expressions(sc, "Color", cu, "SceneColor")
MEL.connect_material_expressions(st, "Color", cu, "StencilDummy")
MEL.connect_material_expressions(cd, "Color", cu, "CustomDepthDummy")
MEL.connect_material_expressions(sd, "Color", cu, "SceneDepthDummy")
MEL.connect_material_expressions(th, "", cu, "Thickness")
MEL.connect_material_expressions(oc, "", cu, "OutlineColor")
MEL.connect_material_property(cu, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(mat)
EAL.save_asset(path)
unreal.log("M_PP_Outline built: " + path)
