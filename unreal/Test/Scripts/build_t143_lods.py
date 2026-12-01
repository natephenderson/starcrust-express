"""T-143: LODs on the exit tower and the three landmarks (two reduced LODs each). StaticMeshEditorSubsystem.set_lods needs GEditor, which the headless
pythonscript commandlet does not have, so this runs in a full offscreen editor:
  python work/T-141/cap.py unreal/Test/Scripts/build_t143_lods.py work/T-143/lods lods
(or with the editor open: py <this file> in its Python console). Quits the editor when done."""
import os
import stat

import unreal

EAL = unreal.EditorAssetLibrary


def unlock(asset_path, ext=".uasset"):
    f = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()) + asset_path.replace("/Game/", "") + ext
    if os.path.exists(f):
        os.chmod(f, stat.S_IWRITE | stat.S_IREAD)


sme = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
for name in ["SM_ExitBay_Tower", "SM_Landmark_Plorzod", "SM_Landmark_RedGas", "SM_Landmark_RingedGiant"]:
    p = f"/Game/Art/M3/{name}"
    unlock(p)
    mesh = unreal.load_asset(p)
    opts = unreal.StaticMeshReductionOptions()
    opts.auto_compute_lod_screen_size = False
    rs = []
    for pct, screen in [(1.0, 1.0), (0.5, 0.3), (0.2, 0.12)]:
        s = unreal.StaticMeshReductionSettings()
        s.percent_triangles = pct
        s.screen_size = screen
        rs.append(s)
    opts.reduction_settings = rs
    n = sme.set_lods(mesh, opts)
    EAL.save_asset(p)
    unreal.log(f"LODS {name}: {n} LODs, triangles LOD0 {sme.get_number_verts(mesh, 0)} verts, LOD1 {sme.get_number_verts(mesh, 1)}, LOD2 {sme.get_number_verts(mesh, 2)}")
unreal.log("T143 LODS DONE")
unreal.SystemLibrary.execute_console_command(unreal.EditorLevelLibrary.get_editor_world(), "QUIT_EDITOR")
