"""Programmer's merge gate: build, run all tests, merge task branch into main only if green.

  python tools/ci/merge_if_green.py T-012 "Double jump"

Run on branch task/<id> (created by QA with the tests). Writes work/<id>/ci-report.md either way and posts it
to the Studio Tracker (green: the task is marked Approved).
"""
import datetime
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from common import git, load_game, uproject  # noqa: E402
import unreal_ci  # noqa: E402

TEST_PATH = re.compile(r"^unreal/(?:[^/]+/)?(Source/[^/]*Tests/|Content/Tests/)", re.I)
ALLOWED = re.compile(r"^unreal/", re.I)


def tracker(cfg, task_id, report_rel, green, summary):
    """Post the CI result to the Studio Tracker (best effort; the merge result stands either way)."""
    try:
        sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tracker"))
        import db
        con = db.connect()
        game = cfg["name"]
        t = db.get_task(con, game, task_id)
        if t is None:
            print(f"(No task {task_id} in the tracker; CI result not posted.)")
            return
        rnd = t["round"] + 1
        con.execute("UPDATE tasks SET round=?, updated=? WHERE game=? AND key=?", (rnd, db.now(), game, t["key"]))
        con.execute("INSERT INTO attachments (game, task, path, label, kind, round, actor, created) VALUES (?,?,?,?,?,?,?,?)",
                    (game, t["key"], report_rel, "CI report", "deliverable", rnd, "programmer", db.now()))
        if green:
            con.execute("INSERT INTO reviews (game, task, reviewer, verdict, comment, round, created, seen) VALUES (?,?,?,?,?,?,?,1)",
                        (game, t["key"], "programmer", "approved", f"Tests green, merged to main: {summary}", rnd, db.now()))
            con.execute("UPDATE tasks SET status='Approved', updated=? WHERE game=? AND key=?", (db.now(), game, t["key"]))
            db.log(con, game, t["key"], "programmer", "status", f"Approved: merged by merge_if_green.py ({summary})")
            db.set_agent(con, game, "programmer", "idle", t["key"])
        else:
            db.log(con, game, t["key"], "programmer", "note", f"CI failed: {summary}")
    except Exception as ex:
        print(f"(Couldn't post to the tracker: {ex})")


def main(task_id: str, summary: str):
    cfg = load_game()
    root = cfg["_root"]
    branch = git("rev-parse", "--abbrev-ref", "HEAD")
    if branch != f"task/{task_id}":
        sys.exit(f"Switch to task/{task_id} first (you are on {branch}).")

    # The working folder is shared with other specialists, so only the Programmer's own
    # paths are considered; other people's uncommitted work is left untouched.
    changed = [line[3:].strip('"') for line in git("status", "--porcelain", "-uall").splitlines()]
    tests_touched = [p for p in changed if TEST_PATH.match(p)]
    if tests_touched:
        sys.exit("Refusing: tests belong to QA. Undo your changes to:\n  " + "\n  ".join(tests_touched))
    mine = [p for p in changed if ALLOWED.match(p) and not TEST_PATH.match(p)]

    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    log_dir = uproject(cfg).parent / "Saved" / "ci" / f"{task_id}-{stamp}"
    log_dir.mkdir(parents=True, exist_ok=True)

    built = unreal_ci.build(cfg, log_dir)
    result = unreal_ci.run_tests(cfg, log_dir) if built else {"ok": False, "summary": "Build failed", "failed": []}
    green = built and result["ok"]

    report = root / "work" / task_id / "ci-report.md"
    report.parent.mkdir(parents=True, exist_ok=True)
    report_rel = report.relative_to(root).as_posix()
    lines = [f"# {task_id} CI: {'PASSED, merged' if green else 'FAILED'}", "",
             f"- Build: {'ok' if built else 'failed'} (log: {log_dir / 'build.log'})",
             f"- Tests: {result['summary']}"]
    lines += [f"  - FAILED: {t}" for t in result["failed"]]
    report.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n".join(lines))
    if not green:
        tracker(cfg, task_id, report_rel, False, result["summary"])
        sys.exit(1)

    if not mine:
        sys.exit("Tests are green but there are no Programmer changes to merge.")
    git("add", "-A", "--", *mine)
    git("commit", "-m", f"{task_id}: {summary}\n\nMerged by merge_if_green.py: {result['summary']}.")
    git("switch", "main")
    git("merge", "--no-ff", f"task/{task_id}", "-m", f"Merge {task_id}: {summary} (tests green)")
    tracker(cfg, task_id, report_rel, True, summary)
    print(f"Merged task/{task_id} into main.")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
