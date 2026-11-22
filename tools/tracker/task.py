"""Studio Tracker command line for the Director and specialists. Run from the game folder.

Specialists always say who they are with --as <role>:
  python tools/tracker/task.py --as artist mine                     my open tasks
  python tools/tracker/task.py --as artist show T-012               task details, review comments, attachments
  python tools/tracker/task.py --as artist start T-012              status -> In progress; prints the task's work folder
  python tools/tracker/task.py --as artist note T-012 "Blocked out the hull, starting the cabin"
  python tools/tracker/task.py --as artist attach T-012 work/T-012/previews/*.png [--label "Final previews"]
  python tools/tracker/task.py --as artist submit T-012 --note-file work/T-012/handoff.md
  python tools/tracker/task.py --as artist block T-012 "Need the approved concept for the cabin"
  python tools/tracker/task.py --as artist record asset SM_Boat Type=Mesh Tris=4200 Status=Ready Path=art/export/SM_Boat.fbx

Director only:
  python tools/tracker/task.py list [--status "Ready for review"] [--owner programmer] [--all]
  python tools/tracker/task.py add "Double jump" --owner programmer --type code --accept "..." [--paired T-013]
                                   [--depends T-010,T-011] [--milestone M1] [--needs-nate]
  python tools/tracker/task.py edit T-012 [--title ..] [--owner ..] [--status ..] [--accept ..] [--needs-nate yes|no] ...
  python tools/tracker/task.py review T-012 approve|changes|nate "comment"   (nate = send to Nate for his decision)
  python tools/tracker/task.py promote T-012 work/T-012/concept/hero/hero_5_1.png art/reference/hero/
  python tools/tracker/task.py inbox                         Nate's new decisions and comments, tasks waiting for review
  python tools/tracker/task.py game [--genre ..] [--setting ..] [--pitch ..] [--pillars ..] [--milestone ..] ...
  python tools/tracker/task.py import-sheet                  one-time: copy the Google Sheet's tabs into the tracker

Work in progress lives in work/<task-id>/ (ignored by git). Only promoted, approved files enter the repo.
"""
import argparse
import glob
import json
import shutil
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import db  # noqa: E402
from common import load_game  # noqa: E402

DIRECTOR_ONLY = {"list", "add", "edit", "review", "promote", "inbox", "game", "import-sheet"}


def fmt_time(t):
    return time.strftime("%Y-%m-%d %H:%M", time.localtime(t)) if t else ""


def need_task(con, game, key):
    row = db.get_task(con, game, key)
    if row is None:
        sys.exit(f"No task {key.upper()} in {game}. See: python tools/tracker/task.py list")
    return row


def set_status(con, game, key, status, actor, body=""):
    con.execute("UPDATE tasks SET status=?, updated=? WHERE game=? AND key=?", (status, db.now(), game, key))
    db.log(con, game, key, actor, "status", status + (f": {body}" if body else ""))


def rel_to_root(root: Path, p: str) -> str:
    full = (root / p).resolve() if not Path(p).is_absolute() else Path(p).resolve()
    try:
        rel = full.relative_to(root.resolve())
    except ValueError:
        sys.exit(f"{p} is outside the game folder.")
    if not full.is_file():
        sys.exit(f"Not a file: {p}")
    s = rel.as_posix()
    if s.lower().startswith(("secrets/", ".git/", ".claude/")):
        sys.exit(f"Can't attach {s}.")
    return s


