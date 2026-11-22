"""Import every FBX in art/export/ into /Game/Art/.

Headless:  python tools/unreal/run_python.py tools/unreal/import_assets.py
Or inside an open editor's Python console:  exec(open(r"<game>/tools/unreal/import_assets.py").read())
Re-running replaces existing assets with the same name.
"""
import os

import unreal

project_dir = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
# Walk up from the Unreal project (unreal/<Game>/) to the game root that holds game.json.
game_root = os.path.normpath(project_dir)
while not os.path.exists(os.path.join(game_root, "game.json")):
    parent = os.path.dirname(game_root)
    if parent == game_root:
        raise RuntimeError("game.json not found above the Unreal project")
    game_root = parent
export_dir = os.path.join(game_root, "art", "export")

tasks = []
for name in sorted(os.listdir(export_dir)):
    if not name.lower().endswith(".fbx"):
        continue
    base = os.path.splitext(name)[0]
    folder = "/Game/Art/Characters" if base.startswith("SK_") else "/Game/Art/Props"
    task = unreal.AssetImportTask()
    task.filename = os.path.join(export_dir, name)
    task.destination_path = folder
    task.destination_name = base
    task.automated = True
    task.replace_existing = True
    task.save = True
    opts = unreal.FbxImportUI()
    opts.import_mesh = True
    opts.import_materials = True
    opts.import_textures = True
    opts.import_as_skeletal = base.startswith("SK_")
    opts.import_animations = base.startswith("SK_") or base.startswith("A_")
    task.options = opts
    tasks.append(task)

unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for t in tasks:
    print("Imported:", t.filename, "->", list(t.imported_object_paths))
