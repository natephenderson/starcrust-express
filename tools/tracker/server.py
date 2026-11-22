"""Studio Tracker web app: every game, what each specialist is doing, the task board and reviews.

  python studio/tools/tracker/server.py                 http://127.0.0.1:8765 (this PC only)
  python studio/tools/tracker/server.py --port 9000

For your phone, keep it on 127.0.0.1 and publish it to your own devices with Tailscale:
  tailscale serve --bg 8765        ->  https://<pc-name>.<tailnet>.ts.net
Python standard library only; reads and writes the same database as tools/tracker/task.py.
"""
import argparse
import html
import json
import mimetypes
import re
import sys
import time
import urllib.parse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import db  # noqa: E402

e = html.escape
STATUS_CLASS = {"To do": "todo", "In progress": "prog", "Ready for review": "review", "Needs Nate": "nate",
                "Needs changes": "changes", "Blocked": "blocked", "Approved": "done"}
NEEDS_YOU = '<span class="tag you">Needs you</span>'
IMAGE = (".png", ".jpg", ".jpeg", ".webp", ".gif")
AUDIO = (".wav", ".mp3", ".ogg", ".flac")
TEXT = (".md", ".txt", ".json", ".log", ".csv", ".py")
GAME_LABELS = {"title": "Title", "genre": "Genre", "setting": "Setting", "perspective": "Perspective", "pitch": "Pitch",
               "pillars": "Pillars", "tone": "Tone", "references": "References", "milestone": "Current milestone",
               "milestone_goal": "Milestone goal", "milestone_due": "Milestone due"}
LONG_FIELDS = {"pitch", "pillars", "tone", "references", "milestone_goal"}

