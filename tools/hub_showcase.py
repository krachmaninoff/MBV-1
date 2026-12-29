"""Render MBV-1 from the supplied MIDI and the actual host board.

Run after build.py web. Only the continuous MIDI pass feeds the audio track.
Panel cutaways run separately so count-in clicks and pattern playback never
double the performance. No MIDI data or rendered movie is stored in source.
"""
import array, functools, json, math, os, subprocess, tempfile, wave
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageOps
from classics import excerpt

ROOT=Path(__file__).resolve().parents[1]
HOST=ROOT/'app/build/host/mbv1_host'
OUT=ROOT/'build/showcase'
FPS=30
BAR=240/91
LENGTH=22*BAR
FRAMES=round(LENGTH*FPS)
ROUTE={0:(0,1.08),2:(2,.95),4:(3,1.15),6:(1,.9),9:(9,1.11)}
INK='#110717'; PINK='#ff598b'; PAPER='#fff1e0'; CYAN='#83fff4'

def packets(start,bars,route=ROUTE):
    bpm,events=excerpt('Leave Them',start,route,BAR*bars-.0001)
    assert bpm==91
    return events

def setup():
    actions=['spin SELECT -19','spin K1 -8','spin K2 -10','spin K3 -15','spin K4 11']
    for j,(patch,gain,attack,tail) in enumerate([(234,74,1,16),(232,58,2,7),(168,61,1,17),(235,78,1,6)]):
        if j:actions.append('spin ALGO 1')
        actions+=['spin PRESET -256',f'spin PRESET {patch}','tap ENV','spin K1 -100',f'spin K1 {attack}',
                  'spin K2 -100',f'spin K2 {tail}','spin K4 -100',f'spin K4 {gain}','tap HOME']
    return actions+['spin ALGO 2','spin PRESET -36','spin PRESET 4','spin ALGO -4','tap FX',
                    'spin SELECT 5','spin K1 15','spin SELECT -5','tap HOME','wait 500']

def automation():
    # Non-blocking presses leave the MIDI clock free between press/release.
    moves=[(1,'LFO'),(2,'GLO'),(2.2,'spin ALGO -2'),(3.2,'spin ALGO -2'),
           (9.84,'HOME'),(9.9,'spin ALGO -5'),(11,'ENV'),
           (12,'HOME'),(12.06,'spin ALGO 2'),(12.1,'ENV'),(12.17,'spin SELECT 1'),
           (12.52,'spin K3 14'),(12.74,'spin K4 8'),(13,'FX'),(13.4,'spin K1 23'),
           (14,'spin K2 1'),(14.88,'spin K2 -1'),(15,'OCT+'),(15.09,'OCT+'),(15.18,'OCT+'),
           (15.56,'spin SELECT 5'),(15.68,'spin K1 13'),(16,'FX'),(16.16,'spin PRESET 4'),
           (16.52,'spin K4 14'),(19.8,'HOME'),(21,'LFO'),(21.07,'LFO'),(21.49,'spin SELECT 1')]
    result=[]
    for bar,op in moves:
        t=round(bar*BAR*1000)
        if op.startswith('spin'):result.append((t,op))
        else:result.extend([(t,'press '+op),(t+53,'release '+op)])
    return result

def run(tmp,name,commands):
    script=tmp/(name+'.txt');script.write_text('\n'.join(commands)+'\n')
    subprocess.run([HOST,script,tmp],executable=HOST,check=True)

def timeline(cmds,events,ms,shots=None):
    todo=list(events)
    if shots:todo.extend((round(i*1000/FPS),'shot '+p.name) for i,p in enumerate(shots))
    now=0
    for at,op in sorted(todo,key=lambda e:e[0]):
        if at>ms:break
        if at>now:cmds.append(f'wait {at-now}');now=at
        cmds.append(op)
        now+={'press':2,'release':2,'spin':1,'key':2,'tap':80,'tapkey':90}.get(op.split()[0],0)
    if now<ms:cmds.append(f'wait {ms-now}')

