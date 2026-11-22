# Studio Tracker

A small web app for following every game: game info, what each specialist is doing right now,
the task board, review pages with the submitted files, and asset / music cue records.
Agents use `task.py`; you use the web pages. Both share one SQLite database at
`C:\studio-man-down\data\tracker.db` (not in git; back it up with the rest of the folder).
Python standard library only: nothing to install.

## Start it
Double-click `studio\start-tracker.cmd`, then open http://127.0.0.1:8765.
To start it when you log in: press Win+R, type `shell:startup`, and put a shortcut to
`start-tracker.cmd` in that folder.

## On your phone (Tailscale)
The server only listens on this PC. Tailscale makes it reachable from your own devices only:
1. Install Tailscale on the PC and on your phone, and sign in to the same account on both.
2. On the PC, in a terminal: `tailscale serve --bg 8765`
3. On your phone open the https://<pc-name>.<tailnet>.ts.net address it prints (add it to your home screen).
Nobody outside your Tailscale account can reach it. Don't use `tailscale funnel`, which makes it public.

## How work flows
- The Director creates tasks (`task.py add`), specialists `start`, `note`, `attach` and `submit` them.
- Work in progress goes in `<game>\work\<task-id>\`, which git ignores.
- The Director reviews (`task.py review <id> approve|changes|nate`). "nate" puts the task on your
  "Waiting on you" list, where you can Approve or Request changes with a comment.
- Approved files are copied into the repo with `task.py promote` and committed by the Director.
- Code-only tasks are approved automatically when `merge_if_green.py` passes.

## Moving an existing game over (once)
From the game folder:
```
python tools\tracker\task.py import-sheet
```
This copies the Google Sheet's Task Board, Asset List and Music Cues into the tracker and copies
files from `review\` into `work\`. Then stop tracking the old work-in-progress folders in git
(the files stay on disk):
```
git rm -r --cached review art/concept
git commit -m "Move work in progress out of git (Studio Tracker)"
```