CSS = """
:root{--bg:#f6f5f2;--panel:#fff;--ink:#1d1c1a;--muted:#6b6862;--line:#e4e1da;--accent:#4b5bd6;--accent-ink:#fff;
--todo:#8a867e;--prog:#2f7fd8;--review:#c98a12;--nate:#8b4fd6;--changes:#d4652a;--blocked:#c93a3a;--done:#2e9a5c;
--shadow:0 1px 2px rgba(0,0,0,.05),0 2px 8px rgba(0,0,0,.04)}
@media (prefers-color-scheme:dark){:root:not([data-theme="light"]){--bg:#141413;--panel:#1e1d1b;--ink:#ecebe8;
--muted:#9d9a93;--line:#33312d;--accent:#8592ff;--accent-ink:#10111a;--shadow:none}}
:root[data-theme="dark"]{--bg:#141413;--panel:#1e1d1b;--ink:#ecebe8;--muted:#9d9a93;--line:#33312d;--accent:#8592ff;
--accent-ink:#10111a;--shadow:none}
*{box-sizing:border-box}html{-webkit-text-size-adjust:100%}
body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.5 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
a{color:var(--accent);text-decoration:none}a:hover{text-decoration:underline}
header.top{display:flex;align-items:center;gap:12px;padding:12px 16px;border-bottom:1px solid var(--line);background:var(--panel);
position:sticky;top:0;z-index:5}
header.top .brand{font-weight:700;color:var(--ink)}header.top .crumb{color:var(--muted);overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
main{max-width:1200px;margin:0 auto;padding:16px}
h1{font-size:24px;margin:4px 0 4px}h2{font-size:17px;margin:24px 0 10px}h3{font-size:15px;margin:0 0 6px}
.muted{color:var(--muted)}.small{font-size:13px}
.card{background:var(--panel);border:1px solid var(--line);border-radius:10px;padding:14px;box-shadow:var(--shadow);min-width:0}
.grid{display:grid;gap:12px;grid-template-columns:repeat(auto-fill,minmax(min(100%,280px),1fr))}
.board{display:grid;gap:12px;grid-template-columns:repeat(auto-fit,minmax(min(100%,230px),1fr));align-items:start}
.col{background:transparent;min-width:0}.col h3{display:flex;justify-content:space-between;color:var(--muted);font-size:13px;
text-transform:uppercase;letter-spacing:.04em}
.task{display:block;background:var(--panel);border:1px solid var(--line);border-left:4px solid var(--c,var(--line));
border-radius:8px;padding:10px;margin-bottom:8px;color:var(--ink)}.task:hover{text-decoration:none;border-color:var(--accent)}
.task .k{font-size:12px;color:var(--muted)}
.pill{display:inline-block;font-size:12px;font-weight:600;padding:2px 8px;border-radius:99px;color:#fff;background:var(--c);white-space:nowrap}
.todo{--c:var(--todo)}.prog{--c:var(--prog)}.review{--c:var(--review)}.nate{--c:var(--nate)}.changes{--c:var(--changes)}
.blocked{--c:var(--blocked)}.done{--c:var(--done)}
.tag{display:inline-block;font-size:12px;padding:1px 7px;border-radius:99px;border:1px solid var(--line);color:var(--muted)}
.tag.you{border-color:var(--nate);color:var(--nate);font-weight:600}
.tabs{display:flex;gap:4px;flex-wrap:wrap;border-bottom:1px solid var(--line);margin:16px 0}
.tabs a{padding:8px 12px;color:var(--muted);border-bottom:2px solid transparent}.tabs a.on{color:var(--ink);border-color:var(--accent)}
.team{display:grid;gap:10px;grid-template-columns:repeat(auto-fill,minmax(min(100%,250px),1fr))}
.dot{display:inline-block;width:9px;height:9px;border-radius:50%;background:var(--todo);margin-right:6px}
.dot.working{background:var(--done);box-shadow:0 0 0 3px color-mix(in srgb,var(--done) 25%,transparent)}
.dot.quiet{background:var(--review)}.dot.blocked{background:var(--blocked)}
dl.info{display:grid;grid-template-columns:max-content 1fr;gap:6px 16px;margin:0}dl.info dt{color:var(--muted)}dl.info dd{margin:0;white-space:pre-wrap}
@media (max-width:560px){dl.info{grid-template-columns:1fr}dl.info dd{margin-bottom:8px}}
.thumbs{display:grid;gap:10px;grid-template-columns:repeat(auto-fill,minmax(min(100%,180px),1fr))}
.thumbs figure{margin:0}.thumbs img{width:100%;height:auto;border-radius:6px;border:1px solid var(--line);background:var(--bg)}
.thumbs figcaption{font-size:12px;color:var(--muted);word-break:break-all}
.md{overflow-wrap:anywhere}.md pre,pre.raw{background:var(--bg);padding:10px;border-radius:6px;overflow-x:auto;font-size:13px}
.md h1,.md h2,.md h3{font-size:15px;margin:12px 0 4px}
.timeline{list-style:none;padding:0;margin:0}.timeline li{padding:8px 0;border-bottom:1px solid var(--line)}
.timeline .who{font-weight:600}
form.inline{display:flex;flex-direction:column;gap:8px}
textarea,input[type=text]{width:100%;font:inherit;color:var(--ink);background:var(--bg);border:1px solid var(--line);border-radius:8px;padding:8px}
textarea{min-height:70px}
.btns{display:flex;gap:8px;flex-wrap:wrap}
button{font:inherit;font-weight:600;border-radius:8px;padding:8px 14px;border:1px solid var(--line);background:var(--panel);color:var(--ink);cursor:pointer}
button.ok{background:var(--done);border-color:var(--done);color:#fff}button.no{background:var(--changes);border-color:var(--changes);color:#fff}
button.primary{background:var(--accent);border-color:var(--accent);color:var(--accent-ink)}
.decide{border:2px solid var(--nate)}
table{width:100%;border-collapse:collapse;font-size:14px}th,td{text-align:left;padding:6px 8px;border-bottom:1px solid var(--line);vertical-align:top}
.tablewrap{overflow-x:auto}
.stats{display:flex;gap:6px;flex-wrap:wrap;margin-top:8px}
details>summary{cursor:pointer;color:var(--muted)}
.empty{color:var(--muted);font-size:13px;padding:6px 0}
"""

LIVE_JS = """
<script>
(function(){var last=null,q=%s;function busy(){var a=document.activeElement;if(a&&(a.tagName==='TEXTAREA'||a.tagName==='INPUT'))return true;
var t=document.querySelectorAll('textarea,input[type=text]');for(var i=0;i<t.length;i++){if(t[i].value&&t[i].value!==t[i].defaultValue)return true}return false}
function tick(){fetch('/api/stamp'+q).then(function(r){return r.text()}).then(function(s){if(last!==null&&s!==last&&!busy())location.reload();last=s}).catch(function(){})}
tick();setInterval(tick,8000)})();
</script>"""


def ago(t):
    if not t:
        return ""
    s = time.time() - t
    if s < 60:
        return "just now"
    if s < 3600:
        return f"{int(s // 60)} min ago"
    if s < 86400:
        return f"{int(s // 3600)} h ago"
    return f"{int(s // 86400)} d ago"


def stamp(t):
    return time.strftime("%Y-%m-%d %H:%M", time.localtime(t)) if t else ""


def when(t):
    return f'<span title="{stamp(t)}">{ago(t)}</span>'


