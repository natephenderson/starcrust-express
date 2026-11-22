"""Adds (or refreshes) an unbound PostProcessVolume with the M_PP_Outline blendable to the level given after '--'
(default /Game/Maps/M1_FlightTest) and saves it."""
import sys
import unreal

args = [a for a in sys.argv[1:] if a.startswith("/Game")]
print("ARGS", sys.argv)
MAP = args[0] if args else "/Game/Maps/M1_FlightTest"
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
print("LOAD", les.load_level(MAP))
for a in eas.get_all_level_actors():
    if a.get_actor_label() == "OutlineVolume":
        eas.destroy_actor(a)
v = eas.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
v.set_actor_label("OutlineVolume")
v.set_editor_property("unbound", True)
mat = unreal.load_asset("/Game/Art/CrustBucket/Materials/M_PP_Outline")
s = v.get_editor_property("settings")
wb = s.get_editor_property("weighted_blendables")
entry = unreal.WeightedBlendable(weight=1.0, object=mat)
wb.set_editor_property("array", [entry])
s.set_editor_property("weighted_blendables", wb)
v.set_editor_property("settings", s)
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
print("WORLD", w.get_path_name())
print("SAVE", les.save_current_level(), unreal.EditorLoadingAndSavingUtils.save_map(w, MAP))
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
unreal.log("OUTLINE VOLUME SAVED " + MAP)
