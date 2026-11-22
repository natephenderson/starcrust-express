"""Google Docs access for the Writer (and anyone who needs to read the design).

The game's docs are listed in game.json under "docs" (name -> Google Doc ID), e.g.
  "docs": {"design_doc": "1AbC...", "story_bible": "1XyZ...", "script": "1Qrs..."}

  python tools/docs/docs.py list                          show the configured docs and their titles
  python tools/docs/docs.py init                          add the standard headings to any empty doc
  python tools/docs/docs.py read <doc>                    print a doc as Markdown
  python tools/docs/docs.py outline <doc>                 print only its headings
  python tools/docs/docs.py append <doc> <file.md>        add Markdown to the end
  python tools/docs/docs.py set-section <doc> "<Heading>" <file.md>
                                                          replace everything under a heading
  python tools/docs/docs.py replace <doc> "<old>" "<new>" replace text everywhere in the doc
  python tools/docs/docs.py export                        write every doc to design/<doc>.md, and the
                                                          script's lines to design/dialogue.csv + ui_text.csv

Markdown supported when writing: "#", "##", "###" headings, "- " bullets, plain paragraphs.
Needs: pip install gspread (brings google-auth and requests). The Google Docs API must be enabled.
"""
import csv
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from common import load_game  # noqa: E402

API = "https://docs.googleapis.com/v1/documents/"
SCOPES = ["https://www.googleapis.com/auth/documents", "https://www.googleapis.com/auth/drive.readonly"]
HEADING = {"TITLE": 1, "HEADING_1": 1, "HEADING_2": 2, "HEADING_3": 3, "HEADING_4": 4, "HEADING_5": 5, "HEADING_6": 6}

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


def u16(s: str) -> int:
    """Google Docs indexes count UTF-16 code units."""
    return len(s.encode("utf-16-le")) // 2


class Docs:
    def __init__(self):
        try:
            from google.auth.transport.requests import AuthorizedSession
            from google.oauth2.service_account import Credentials
        except ImportError:
            sys.exit("google-auth is not installed. Run: uv pip install --system --break-system-packages gspread")
        self.cfg = load_game()
        import os
        key = os.environ.get("STUDIO_SHEETS_KEY") or str((self.cfg["_root"] / self.cfg.get("sheets_key", "")).resolve())
        if not Path(key).exists():
            sys.exit(f"Google key not found at {key}")
        self.http = AuthorizedSession(Credentials.from_service_account_file(key, scopes=SCOPES))
        self.ids = {k: v for k, v in (self.cfg.get("docs") or {}).items() if v}

    def doc_id(self, name: str) -> str:
        if name in self.ids:
            return self.ids[name]
        if re.fullmatch(r"[A-Za-z0-9_-]{25,}", name):
            return name
        sys.exit(f"Unknown doc '{name}'. Configured: {', '.join(self.ids) or 'none (fill docs in game.json)'}")

    def get(self, name: str) -> dict:
        r = self.http.get(API + self.doc_id(name))
        if r.status_code == 403:
            sys.exit("Access denied. Share the doc (or its Drive folder) with the service account as Editor, "
                     "and check the Google Docs API is enabled in your Cloud project.")
        r.raise_for_status()
        return r.json()

    def update(self, name: str, requests: list) -> None:
        if not requests:
            return
        r = self.http.post(API + self.doc_id(name) + ":batchUpdate", json={"requests": requests})
        if not r.ok:
            sys.exit(f"Docs API error {r.status_code}: {r.text[:500]}")


# ---------- reading ----------

def paragraphs(doc: dict) -> list[dict]:
    """Flatten the body into paragraphs: start, end, level (0 = body text), bullet, text."""
    out = []
    for el in doc.get("body", {}).get("content", []):
        if "paragraph" in el:
            p = el["paragraph"]
            text = "".join(e.get("textRun", {}).get("content", "") for e in p.get("elements", []))
            out.append({
                "start": el["startIndex"], "end": el["endIndex"],
                "level": HEADING.get(p.get("paragraphStyle", {}).get("namedStyleType", ""), 0),
                "bullet": "bullet" in p, "text": text.rstrip("\n"),
            })
        elif "table" in el:
            rows = []
            for row in el["table"].get("tableRows", []):
                cells = []
                for cell in row.get("tableCells", []):
                    t = "".join(e.get("textRun", {}).get("content", "")
                                for c in cell.get("content", []) if "paragraph" in c
                                for e in c["paragraph"].get("elements", []))
                    cells.append(t.strip().replace("\n", " "))
                rows.append("| " + " | ".join(cells) + " |")
            out.append({"start": el["startIndex"], "end": el["endIndex"], "level": 0, "bullet": False,
                        "text": "\n".join(rows), "table": True})
    return out


def to_markdown(doc: dict) -> str:
    lines = []
    for p in paragraphs(doc):
        if p["level"]:
            lines += ["", "#" * p["level"] + " " + p["text"], ""]
        elif p["bullet"]:
            lines.append("- " + p["text"])
        else:
            lines.append(p["text"])
    return re.sub(r"\n{3,}", "\n\n", "\n".join(lines)).strip() + "\n"


def body_end(doc: dict) -> int:
    return doc["body"]["content"][-1]["endIndex"]


# ---------- writing ----------

def parse_md(md: str) -> list[tuple[str, int, bool]]:
    """Markdown -> [(text, heading level, is_bullet)]; blank lines dropped."""
    out = []
    for raw in md.replace("\r\n", "\n").split("\n"):
        line = raw.rstrip()
        if not line.strip():
            continue
        m = re.match(r"^(#{1,6})\s+(.*)$", line)
        if m:
            out.append((m.group(2).strip(), len(m.group(1)), False))
        elif re.match(r"^\s*[-*]\s+", line):
            out.append((re.sub(r"^\s*[-*]\s+", "", line), 0, True))
        else:
            out.append((line, 0, False))
    return out