def pill(status):
    return f'<span class="pill {STATUS_CLASS.get(status, "todo")}">{e(status)}</span>'


def role(r):
    return e(db.ROLE_NAMES.get(r, r or ""))


def inline_md(s):
    s = e(s)
    s = re.sub(r"`([^`]+)`", r"<code>\1</code>", s)
    s = re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", s)
    s = re.sub(r"(?<![\w*])\*([^*\n]+)\*(?![\w*])", r"<em>\1</em>", s)
    return s


def markdown(text):
    out, in_code, in_list = [], False, False
    for line in text.splitlines():
        if line.strip().startswith("```"):
            if in_list:
                out.append("</ul>"); in_list = False
            out.append("</pre>" if in_code else "<pre>")
            in_code = not in_code
            continue
        if in_code:
            out.append(e(line))
            continue
        m = re.match(r"^\s*[-*]\s+(.*)", line)
        if m:
            if not in_list:
                out.append("<ul>"); in_list = True
            out.append(f"<li>{inline_md(m.group(1))}</li>")
            continue
        if in_list:
            out.append("</ul>"); in_list = False
        m = re.match(r"^(#{1,6})\s+(.*)", line)
        if m:
            out.append(f"<h3>{inline_md(m.group(2))}</h3>")
        elif line.strip():
            out.append(f"<p>{inline_md(line)}</p>")
    if in_code:
        out.append("</pre>")
    if in_list:
        out.append("</ul>")
    return '<div class="md">' + "\n".join(out) + "</div>"


def page(title, crumbs, body, live_q=""):
    crumb = " / ".join(crumbs)
    return f"""<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>{e(title)}</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'%3E%3Crect width='16' height='16' rx='3' fill='%234b5bd6'/%3E%3Cpath d='M4 5h8M4 8h8M4 11h5' stroke='white' stroke-width='1.6'/%3E%3C/svg%3E">
<style>{CSS}</style></head><body>
<header class="top"><a class="brand" href="/">Studio Tracker</a><span class="crumb">{crumb}</span></header>
<main>{body}</main>{LIVE_JS % json.dumps(live_q)}</body></html>"""


class Store:
    def __init__(self):
        self.root = db.studio_root()

    def con(self):
        return db.connect()

    def sync_games(self, con):
        games_dir = self.root / "games"
        if games_dir.is_dir():
            for gj in sorted(games_dir.glob("*/game.json")):
                try:
                    cfg = json.loads(gj.read_text(encoding="utf-8-sig"))
                except Exception:
                    continue
                name = cfg.get("name") or gj.parent.name
                if "{{" in name:
                    continue
                db.ensure_game(con, name, gj.parent, cfg)

    def game_root(self, g):
        return Path(g["root"]) if g["root"] else self.root / "games" / g["id"]


STORE = None


def home(con):
    STORE.sync_games(con)
    games = con.execute("SELECT * FROM games ORDER BY updated DESC").fetchall()
    needs = con.execute("SELECT * FROM tasks WHERE status='Needs Nate' ORDER BY updated").fetchall()
    body = ["<h1>Studio</h1>"]
    body.append('<h2>Waiting on you</h2>')
    if needs:
        body.append('<div class="grid">')
        for t in needs:
            body.append(f'<a class="task nate" href="/g/{e(t["game"])}/t/{e(t["key"])}"><div class="k">{e(t["game"])} · {e(t["key"])} · '
                        f'{role(t["owner"])}</div>{e(t["title"])}<div class="small muted">{when(t["updated"])}</div></a>')
        body.append("</div>")
    else:
        body.append('<p class="empty">Nothing needs your decision right now.</p>')
    body.append("<h2>Games</h2><div class=\"grid\">")
    for g in games:
        counts = dict(con.execute("SELECT status, COUNT(*) FROM tasks WHERE game=? GROUP BY status", (g["id"],)).fetchall())
        working = con.execute("SELECT COUNT(*) FROM agents WHERE game=? AND state='working' AND last_seen>?",
                              (g["id"], time.time() - 600)).fetchone()[0]
        stats = "".join(f'<span class="pill {STATUS_CLASS[s]}">{counts[s]} {e(s)}</span>' for s in db.STATUSES if counts.get(s))
        sub = " · ".join(e(x) for x in (g["genre"], g["setting"]) if x) or '<span class="muted">Genre and setting not set yet</span>'
        body.append(f'<a class="card" href="/g/{e(g["id"])}" style="color:var(--ink);text-decoration:none"><h3>{e(g["title"] or g["id"])}</h3>'
                    f'<div class="small">{sub}</div>'
                    f'<div class="small muted">{e(g["milestone"] or "No milestone set")}'
                    f'{" · " + str(working) + " working now" if working else ""}</div>'
                    f'<div class="stats">{stats or "<span class=muted>No tasks yet</span>"}</div></a>')
    if not games:
        body.append('<p class="empty">No games found in the games folder.</p>')
    body.append("</div>")
    return page("Studio Tracker", [], "".join(body), "")


