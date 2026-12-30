"""Local walkthrough inserts. Source MIDI supplies every note and timestamp."""
from pathlib import Path
import os
from mido import MidiFile, tempo2bpm

# Source channel -> FM-1 part and velocity trim. GM percussion to the kit's
# white keys. The two guitars remain separate even when voicing the same chord.
drum={35:0,36:0,37:4,38:1,40:1,41:7,42:2,43:7,44:2,45:6,46:3,47:6,48:6,49:8,51:9,54:10,70:5}

def excerpt(token,beat,routing,duration=15.92):
    paths=[path for path in Path(os.environ.get('MBV_MIDI_DIR','midi-classics')).glob('*.mid') if token.casefold() in path.name.casefold()]
    if len(paths)!=1:raise ValueError(f'Expected one supplied MIDI matching {token}')
    source=MidiFile(paths[0]);tempo=500000;seconds=0;quarters=0;events=[];active={};start=None
    for msg in source:
        delta=msg.time*1e6/tempo
        if start is None and quarters+delta>=beat-1e-8:
            start=seconds+(beat-quarters)*tempo/1e6; bpm=round(tempo2bpm(tempo))
        quarters+=delta;seconds+=msg.time
        if msg.type=='set_tempo':tempo=msg.tempo;continue
        if start is not None and seconds-start>=duration:break
        if msg.type not in ('note_on','note_off') or msg.channel not in routing:continue
        part,gain=routing[msg.channel];pitch=msg.note
        vel=round(msg.velocity*gain) if msg.type=='note_on' else 0
        if msg.channel==9:
            if not vel or pitch not in drum:continue
            pitch=36+drum[pitch]
        ident=(part,pitch)
        # Carry notes already sounding at the cut; never invent continuation.
        if start is None:
            if msg.channel!=9:
                if vel:active[ident]=vel
                else:active.pop(ident,None)
            continue
        if active:
            events.extend((0,f'packet {144+ch:02x} {n:02x} {min(127,v):02x}') for (ch,n),v in active.items());active.clear()
        events.append((max(0,round((seconds-start)*1000)),f'packet {144+part:02x} {pitch:02x} {min(127,vel):02x}'))
    if not events:raise ValueError(f'No events in {token}')
    print(token,bpm,'BPM',len(events),'MIDI packets',flush=True)
    return bpm,events

def section(token,title,art,beat,routing,patches,kit,room,macros,labels):
    bpm,events=excerpt(token,beat,routing)
    setup=[f'spin SELECT {bpm-110}',*(f'spin K{i+1} {v}' for i,v in enumerate(macros))]
    for i,(patch,level,attack,tail) in enumerate(patches):
        if i:setup.append('spin ALGO 1')
        setup+=['spin PRESET -256',f'spin PRESET {patch}','tap HOME','tap ENV',
                'spin K1 -100',f'spin K1 {attack}','spin K2 -100',f'spin K2 {tail}',
                'spin K4 -100',f'spin K4 {level}','tap HOME']
    setup+=['spin ALGO 1','spin PRESET -36',f'spin PRESET {kit}','spin ALGO -5','tap FX',
            'spin SELECT 5','spin PRESET -16',f'spin PRESET {room+5}','spin K1 15','tap GLO']
    # Keep visual controls on the main simulator clock. No sequencer backing.
    steps=[]
    for i,(a,b,display) in enumerate(labels):
        lo=(0,5200,10600)[i];hi=(5200,10600,16000)[i]
        actions=[(t-lo,cmd) for t,cmd in events if lo<=t<hi]
        # A long simulated tap must not block incoming note packets.
        for i,cmd in enumerate(display.split(';')):
            if cmd.startswith('tap '):
                actions.extend([(110*i,'press '+cmd[4:]),(110*i+56,'release '+cmd[4:])])
            else:actions.append((110*i,cmd))
        steps.append((lo,a,b,actions))
    return title,art,';'.join(setup),steps

