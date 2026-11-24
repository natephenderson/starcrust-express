"""Builds /Game/Art/T2/M_EnforcerBeam (T-056): the translucent unlit tractor beam. Params: Color (vector), Opacity (scalar, default 0.35).
Run: python tools/unreal/run_python.py unreal/Test/Scripts/build_enforcer_materials.py
"""
import unreal

ZDIR = "/Game/Art/T2"
NAME = "M_EnforcerBeam"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()

if EAL.does_asset_exist(f"{ZDIR}/{NAME}"):
    unreal.log("M_EnforcerBeam exists")
else:
    m = AT.create_asset(NAME, ZDIR, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("two_sided", True)
    col = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -400, 0)
    col.set_editor_property("parameter_name", "Color")
    col.set_editor_property("default_value", unreal.LinearColor(0.35, 1.0, 0.55, 1.0))
    MEL.connect_material_property(col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    op = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -400, 200)
    op.set_editor_property("parameter_name", "Opacity")
    op.set_editor_property("default_value", 0.35)
    MEL.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
    MEL.recompile_material(m)
    EAL.save_asset(f"{ZDIR}/{NAME}")
    unreal.log("M_EnforcerBeam created")
