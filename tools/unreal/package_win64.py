"""Package the game for Win64 (Development). Run from the game root.

Usage: python tools/unreal/package_win64.py <out_dir>   (default work/package/build)

Step 1 copies design/ui_text.csv (single source of truth) to
unreal/<Game>/Content/Data/ui_text.csv, which DefaultGame.ini stages as a
non-UFS file; the HUD reads it there in packaged builds. The copy is git-ignored
and regenerated on every package, so it cannot drift.
Step 2 runs RunUAT BuildCookRun with the StarcrustExpress game target (a target
named "Test" cannot be built: UBT reads it as the Test configuration).
"""
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from common import engine_dir, load_game, uproject  # noqa: E402

cfg = load_game()
root = cfg["_root"]
proj = uproject(cfg)
out = Path(sys.argv[1] if len(sys.argv) > 1 else root / "work/package/build").resolve()

dst = proj.parent / "Content/Data/ui_text.csv"
dst.parent.mkdir(parents=True, exist_ok=True)
shutil.copyfile(root / "design/ui_text.csv", dst)
print("Copied design/ui_text.csv ->", dst)

uat = engine_dir(cfg) / "Engine/Build/BatchFiles/RunUAT.bat"
cmd = [str(uat), "BuildCookRun", f"-project={proj}", "-platform=Win64", "-clientconfig=Development",
       "-target=StarcrustExpress", "-build", "-cook", "-stage", "-pak", "-archive",
       f"-archivedirectory={out}", "-noP4", "-utf8output", "-unattended"]
sys.exit(subprocess.run(cmd).returncode)