def insert_requests(at: int, md: str, at_doc_end: bool, fill: bool = False) -> list:
    """Requests that insert Markdown at index `at` with heading/bullet styles.

    Mid-document, text goes in front of the paragraph starting at `at`.
    At the document end, `at` is the final newline, so the text is prefixed with a newline instead.
    With fill=True, `at` is an empty paragraph that the text fills.
    """
    items = parse_md(md)
    if not items:
        return []
    text = "\n".join(t for t, _, _ in items)
    if fill:
        insert, pos = text, at
    elif at_doc_end:
        insert, pos = "\n" + text, at + 1
    else:
        insert, pos = text + "\n", at
    reqs = [{"insertText": {"location": {"index": at}, "text": insert}}]
    reqs.append({"deleteParagraphBullets": {"range": {"startIndex": pos, "endIndex": pos + u16(text) + 1}}})
    for t, level, bullet in items:
        end = pos + u16(t) + 1
        style = f"HEADING_{level}" if level else "NORMAL_TEXT"
        reqs.append({"updateParagraphStyle": {"range": {"startIndex": pos, "endIndex": end},
                                              "paragraphStyle": {"namedStyleType": style}, "fields": "namedStyleType"}})
        if bullet:
            reqs.append({"createParagraphBullets": {"range": {"startIndex": pos, "endIndex": end},
                                                    "bulletPreset": "BULLET_DISC_CIRCLE_SQUARE"}})
        pos = end
    return reqs


def find_section(doc: dict, heading: str):
    paras = paragraphs(doc)
    for i, p in enumerate(paras):
        if p["level"] and p["text"].strip().lower() == heading.strip().lower():
            stop = body_end(doc) - 1
            for q in paras[i + 1:]:
                if q["level"] and q["level"] <= p["level"]:
                    stop = q["start"]
                    break
            return p, stop
    return None, None


# ---------- commands ----------

def main(argv):
    if not argv:
        sys.exit(__doc__)
    cmd, args = argv[0], argv[1:]
    d = Docs()

    if cmd == "list":
        for name in d.ids:
            print(f"{name}: {d.get(name).get('title')}")
    elif cmd == "init":
        for name, heads in TEMPLATES.items():
            if name not in d.ids:
                print(f"skip {name}: no ID in game.json")
                continue
            doc = d.get(name)
            if to_markdown(doc).strip():
                print(f"skip {name}: not empty")
                continue
            md = "\n".join(f"# {h}\n_(to write)_" for h in heads)
            if name == "script":
                md = md.replace("# How to write lines\n_(to write)_", "# How to write lines\n" + SCRIPT_HELP)
            d.update(name, insert_requests(body_end(doc) - 1, md, at_doc_end=True))
            print(f"initialised {name}")
    elif cmd == "read":
        print(to_markdown(d.get(args[0])), end="")
    elif cmd == "outline":
        for p in paragraphs(d.get(args[0])):
            if p["level"]:
                print("  " * (p["level"] - 1) + p["text"])
    elif cmd == "append":
        doc = d.get(args[0])
        d.update(args[0], insert_requests(body_end(doc) - 1, Path(args[1]).read_text(encoding="utf-8"), at_doc_end=True))
        print("ok")
    elif cmd == "set-section":
        name, heading, md = args[0], args[1], Path(args[2]).read_text(encoding="utf-8")
        doc = d.get(name)
        head, stop = find_section(doc, heading)
        if not head:
            sys.exit(f"Heading '{heading}' not found. Use 'outline' to see headings, or 'append' to add a new one.")
        if stop > head["end"]:
            d.update(name, [{"deleteContentRange": {"range": {"startIndex": head["end"], "endIndex": stop}}}])
            doc = d.get(name)
            head, stop = find_section(doc, heading)
        at_end = head["end"] >= body_end(doc)
        nxt = [p for p in paragraphs(doc) if p["start"] == head["end"]]
        fill = bool(nxt) and not nxt[0]["text"] and nxt[0]["end"] >= body_end(doc)  # empty last paragraph
        d.update(name, insert_requests(head["end"] - 1 if at_end else head["end"], md, at_doc_end=at_end, fill=fill))
        print("ok")
    elif cmd == "replace":
        d.update(args[0], [{"replaceAllText": {"containsText": {"text": args[1], "matchCase": True},
                                               "replaceText": args[2]}}])
        print("ok")
    elif cmd == "export":
        out = d.cfg["_root"] / "design"
        out.mkdir(exist_ok=True)
        for name in d.ids:
            doc = d.get(name)
            (out / f"{name}.md").write_text(to_markdown(doc), encoding="utf-8")
            print(f"wrote design/{name}.md")
            if name == "script":
                write_script_csvs(doc, out)
    else:
        sys.exit(__doc__)


def write_script_csvs(doc: dict, out: Path) -> None:
    dialogue, ui, seen, problems = [], [], set(), []
    for p in paragraphs(doc):
        t = p["text"].strip()
        if not t.startswith("[") or p["level"]:
            continue
        m = UI_TEXT.match(t)
        if m:
            row = [m.group(1), m.group(2)]
            target = ui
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
    for fname, header, rows in (("dialogue.csv", ["Name", "Speaker", "Line", "Context"], dialogue),
                                ("ui_text.csv", ["Name", "Text"], ui)):
        with open(out / fname, "w", newline="", encoding="utf-8") as f:
            w = csv.writer(f)
            w.writerow(header)
            w.writerows(rows)
        print(f"wrote design/{fname} ({len(rows)} rows)")
    for p in problems:
        print("WARNING could not parse:", p)


if __name__ == "__main__":
    main(sys.argv[1:])
