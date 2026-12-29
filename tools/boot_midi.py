"""Optional provenance check: compare the supplied MIDI with the standard boot cues."""
from pathlib import Path
from mido import MidiFile

def pickup(path):
    # Mido merges tracks and applies tempo changes. Round absolute sample positions,
    # never individual intervals. Ignore note-on with velocity zero (running note-off).
    elapsed=0.0
    hits=[]
    accent={}
    for msg in MidiFile(path):
        elapsed+=msg.time
        if msg.type!='note_on' or msg.channel!=9 or not msg.velocity:
            continue
        if len(hits)<4:
            if msg.note in (38,40):hits.append((elapsed,msg.velocity))
        else:
            if not accent:downbeat=elapsed
            if elapsed>downbeat:break
            accent[msg.note]=msg.velocity
    if len(hits)!=4 or not accent:raise ValueError('Expected four snare strikes and a following percussion onset')
    def frame(t):return round((.22+t-hits[0][0])*44100)
    events=[(frame(t),vel) for t,vel in hits]
    end=frame(downbeat)
    if not all(a<b for a,b in zip([t for t,_ in events],[t for t,_ in events[1:]]+[end])) or end>44100*1.5:
        raise ValueError('Pickup does not fit the boot film')
    def velocity(*notes):return max(accent.get(n,0) for n in notes)
    return events,(end,velocity(35,36),velocity(51,53,59),velocity(49,57))

if __name__=='__main__':
    root=Path(__file__).resolve().parents[1]
    paths=[p for p in root.iterdir() if p.suffix.lower() in ('.mid','.midi') and p.is_file()]
    if len(paths)!=1:raise ValueError('Provide exactly one local .mid or .midi at the project root')
    cues,accent=pickup(paths[0])
    rows=[f'{{{round(pos*1000/44100)},1,{vel},{pos}u}}' for pos,vel in cues]
    expected='const Cue cuts[CUTS]={'+','.join(rows)+'};\nconst Accent accent={'+','.join(map(str,accent))+'};\n'
    if (root/'app/performance.h').read_text()!=expected:raise SystemExit('Boot cue mismatch')
    print('Boot cues match the local MIDI pickup')
