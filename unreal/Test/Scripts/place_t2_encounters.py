"""Places the four Enforcer encounters of the Cheddar Reach Run in T2_TunnelGreybox (T-093) and saves the map. Replaces any encounters already there.
Run: python tools/unreal/run_python.py unreal/Test/Scripts/place_t2_encounters.py   (the map file is read-only in git: the flag is cleared first)
"""
import os
import stat
import sys

import unreal

try:
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
except NameError:
    sys.path.insert(0, os.path.join(unreal.Paths.project_dir(), "Scripts"))
import t2_layout as L

MAP = "/Game/Maps/T2_TunnelGreybox"
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les.load_level(MAP)
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.EnforcerEncounter):
    eas.destroy_actor(a)
track = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.TunnelTrack)[0]
length = track.get_length_cm()
for frac, entry, side, saucers, cruisers in L.ENCOUNTERS:
    e = eas.spawn_actor_from_class(unreal.EnforcerEncounter, unreal.Vector(0, 0, 0))
    wave = unreal.EnforcerWave()
    wave.set_editor_property("saucers", saucers)
    wave.set_editor_property("cruisers", cruisers)
    wave.set_editor_property("entry", getattr(unreal.EncounterEntry, entry))
    wave.set_editor_property("side", getattr(unreal.EncounterSide, side))
    wave.set_editor_property("spawn_delay_sec", 0.4)
    e.set_editor_property("distance_cm", length * frac)
    e.set_editor_property("wave", wave)
    e.snap_to_track()
    e.set_actor_label(f"Encounter_{entry}")
    unreal.log(f"T-093: {entry} at {frac * 100:.0f}% = {length * frac:.0f} cm of {length:.0f}")

path = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()) + "Maps/T2_TunnelGreybox.umap"
if os.path.exists(path):
    os.chmod(path, stat.S_IWRITE | stat.S_IREAD)
les.save_current_level()
unreal.log("T2_TunnelGreybox saved with encounters")
