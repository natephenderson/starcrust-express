"""Package the game for Win64 (Development). Run from the game root.

Usage: python tools/unreal/package_win64.py <out_dir>   (default work/package/build)

Step 1 copies design/ui_text.csv and design/dialogue.csv (single sources of truth) to
unreal/<Game>/Content/Data/, which DefaultGame.ini stages as non-UFS files; the HUD
reads ui_text.csv there in packaged builds and the review card reads dialogue.csv
(RunScoring::GetCommentText). The copies are git-ignored and regenerated on every
package, so they cannot drift.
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

for name in ("ui_text.csv", "dialogue.csv"):
    dst = proj.parent / "Content/Data" / name
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(root / "design" / name, dst)
    print(f"Copied design/{name} ->", dst)

uat = engine_dir(cfg) / "Engine/Build/BatchFiles/RunUAT.bat"
cmd = [str(uat), "BuildCookRun", f"-project={proj}", "-platform=Win64", "-clientconfig=Development",
       "-target=StarcrustExpress", "-build", "-cook", "-stage", "-pak", "-archive",
       f"-archivedirectory={out}", "-noP4", "-utf8output", "-unattended"]
sys.exit(subprocess.run(cmd).returncode)
