"""Wrapper: run_python.py passes a backslash path that Unreal turns '\t' of 'tools' into a tab, so tools/unreal/import_art.py cannot be launched directly.
Run: python tools/unreal/run_python.py unreal/Test/Scripts/import_m3_art.py"""
import unreal
_p = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()).replace("\\", "/")
_root = _p
import os
while not os.path.exists(os.path.join(_root, "game.json")):
    _root = os.path.dirname(_root)
exec(compile(open(os.path.join(_root, "tools/unreal/import_art.py")).read(), "import_art.py", "exec"))
