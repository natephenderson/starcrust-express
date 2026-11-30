"""Builds /Game/Maps/M3_Title headless (T-106): the title map, the project's GameDefaultMap. The menu screens (UMG) live here.
An empty greybox: one PlayerStart so the game mode can start. Run: python tools/unreal/run_python.py unreal/Test/Scripts/build_m3_title.py
"""
import unreal

MAP = "/Game/Maps/M3_Title"

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

if unreal.EditorAssetLibrary.does_asset_exist(MAP):
    les.load_level(MAP)
else:
    les.new_level(MAP)

for a in eas.get_all_level_actors():
    if isinstance(a, unreal.PlayerStart):
        eas.destroy_actor(a)
eas.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 100))
print("SAVE", les.save_current_level())
