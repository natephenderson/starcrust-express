"""Game docs: Markdown files in the game's design/ folder, committed to git with the rest of the game.

Used by docs.py (agents' command line), the Studio Tracker web app (Nate's view/edit pages) and
new_game.py. Python standard library only.

Every design/<name>.md file is a doc. The three standard ones are created for every game:
  design_doc   Design Doc    pitch, pillars, core loop, controls, camera, systems, levels, milestones
  story_bible  Story Bible   world, characters, factions, quests, timeline, glossary
  script       Script        every line of dialogue and UI text (exported to dialogue.csv / ui_text.csv)

One paragraph per line: consecutive lines are separate paragraphs.
"""
import csv
import hashlib
import os
import re
from pathlib import Path

STANDARD = {"design_doc": "Design Doc", "story_bible": "Story Bible", "script": "Script"}
TEMPLATES = {
    "design_doc": ["Pitch", "Pillars", "Core Loop", "Player Character", "Controls", "Camera",
                   "Systems", "Levels", "Art Direction", "Audio Direction", "Milestones"],
    "story_bible": ["World", "Characters", "Factions", "Quests", "Timeline", "Glossary"],
    "script": ["How to write lines", "Scenes", "UI Text"],
}
SCRIPT_HELP = ("Dialogue: one line per paragraph, as  [SCENE_001_010] SPEAKER: Line text (optional context)\n"
               "UI text: [UI_MENU_START] Start Game\n"
               "IDs never change once used. Lines are exported to design/dialogue.csv for Unreal.")
DIALOGUE = re.compile(r"^\[([A-Z0-9_]+)\]\s*([^:\]]{1,40}):\s*(.+?)(?:\s+\(([^()]*)\))?\s*$")
UI_TEXT = re.compile(r"^\[(UI_[A-Z0-9_]+)\]\s*(.+?)\s*$")
NAME = re.compile(r"^[a-z0-9][a-z0-9_-]{0,47}$")
HEADING = re.compile(r"^(#{1,6})\s+(.*?)\s*#*\s*$")
FENCE = re.compile(r"^\s*(```|~~~)")


# ---------- files ----------

def design_dir(root: Path) -> Path:
    return Path(root) / "design"


def check_name(name: str) -> str:
    name = name.strip()
    if name.lower().endswith(".md"):
        name = name[:-3]
    parts = name.replace("\\", "/").split("/")
    # Topic files in design/doc/ are named doc__<stem> (one token, safe in URLs); doc/<stem> is accepted too.
    name = f"{TOPIC_PREFIX}{parts[-1]}" if len(parts) >= 2 and parts[-2] == TOPIC_DIR else parts[-1]
    if not NAME.match(name):
        raise ValueError(f"Bad doc name '{name}': use lower case letters, digits, _ or - (e.g. level_notes).")
    return name


TOPIC_DIR = "doc"
TOPIC_PREFIX = "doc__"


def doc_path(root: Path, name: str) -> Path:
    name = check_name(name)
    if name.startswith(TOPIC_PREFIX):
        return design_dir(root) / TOPIC_DIR / f"{name[len(TOPIC_PREFIX):]}.md"
    return design_dir(root) / f"{name}.md"


def title(name: str) -> str:
    if name.startswith(TOPIC_PREFIX):
        return "Design: " + name[len(TOPIC_PREFIX):].replace("_", " ").replace("-", " ").title()
    return STANDARD.get(name) or name.replace("_", " ").replace("-", " ").title()


def names(root: Path) -> list[str]:
    """Standard docs first (if present), then any other design/*.md, then the design/doc/*.md topic files."""
    d = design_dir(root)
    found = {p.stem for p in d.glob("*.md") if NAME.match(p.stem)} if d.is_dir() else set()
    t = d / TOPIC_DIR
    topics = sorted(f"{TOPIC_PREFIX}{p.stem}" for p in t.glob("*.md") if NAME.match(f"{TOPIC_PREFIX}{p.stem}")) if t.is_dir() else []
    return [n for n in STANDARD if n in found] + sorted(found - set(STANDARD)) + topics


def read(root: Path, name: str) -> str:
    p = doc_path(root, name)
    if not p.exists():
        return ""
    return p.read_text(encoding="utf-8-sig").replace("\r\n", "\n").replace("\r", "\n")


def write(root: Path, name: str, text: str) -> Path:
    """Write a doc atomically (native line endings). Re-exports the script CSVs when the script changes."""
    p = doc_path(root, name)
    p.parent.mkdir(parents=True, exist_ok=True)
    text = text.replace("\r\n", "\n").replace("\r", "\n").rstrip() + "\n"
    tmp = p.with_name(p.name + ".tmp")
    with open(tmp, "w", encoding="utf-8") as f:
        f.write(text)
    os.replace(tmp, p)
    if p.stem == "script":
        export_script(root)
    return p


