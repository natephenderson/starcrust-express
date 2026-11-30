"""Run an Unreal Editor Python script headless (no editor window).

  python tools/unreal/run_python.py tools/unreal/import_assets.py
  python tools/unreal/run_python.py unreal/Pilot/Scripts/build_level.py -- arg1 arg2
  python tools/unreal/run_python.py my_script.py --render     (allow rendering, e.g. for screenshots)

Uses UnrealEditor-Cmd.exe with the PythonScript commandlet, so the "Python Editor Script Plugin"
must be enabled in the project. Each run loads the engine (roughly 30 seconds to 2 minutes).
Refuses to run while the Unreal Editor is open on this machine, because both would edit the same assets;
close it first with: python tools/unreal/editor.py stop
"""
import datetime
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ci"))
from common import load_game, uproject  # noqa: E402
import unreal_ci  # noqa: E402

ERROR_MARKERS = ("Traceback (most recent call last)", "LogPython: Error", "LogPython: Warning: Traceback")


def main(argv):
    extra = []
    if "--" in argv:
        i = argv.index("--")
        argv, extra = argv[:i], argv[i + 1:]
    render = "--render" in argv
    argv = [a for a in argv if a != "--render"]
    if len(argv) != 1:
        sys.exit(__doc__)
    cfg = load_game()
    script = (cfg["_root"] / argv[0]).resolve()
    if not script.exists():
        sys.exit(f"Script not found: {script}")
    if unreal_ci.editor_running():
        sys.exit("The Unreal Editor is open. Headless scripts would fight it over the same assets.\n"
                 "Either do this through Unreal MCP, or ask the Director to run: python tools/unreal/editor.py stop")
    proj, _, editor_cmd = unreal_ci.paths(cfg)
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    log = proj.parent / "Saved" / "ci" / f"python-{script.stem}-{stamp}.log"
    log.parent.mkdir(parents=True, exist_ok=True)
    script_arg = " ".join([f'"{script.as_posix()}"', *[f'"{a}"' for a in extra]])
    cmd = [str(editor_cmd), str(proj), "-run=pythonscript", f"-script={script_arg}",
           "-unattended", "-nosplash", "-nosound", "-NoP4", f"-abslog={log}"]
    cmd += ["-RenderOffscreen"] if render else ["-nullrhi"]
    print(f"Running {script.name} headless in Unreal ...")
    r = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace")
    text = log.read_text(encoding="utf-8", errors="replace") if log.exists() else r.stdout + r.stderr
    python_lines = [l for l in text.splitlines() if "LogPython" in l]
    print("\n".join(python_lines[-200:]) or "(no Python output)")
    failed = r.returncode != 0 or any(m in text for m in ERROR_MARKERS)
    print(("FAILED" if failed else "OK") + f"  (full log: {log})")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main(sys.argv[1:])
