"""T-119 / T-141: adds (or refreshes) the look volume (ink lines, AO, grade) in the three tunnel maps and the title map, the light height fog and the look values of the
tunnel track in the tunnels, and saves them. Re-runnable. The map files are read-only in git: the flag is cleared first.
Run: python tools/unreal/run_python.py unreal/Test/Scripts/add_m3_outline_volumes.py"""
import os
import stat
import sys

import unreal

try:
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
except NameError:
    sys.path.insert(0, os.path.join(unreal.Paths.project_dir(), "Scripts"))
import outline_volume

TUNNELS = ["/Game/Maps/T2_TunnelGreybox", "/Game/Maps/M3_SauceNebulaBypass", "/Game/Maps/M3_PepperoniRingsLoop"]
MAPS = TUNNELS + ["/Game/Maps/M3_Title"]
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
content = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())


def srgb(h):
    h = h.lstrip("#")
    c = [int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    c = [((v + 0.055) / 1.055) ** 2.4 if v > 0.04045 else v / 12.92 for v in c]
    return unreal.LinearColor(c[0], c[1], c[2], 1.0)


for m in MAPS:
    f = content + m.replace("/Game/", "") + ".umap"
    if os.path.exists(f):
        os.chmod(f, stat.S_IWRITE | stat.S_IREAD)
    les.load_level(m)
    outline_volume.ensure(eas)
    if m in TUNNELS:
        track = next((a for a in eas.get_all_level_actors() if a.get_class().get_name() == "TunnelTrack"), None)
        loc = track.get_actor_location() if track else unreal.Vector(0, 0, 0)
        outline_volume.ensure_fog(eas, loc)
        if track:
            # Drop the pastel haze: the baked distance haze goes to the deep sky teal and a light touch; the glass shell stops tinting the sky lavender.
            track.set_editor_property("haze_color", srgb("#4C8E92"))
            track.set_editor_property("haze_strength", 0.28)
            track.set_editor_property("shell_tint", srgb("#3E7E7A"))
            track.set_editor_property("shell_opacity", 0.22)
    les.save_current_level()
    unreal.log("LOOK VOLUME SAVED " + m)
