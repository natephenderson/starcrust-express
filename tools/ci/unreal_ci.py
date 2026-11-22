"""Build the Unreal editor target and run automation tests from the command line (no editor window)."""
import json
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from common import engine_dir, uproject  # noqa: E402


def paths(cfg):
    proj = uproject(cfg)
    ue = engine_dir(cfg)
    build_bat = ue / "Engine/Build/BatchFiles/Build.bat"
    editor_cmd = ue / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
    for p in (build_bat, editor_cmd):
        if not p.exists():
            sys.exit(f"Not found: {p}. Set unreal.engine_dir in game.json to your UE install folder.")
    return proj, build_bat, editor_cmd


def editor_running() -> bool:
    try:
        out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq UnrealEditor.exe", "/NH"],
                             capture_output=True, text=True).stdout
        return "UnrealEditor.exe" in out
    except FileNotFoundError:
        return False


def build(cfg, log_dir: Path) -> bool:
    proj, build_bat, _ = paths(cfg)
    if not (proj.parent / "Source").exists():
        print("No Source/ folder (Blueprint-only project): skipping C++ build.")
        return True
    target = f"{proj.stem}Editor"
    cmd = [str(build_bat), target, "Win64", "Development", f"-Project={proj}", "-WaitMutex"]
    print("Building", target, "...")
    r = subprocess.run(cmd, capture_output=True, text=True)
    (log_dir / "build.log").write_text(r.stdout + r.stderr, encoding="utf-8")
    if r.returncode != 0 and "Live Coding" in (r.stdout + r.stderr):
        print("Build blocked by Live Coding in the open editor. Ask the Director to run: python tools/unreal/editor.py stop")
    return r.returncode == 0


def run_tests(cfg, log_dir: Path, prefix: str | None = None) -> dict:
    proj, _, editor_cmd = paths(cfg)
    prefix = prefix or cfg["unreal"].get("test_prefix") or proj.stem
    report = log_dir / "tests"
    cmd = [
        str(editor_cmd), str(proj),
        f"-ExecCmds=Automation RunTests {prefix};Quit",
        "-unattended", "-nullrhi", "-nosplash", "-nosound", "-NoP4",
        f"-ReportExportPath={report}", f"-abslog={log_dir / 'tests.log'}",
    ]
    print(f"Running automation tests '{prefix}' ...")
    subprocess.run(cmd, capture_output=True, text=True)
    index = report / "index.json"
    if not index.exists():
        return {"ok": False, "summary": "No test report produced (see tests.log).", "failed": []}
    data = json.loads(index.read_text(encoding="utf-8-sig"))
    failed = [t.get("fullTestPath", t.get("testDisplayName")) for t in data.get("tests", [])
              if t.get("state") not in ("Success",)]
    passed = data.get("succeeded", 0) + data.get("succeededWithWarnings", 0)
    total = passed + data.get("failed", 0) + data.get("notRun", 0)
    ok = total > 0 and not failed
    summary = f"{passed}/{total} tests passed" if total else "No tests found for prefix " + prefix
    return {"ok": ok, "summary": summary, "failed": failed}
