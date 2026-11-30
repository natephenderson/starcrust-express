"""Builds the 11 menu widget blueprints under /Game/UI (T-106) and points the title map at the menu game mode.
Each WBP_* is a thin Widget Blueprint subclass of a C++ screen class (Source/Test/MenuWidgets.h): the C++ builds the widget tree from the flow views.
Re-runnable: existing assets are kept. Run: python tools/unreal/run_python.py unreal/Test/Scripts/build_m3_ui.py
"""
import unreal

SCREENS = {
    "WBP_Title": unreal.MenuTitleWidget,
    "WBP_NamePrompt": unreal.MenuNamePromptWidget,
    "WBP_RouteMap": unreal.MenuRouteMapWidget,
    "WBP_OrderCard": unreal.MenuOrderCardWidget,
    "WBP_Payout": unreal.MenuPayoutWidget,
    "WBP_Garage": unreal.MenuGarageWidget,
    "WBP_Profile": unreal.MenuProfileWidget,
    "WBP_Pause": unreal.MenuPauseWidget,
    "WBP_Options": unreal.MenuOptionsWidget,
    "WBP_Confirm": unreal.MenuConfirmWidget,
    "WBP_Toast": unreal.MenuToastWidget,
}

tools = unreal.AssetToolsHelpers.get_asset_tools()
for name, parent in SCREENS.items():
    path = "/Game/UI/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        print("EXISTS", path)
        continue
    factory = unreal.WidgetBlueprintFactory()
    factory.set_editor_property("parent_class", parent)
    asset = tools.create_asset(name, "/Game/UI", unreal.WidgetBlueprint, factory)
    print("CREATED", path, asset)
    if asset:
        unreal.EditorAssetLibrary.save_asset(path)

# The title map uses the menu game mode (no pawn, menu HUD).
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/M3_Title")
ws = unreal.EditorLevelLibrary.get_editor_world().get_world_settings()
ws.set_editor_property("default_game_mode", unreal.MenuGameMode)
print("GAMEMODE", ws.get_editor_property("default_game_mode"))
print("SAVE", les.save_current_level())