def fingerprint(text: str) -> str:
    return hashlib.sha1(text.replace("\r\n", "\n").encode("utf-8")).hexdigest()[:16]


def template(name: str) -> str:
    out = []
    for h in TEMPLATES.get(name, []):
        body = SCRIPT_HELP if (name == "script" and h == "How to write lines") else "_(to write)_"
        out.append(f"# {h}\n\n{body}\n")
    return "\n".join(out) or f"# {title(name)}\n"


def init_docs(root: Path) -> list[str]:
    """Create any missing (or empty) standard doc from its template. Returns the names created."""
    made = []
    for name in STANDARD:
        if not read(root, name).strip():
            write(root, name, template(name))
            made.append(name)
    return made


# ---------- structure ----------

def headings(text: str) -> list[tuple[int, int, str]]:
    """[(line index, level, heading text)], ignoring anything inside ``` code blocks."""
    out, code = [], False
    for i, line in enumerate(text.split("\n")):
        if FENCE.match(line):
            code = not code
            continue
        if code:
            continue
        m = HEADING.match(line)
        if m:
            out.append((i, len(m.group(1)), m.group(2).strip()))
    return out


def section_span(text: str, line: int) -> tuple[int, int]:
    """Lines [start, end) of the section whose heading is on `line`: up to the next heading of the same or higher level."""
    hs = headings(text)
    level = next((lv for i, lv, _ in hs if i == line), None)
    if level is None:
        raise ValueError(f"No heading on line {line + 1}.")
    n = len(text.split("\n"))
    end = next((i for i, lv, _ in hs if i > line and lv <= level), n)
    return line, end


def find_heading(text: str, heading: str) -> int | None:
    want = heading.strip().lstrip("#").strip().lower()
    for i, _, h in headings(text):
        if h.lower() == want:
            return i
    return None


def get_lines(text: str, start: int, end: int) -> str:
    return "\n".join(text.split("\n")[start:end]).strip("\n")


def splice(text: str, start: int, end: int, new: str) -> str:
    """Replace lines [start, end) with `new`, keeping one blank line between it and what follows."""
    lines = text.split("\n")
    new_lines = new.replace("\r\n", "\n").strip("\n").split("\n") if new.strip() else []
    after = lines[end:]
    if new_lines and after and after[0].strip():
        new_lines.append("")
    return "\n".join(lines[:start] + new_lines + after)


def set_section(text: str, heading: str, body: str) -> str:
    """Replace everything under `heading` (keeping the heading line) with `body`."""
    i = find_heading(text, heading)
    if i is None:
        raise KeyError(heading)
    start, end = section_span(text, i)
    head = text.split("\n")[i]
    body = body.replace("\r\n", "\n").strip("\n")
    # If the new body starts with the same heading, don't double it.
    first = body.split("\n", 1)[0]
    m = HEADING.match(first)
    if m and m.group(2).strip().lower() == heading.strip().lstrip("#").strip().lower():
        body = body.split("\n", 1)[1].strip("\n") if "\n" in body else ""
    return splice(text, start, end, head + ("\n\n" + body if body else ""))


def append(text: str, md: str) -> str:
    md = md.replace("\r\n", "\n").strip("\n")
    return (text.rstrip("\n") + "\n\n" + md + "\n") if text.strip() else md + "\n"


# ---------- script export (for Unreal) ----------

def script_rows(text: str):
    """(dialogue rows, ui rows, problems) from the script's [ID] lines."""
    dialogue, ui, seen, problems, code = [], [], set(), [], False
    for raw in text.split("\n"):
        if FENCE.match(raw):
            code = not code
            continue
        t = re.sub(r"^\s*(?:[-*+]|\d+[.)])\s+", "", raw).strip()
        if code or not t.startswith("[") or HEADING.match(raw):
            continue
        m = UI_TEXT.match(t)
        if m:
            row, target = [m.group(1), m.group(2)], ui
        else:
            m = DIALOGUE.match(t)
            if not m:
                problems.append(t)
                continue
            row = [m.group(1), m.group(2).strip(), m.group(3).strip(), (m.group(4) or "").strip()]
            target = dialogue
        if row[0] in seen:
            problems.append(f"duplicate ID {row[0]}")
            continue
        seen.add(row[0])
        target.append(row)
    return dialogue, ui, problems


def export_script(root: Path):
    """Write design/dialogue.csv and design/ui_text.csv from the script. Returns (dialogue, ui, problems)."""
    dialogue, ui, problems = script_rows(read(root, "script"))
    out = design_dir(root)
    for fname, header, rows in (("dialogue.csv", ["Name", "Speaker", "Line", "Context"], dialogue),
                                ("ui_text.csv", ["Name", "Text"], ui)):
        tmp = out / (fname + ".tmp")
        with open(tmp, "w", newline="", encoding="utf-8") as f:
            w = csv.writer(f)
            w.writerow(header)
            w.writerows(rows)
        os.replace(tmp, out / fname)
    return dialogue, ui, problems