def team_panel(con, gid):
    agents = {r["role"]: r for r in con.execute("SELECT * FROM agents WHERE game=?", (gid,))}
    out = ['<div class="team">']
    for r in db.ROLES:
        a = agents.get(r)
        current = con.execute("SELECT key, title, status FROM tasks WHERE game=? AND owner=? AND status IN "
                              "('In progress','Blocked','Needs changes') ORDER BY updated DESC LIMIT 1", (gid, r)).fetchone()
        queued = con.execute("SELECT COUNT(*) FROM tasks WHERE game=? AND owner=? AND status='To do'", (gid, r)).fetchone()[0]
        state, line = "idle", "Idle"
        if a:
            fresh = a["last_seen"] and time.time() - a["last_seen"] < 600
            if a["state"] == "working" and fresh:
                state, line = "working", f"Working · started {ago(a['started'])}"
            elif a["state"] == "working":
                state, line = "quiet", f"Last active {ago(a['last_seen'])}"
            elif a["state"] == "blocked":
                state, line = "blocked", f"Blocked · {ago(a['last_seen'])}"
            else:
                line = f"Idle · last active {ago(a['last_seen'])}" if a["last_seen"] else "Idle"
        task_html = (f'<a href="/g/{e(gid)}/t/{e(current["key"])}">{e(current["key"])} {e(current["title"])}</a> {pill(current["status"])}'
                     if current else '<span class="muted">No task in progress</span>')
        doing = f'<div class="small muted">{e(a["doing"])}</div>' if a and a["doing"] and state in ("working", "quiet") else ""
        out.append(f'<div class="card"><h3><span class="dot {state}"></span>{role(r)}</h3><div class="small">{e(line)}</div>'
                   f'<div class="small" style="margin-top:6px">{task_html}</div>{doing}'
                   f'<div class="small muted">{queued} queued</div></div>')
    out.append("</div>")
    return "".join(out)


def board(con, gid, show_done):
    tasks = con.execute("SELECT * FROM tasks WHERE game=? ORDER BY key", (gid,)).fetchall()
    out = ['<div class="board">']
    for s in db.STATUSES:
        col = [t for t in tasks if t["status"] == s]
        if s == "Approved" and not show_done:
            out.append(f'<div class="col"><h3><span>{e(s)}</span><span>{len(col)}</span></h3>'
                       f'<a class="small" href="?tab=board&done=1">Show approved</a></div>')
            continue
        if not col and s in ("Blocked", "Needs Nate", "Needs changes"):
            continue
        out.append(f'<div class="col"><h3><span>{e(s)}</span><span>{len(col)}</span></h3>')
        for t in col:
            tags = f'<span class="tag">{e(t["type"] or "")}</span> '
            if t["needs_nate"]:
                tags += '<span class="tag you">You</span> '
            out.append(f'<a class="task {STATUS_CLASS[s]}" href="/g/{e(gid)}/t/{e(t["key"])}"><div class="k">{e(t["key"])} · {role(t["owner"])}</div>'
                       f'{e(t["title"])}<div style="margin-top:4px">{tags}</div></a>')
        if not col:
            out.append('<div class="empty">None</div>')
        out.append("</div>")
    out.append("</div>")
    return "".join(out)


def activity(con, gid, limit=40, task=None):
    q = "SELECT * FROM events WHERE game=? AND kind NOT IN ('inbox-read')"
    args = [gid]
    if task:
        q += " AND task=?"; args.append(task)
    rows = con.execute(q + " ORDER BY id DESC LIMIT ?", (*args, limit)).fetchall()
    if not rows:
        return '<p class="empty">No activity yet.</p>'
    out = ['<ul class="timeline">']
    verbs = {"status": "set status", "note": "noted", "attach": "attached", "submit": "submitted for review",
             "created": "created", "edit": "edited", "promote": "promoted", "comment": "commented", "game": "updated the game info",
             "block": "blocked", "review": "reviewed"}
    for r in rows:
        link = f' <a href="/g/{e(gid)}/t/{e(r["task"])}">{e(r["task"])}</a>' if r["task"] and not task else ""
        body = r["body"] or ""
        if r["kind"] == "submit" and task:
            body_html = markdown(body)
        else:
            short = body if len(body) < 300 else body[:300] + " ..."
            body_html = f'<div class="small">{e(short)}</div>' if short else ""
        out.append(f'<li><span class="who">{role(r["actor"])}</span> {e(verbs.get(r["kind"], r["kind"]))}{link} '
                   f'<span class="small muted">{when(r["created"])}</span>{body_html}</li>')
    out.append("</ul>")
    return "".join(out)


