"""T-119: adds (or refreshes) the vehicle outline volume in the three tunnel maps and saves them. Re-runnable. The map files are read-only in git: the flag is cleared first.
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

MAPS = ["/Game/Maps/T2_TunnelGreybox", "/Game/Maps/M3_SauceNebulaBypass", "/Game/Maps/M3_PepperoniRingsLoop"]
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
content = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())
for m in MAPS:
    f = content + m.replace("/Game/", "") + ".umap"
    if os.path.exists(f):
        os.chmod(f, stat.S_IWRITE | stat.S_IREAD)
    les.load_level(m)
    outline_volume.ensure(eas)
    les.save_current_level()
    unreal.log("OUTLINE VOLUME SAVED " + m)
