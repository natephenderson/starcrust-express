"""Sets the rating tunables on the T2_TunnelGreybox tunnel (T-060) and saves the map.
Run: python tools/unreal/run_python.py unreal/Test/Scripts/set_t2_star_thresholds.py
Round 7 (T-091): calibrated with the autopilot, see work/T-091/handoff.md.
"""
import unreal

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/T2_TunnelGreybox")
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
found = 0
for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.TunnelTrack):
    a.set_editor_property("star_thresholds", [100.0, 300.0, 410.0, 435.0])
    a.set_editor_property("difficulty", unreal.TunnelDifficulty.EASY)
    a.set_editor_property("customer_type", unreal.CustomerType.NONE)
    a.set_editor_property("low_time_warn_sec", 10.0)
    found += 1
unreal.log(f"T-060: set rating tunables on {found} tunnel(s)")
if found != 1:
    raise RuntimeError("expected exactly one TunnelTrack")
les.save_current_level()
unreal.log("T2_TunnelGreybox saved")