def print_task(con, game, t):
    print(f"{t['key']}  {t['title']}")
    print(f"  owner {db.ROLE_NAMES.get(t['owner'], t['owner'])} | type {t['type']} | status {t['status']}"
          + (" | needs Nate" if t["needs_nate"] else "") + (f" | milestone {t['milestone']}" if t["milestone"] else "")
          + (f" | round {t['round']}" if t["round"] else ""))
    if t["paired"]:
        print(f"  paired with {t['paired']}")
    if t["depends"]:
        print(f"  depends on {t['depends']}")
    if t["acceptance"]:
        print("  acceptance criteria:\n    " + t["acceptance"].replace("\n", "\n    "))
    print(f"  work folder: work/{t['key']}/")


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--as", dest="actor", default="director", choices=db.ROLES)
    sub = ap.add_subparsers(dest="cmd", required=True)

    s = sub.add_parser("list"); s.add_argument("--status"); s.add_argument("--owner"); s.add_argument("--all", action="store_true")
    sub.add_parser("mine")
    s = sub.add_parser("show"); s.add_argument("key")
    s = sub.add_parser("start"); s.add_argument("key")
    s = sub.add_parser("note"); s.add_argument("key"); s.add_argument("text")
    s = sub.add_parser("attach"); s.add_argument("key"); s.add_argument("files", nargs="+"); s.add_argument("--label", default="")
    s.add_argument("--kind", default="deliverable", choices=["deliverable", "iteration"])
    s = sub.add_parser("submit"); s.add_argument("key"); g = s.add_mutually_exclusive_group(required=True)
    g.add_argument("--note"); g.add_argument("--note-file")
    s = sub.add_parser("block"); s.add_argument("key"); s.add_argument("reason")
    s = sub.add_parser("record"); s.add_argument("kind", choices=list(db.RECORD_KINDS)); s.add_argument("name")
    s.add_argument("fields", nargs="*", help="Field=value pairs")
    s = sub.add_parser("add"); s.add_argument("title"); s.add_argument("--owner", required=True, choices=db.ROLES)
    s.add_argument("--type", default="other", choices=db.TASK_TYPES); s.add_argument("--accept", default="")
    s.add_argument("--paired", default=""); s.add_argument("--depends", default=""); s.add_argument("--milestone", default="")
    s.add_argument("--needs-nate", action="store_true"); s.add_argument("--key")
    s = sub.add_parser("edit"); s.add_argument("key")
    for f in ("title", "owner", "type", "accept", "paired", "depends", "milestone", "status", "needs-nate"):
        s.add_argument(f"--{f}")
    s = sub.add_parser("review"); s.add_argument("key"); s.add_argument("verdict", choices=["approve", "changes", "nate"])
    s.add_argument("comment", nargs="?", default="")
    s = sub.add_parser("promote"); s.add_argument("key"); s.add_argument("src"); s.add_argument("dest")
    sub.add_parser("inbox")
    s = sub.add_parser("game")
    for f in db.GAME_FIELDS:
        s.add_argument(f"--{f.replace('_', '-')}")
    sub.add_parser("import-sheet")
    a = ap.parse_args(argv)

    if a.cmd in DIRECTOR_ONLY and a.actor != "director":
        sys.exit(f"'{a.cmd}' is for the Director. Use: mine, show, start, note, attach, submit, block, record.")

    cfg = load_game()
    root, game = cfg["_root"], cfg["name"]
    con = db.connect()
    db.ensure_game(con, game, root, cfg)
    actor = a.actor

    if a.cmd == "list" or a.cmd == "mine":
        q, args = "SELECT * FROM tasks WHERE game=?", [game]
        if a.cmd == "mine":
            q += " AND owner=? AND status != 'Approved'"; args.append(actor)
        else:
            if a.status:
                q += " AND status=?"; args.append(a.status)
            elif not a.all:
                q += " AND status != 'Approved'"
            if a.owner:
                q += " AND owner=?"; args.append(a.owner)
        rows = con.execute(q + " ORDER BY key", args).fetchall()
        for t in rows:
            print(f"{t['key']:7} {t['status']:17} {db.ROLE_NAMES.get(t['owner'], t['owner']):15} {t['title']}"
                  + ("  [needs Nate]" if t["needs_nate"] else "") + (f"  (depends {t['depends']})" if t["depends"] else ""))
        if not rows:
            print("No tasks.")

    elif a.cmd == "show":
        t = need_task(con, game, a.key)
        print_task(con, game, t)
        revs = con.execute("SELECT * FROM reviews WHERE game=? AND task=? ORDER BY id", (game, t["key"])).fetchall()
        if revs:
            print("  reviews:")
            for r in revs:
                print(f"    [{fmt_time(r['created'])}] {db.ROLE_NAMES.get(r['reviewer'], r['reviewer'])}: {r['verdict']}"
                      + (f" - {r['comment']}" if r["comment"] else ""))
        evs = con.execute("SELECT * FROM events WHERE game=? AND task=? AND kind IN ('note','comment','submit','block') "
                          "ORDER BY id DESC LIMIT 15", (game, t["key"])).fetchall()
        if evs:
            print("  latest notes:")
            for e in reversed(evs):
                body = e["body"] if len(e["body"]) < 400 else e["body"][:400] + " ..."
                print(f"    [{fmt_time(e['created'])}] {db.ROLE_NAMES.get(e['actor'], e['actor'])} ({e['kind']}): {body}")
        atts = con.execute("SELECT * FROM attachments WHERE game=? AND task=? AND kind='deliverable' ORDER BY id",
                           (game, t["key"])).fetchall()
        if atts:
            print("  attachments:")
            for x in atts:
                print(f"    round {x['round']}: {x['path']}" + (f"  ({x['label']})" if x["label"] else ""))

    elif a.cmd == "start":
        t = need_task(con, game, a.key)
        if actor != "director" and t["owner"] != actor:
            sys.exit(f"{t['key']} belongs to {t['owner']}.")
        for dep in filter(None, (d.strip() for d in t["depends"].split(","))):
            d = db.get_task(con, game, dep)
            if d is not None and d["status"] != "Approved":
                print(f"Warning: depends on {dep} which is '{d['status']}'.")
        set_status(con, game, t["key"], "In progress", actor)
        db.set_agent(con, game, actor, "working", t["key"])
        work = root / "work" / t["key"]
        work.mkdir(parents=True, exist_ok=True)
        print_task(con, game, db.get_task(con, game, t["key"]))
        unseen = con.execute("SELECT * FROM reviews WHERE game=? AND task=? AND verdict='changes' ORDER BY id DESC LIMIT 1",
                             (game, t["key"])).fetchone()
        if unseen:
            print(f"  last requested changes ({db.ROLE_NAMES.get(unseen['reviewer'])}): {unseen['comment']}")

    elif a.cmd == "note":
        t = need_task(con, game, a.key)
        db.log(con, game, t["key"], actor, "note", a.text)
        con.execute("UPDATE agents SET doing=?, last_seen=? WHERE game=? AND role=?", (a.text[:200], db.now(), game, actor))
        print("Noted.")

    elif a.cmd == "attach":
        t = need_task(con, game, a.key)
        files = []
        for pattern in a.files:
            matches = glob.glob(str(root / pattern)) if any(c in pattern for c in "*?[") else [pattern]
            files += [rel_to_root(root, m) for m in sorted(matches)]
        if not files:
            sys.exit("No files matched.")
        rnd = t["round"] + 1 if t["status"] in ("In progress", "Needs changes", "To do", "Blocked") else t["round"]
        for f in files:
            con.execute("INSERT INTO attachments (game, task, path, label, kind, round, actor, created) VALUES (?,?,?,?,?,?,?,?)",
                        (game, t["key"], f, a.label, a.kind, rnd, actor, db.now()))
        db.log(con, game, t["key"], actor, "attach", f"{len(files)} file(s)" + (f": {a.label}" if a.label else ""))
        print(f"Attached {len(files)} file(s) to {t['key']}.")

    elif a.cmd == "submit":
        t = need_task(con, game, a.key)
        note = a.note if a.note is not None else (root / a.note_file).read_text(encoding="utf-8-sig")
        rnd = t["round"] + 1
        con.execute("UPDATE tasks SET round=?, updated=? WHERE game=? AND key=?", (rnd, db.now(), game, t["key"]))
        db.log(con, game, t["key"], actor, "submit", note)
        set_status(con, game, t["key"], "Ready for review", actor)
        db.set_agent(con, game, actor, "idle", t["key"])
        n = con.execute("SELECT COUNT(*) FROM attachments WHERE game=? AND task=? AND round=? AND kind='deliverable'",
                        (game, t["key"], rnd)).fetchone()[0]
        print(f"{t['key']} submitted for review (round {rnd}, {n} attachment(s)).")
        if n == 0 and t["type"] in ("concept", "art", "music"):
            print("Warning: no files attached for this round. Attach your picks/previews with 'attach' first.")

    elif a.cmd == "block":
        t = need_task(con, game, a.key)
        set_status(con, game, t["key"], "Blocked", actor, a.reason)
        db.set_agent(con, game, actor, "blocked", t["key"])
        print(f"{t['key']} marked Blocked.")

    elif a.cmd == "record":
        allowed = db.RECORD_KINDS[a.kind]
        row = con.execute("SELECT fields FROM records WHERE game=? AND kind=? AND key=?", (game, a.kind, a.name)).fetchone()
        fields = json.loads(row["fields"]) if row else {}
        for kv in a.fields:
            if "=" not in kv:
                sys.exit(f"Expected Field=value, got {kv}")
            k, v = kv.split("=", 1)
            match = next((f for f in allowed if f.lower() == k.strip().lower() or f.split(" ")[0].lower() == k.strip().lower()), None)
            if not match:
                sys.exit(f"Unknown field {k}. Fields for {a.kind}: {', '.join(allowed)}")
            fields[match] = v
        con.execute("INSERT INTO records (game, kind, key, fields, updated) VALUES (?,?,?,?,?) "
                    "ON CONFLICT(game, kind, key) DO UPDATE SET fields=excluded.fields, updated=excluded.updated",
                    (game, a.kind, a.name, json.dumps(fields), db.now()))
        print(f"{a.kind} {a.name}: {fields}")

    elif a.cmd == "add":
        key = (a.key or db.next_key(con, game)).upper()
        if db.get_task(con, game, key):
            sys.exit(f"{key} already exists.")
        con.execute("INSERT INTO tasks (game, key, title, type, owner, status, acceptance, paired, depends, milestone, "
                    "needs_nate, created, updated) VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?)",
                    (game, key, a.title, a.type, a.owner, "To do", a.accept, a.paired.upper(), a.depends.upper(),
                     a.milestone, int(a.needs_nate), db.now(), db.now()))
        db.log(con, game, key, actor, "created", a.title)
        print(f"Created {key}: {a.title} ({a.owner})")

    elif a.cmd == "edit":
        t = need_task(con, game, a.key)
        changes = {}
        for f, col in (("title", "title"), ("owner", "owner"), ("type", "type"), ("accept", "acceptance"),
                       ("paired", "paired"), ("depends", "depends"), ("milestone", "milestone")):
            v = getattr(a, f)
            if v is not None:
                changes[col] = v.upper() if col in ("paired", "depends") else v
        if a.needs_nate is not None:
            changes["needs_nate"] = int(a.needs_nate.lower() in ("y", "yes", "1", "true"))
        if a.owner and a.owner not in db.ROLES:
            sys.exit(f"Owner must be one of {', '.join(db.ROLES)}")
        for col, v in changes.items():
            con.execute(f"UPDATE tasks SET {col}=?, updated=? WHERE game=? AND key=?", (v, db.now(), game, t["key"]))
        if changes:
            db.log(con, game, t["key"], actor, "edit", ", ".join(f"{k}={v}" for k, v in changes.items()))
        if a.status:
            if a.status not in db.STATUSES:
                sys.exit(f"Status must be one of: {', '.join(db.STATUSES)}")
            set_status(con, game, t["key"], a.status, actor)
        print(f"Updated {t['key']}.")

    elif a.cmd == "review":
        t = need_task(con, game, a.key)
        verdict = {"approve": "approved", "changes": "changes", "nate": "to Nate"}[a.verdict]
        con.execute("INSERT INTO reviews (game, task, reviewer, verdict, comment, round, created, seen) VALUES (?,?,?,?,?,?,?,1)",
                    (game, t["key"], "director", verdict, a.comment, t["round"], db.now()))
        status = {"approve": "Approved", "changes": "Needs changes", "nate": "Needs Nate"}[a.verdict]
        if a.verdict == "nate":
            con.execute("UPDATE tasks SET needs_nate=1 WHERE game=? AND key=?", (game, t["key"]))
        set_status(con, game, t["key"], status, actor, a.comment)
        if a.verdict == "approve":
            db.set_agent(con, game, t["owner"], "idle", t["key"])
        print(f"{t['key']} -> {status}")

    elif a.cmd == "promote":
        t = need_task(con, game, a.key)
        src = root / a.src
        if not src.is_file():
            sys.exit(f"Not a file: {a.src}")
        dest = root / a.dest
        if a.dest.endswith(("/", "\\")) or dest.is_dir():
            dest = dest / src.name
        rel = dest.resolve().relative_to(root.resolve()).as_posix()
        if rel.lower().startswith(("work/", "secrets/", ".git/", ".claude/")):
            sys.exit("Promote into the repo's own folders (art/, audio/, design/ ...), not work/ or secrets/.")
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(src, dest)
        copied = [rel]
        sidecar = src.with_suffix(".json")
        if sidecar.exists() and sidecar != src:
            shutil.copy2(sidecar, dest.with_suffix(".json"))
            copied.append(dest.with_suffix(".json").resolve().relative_to(root.resolve()).as_posix())
        db.log(con, game, t["key"], actor, "promote", f"{a.src} -> {rel}")
        print("Promoted: " + ", ".join(copied) + ". Commit them with the task.")

    elif a.cmd == "inbox":
        revs = con.execute("SELECT * FROM reviews WHERE game=? AND reviewer='nate' AND seen=0 ORDER BY id", (game,)).fetchall()
        comments = con.execute("SELECT * FROM events WHERE game=? AND actor='nate' AND kind='comment' AND id > "
                               "COALESCE((SELECT CAST(body AS INTEGER) FROM events WHERE game=? AND kind='inbox-read' "
                               "ORDER BY id DESC LIMIT 1), 0) ORDER BY id", (game, game)).fetchall()
        if revs:
            print("Nate's decisions:")
            for r in revs:
                print(f"  {r['task']}: {r['verdict']}" + (f" - {r['comment']}" if r["comment"] else ""))
        if comments:
            print("Nate's comments:")
            for e in comments:
                print(f"  {e['task'] or '(game)'}: {e['body']}")
        waiting = con.execute("SELECT * FROM tasks WHERE game=? AND status='Ready for review' ORDER BY key", (game,)).fetchall()
        if waiting:
            print("Waiting for your review:")
            for t in waiting:
                print(f"  {t['key']} {t['title']} ({db.ROLE_NAMES.get(t['owner'])}, round {t['round']})")
        blocked = con.execute("SELECT * FROM tasks WHERE game=? AND status='Blocked' ORDER BY key", (game,)).fetchall()
        if blocked:
            print("Blocked:")
            for t in blocked:
                print(f"  {t['key']} {t['title']} ({db.ROLE_NAMES.get(t['owner'])})")
        with_nate = con.execute("SELECT key, title FROM tasks WHERE game=? AND status='Needs Nate' ORDER BY key", (game,)).fetchall()
        if with_nate:
            print("Still waiting on Nate: " + ", ".join(t["key"] for t in with_nate))
        if not (revs or comments or waiting or blocked or with_nate):
            print("Inbox empty.")
        con.execute("UPDATE reviews SET seen=1 WHERE game=? AND reviewer='nate'", (game,))
        last = con.execute("SELECT MAX(id) FROM events WHERE game=?", (game,)).fetchone()[0] or 0
        db.log(con, game, None, "director", "inbox-read", str(last))

    elif a.cmd == "game":
        changes = {f: getattr(a, f) for f in db.GAME_FIELDS if getattr(a, f) is not None}
        for col, v in changes.items():
            con.execute(f'UPDATE games SET "{col}"=?, updated=? WHERE id=?', (v, db.now(), game))
        if changes:
            db.log(con, game, None, actor, "game", "Updated " + ", ".join(changes))
        g = con.execute("SELECT * FROM games WHERE id=?", (game,)).fetchone()
        for f in db.GAME_FIELDS:
            print(f"{f:15} {g[f] or ''}")

    elif a.cmd == "import-sheet":
        sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "sheets"))
        import sync  # noqa: E402
        sh, _ = sync.open_sheet()
        tabs = {ws.title: ws for ws in sh.worksheets()}
        n = 0
        if "Task Board" in tabs:
            rows = tabs["Task Board"].get_all_records()
            for r in rows:
                key = str(r.get("ID", "")).strip().upper()
                if not key or db.get_task(con, game, key):
                    continue
                owner = str(r.get("Owner", "")).strip().lower().replace(" ", "-").replace("3d-", "")
                owner = {"qa": "qa-tester", "qa-tester": "qa-tester", "concept": "concept-artist"}.get(owner, owner)
                status = str(r.get("Status", "To do")).strip()
                status = next((s for s in db.STATUSES if status.lower().startswith(s.lower())), "To do")
                ttype = str(r.get("Type", "other")).strip().lower()
                con.execute("INSERT INTO tasks (game, key, title, type, owner, status, acceptance, paired, needs_nate, "
                            "created, updated) VALUES (?,?,?,?,?,?,?,?,?,?,?)",
                            (game, key, str(r.get("Title", "")), ttype if ttype in db.TASK_TYPES else "other",
                             owner if owner in db.ROLES else "director", status, str(r.get("Acceptance Criteria", "")),
                             str(r.get("Paired Task", "")).upper(), int(str(r.get("Needs Nate", "")).upper().startswith("Y")),
                             db.now(), db.now()))
                if str(r.get("Notes", "")).strip():
                    db.log(con, game, key, "director", "note", str(r["Notes"]))
                db.log(con, game, key, "director", "created", "Imported from the Google Sheet")
                n += 1
        print(f"Imported {n} task(s).")
        for kind, tab, keycol in (("asset", "Asset List", "Asset"), ("cue", "Music Cues", "CUE_ID")):
            if tab not in tabs:
                continue
            m = 0
            for r in tabs[tab].get_all_records():
                name = str(r.get(keycol, "")).strip()
                if not name:
                    continue
                fields = {f: str(r.get(f, "")) for f in db.RECORD_KINDS[kind] if str(r.get(f, "")).strip()}
                con.execute("INSERT OR IGNORE INTO records (game, kind, key, fields, updated) VALUES (?,?,?,?,?)",
                            (game, kind, name, json.dumps(fields), db.now()))
                m += 1
            print(f"Imported {m} row(s) from {tab}.")
        review = root / "review"
        if review.is_dir():
            moved = 0
            for f in sorted(review.rglob("*")):
                if not f.is_file() or f.name == ".gitkeep":
                    continue
                key = f.name.split("-")[0] + "-" + f.name.split("-")[1] if f.name.upper().startswith("T-") and "-" in f.name[2:] else ""
                key = key.upper() if key and db.get_task(con, game, key.upper()) else ""
                dest = root / "work" / (key or "old-review") / f.relative_to(review)
                dest.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(f, dest)
                if key:
                    con.execute("INSERT INTO attachments (game, task, path, label, kind, round, actor, created) VALUES (?,?,?,?,?,?,?,?)",
                                (game, key, dest.relative_to(root).as_posix(), "From review/", "deliverable", 0, "director", db.now()))
                moved += 1
            print(f"Copied {moved} file(s) from review/ into work/. Once you've checked them, untrack review/ "
                  "(see the tracker README).")


if __name__ == "__main__":
    main(sys.argv[1:])
