"""Studio Tracker database: one SQLite file shared by every game, the agents (task.py) and the web app (server.py).

Location: <studio root>/data/tracker.db, where <studio root> is the folder holding studio/ and games/
(C:\\studio-man-down). Override with the STUDIO_TRACKER_DB environment variable.
Python standard library only.
"""
import json
import os
import sqlite3
import time
from pathlib import Path

STATUSES = ["To do", "In progress", "Ready for review", "Needs Nate", "Needs changes", "Blocked", "Approved"]
OPEN_STATUSES = [s for s in STATUSES if s != "Approved"]
ROLES = ["director", "writer", "concept-artist", "artist", "programmer", "qa-tester", "composer"]
ROLE_NAMES = {"director": "Director", "writer": "Writer", "concept-artist": "Concept Artist", "artist": "3D Artist",
              "programmer": "Programmer", "qa-tester": "QA Tester", "composer": "Composer", "nate": "Nate"}
TASK_TYPES = ["code", "test", "concept", "art", "writing", "music", "design", "other"]
RECORD_KINDS = {
    "asset": ["Type", "Owner", "Status", "Source / Licence", "Tris", "Textures", "Path", "Notes"],
    "cue": ["Use", "Mood", "Tempo", "Key", "Length (bars)", "Loop", "Status", "Notes"],
}
GAME_FIELDS = ["title", "genre", "setting", "perspective", "pitch", "pillars", "tone", "references",
               "milestone", "milestone_goal", "milestone_due"]

SCHEMA = """
CREATE TABLE IF NOT EXISTS games (
  id TEXT PRIMARY KEY, title TEXT, genre TEXT, setting TEXT, perspective TEXT, pitch TEXT, pillars TEXT,
  tone TEXT, "references" TEXT, milestone TEXT, milestone_goal TEXT, milestone_due TEXT,
  root TEXT, docs TEXT, updated REAL);
CREATE TABLE IF NOT EXISTS tasks (
  game TEXT NOT NULL, key TEXT NOT NULL, title TEXT NOT NULL, type TEXT, owner TEXT, status TEXT NOT NULL,
  acceptance TEXT DEFAULT '', paired TEXT DEFAULT '', depends TEXT DEFAULT '', milestone TEXT DEFAULT '',
  needs_nate INTEGER DEFAULT 0, round INTEGER DEFAULT 0, created REAL, updated REAL,
  PRIMARY KEY (game, key));
CREATE TABLE IF NOT EXISTS events (
  id INTEGER PRIMARY KEY AUTOINCREMENT, game TEXT NOT NULL, task TEXT, actor TEXT, kind TEXT, body TEXT,
  created REAL);
CREATE INDEX IF NOT EXISTS events_game ON events (game, id);
CREATE TABLE IF NOT EXISTS attachments (
  id INTEGER PRIMARY KEY AUTOINCREMENT, game TEXT NOT NULL, task TEXT NOT NULL, path TEXT NOT NULL,
  label TEXT DEFAULT '', kind TEXT DEFAULT 'deliverable', round INTEGER DEFAULT 0, actor TEXT, created REAL);
CREATE INDEX IF NOT EXISTS attachments_task ON attachments (game, task);
CREATE TABLE IF NOT EXISTS reviews (
  id INTEGER PRIMARY KEY AUTOINCREMENT, game TEXT NOT NULL, task TEXT NOT NULL, reviewer TEXT, verdict TEXT,
  comment TEXT, round INTEGER, created REAL, seen INTEGER DEFAULT 0);
CREATE TABLE IF NOT EXISTS agents (
  game TEXT NOT NULL, role TEXT NOT NULL, task TEXT, state TEXT, started REAL, last_seen REAL, doing TEXT,
  PRIMARY KEY (game, role));
CREATE TABLE IF NOT EXISTS records (
  game TEXT NOT NULL, kind TEXT NOT NULL, key TEXT NOT NULL, fields TEXT, updated REAL,
  PRIMARY KEY (game, kind, key));
"""


def studio_root() -> Path:
    env = os.environ.get("STUDIO_ROOT")
    if env:
        return Path(env)
    for start in (Path.cwd(), Path(__file__).resolve()):
        for p in [start, *start.parents]:
            if (p / "games").is_dir() and (p / "studio").is_dir():
                return p
    # A game folder is <root>/games/<Game>
    return Path(__file__).resolve().parents[3]


def db_path() -> Path:
    return Path(os.environ.get("STUDIO_TRACKER_DB") or studio_root() / "data" / "tracker.db")


def connect(path: Path | None = None) -> sqlite3.Connection:
    p = Path(path or db_path())
    p.parent.mkdir(parents=True, exist_ok=True)
    con = sqlite3.connect(p, timeout=15, isolation_level=None)  # autocommit; explicit BEGIN where needed
    con.row_factory = sqlite3.Row
    con.execute("PRAGMA journal_mode=WAL")
    con.execute("PRAGMA busy_timeout=15000")
    con.executescript(SCHEMA)
    return con


def now() -> float:
    return time.time()


def log(con, game, task, actor, kind, body=""):
    con.execute("INSERT INTO events (game, task, actor, kind, body, created) VALUES (?,?,?,?,?,?)",
                (game, task, actor, kind, body, now()))


def ensure_game(con, game: str, root: Path | None = None, cfg: dict | None = None):
    row = con.execute("SELECT * FROM games WHERE id=?", (game,)).fetchone()
    if row is None:
        cfg = cfg or {}
        con.execute("INSERT INTO games (id, title, perspective, root, docs, updated) VALUES (?,?,?,?,?,?)",
                    (game, cfg.get("title") or game, cfg.get("perspective", ""), str(root or ""),
                     json.dumps(cfg.get("docs") or {}), now()))
    elif root and row["root"] != str(root):
        con.execute("UPDATE games SET root=? WHERE id=?", (str(root), game))


def get_task(con, game, key):
    return con.execute("SELECT * FROM tasks WHERE game=? AND key=?", (game, key.upper())).fetchone()


def next_key(con, game) -> str:
    n = 0
    for (k,) in con.execute("SELECT key FROM tasks WHERE game=?", (game,)):
        try:
            n = max(n, int(k.split("-")[1]))
        except (IndexError, ValueError):
            pass
    return f"T-{n + 1:03d}"


def heartbeat(con, game, role, doing=""):
    """Called by the guard hook on every specialist tool call: keeps the Team panel live."""
    t = now()
    row = con.execute("SELECT state FROM agents WHERE game=? AND role=?", (game, role)).fetchone()
    if row is None:
        con.execute("INSERT INTO agents (game, role, state, started, last_seen, doing) VALUES (?,?,?,?,?,?)",
                    (game, role, "working", t, t, doing))
    elif row["state"] != "working":
        con.execute("UPDATE agents SET state='working', started=?, last_seen=?, doing=? WHERE game=? AND role=?",
                    (t, t, doing, game, role))
    else:
        con.execute("UPDATE agents SET last_seen=?, doing=? WHERE game=? AND role=?", (t, doing, game, role))


def set_agent(con, game, role, state, task=None):
    t = now()
    con.execute("INSERT INTO agents (game, role, task, state, started, last_seen) VALUES (?,?,?,?,?,?) "
                "ON CONFLICT(game, role) DO UPDATE SET state=excluded.state, last_seen=excluded.last_seen, "
                "task=COALESCE(excluded.task, agents.task), "
                "started=CASE WHEN agents.state=excluded.state THEN agents.started ELSE excluded.started END",
                (game, role, task, state, t, t))
