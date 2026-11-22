"""Turn a Composer score (JSON) into MIDI files for Ableton.

  python tools/audio/score_to_midi.py audio/midi/MX_TOWN/MX_TOWN.json

Writes <CUE>_<Part>.mid for each part and <CUE>_full.mid with every part, next to the JSON.
Needs: pip install mido

Score format (times and lengths in beats; pitch as MIDI number or name like "C4", "F#3", "Bb2"):
{
  "cue": "MX_TOWN",
  "tempo": 96,
  "time_signature": [4, 4],
  "parts": [
    {"name": "Piano", "program": 0, "channel": 0,
     "notes": [{"pitch": "C4", "start": 0, "dur": 1, "vel": 80}]},
    {"name": "Drums", "channel": 9, "notes": [{"pitch": 36, "start": 0, "dur": 0.5}]}
  ]
}
"""
import json
import re
import sys
from pathlib import Path

PPQ = 480
NOTE_RE = re.compile(r"^([A-Ga-g])([#b]?)(-?\d)$")
SEMI = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def pitch(v) -> int:
    if isinstance(v, int):
        n = v
    else:
        m = NOTE_RE.match(str(v).strip())
        if not m:
            raise ValueError(f"Bad pitch {v!r}")
        n = SEMI[m.group(1).upper()] + {"#": 1, "b": -1, "": 0}[m.group(2)] + (int(m.group(3)) + 1) * 12
    if not 0 <= n <= 127:
        raise ValueError(f"Pitch {v!r} out of MIDI range")
    return n


def part_track(mido, part, tempo, ts):
    track = mido.MidiTrack()
    track.append(mido.MetaMessage("track_name", name=part["name"], time=0))
    if tempo is not None:
        track.append(mido.MetaMessage("set_tempo", tempo=mido.bpm2tempo(tempo), time=0))
        track.append(mido.MetaMessage("time_signature", numerator=ts[0], denominator=ts[1], time=0))
    ch = int(part.get("channel", 0))
    if ch != 9 and "program" in part:
        track.append(mido.Message("program_change", channel=ch, program=int(part["program"]), time=0))
    events = []
    for n in part["notes"]:
        p, vel = pitch(n["pitch"]), int(n.get("vel", 90))
        on, off = round(n["start"] * PPQ), round((n["start"] + n["dur"]) * PPQ)
        if off <= on:
            raise ValueError(f"Note {n} has no length")
        events.append((on, 1, mido.Message("note_on", channel=ch, note=p, velocity=vel)))
        events.append((off, 0, mido.Message("note_off", channel=ch, note=p, velocity=0)))
    events.sort(key=lambda e: (e[0], e[1]))  # note-offs before note-ons at the same tick
    now = 0
    for tick, _, msg in events:
        track.append(msg.copy(time=tick - now))
        now = tick
    track.append(mido.MetaMessage("end_of_track", time=0))
    return track


def main(path: str):
    try:
        import mido
    except ImportError:
        sys.exit("mido is not installed. Run: pip install mido")
    src = Path(path)
    score = json.loads(src.read_text(encoding="utf-8"))
    cue, tempo = score["cue"], float(score["tempo"])
    ts = score.get("time_signature", [4, 4])
    full = mido.MidiFile(type=1, ticks_per_beat=PPQ)
    conductor = mido.MidiTrack([
        mido.MetaMessage("track_name", name=cue, time=0),
        mido.MetaMessage("set_tempo", tempo=mido.bpm2tempo(tempo), time=0),
        mido.MetaMessage("time_signature", numerator=ts[0], denominator=ts[1], time=0),
        mido.MetaMessage("end_of_track", time=0),
    ])
    full.tracks.append(conductor)
    for part in score["parts"]:
        single = mido.MidiFile(type=1, ticks_per_beat=PPQ)
        single.tracks.append(part_track(mido, part, tempo, ts))
        out = src.with_name(f"{cue}_{re.sub(r'[^A-Za-z0-9]+', '', part['name'])}.mid")
        single.save(out)
        print(f"wrote {out}")
        full.tracks.append(part_track(mido, part, None, ts))
    out = src.with_name(f"{cue}_full.mid")
    full.save(out)
    print(f"wrote {out}")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