def records_table(con, gid, kind):
    rows = con.execute("SELECT * FROM records WHERE game=? AND kind=? ORDER BY key", (gid, kind)).fetchall()
    if not rows:
        return '<p class="empty">Nothing recorded yet.</p>'
    cols = db.RECORD_KINDS[kind]
    head = "".join(f"<th>{e(c)}</th>" for c in cols)
    body = ""
    for r in rows:
        f = json.loads(r["fields"] or "{}")
        body += f"<tr><td><strong>{e(r['key'])}</strong></td>" + "".join(f"<td>{e(str(f.get(c, '')))}</td>" for c in cols) + "</tr>"
    return f'<div class="tablewrap"><table><tr><th>{"Asset" if kind == "asset" else "Cue"}</th>{head}</tr>{body}</table></div>'


def game_page(con, gid, tab, show_done):
    STORE.sync_games(con)
    g = con.execute("SELECT * FROM games WHERE id=?", (gid,)).fetchone()
    if g is None:
        return None
    tabs = [("overview", "Overview"), ("board", "Board"), ("team", "Team"), ("assets", "Assets"), ("music", "Music"), ("activity", "Activity")]
    nav = '<nav class="tabs">' + "".join(f'<a class="{"on" if k == tab else ""}" href="?tab={k}">{v}</a>' for k, v in tabs) + "</nav>"
    sub = " · ".join(e(x) for x in (g["genre"], g["setting"], g["perspective"]) if x)
    body = [f'<h1>{e(g["title"] or gid)}</h1><div class="muted">{sub}</div>', nav]
    if tab == "overview":
        needs = con.execute("SELECT * FROM tasks WHERE game=? AND status='Needs Nate' ORDER BY key", (gid,)).fetchall()
        if needs:
            body.append('<h2>Waiting on you</h2><div class="grid">' + "".join(
                f'<a class="task nate" href="/g/{e(gid)}/t/{e(t["key"])}"><div class="k">{e(t["key"])} · {role(t["owner"])}</div>{e(t["title"])}</a>'
                for t in needs) + "</div>")
        info = "".join(f"<dt>{e(GAME_LABELS[f])}</dt><dd>{e(g[f] or '') or '<span class=muted>Not set</span>'}</dd>"
                       for f in db.GAME_FIELDS if f != "title")
        docs = json.loads(g["docs"] or "{}")
        links = " · ".join(f'<a href="https://docs.google.com/document/d/{e(v)}" target="_blank" rel="noopener">{e(k.replace("_", " ").title())}</a>'
                           for k, v in docs.items() if v)
        body.append(f'<h2>About the game</h2><div class="card"><dl class="info">{info}</dl>'
                    f'{"<p class=small>Docs: " + links + "</p>" if links else ""}'
                    f'<p class="small"><a href="/g/{e(gid)}/edit">Edit game info</a></p></div>')
        body.append("<h2>Team</h2>" + team_panel(con, gid))
        body.append("<h2>Recent activity</h2>" + activity(con, gid, 12))
    elif tab == "board":
        body.append(board(con, gid, show_done))
    elif tab == "team":
        body.append(team_panel(con, gid))
    elif tab == "assets":
        body.append(records_table(con, gid, "asset"))
    elif tab == "music":
        body.append(records_table(con, gid, "cue"))
    else:
        body.append(activity(con, gid, 150))
    return page(f"{g['title'] or gid} · Studio Tracker", [f'<a href="/g/{e(gid)}">{e(g["title"] or gid)}</a>'], "".join(body), f"?game={gid}")


def edit_page(con, gid):
    g = con.execute("SELECT * FROM games WHERE id=?", (gid,)).fetchone()
    if g is None:
        return None
    fields = []
    for f in db.GAME_FIELDS:
        v = e(g[f] or "")
        ctl = f'<textarea name="{f}">{v}</textarea>' if f in LONG_FIELDS else f'<input type="text" name="{f}" value="{v}">'
        fields.append(f'<label class="small muted">{e(GAME_LABELS[f])}</label>{ctl}')
    body = (f'<h1>Edit {e(g["title"] or gid)}</h1><form class="inline card" method="post">{"".join(fields)}'
            f'<div class="btns"><button class="primary" type="submit">Save</button><a href="/g/{e(gid)}">Cancel</a></div></form>')
    return page("Edit game", [f'<a href="/g/{e(gid)}">{e(g["title"] or gid)}</a>', "Edit"], body)


