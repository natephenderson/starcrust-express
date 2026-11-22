"""PreToolUse guard for studio specialists.

Usage (from an agent's frontmatter hook):  python guard.py <role>       (PreToolUse)
                                            python guard.py <role> --stop  (Stop: marks the agent idle)

Blocks:
  * git commands that change history (commit, push, merge, rebase, reset, ...).
    Only the Director commits; the Programmer merges through tools/ci/merge_if_green.py
    and QA commits tests through tools/ci/commit_tests.py.
  * file edits outside the role's own folders.
  * Studio Tracker commands without "--as <role>" (task.py), so specialists can't act as the Director.
Also records a heartbeat in the Studio Tracker on every tool call (the web app's Team panel).
Reads the hook payload (JSON) from stdin and prints a deny decision when blocked.
"""
import json
import os
import re
import sys

# Folders each role may write to (relative to the game root, forward slashes, lower case).
# work/ is the git-ignored work-in-progress area (work/<task-id>/); approved files are promoted
# into the repo by the Director with tools/tracker/task.py promote.
OWNED = {
    "writer": ["design/", "work/"],
    "artist": ["art/scripts/", "art/source/", "art/export/", "work/"],
    "concept-artist": ["work/"],
    "composer": ["audio/", "work/"],
    "programmer": ["unreal/", "work/"],
    "qa-tester": ["work/"],  # plus the test folders below
}
TEST_PATTERNS = [
    # The Unreal project sits in unreal/<Game>/ (older layouts: directly in unreal/).
    re.compile(r"^unreal/(?:[^/]+/)?source/[^/]*tests/"),
    re.compile(r"^unreal/(?:[^/]+/)?content/tests/"),
]
GIT_WRITE = re.compile(
    r"\bgit\b[^|;&]*\b(commit|push|merge|rebase|reset|revert|cherry-pick|tag|"
    r"am|apply|filter-branch|update-ref|clean|restore|stash|checkout\s+--|branch\s+-[dDmMfF])\b"
)
BLOCK_SHELL = re.compile(r"(\brm\s+-[a-z]*r[a-z]*f|\bremove-item\b.*-recurse|\brmdir\s+/s|\bdel\s+/s|\bformat\s+[a-z]:)", re.I)


def deny(reason: str) -> None:
    print(json.dumps({
        "hookSpecificOutput": {
            "hookEventName": "PreToolUse",
            "permissionDecision": "deny",
            "permissionDecisionReason": reason,
        }
    }))
    sys.exit(0)


def heartbeat(role: str, root: str, doing: str, stop: bool = False) -> None:
    """Best effort: never blocks or slows a tool call if the tracker is unavailable."""
    try:
        sys.path.insert(0, os.path.join(root, "tools", "tracker"))
        import db  # noqa: E402
        with open(os.path.join(root, "game.json"), encoding="utf-8-sig") as f:
            game = json.load(f).get("name")
        con = db.connect()
        if stop:
            con.execute("UPDATE agents SET state='idle', last_seen=? WHERE game=? AND role=? AND state='working'",
                        (db.now(), game, role))
        else:
            db.heartbeat(con, game, role, doing[:160])
        con.close()
    except Exception:
        pass


def rel_path(path: str, root: str) -> str | None:
    p = os.path.normcase(os.path.abspath(os.path.join(root, path)))
    r = os.path.normcase(os.path.abspath(root))
    if not (p == r or p.startswith(r + os.sep)):
        return None
    return os.path.relpath(p, r).replace("\\", "/").lower()


def main() -> None:
    role = sys.argv[1] if len(sys.argv) > 1 else ""
    try:
        data = json.load(sys.stdin)
    except Exception:
        return  # malformed payload: don't block, Claude Code's own permissions still apply
    tool = data.get("tool_name", "")
    tin = data.get("tool_input", {}) or {}
    root = os.environ.get("CLAUDE_PROJECT_DIR") or data.get("cwd") or os.getcwd()

    if "--stop" in sys.argv[2:]:
        heartbeat(role, root, "", stop=True)
        return
    target = tin.get("command") or tin.get("file_path") or tin.get("notebook_path") or tin.get("path") or ""
    if tool not in ("Bash", "PowerShell") and target:
        target = rel_path(target, root) or target
    heartbeat(role, root, f"{tool}: {target}".strip())

    if tool in ("Bash", "PowerShell"):
        cmd = tin.get("command", "")
        if re.search(r"tools[/\\]tracker[/\\]task\.py", cmd) and set(re.findall(r"--as[ =]['\"]?([\w-]+)", cmd)) != {role}:
            deny(f"Run the tracker as yourself: python tools/tracker/task.py --as {role} <command> ...")
        if re.search(r"tools[/\\]tracker[/\\](server|db)\.py", cmd):
            deny("Only task.py is for agents.")
        if GIT_WRITE.search(cmd):
            deny(f"The {role} may not run git commands that change history. "
                 "Submit the task with tools/tracker/task.py and the Director will commit "
                 "(Programmer: use tools/ci/merge_if_green.py; QA: tools/ci/commit_tests.py).")
        if re.search(r"tools[/\\]unreal[/\\]editor\.py", cmd):
            deny("Only the Director starts or stops the Unreal Editor. Say in a task note that you need it.")
        if BLOCK_SHELL.search(cmd):
            deny("Recursive deletes are blocked for specialists. Ask the Director.")
        return

    path = tin.get("file_path") or tin.get("notebook_path") or tin.get("path")
    if not path:
        return
    rel = rel_path(path, root)
    if rel is None:
        deny(f"The {role} may only edit files inside the game folder.")
    is_test = any(p.match(rel) for p in TEST_PATTERNS)
    if role == "qa-tester":
        if is_test or any(rel.startswith(o) for o in OWNED[role]):
            return
        deny("QA may only edit test modules (unreal/<Game>/Source/*Tests/), test maps (unreal/<Game>/Content/Tests/) and work/.")
    if is_test:
        deny("Tests belong to the QA Tester. If a test looks wrong, explain why in a task note.")
    owned = OWNED.get(role, [])
    if not any(rel.startswith(o) for o in owned):
        deny(f"The {role} may only edit: {', '.join(owned)}. '{rel}' belongs to someone else.")


if __name__ == "__main__":
    main()
