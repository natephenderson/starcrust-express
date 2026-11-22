"""Run a Blender Python script headless (no Blender window).

  python tools/blender/run.py art/scripts/SM_Crate.py --blend art/source/SM_Crate.blend [-- script args]

- Opens --blend if it exists, otherwise starts from an empty scene.
- Runs the script, then saves the scene to --blend (unless --no-save).
- Exits non-zero if the script raises, and prints Blender's output.
Script args after "--" are available in the script as sys.argv after "--".
"""
import argparse
import os
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from common import blender_exe, load_game  # noqa: E402

WRAPPER = r'''
import bpy, runpy, sys, traceback
script, blend, save, fresh = {script!r}, {blend!r}, {save!r}, {fresh!r}
if fresh:
    # empty scene: remove the default cube/light/camera
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
try:
    runpy.run_path(script, run_name="__main__")
except SystemExit:
    pass
except Exception:
    traceback.print_exc()
    sys.exit(1)
if save and blend:
    bpy.ops.wm.save_as_mainfile(filepath=blend)
    print("STUDIO: saved", blend)
'''


def main():
    argv = sys.argv[1:]
    extra = []
    if "--" in argv:
        i = argv.index("--")
        argv, extra = argv[:i], argv[i + 1:]
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("script")
    ap.add_argument("--blend", help=".blend file to open and save")
    ap.add_argument("--no-save", action="store_true")
    a = ap.parse_args(argv)

    cfg = load_game()
    root = cfg["_root"]
    script = str((root / a.script).resolve())
    if not Path(script).exists():
        sys.exit(f"Script not found: {script}")
    blend = str((root / a.blend).resolve()) if a.blend else ""
    fresh = not (blend and Path(blend).exists())
    if blend:
        Path(blend).parent.mkdir(parents=True, exist_ok=True)

    with tempfile.NamedTemporaryFile("w", suffix=".py", delete=False, encoding="utf-8") as f:
        f.write(WRAPPER.format(script=script, blend=blend, save=not a.no_save, fresh=fresh))
        wrapper = f.name
    cmd = [blender_exe(cfg), "-b"]
    cmd += ["--factory-startup"] if fresh else [blend]
    cmd += ["--python-exit-code", "1", "--python", wrapper, "--", *extra]
    try:
        r = subprocess.run(cmd, cwd=root, capture_output=True, text=True, encoding="utf-8", errors="replace")
    except FileNotFoundError:
        sys.exit("Blender not found. Install it, or set blender_exe in game.json.")
    finally:
        os.unlink(wrapper)
    out = "\n".join(l for l in (r.stdout + r.stderr).splitlines()
                    if not l.startswith(("Blender ", "Read prefs", "Color management")))
    print(out.strip())
    sys.exit(r.returncode)


if __name__ == "__main__":
    main()
