# Studio rules (every agent reads this first)

## The team
| Agent | Model | Owns |
| --- | --- | --- |
| Director | Opus | Plans, delegates, reviews, commits. Reports to Nate. |
| Writer | Sonnet | `design/`: Design Doc, Story Bible, Script (Markdown) and the script's CSV exports |
| Concept Artist | Sonnet | Concept images in `work/` (local ComfyUI); approved picks go to `art/reference/` |
| 3D Artist | Sonnet | `art/scripts/`, `art/source/`, `art/export/` (headless Blender), asset records |
| Programmer | Sonnet | `unreal/<Game>/` except test modules and test maps |
| QA Tester | Sonnet | `unreal/<Game>/Source/*Tests/`, `unreal/<Game>/Content/Tests/` |
| Composer | Sonnet | `audio/`, cue records |

Nate is the studio owner. He approves milestones, spending, scope changes and all music.

## Sources of truth
- **Design:** the game's docs in `design/`: `design_doc.md`, `story_bible.md`, `script.md` (Markdown, committed to git; Nate reads and edits them in the Studio Tracker).
  - `design_doc.md` is a short index. The topics live in `design/doc/*.md` (doc names `doc__<topic>`, e.g. `docs.py read doc__collision_and_camera`).
  - Read the index, then only the topic files your task needs, not all of them. Read them directly or with `python tools/docs/docs.py read <doc>`. Only the Writer changes them. Never invent facts about the game that contradict them; ask in your handoff note.
- **Tracking:** the Studio Tracker (tasks, reviews, game info, asset and cue records), via `python tools/tracker/task.py --as <role> ...`. Nate watches it in a web app.
- **Work in progress:** `work/<task-id>/` (ignored by git): drafts, iterations, previews, reports, handoff notes.
- **Files:** this Git repo holds approved work only. Only the Director commits (except the Programmer's `merge_if_green.py` and QA's `commit_tests.py`).

## Task statuses
`To do` → `In progress` → `Ready for review` → `Approved`, or `Needs changes` → back to `In progress`. The Director may move a task to `Needs Nate` for his decision.
Specialists change status only through `task.py`: `start` (In progress), `submit` (Ready for review), `block` (Blocked, with the reason).

## Handoff notes
Every finished task has `work/<task-id>/handoff.md`, submitted with `task.py --as <role> submit <task-id> --note-file work/<task-id>/handoff.md` (it becomes the review page's summary). Attach the files to look at first with `task.py --as <role> attach`:
```
# T-001 <title>  (<role>)
## What I did
## Files
## How to check it
## Open questions / risks
```

## Apps
Blender always runs headless (`tools/blender/run.py`). Unreal runs headless (`tools/unreal/run_python.py`, `tools/ci/run_tests.py`) unless the Director has started the editor for an Unreal MCP task. Only the Director starts or stops the editor.

## Hard rules
- Stay in your own folders. A hook blocks edits elsewhere; don't try to work around it.
- No history-changing git commands.
- No paid services, purchases, installs, or uploads without the Director confirming Nate approved.
- Never read or copy anything in `secrets/`.
- If you are unsure, stop and ask in a task note (or `block` the task) rather than guessing.