def capture(tmp):
    frames=[tmp/f'f{i:04}.png' for i in range(FRAMES)]
    cmds=setup()+['expect bpm 91','expect playing 0','wav performance.wav']
    timeline(cmds,packets(24,22)+automation(),round(LENGTH*1000),frames)
    cmds+=['wavstop','expect playing 0','expect valid 1']
    run(tmp,'music',cmds)
    # Actual power-on screen, then separate recorder and song editor inserts.
    def insert(start,end,cmds,events):
        a,b=[round(t*BAR*FPS) for t in (start,end)]
        shots=[tmp/f'cut{i:04}.png' for i in range(a,b)]
        timeline(cmds,events,round((end-start)*BAR*1000),shots)
        frames[a:b]=shots
        return cmds
    run(tmp,'start',insert(0,1,['wait 1320'],[]))
    cmds=['tap SAVE','spin K1 3','tap SEL','tap SEL','spin SELECT -19','expect bpm 91',
          'tap SEQ','spin K4 -60','tap HOME','spin ALGO 5','spin PRESET 3','tap LFO','wait 450']
    # Record one bar from each supplied part. Use the same user controls as
    # the physical board. Capture the kit pass and its replay in the film.
    for src,tr in [(0,0),(6,1),(2,2),(4,3)]:
        cmds+=['spin ALGO -5',f'spin ALGO {tr}','tap REC','wait 2560']
        timeline(cmds,packets(64,1,{src:ROUTE[src]}),round(BAR*1000)+40)
        cmds+=['expect rec 0','expect undo 1','tap PLAY']
    cmds+=['tap LFO','expect page 14','expect track 5','wait 300']
    kit=[(t+round(BAR*1000),p) for t,p in packets(44,1,{9:ROUTE[9]})]
    ms=lambda b:round(b*BAR*1000)
    edits=[(0,'tap REC'),(ms(2),'tap SEQ'),(ms(2.08),'spin SELECT 1'),(ms(2.48),'tapkey w10'),
           (ms(3),'tap SEL'),(ms(3.13),'tapkey w4'),(ms(3.33),'spin K1 2'),(ms(3.65),'spin K2 -1'),
           (ms(4),'tap SEQ'),(ms(4.09),'spin SELECT -2'),(ms(4.22),'tapkey b9'),
           (ms(5.05),'key w0 down'),(ms(5.2),'spin K2 2'),(ms(5.43),'key w0 up'),(ms(5.65),'tapkey b10')]
    run(tmp,'write',insert(4,10,cmds,kit+edits)+['expect page 2','expect detail 0','expect valid 1'])
    clips=['spin SELECT -19','tap PLAY','tap ARP','wait 320']
    keys=[(i*38,f'key {k} down') for i,k in enumerate([0,7,12,16])]
    keys+=[(ms(.89)+i*4,f'key {k} up') for i,k in enumerate([0,7,12,16])]
    keys+=[(ms(.5),'spin K1 2'),(ms(.95),'tap HOME'),(ms(1),'tap HOME'),(ms(1.17),'tapkey w3'),
           (ms(1.66),'tap SEL'),(ms(2),'tap EDIT'),(ms(2.2),'spin SELECT 2'),(ms(2.42),'tap SEL'),
           (ms(2.64),'spin SELECT 1'),(ms(2.94),'tap PLAY'),(ms(3),'tap SAVE'),(ms(3.08),'spin K1 4'),
           (ms(3.39),'spin K2 1'),(ms(3.66),'spin K2 6')]
    run(tmp,'arrange',insert(17,21,clips,keys)+['expect page 9','expect valid 1'])
    with wave.open(str(tmp/'performance.wav')) as f:
        assert f.getframerate()==44100 and f.getnchannels()==2 and abs(f.getnframes()/44100-LENGTH)<.01
        samples=array.array('h',f.readframes(f.getnframes()))
    peaks=[max(map(abs,samples[i*2940:(i+1)*2940])) for i in range(FRAMES)]
    assert 500<max(peaks)<32000
    return frames,peaks

