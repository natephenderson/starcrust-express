"""Imports the four Crust Bucket FBX files into /Game/Art/CrustBucket/ and prints their bounds and material slots."""
import os
import unreal

project_dir = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
root = os.path.normpath(project_dir)
while not os.path.exists(os.path.join(root, "game.json")):
    root = os.path.dirname(root)
export_dir = os.path.join(root, "art", "export")
DEST = "/Game/Art/CrustBucket"
NAMES = ["SM_CrustBucket_Hull", "SM_CrustBucket_Dome", "SM_CrustBucket_Topper", "SM_Pip_Seated"]

tasks = []
for n in NAMES:
    t = unreal.AssetImportTask()
    t.filename = os.path.join(export_dir, n + ".fbx")
    t.destination_path = DEST
    t.destination_name = n
    t.automated = True
    t.replace_existing = True
    t.replace_existing_settings = True
    t.save = True
    o = unreal.FbxImportUI()
    o.import_mesh = True
    o.import_materials = False
    o.import_textures = False
    o.import_as_skeletal = False
    o.import_animations = False
    o.static_mesh_import_data.set_editor_property("combine_meshes", True)
    t.options = o
    tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for n in NAMES:
    m = unreal.load_asset(f"{DEST}/{n}")
    b = m.get_bounding_box()
    print("MESH", n, "min", b.min, "max", b.max, "slots", [str(s.material_slot_name) for s in m.static_materials], "tris", m.get_num_triangles(0) if hasattr(m, "get_num_triangles") else "?")
