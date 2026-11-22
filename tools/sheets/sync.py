"""Google Sheets access for the old studio tracking (Task Board, Asset List, Music Cues).
Replaced by the Studio Tracker (tools/tracker/); kept for `task.py import-sheet`.
Writing (design doc, story, script) lives in Google Docs: see tools/docs/docs.py.

  python tools/sheets/sync.py init                     create the standard tabs + headers
  python tools/sheets/sync.py tabs                     list tabs
  python tools/sheets/sync.py read "<Tab>"             print a tab as CSV
  python tools/sheets/sync.py append "<Tab>" v1 v2 ...  add a row
  python tools/sheets/sync.py update "<Tab>" B4 "value" set one cell
  python tools/sheets/sync.py set-status T-001 "Ready for review"
  python tools/sheets/sync.py export                   write every tab to design/<tab>.csv

Needs: pip install gspread. The sheet ID and key path come from game.json
(or the STUDIO_SHEETS_KEY environment variable for the key).
"""
import csv
import io
import os
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from common import load_game  # noqa: E402

TEMPLATE = {
    "Task Board": ["ID", "Type", "Title", "Owner", "Paired Task", "Acceptance Criteria", "Status", "Needs Nate", "Notes"],
    "Asset List": ["Asset", "Type", "Owner", "Status", "Source / Licence", "Tris", "Textures", "Path", "Notes"],
    "Music Cues": ["CUE_ID", "Use", "Mood", "Tempo", "Key", "Length (bars)", "Loop", "Status", "Notes"],
}


def open_sheet():
    try:
        import gspread
    except ImportError:
        sys.exit("gspread is not installed. Run: pip install gspread")
    cfg = load_game()
    if not cfg.get("sheet_id"):
        sys.exit("Set sheet_id in game.json (the long ID in the Sheet's URL).")
    key = os.environ.get("STUDIO_SHEETS_KEY") or str((cfg["_root"] / cfg.get("sheets_key", "")).resolve())
    if not Path(key).exists():
        sys.exit(f"Sheets key not found at {key}")
    gc = gspread.service_account(filename=key)
    return gc.open_by_key(cfg["sheet_id"]), cfg


def to_csv(rows):
    buf = io.StringIO()
    csv.writer(buf, lineterminator="\n").writerows(rows)
    return buf.getvalue()


def slug(name: str) -> str:
    return re.sub(r"[^a-z0-9]+", "_", name.lower()).strip("_")


def main(argv):
    if not argv:
        sys.exit(__doc__)
    cmd, args = argv[0], argv[1:]
    sh, cfg = open_sheet()

    if cmd == "init":
        existing = {ws.title for ws in sh.worksheets()}
        for title, headers in TEMPLATE.items():
            if title in existing:
                print(f"exists: {title}")
                continue
            ws = sh.add_worksheet(title=title, rows=200, cols=len(headers))
            ws.update([headers], "A1")
            ws.freeze(rows=1)
            print(f"created: {title}")
        if "Sheet1" in existing and len(sh.worksheets()) > 1:
            sh.del_worksheet(sh.worksheet("Sheet1"))
    elif cmd == "tabs":
        for ws in sh.worksheets():
            print(ws.title)
    elif cmd == "read":
        print(to_csv(sh.worksheet(args[0]).get_all_values()), end="")
    elif cmd == "append":
        sh.worksheet(args[0]).append_row(args[1:], value_input_option="USER_ENTERED")
        print("ok")
    elif cmd == "update":
        sh.worksheet(args[0]).update_acell(args[1], args[2])
        print("ok")
    elif cmd == "set-status":
        ws = sh.worksheet("Task Board")
        rows = ws.get_all_values()
        col = rows[0].index("Status") + 1
        for i, row in enumerate(rows[1:], start=2):
            if row and row[0] == args[0]:
                ws.update_cell(i, col, args[1])
                print("ok")
                return
        sys.exit(f"Task {args[0]} not found on the Task Board")
    elif cmd == "export":
        out = cfg["_root"] / "design"
        out.mkdir(exist_ok=True)
        for ws in sh.worksheets():
            if ws.title == "Task Board":
                continue
            path = out / f"{slug(ws.title)}.csv"
            path.write_text(to_csv(ws.get_all_values()), encoding="utf-8")
            print(f"wrote {path.relative_to(cfg['_root'])}")
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