# Start bar, plate, headline, controls and short screen caption.
CUTS=[(0,'offset','mbv-1','M-VAVE FM-1','Shoegaze groovebox'),
      (1,'stomp','drum pads','LFO','16 pads  /  36 kits'),
      (2,'wash','the band','GLO   +   ALGO','Mix six parts. Send drums to FX.'),
      (4,'negative','one take','REC','Four clicks to count you in.'),
      (5,'negative','one take','REC','Play a bar. It loops back.'),
      (6,'stomp','the break','SEQ   +   SELECT','Pick a lane. Tap in a hit.'),
      (7,'stomp','step locks','SEL   +   K1 / K2','Set rolls and probability.'),
      (8,'petals','six tracks','SEQ   /   BLACK 10','Double the bass line.'),
      (9,'petals','variation','K2   /   BLACK 11','Edit the copy. Undo with one tap.'),
      (10,'wash','chord view','HOME','Follow the current and next chords.'),
      (11,'wash','twin guitars','ENV','256 patches  /  32 band families'),
      (12,'offset','pick & wire','ENV   +   SELECT','Shape drift and attack.'),
      (13,'stomp','pedalboard','FX   +   K1','Six pedals. Bring up Reverse.'),
      (14,'stomp','fuzz first','K2','Move Reverse behind Fuzz.'),
      (15,'stomp','parallel','OCT +','Split the chain into two paths.'),
      (16,'wash','soft focus','FX   +   PRESET','One of eight stereo spaces.'),
      (17,'petals','arpeggio','ARP   +   K1','Hold keys. Change direction.'),
      (18,'negative','live scenes','HOME','Cue the next scene on the bar.'),
      (19,'negative','song mode','EDIT   +   SEL','Queue a cue on the next bar.'),
      (20,'petals','32 demos','SAVE   +   K1','Every arrangement is editable.'),
      (21,'wash','mbv-1','M-VAVE FM-1','by krachmaninoff')]

@functools.cache
def face(px,weight='Bold'):
    return ImageFont.truetype(str(ROOT/f'base/assets/fonts/BarlowSemiCondensed-{weight}.ttf'),px)

@functools.lru_cache(maxsize=3)
def plate(name):
    with Image.open(ROOT/(name+'.png')) as im:
        gray=ImageOps.fit(im.convert('L'),(2100,1200))
    art=ImageOps.colorize(gray,'#120517','#ff427e','#861241')
    veil=Image.new('L',art.size);d=ImageDraw.Draw(veil)
    for y in range(1200):
        v=int(36+156*max(0,1-abs(y-337)/428))
        d.line((0,y,2100,y),v)
    return Image.composite(art,Image.new('RGB',art.size,INK),veil)

def label(draw,x,y,value,px,colour,limit=860,weight='Bold'):
    while draw.textlength(value,font=face(px,weight))>limit:px-=1
    draw.text((x,y),value,font=face(px,weight),anchor='lt',fill=colour)

