"""The game's docs: Markdown files in design/ (committed to git). Nate reads and edits them in the Studio Tracker.

  python tools/docs/docs.py list                          show the docs (design/*.md)
  python tools/docs/docs.py init                          create any missing standard doc from its template
  python tools/docs/docs.py read <doc>                    print a doc
  python tools/docs/docs.py outline <doc>                 print only its headings
  python tools/docs/docs.py append <doc> <file.md>        add Markdown to the end (creates the doc if new)
  python tools/docs/docs.py set-section <doc> "<Heading>" <file.md>
                                                          replace everything under a heading
  python tools/docs/docs.py replace <doc> "<old>" "<new>" replace text everywhere in the doc
  python tools/docs/docs.py export                        check the script and rewrite design/dialogue.csv
                                                          and design/ui_text.csv for Unreal

<doc> is a name like design_doc, story_bible, script (or any other design/<name>.md).
Every change to the script also rewrites the CSVs. Python standard library only.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import doclib  # noqa: E402
from common import load_game  # noqa: E402


def existing(root, name):
    try:
        name = doclib.check_name(name)
    except ValueError as err:
        sys.exit(str(err))
    if not doclib.doc_path(root, name).exists():
        sys.exit(f"No doc '{name}'. Docs: {', '.join(doclib.names(root)) or 'none (run: python tools/docs/docs.py init)'}")
    return name


def report_script(root):
    dialogue, ui, problems = doclib.export_script(root)
    print(f"wrote design/dialogue.csv ({len(dialogue)} rows), design/ui_text.csv ({len(ui)} rows)")
    for p in problems:
        print("WARNING could not parse:", p)


def main(argv):
    if not argv:
        sys.exit(__doc__)
    cmd, args = argv[0], argv[1:]
    root = load_game()["_root"]

    if cmd == "list":
        for name in doclib.names(root):
            text = doclib.read(root, name)
            print(f"{name:14} {doclib.doc_path(root, name).relative_to(root).as_posix()}  {doclib.title(name)}  ({len(doclib.headings(text))} headings, {len(text.split())} words)")
    elif cmd == "init":
        made = doclib.init_docs(root)
        print("created " + ", ".join(f"design/{n}.md" for n in made) if made else "all standard docs exist")
    elif cmd == "read" and len(args) == 1:
        print(doclib.read(root, existing(root, args[0])), end="")
    elif cmd == "outline" and len(args) == 1:
        for _, level, h in doclib.headings(doclib.read(root, existing(root, args[0]))):
            print("  " * (level - 1) + h)
    elif cmd == "append" and len(args) == 2:
        try:
            name = doclib.check_name(args[0])
        except ValueError as err:
            sys.exit(str(err))
        md = Path(args[1]).read_text(encoding="utf-8-sig")
        doclib.write(root, name, doclib.append(doclib.read(root, name), md))
        print("ok")
        if name == "script":
            report_script(root)
    elif cmd == "set-section" and len(args) == 3:
        name = existing(root, args[0])
        md = Path(args[2]).read_text(encoding="utf-8-sig")
        try:
            text = doclib.set_section(doclib.read(root, name), args[1], md)
        except KeyError:
            sys.exit(f"Heading '{args[1]}' not found. Use 'outline' to see headings, or 'append' to add a new one.")
        doclib.write(root, name, text)
        print("ok")
        if name == "script":
            report_script(root)
    elif cmd == "replace" and len(args) == 3:
        name = existing(root, args[0])
        text = doclib.read(root, name)
        n = text.count(args[1])
        if n:
            doclib.write(root, name, text.replace(args[1], args[2]))
        print(f"ok ({n} replaced)")
        if n and name == "script":
            report_script(root)
    elif cmd == "export":
        if not doclib.doc_path(root, "script").exists():
            sys.exit("No design/script.md. Run: python tools/docs/docs.py init")
        report_script(root)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