def attachment_html(gid, x):
    p = x["path"]
    url = f"/f/{urllib.parse.quote(gid)}/{x['id']}"
    name = e(p.split("/")[-1])
    low = p.lower()
    if low.endswith(IMAGE):
        return f'<figure><a href="{url}" target="_blank"><img loading="lazy" src="{url}" alt="{name}"></a><figcaption>{e(p)}</figcaption></figure>'
    if low.endswith(AUDIO):
        return f'<figure><audio controls preload="none" src="{url}" style="width:100%"></audio><figcaption>{e(p)}</figcaption></figure>'
    return f'<figure><a href="{url}" target="_blank">{name}</a><figcaption>{e(p)}</figcaption></figure>'


def text_attachments(root, atts):
    out = []
    for x in atts:
        if not x["path"].lower().endswith(TEXT):
            continue
        f = root / x["path"]
        try:
            if f.stat().st_size > 200_000:
                continue
            txt = f.read_text(encoding="utf-8-sig", errors="replace")
        except OSError:
            continue
        inner = markdown(txt) if x["path"].lower().endswith(".md") else f'<pre class="raw">{e(txt)}</pre>'
        out.append(f'<details open><summary>{e(x["path"])}</summary>{inner}</details>')
    return "".join(out)


def task_page(con, gid, key):
    g = con.execute("SELECT * FROM games WHERE id=?", (gid,)).fetchone()
    t = db.get_task(con, gid, key)
    if g is None or t is None:
        return None
    root = STORE.game_root(g)
    head = (f'<div class="k muted">{e(t["key"])} · {role(t["owner"])} · {e(t["type"] or "")}'
            f'{" · milestone " + e(t["milestone"]) if t["milestone"] else ""}</div>'
            f'<h1>{e(t["title"])}</h1><div class="btns">{pill(t["status"])}'
            f'{NEEDS_YOU if t["needs_nate"] else ""}'
            f'{"<span class=tag>Round " + str(t["round"]) + "</span>" if t["round"] else ""}</div>')
    body = [head]
    if t["status"] in ("Ready for review", "Needs Nate"):
        cls = "card decide" if t["status"] == "Needs Nate" else "card"
        hint = ("The Director sent this to you for a decision." if t["status"] == "Needs Nate"
                else "Waiting for the Director's review. You can decide now if you like.")
        body.append(f'<h2>Your decision</h2><div class="{cls}"><p class="small muted" style="margin-top:0">{hint}</p>'
                    f'<form class="inline" method="post" action="/g/{e(gid)}/t/{e(t["key"])}/review">'
                    f'<textarea name="comment" placeholder="Comment (needed when requesting changes)"></textarea>'
                    f'<div class="btns"><button class="ok" name="verdict" value="approve">Approve</button>'
                    f'<button class="no" name="verdict" value="changes">Request changes</button></div></form></div>')
    meta = []
    if t["acceptance"]:
        meta.append(f"<dt>Acceptance</dt><dd>{e(t['acceptance'])}</dd>")
    for label, col in (("Depends on", "depends"), ("Paired with", "paired")):
        if t[col]:
            links = ", ".join(f'<a href="/g/{e(gid)}/t/{e(k.strip())}">{e(k.strip())}</a>' for k in t[col].split(",") if k.strip())
            meta.append(f"<dt>{label}</dt><dd>{links}</dd>")
    meta.append(f"<dt>Created</dt><dd>{stamp(t['created'])}</dd><dt>Updated</dt><dd>{when(t['updated'])}</dd>")
    body.append(f'<h2>Details</h2><div class="card"><dl class="info">{"".join(meta)}</dl></div>')

    revs = con.execute("SELECT * FROM reviews WHERE game=? AND task=? ORDER BY id DESC", (gid, t["key"])).fetchall()
    if revs:
        body.append('<h2>Reviews</h2><div class="card"><ul class="timeline">' + "".join(
            f'<li><span class="who">{role(r["reviewer"])}</span> {e(r["verdict"])} (round {r["round"]}) '
            f'<span class="small muted">{when(r["created"])}</span>{"<div>" + e(r["comment"]) + "</div>" if r["comment"] else ""}</li>'
            for r in revs) + "</ul></div>")

    atts = con.execute("SELECT * FROM attachments WHERE game=? AND task=? ORDER BY round DESC, id", (gid, t["key"])).fetchall()
    deliver = [x for x in atts if x["kind"] == "deliverable"]
    iters = [x for x in atts if x["kind"] == "iteration"]
    if deliver:
        body.append("<h2>Submitted work</h2>")
        rounds = sorted({x["round"] for x in deliver}, reverse=True)
        for i, rnd in enumerate(rounds):
            group = [x for x in deliver if x["round"] == rnd]
            labels = sorted({x["label"] for x in group if x["label"]})
            inner = (f'<div class="thumbs">{"".join(attachment_html(gid, x) for x in group)}</div>'
                     f'{text_attachments(root, group)}')
            title = f"Round {rnd}" + (f" · {e(', '.join(labels))}" if labels else "")
            if i == 0:
                body.append(f'<div class="card"><h3>{title}</h3>{inner}</div>')
            else:
                body.append(f'<details class="card" style="margin-top:10px"><summary>{title}</summary>{inner}</details>')
    if iters:
        body.append(f'<details class="card" style="margin-top:10px"><summary>All iterations ({len(iters)})</summary>'
                    f'<div class="thumbs" style="margin-top:10px">{"".join(attachment_html(gid, x) for x in iters)}</div></details>')

    body.append(f'<h2>Comment</h2><form class="inline card" method="post" action="/g/{e(gid)}/t/{e(t["key"])}/comment">'
                f'<textarea name="comment" placeholder="Note for the Director"></textarea>'
                f'<div class="btns"><button class="primary" type="submit">Send</button></div></form>')
    body.append("<h2>History</h2>" + activity(con, gid, 100, t["key"]))
    return page(f"{t['key']} {t['title']}", [f'<a href="/g/{e(gid)}">{e(g["title"] or gid)}</a>', e(t["key"])],
                "".join(body), f"?game={gid}&task={t['key']}")