def render_frame(i,screens,peaks):
    t=i/FPS;bar=t/BAR
    start,art,title,hot,caption=max(c for c in CUTS if c[0]<=bar)
    age=t-start*BAR
    shift=math.exp(-age*12) if start not in (0,5) else 0
    x=round(90+80*math.sin(t*.51));y=round(60+56*math.cos(t*.65))
    card=plate(art).crop((x,y,x+1920,y+1080));d=ImageDraw.Draw(card)
    label(d,106,82,'M B V - 1',36,PAPER)
    label(d,106,146,'M-VAVE FM-1',36,CYAN)
    size=228 if title=='mbv-1' else 182
    tx=106+round(44*shift);ty=320 if size==182 else 272
    split=6+round(21*shift)
    for dx,dy,col in [(-split,3,'#27c5c6'),(split,-3,'#fb134d'),(0,0,PAPER)]:
        label(d,tx+dx,ty+dy,title,size,col,864)
    width=round(d.textlength(hot,font=face(38)))+50
    d.rectangle((106,562,106+width,629),fill=CYAN)
    label(d,131,582,hot,38,INK)
    label(d,106,666,caption,56,PAPER,870,'SemiBold')
    # Magnify the native display by exactly three; keep the pixels intact.
    left,top=1084,171
    d.rectangle((left-14,top-14,left+733,top+733),INK,outline='#c84775',width=2)
    for a,b in [(0,0),(1,0),(0,1),(1,1)]:
        xx,yy=left-14+747*a,top-14+747*b
        d.line((xx,yy+(1-2*b)*21,xx,yy,xx+(1-2*a)*21,yy),CYAN,3)
    with Image.open(screens[i]) as im:card.paste(im.convert('RGB').resize((720,720),Image.Resampling.NEAREST),(left,top))
    label(d,left,90,'FM-1    /    SIMULATOR',30,PAPER)
    label(d,1630,90,'91 BPM',30,CYAN)
    for j in range(4):
        xx=1730+20*j;d.rectangle((xx,94,xx+12,115),CYAN if j==int(bar*4)%4 else '#95415e')
    for j,h in enumerate(peaks):
        xx=106+6*j
        d.line((xx,835-h,xx,835+h),CYAN if j/len(peaks)<=i/FRAMES else '#ad395d',3)
    pos=106+round(6*(len(peaks)-1)*i/FRAMES);d.line((pos,764,pos,906),PAPER,3)
    label(d,106,947,'MBV-1',40,PAPER)
    label(d,1084,951,'MIDI IN     /     MBV-1 AUDIO',29,CYAN)
    label(d,1627,951,'krachmaninoff',29,PAPER)
    return card

def film(tmp,screens,peaks):
    maximum=max(peaks)
    envelope=[max(3,round(56*(max(peaks[j:j+12])/maximum)**.74)) for j in range(0,FRAMES,12)]
    # Two-pass loudness measurement of the board's stereo output.
    af='afade=t=in:d=0.035,afade=t=out:st=56.62:d=1.38,loudnorm=I=-15:LRA=10:TP=-1.5'
    report=subprocess.run(['ffmpeg','-hide_banner','-i',tmp/'performance.wav','-af',af+':print_format=json','-f','null','-'],
                          capture_output=True,text=True,check=True).stderr
    stats,_=json.JSONDecoder().raw_decode(report[report.rindex('{'):]);print(stats,flush=True)
    af+=':linear=true'+''.join(f':measured_{x}={stats["input_"+x.lower()]}' for x in ('I','LRA','TP','thresh'))+':offset='+stats['target_offset']
    dest=OUT/'MBV-1.mp4'
    proc=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-s','1920x1080','-pix_fmt','rgb24',
        '-framerate',str(FPS),'-i','-','-i',tmp/'performance.wav','-af',af,'-ar','44100','-c:a','aac','-b:a','224k',
        '-vf','scale=out_color_matrix=bt709,format=yuv420p,fade=out:st=57.56:d=0.44','-colorspace','bt709',
        '-color_primaries','bt709','-color_trc','bt709','-c:v','libx264','-preset','veryfast','-crf','19',
        '-movflags','+faststart','-metadata','title=MBV-1',
        '-metadata','artist=krachmaninoff',tmp/'showcase.mp4'],stdin=subprocess.PIPE)
    proof=Image.new('RGB',(1440,270*((len(CUTS)+2)//3)),INK)
    for n,shot in enumerate(CUTS):
        i=round((shot[0]+.62)*BAR*FPS)
        card=render_frame(i,screens,envelope)
        proof.paste(card.resize((480,270)),(n%3*480,n//3*270))
    proof.save(OUT/'review.jpg',quality=93)
    for i in range(FRAMES):proc.stdin.write(render_frame(i,screens,envelope).tobytes())
    proc.stdin.close();assert proc.wait()==0
    (tmp/'showcase.mp4').replace(dest)
    print(dest,FRAMES,'frames',round(LENGTH,2),'seconds')

if __name__=='__main__':
    os.chdir(ROOT);OUT.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUT) as folder:
        tmp=Path(folder);film(tmp,*capture(tmp))