def insert(chapters):
    ride=section('Leave Them','leave them all behind','wash',24,
        {0:(0,1),2:(2,.95),4:(3,1.14),6:(1,.98),9:(9,1.05)},
        [(234,67,2,14),(232,65,2,7),(160,57,1,16),(235,81,1,6),(196,21,31,42)],4,2,(-11,-17,-24,-14),[
        ('RIDE    /    91 BPM','The keyboard loop carries the pulse.','spin ALGO 1'),
        ('LEAVE ORGAN    /    OXFORD','Listen for the kit joining underneath.','tap FX;tap FX'),
        ('CHROME FOUR','A deep bass enters below the organ.','tap GLO;spin ALGO 2')])
    slow=section('Alison','alison','petals',36,
        {0:(2,.94),1:(3,1.05),2:(1,.92),3:(0,2.4),4:(1,.86),5:(4,3.8),9:(9,1.62)},
        [(244,46,6,26),(237,52,22,47),(162,62,3,33),(173,67,1,11),(236,46,19,44)],10,6,(15,4,0,-18),[
        ('SLOWDIVE    /    102 BPM','Soft neck pickup, wound low strings.','spin ALGO 2'),
        ('FOCUS    /    SATIN','Let the diffuse return carry the gaps.','tap FX'),
        ('LUSH STRINGS','Airy keys sit behind the guitar.','tap ENV;spin ALGO -1')])
    soon=section('Soon','soon','stomp',48,
        {0:(0,1.06),2:(2,.87),4:(4,.80),6:(3,1.12),8:(1,.9),9:(9,1.04)},
        [(244,68,4,26),(246,45,20,36),(245,53,4,16),(176,78,1,10),(166,49,6,19)],1,5,(15,29,-5,25),[
        ('MY BLOODY VALENTINE    /    104 BPM','A loose kit under two guitar layers.','spin ALGO 2'),
        ('GLIDE EQ    /    ONLY AIR','The wind voice cuts through the guitars.','tap ENV;spin ALGO -2'),
        ('BLOOM 49','Listen to the tails against the backbeat.','tap FX')])
    rush=section('Leave Them','the guitars','offset',68,
        {0:(0,1.08),2:(2,.95),4:(3,1.15),6:(1,.82),9:(9,1.11)},
        [(234,74,1,16),(232,44,2,7),(168,61,1,17),(235,78,1,6),(196,21,31,42)],4,2,(-8,-10,-15,11),[
        ('RIDE    /    FULL BAND','Hear both guitars against the pulse.','spin ALGO 2'),
        ('ENV    /    SELECT RIGHT','Detuned courses give the attack width.','tap ENV;spin SELECT 1'),
        ('GLO    /    ALGO BASS','Follow the bass through the changes.','tap GLO;spin ALGO 1')])
    keys=section('Alison','keys in the wash','negative',104,
        {0:(2,.96),1:(3,1.10),2:(1,.92),3:(0,2.1),4:(1,1.4),5:(4,3.8),9:(9,1.62)},
        [(244,42,6,26),(237,70,12,52),(162,59,3,33),(173,67,1,11),(236,46,19,44)],10,7,(12,6,0,-18),[
        ('SLOWDIVE    /    STRINGS','Bring the keys out of the guitar wash.','spin ALGO 1'),
        ('FX    /    PRESET STRINGS','More pick in the stereo ensemble.','tap FX'),
        ('K1    /    WET','Bring the room back under the band.','spin K1 -22')])
    loop=section('Soon','the pickup','negative',16,
        {0:(0,1.06),2:(2,.87),4:(4,.80),6:(3,1.12),8:(1,.9),9:(9,1.04)},
        [(244,68,4,26),(246,45,20,36),(245,53,4,16),(176,78,1,10),(166,49,6,19)],1,5,(15,29,-5,25),[
        ('MY BLOODY VALENTINE    /    SOON','A tambourine cuts through the haze.','spin ALGO 5'),
        ('GLO    /    K2  DRUM FX','Keep the kick forward in the mix.','spin K2 -6'),
        ('ALGO    /    STRINGS','A paired guitar layer carries the groove.','spin ALGO -3')])
    for anchor,performance in [('the organ',ride),('leave them all behind',rush),('soft focus',slow),('alison',keys),('before fuzz',loop),('the pickup',soon)]:
        chapters.insert(1+next(i for i,c in enumerate(chapters) if c[0]==anchor),performance)
