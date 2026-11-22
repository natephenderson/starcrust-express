# Director approval checklists

## All work
- [ ] Meets every acceptance criterion on the task (`task.py show <id>`)
- [ ] Consistent with the pitch and pillars in CLAUDE.md
- [ ] Only touches the owner's folders; handoff note complete

## Writing
- [ ] Characters' voices match the Story Bible
- [ ] Script lines follow `[ID] SPEAKER: Line (context)`; IDs unique and unchanged; lines under ~90 characters
- [ ] No new lore that contradicts the Design Doc or Story Bible
- [ ] `docs.py export` run with no parse warnings, so `design/dialogue.csv` and `ui_text.csv` are current

## Concept art
- [ ] Matches the brief, the Story Bible and `docs/art-style.md`
- [ ] Clear silhouette, buildable shapes; flaws (hands, text, symmetry) called out
- [ ] Each pick has its .json sidecar; no imitation of named artists or existing brands
- [ ] New characters, key locations and style changes sent to Nate before modeling starts

## Art
- [ ] Screenshots from front and three-quarter view look right for `docs/art-style.md`
- [ ] Naming prefix correct (SM_, SK_, M_, T_, A_)
- [ ] Scale (1 unit = 1 m), pivot at base, faces +Y in Blender
- [ ] Poly count and texture size within budget for its role
- [ ] Source and licence recorded in the asset record (`task.py record asset ...`)

## Code (Director-reviewed tasks)
- [ ] CI report green, or the reason it couldn't run is understood
- [ ] Diff is readable; no unrelated changes
- [ ] Imports come from `art/export/` and `design/*.csv`, not hand-copied
- [ ] Editor screenshots show the feature working

## Tests (QA)
- [ ] Every acceptance criterion maps to at least one test
- [ ] Edge cases covered; nothing tests feel/visuals the criteria don't specify
- [ ] Tests fail before the feature exists

## Music (prepare for Nate, don't approve alone)
- [ ] Matches the cue record's Use, Mood, Tempo, Key (tracker Music tab)
- [ ] Loops cleanly when Loop = yes
- [ ] Files present: score JSON, .mid per part, combined .mid
- [ ] Sent to Nate (`task.py review <id> nate "..."`) with what to listen for
