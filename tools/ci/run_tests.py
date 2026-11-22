"""Build and run Unreal automation tests headless, without merging anything.

  python tools/ci/run_tests.py                 all tests for this game
  python tools/ci/run_tests.py Pilot.Movement  only tests under that prefix
  python tools/ci/run_tests.py --no-build      skip the C++ build
"""
import datetime
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from common import load_game, uproject  # noqa: E402
import unreal_ci  # noqa: E402


def main(argv):
    no_build = "--no-build" in argv
    args = [a for a in argv if a != "--no-build"]
    cfg = load_game()
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    log_dir = uproject(cfg).parent / "Saved" / "ci" / f"run-{stamp}"
    log_dir.mkdir(parents=True, exist_ok=True)
    if not no_build and not unreal_ci.build(cfg, log_dir):
        sys.exit(f"Build failed. Log: {log_dir / 'build.log'}")
    r = unreal_ci.run_tests(cfg, log_dir, args[0] if args else None)
    print(r["summary"])
    for t in r["failed"]:
        print("  FAILED:", t)
    print("Logs:", log_dir)
    sys.exit(0 if r["ok"] else 1)


if __name__ == "__main__":
    main(sys.argv[1:])