class Handler(BaseHTTPRequestHandler):
    server_version = "StudioTracker"

    def log_message(self, fmt, *args):
        pass

    def send(self, code, body, ctype="text/html; charset=utf-8", extra=None):
        data = body.encode("utf-8") if isinstance(body, str) else body
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Referrer-Policy", "same-origin")
        for k, v in (extra or {}).items():
            self.send_header(k, v)
        self.end_headers()
        self.wfile.write(data)

    def redirect(self, to):
        self.send_response(303)
        self.send_header("Location", to)
        self.end_headers()

    def not_found(self):
        self.send(404, page("Not found", [], "<h1>Not found</h1><p><a href='/'>Back to the studio</a></p>"))

    def do_GET(self):
        url = urllib.parse.urlparse(self.path)
        parts = [urllib.parse.unquote(p) for p in url.path.strip("/").split("/") if p]
        q = urllib.parse.parse_qs(url.query)
        con = STORE.con()
        try:
            if not parts:
                return self.send(200, home(con))
            if parts == ["api", "stamp"]:
                game = q.get("game", [None])[0]
                if game:
                    ev = con.execute("SELECT MAX(id) FROM events WHERE game=? AND kind!='inbox-read'", (game,)).fetchone()[0]
                    ag = con.execute("SELECT MAX(last_seen) FROM agents WHERE game=?", (game,)).fetchone()[0]
                else:
                    ev = con.execute("SELECT MAX(id) FROM events WHERE kind!='inbox-read'").fetchone()[0]
                    ag = con.execute("SELECT COUNT(*) FROM agents WHERE state='working'").fetchone()[0]
                # last_seen changes on every tool call; only reload for it once a minute
                return self.send(200, f"{ev}-{int((ag or 0) // 60)}", "text/plain")
            if parts[0] == "g" and len(parts) >= 2:
                gid = parts[1]
                if len(parts) == 2:
                    html_ = game_page(con, gid, q.get("tab", ["overview"])[0], q.get("done", ["0"])[0] == "1")
                elif len(parts) == 3 and parts[2] == "edit":
                    html_ = edit_page(con, gid)
                elif len(parts) == 4 and parts[2] == "t":
                    html_ = task_page(con, gid, parts[3])
                else:
                    html_ = None
                return self.send(200, html_) if html_ else self.not_found()
            if parts[0] == "f" and len(parts) == 3 and parts[2].isdigit():
                return self.serve_file(con, parts[1], int(parts[2]))
            return self.not_found()
        finally:
            con.close()

    def serve_file(self, con, gid, att_id):
        g = con.execute("SELECT * FROM games WHERE id=?", (gid,)).fetchone()
        x = con.execute("SELECT * FROM attachments WHERE id=? AND game=?", (att_id, gid)).fetchone()
        if g is None or x is None:
            return self.not_found()
        root = STORE.game_root(g).resolve()
        f = (root / x["path"]).resolve()
        if root not in f.parents or f.relative_to(root).as_posix().lower().startswith(("secrets/", ".git/", ".claude/")):
            return self.send(403, "Forbidden", "text/plain")
        if not f.is_file():
            return self.send(404, "File no longer exists: " + x["path"], "text/plain; charset=utf-8")
        ctype = mimetypes.guess_type(f.name)[0] or "application/octet-stream"
        if ctype.startswith("text/") or f.suffix.lower() in (".md", ".json", ".py", ".log"):
            ctype = "text/plain; charset=utf-8"  # never let an attachment run as a page
        self.send(200, f.read_bytes(), ctype, {"Cache-Control": "private, max-age=300",
                                              "Content-Security-Policy": "default-src 'none'; img-src 'self'; media-src 'self'"})

    def same_origin(self):
        if self.headers.get("Sec-Fetch-Site") in ("cross-site",):
            return False
        origin = self.headers.get("Origin")
        if origin and origin != "null":
            return urllib.parse.urlparse(origin).netloc == self.headers.get("Host")
        return True

    def do_POST(self):
        if not self.same_origin():
            return self.send(403, "Cross-site request refused", "text/plain")
        url = urllib.parse.urlparse(self.path)
        parts = [urllib.parse.unquote(p) for p in url.path.strip("/").split("/") if p]
        length = int(self.headers.get("Content-Length") or 0)
        if length > 200_000:
            return self.send(413, "Too large", "text/plain")
        form = {k: v[0] for k, v in urllib.parse.parse_qs(self.rfile.read(length).decode("utf-8"), keep_blank_values=True).items()}
        con = STORE.con()
        try:
            if len(parts) == 3 and parts[0] == "g" and parts[2] == "edit":
                gid = parts[1]
                if con.execute("SELECT 1 FROM games WHERE id=?", (gid,)).fetchone() is None:
                    return self.not_found()
                changed = []
                g = con.execute("SELECT * FROM games WHERE id=?", (gid,)).fetchone()
                for f in db.GAME_FIELDS:
                    if f in form and (form[f].strip() != (g[f] or "")):
                        con.execute(f'UPDATE games SET "{f}"=?, updated=? WHERE id=?', (form[f].strip(), db.now(), gid))
                        changed.append(GAME_LABELS[f].lower())
                if changed:
                    db.log(con, gid, None, "nate", "game", "Updated " + ", ".join(changed))
                return self.redirect(f"/g/{urllib.parse.quote(gid)}")
            if len(parts) == 5 and parts[0] == "g" and parts[2] == "t":
                gid, key, action = parts[1], parts[3], parts[4]
                t = db.get_task(con, gid, key)
                if t is None:
                    return self.not_found()
                comment = form.get("comment", "").strip()
                back = f"/g/{urllib.parse.quote(gid)}/t/{urllib.parse.quote(t['key'])}"
                if action == "comment":
                    if comment:
                        db.log(con, gid, t["key"], "nate", "comment", comment)
                    return self.redirect(back)
                if action == "review":
                    verdict = form.get("verdict")
                    if verdict not in ("approve", "changes"):
                        return self.send(400, "Bad verdict", "text/plain")
                    if verdict == "changes" and not comment:
                        return self.send(400, page("Comment needed", [], f"<h1>Say what to change</h1><p>Requesting changes needs a comment."
                                                                         f" <a href='{e(back)}'>Back</a></p>"))
                    con.execute("INSERT INTO reviews (game, task, reviewer, verdict, comment, round, created, seen) "
                                "VALUES (?,?,?,?,?,?,?,0)", (gid, t["key"], "nate",
                                                             "approved" if verdict == "approve" else "changes", comment, t["round"], db.now()))
                    status = "Approved" if verdict == "approve" else "Needs changes"
                    con.execute("UPDATE tasks SET status=?, updated=? WHERE game=? AND key=?", (status, db.now(), gid, t["key"]))
                    db.log(con, gid, t["key"], "nate", "status", status + (f": {comment}" if comment else ""))
                    return self.redirect(back)
            return self.not_found()
        finally:
            con.close()


def main():
    global STORE
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=8765)
    a = ap.parse_args()
    STORE = Store()
    con = STORE.con()
    STORE.sync_games(con)
    con.close()
    srv = ThreadingHTTPServer((a.host, a.port), Handler)
    print(f"Studio Tracker on http://{a.host}:{a.port}  (database: {db.db_path()})")
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
