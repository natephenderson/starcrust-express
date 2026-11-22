"""QA's commit gate: put new tests on branch task/<id>, created from main.

  python tools/ci/commit_tests.py T-012 "Double jump tests"

Only test modules (unreal/<Game>/Source/*Tests/) and test maps (unreal/<Game>/Content/Tests/) are committed.
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from common import git  # noqa: E402

OK = re.compile(r"^(unreal/(?:[^/]+/)?Source/[^/]*Tests/|unreal/(?:[^/]+/)?Content/Tests/)", re.I)


def main(task_id: str, summary: str):
    # Only QA's own paths are committed; other specialists' uncommitted work is left alone.
    changed = [line[3:].strip('"') for line in git("status", "--porcelain", "-uall").splitlines()]
    mine = [p for p in changed if OK.match(p)]
    if not mine:
        sys.exit("No test changes to commit.")
    branch = f"task/{task_id}"
    current = git("rev-parse", "--abbrev-ref", "HEAD")
    if current != branch:
        exists = git("branch", "--list", branch)
        if exists:
            git("switch", branch)
        else:
            if current != "main":
                sys.exit(f"Start from main (you are on {current}).")
            git("switch", "-c", branch)
    git("add", "-A", "--", *mine)
    git("commit", "-m", f"{task_id}: tests - {summary}")
    print(f"Committed tests on {branch}. The Programmer can now: git switch {branch}")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
