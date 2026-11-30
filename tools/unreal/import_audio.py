"""Import the approved audio renders into /Game/Audio (T-116).

Headless:  python tools/unreal/run_python.py tools/unreal/import_audio.py
(Intended home: tools/unreal/import_audio.py. Until it is moved there, run it from unreal/Test/Scripts/import_audio.py.)

  audio/renders/music/*.wav  ->  /Game/Audio/Music   (sound class SC_Music)
  audio/renders/sfx/*.wav    ->  /Game/Audio/SFX     (sound class SC_Effects, UI cues included)
  /Game/Audio/SoundClasses/SC_Music and SC_Effects (two sibling classes, neither the parent of the other).

Looping: the flight loops, their Enforcer stems, the menu loop and SFX_TRACTOR_HUM_LOOP loop; stings, the fail cue and every other SFX do not.
Re-runnable: imports use replace_existing, the sound classes are loaded when they exist (so references to them survive), and every property is set again after the import.
"""
import os

import unreal

project_dir = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
game_root = os.path.normpath(project_dir)
while not os.path.exists(os.path.join(game_root, "game.json")):
    parent = os.path.dirname(game_root)
    if parent == game_root:
        raise RuntimeError("game.json not found above the Unreal project")
    game_root = parent

MUSIC_SRC = os.path.join(game_root, "audio", "renders", "music")
SFX_SRC = os.path.join(game_root, "audio", "renders", "sfx")
MUSIC_DIR = "/Game/Audio/Music"
SFX_DIR = "/Game/Audio/SFX"
CLASS_DIR = "/Game/Audio/SoundClasses"

# The loops and stems. Everything else in Music (stings, fail cue) is one-shot.
LOOPING_MUSIC = {
    "MX_FLIGHT_STREETFUNK", "MX_FLIGHT_STREETFUNK_ENFORCER_stem",
    "MX_FLIGHT_STREETFUNK_B", "MX_FLIGHT_STREETFUNK_B_ENFORCER_stem",
    "MX_MENU_STREETFUNK",
}
LOOPING_SFX = {"SFX_TRACTOR_HUM_LOOP"}
# Stems sit at volume 0 until a wave: keep them running when silent, or they would stop and fall out of sync with their loop.
STEMS = {n for n in LOOPING_MUSIC if n.endswith("_stem")}
# Helper renders in the folders that are not cues.
SKIP_MARKERS = ("_seam_check", "_with_ENFORCER")

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


def ensure_sound_class(name):
    path = f"{CLASS_DIR}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.EditorAssetLibrary.load_asset(path)
    unreal.EditorAssetLibrary.make_directory(CLASS_DIR)
    sc = asset_tools.create_asset(name, CLASS_DIR, unreal.SoundClass, unreal.SoundClassFactory())
    if sc is None:
        raise RuntimeError(f"Could not create {path}")
    return sc


def wavs(folder):
    out = []
    for f in sorted(os.listdir(folder)):
        base, ext = os.path.splitext(f)
        if ext.lower() != ".wav" or any(m in base for m in SKIP_MARKERS):
            continue
        out.append((base, os.path.join(folder, f)))
    return out


def import_folder(items, dest):
    tasks = []
    for base, src in items:
        t = unreal.AssetImportTask()
        t.filename = src
        t.destination_path = dest
        t.destination_name = base
        t.automated = True
        t.replace_existing = True
        t.replace_existing_settings = True
        t.save = False
        tasks.append(t)
    asset_tools.import_asset_tasks(tasks)
    return tasks


def configure(name, dest, sound_class, loops):
    path = f"{dest}/{name}"
    wave = unreal.EditorAssetLibrary.load_asset(path)
    if wave is None:
        raise RuntimeError(f"Import failed: {path}")
    wave.set_editor_property("sound_class_object", sound_class)
    wave.set_editor_property("looping", name in loops)
    if name in STEMS:
        try:
            wave.set_editor_property("virtualization_mode", unreal.VirtualizationMode.PLAY_WHEN_SILENT)
        except Exception as e:  # property name differs between engine versions: the runtime also restarts lost loops
            unreal.log_warning(f"import_audio: could not set virtualization on {name}: {e}")
    unreal.EditorAssetLibrary.save_asset(path)
    print(f"Configured: {path} class={sound_class.get_name()} looping={name in loops}")


music_class = ensure_sound_class("SC_Music")
effects_class = ensure_sound_class("SC_Effects")

music_items = wavs(MUSIC_SRC)
sfx_items = wavs(SFX_SRC)
import_folder(music_items, MUSIC_DIR)
import_folder(sfx_items, SFX_DIR)

for base, _ in music_items:
    configure(base, MUSIC_DIR, music_class, LOOPING_MUSIC)
for base, _ in sfx_items:
    configure(base, SFX_DIR, effects_class, LOOPING_SFX)

for sc in (music_class, effects_class):
    props = sc.get_editor_property("properties")
    props.set_editor_property("volume", 1.0)
    sc.set_editor_property("properties", props)
    unreal.EditorAssetLibrary.save_asset(sc.get_path_name().split(".")[0])

print(f"import_audio: {len(music_items)} music, {len(sfx_items)} SFX imported")
