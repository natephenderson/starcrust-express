"""Imports the HUD font (T-132): Content/UI/Fonts/ChakraPetch-Bold.ttf (SIL OFL, licence next to it) as /Game/UI/Fonts/FF_Techline (UFontFace) and the runtime UFont
/Game/UI/Fonts/F_Techline that HudStyle::Font() loads. The stock importer needs a Slate window, so UTechlineFontTools builds the assets. Re-runnable.
Run: python tools/unreal/run_python.py unreal/Test/Scripts/import_techline_font.py
"""
import unreal

ttf = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()) + "UI/Fonts/ChakraPetch-Bold.ttf"
ok = unreal.TechlineFontTools.build_font_assets(ttf, "/Game/UI/Fonts/FF_Techline", "/Game/UI/Fonts/F_Techline")
print("BUILT", ok)
assert ok, "font build failed"
