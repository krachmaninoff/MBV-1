"""Make the public 1080p video, thumbnail, chapter list and subtitle file.

Each chapter is a new board session. Render one chapter at a time so even a
small checkout can export the full film. --classics adds local MIDI examples.
"""
import array, json, subprocess, sys, tempfile, wave
from pathlib import Path
from PIL import Image, ImageDraw, ImageOps, ImageFilter
from press import face, host, root, cream, pink, ice, ink

private='--classics' in sys.argv
out=root/('build/private/walkthrough' if private else 'build/walkthrough')
out.mkdir(parents=True,exist_ok=True)
fps=25
seconds=16
frames=seconds*fps
def load(n):return f'tap SAVE;spin K1 4;spin K2 {n-1};tap SEL;tap SEL'

# Each entry: chapter heading, graphic stock, setup, three guided steps.
# Commands within a step are scheduled in milliseconds from its start.
chapters=[
 ('mbv-1','wash','',[
    (0,'MBV-1    /    M-VAVE FM-1','Four hits into a wall of sound.',[]),
    (5800,'PLAY','Start the six-part backing band.',[(0,'tap PLAY')]),
    (10300,'K1  HAZE     K2  GLIDE','Push the strings out of tune.',[(0,'spin K1 38'),(1400,'spin K2 48')])]),
 ('the demo tapes','offset','spin PRESET -256;spin PRESET 237;key 0 down;key 7 down;tap SAVE',[
    (0,'SAVE    /    K1  DEMO','Stop first. Save your edits before loading.',[(480,'spin K1 4'),(1620,'key 0 up;key 7 up')]),
    (2400,'K2  SONG    /    SEL TWICE','Load Die Press, the Curve demo.',[(0,'spin K2 2'),(720,'tap SEL'),(1510,'tap SEL')]),
    (9000,'GLO    /    ALGO + SEL','Drop the guitar. Bring it back.',[(0,'tap GLO;spin ALGO 2'),(1500,'tap SEL'),(4200,'tap SEL')])]),
 ('the organ','petals','spin PRESET -256;tap ENV;tap ENV;spin PRESET 4;tap SEL',[
    (0,'ENV TWICE    /    RIDE 05','Hold a chord. Add a voice in phase.',[(50,'key 0 down'),(400,'key 7 down'),(2100,'key 12 down')]),
    (5000,'FX TWICE    /    K2  CHOP','Open the gate to hear the drawbars.',[(0,'tap FX'),(230,'tap FX'),(900,'spin K2 -88')]),
    (10100,'K2  CHOP    /    K1  RATE','Close the gate and double the pulse.',[(0,'spin K2 84'),(1900,'spin K1 2'),(4500,'key 0 up;key 7 up;key 12 up')])]),
 ('soft focus','negative','spin PRESET -256;tap ENV;tap ENV;spin SELECT 1;spin PRESET 4;tap SEL',[
    (0,'SLOWDIVE 05    /    SEL','Soft Focus: a long, diffuse attack.',[(0,'key 4 down;key 11 down'),(2400,'key 4 up;key 11 up')]),
    (4900,'PRESET +1    /    SEL','Lush Strings brings the pick forward.',[(0,'spin PRESET 1;tap SEL'),(650,'key 4 down;key 11 down'),(3100,'key 4 up;key 11 up')]),
    (10100,'FX TWICE    /    PRESET','Compare the same chord through Bloom 49.',[(0,'tap FX;tap FX;spin PRESET -2'),(470,'key 3 down;key 10 down'),(3400,'key 3 up;key 10 up')])]),
 ('pick & wire','offset','tap ENV;tap ENV;tap ENV;spin SELECT -6',[
    (0,'ENV ×3    /    GUITAR','Listen to the pick on the offset guitar.',[(400,'tapkey 0'),(1100,'tapkey 7'),(1800,'key 12 down'),(3800,'key 12 up')]),
    (5000,'SELECT  BASS    /    OCT−','Drop an octave for Deep Stack.',[(0,'spin SELECT 1;tap OCT-'),(500,'key 0 down'),(1700,'key 0 up'),(2400,'key 7 down'),(3800,'key 7 up')]),
    (9900,'PRESET    /    K4  TAIL','Turn the clean bass into woolly fuzz.',[(0,'spin PRESET 5;spin K4 28'),(550,'key 0 down'),(2000,'key 0 up'),(2700,'key 5 down'),(4800,'key 5 up')])]),
 ('air & dust','petals','tap ENV;tap ENV;tap ENV;spin SELECT -3',[
    (0,'PAD    /    K3  ATTACK','Let three detuned voices open slowly.',[(0,'spin K3 28;key 0 down;key 4 down;key 11 down'),(3500,'key 0 up;key 4 up;key 11 up')]),
    (4500,'SELECT  DRONE / NOISE','Compare the same key on two textures.',[(0,'spin SELECT 1;key 7 down'),(2700,'key 7 up;spin SELECT 1;spin PRESET 2;key 7 down'),(5400,'key 7 up')]),
    (10400,'SELECT  LEAD    /    ENV','Shorten the attack and raise the edge.',[(0,'spin SELECT 1;spin K3 -50;tap ENV;spin SELECT 1'),(700,'key 12 down'),(1800,'spin K4 42'),(4200,'key 12 up')])]),
 ('break dust','stomp','tap HOME;spin SELECT 1;tap SEL;spin ALGO 5;tap SEQ;tap PLAY',[
    (0,'SELECT STEP    /    SEL','Turn to a step and press to toggle it.',[(300,'spin SELECT 3;tap SEL'),(1100,'spin SELECT 4;tap SEL'),(2100,'spin PRESET 1'),(2800,'spin SELECT 3;tap SEL')]),
    (5100,'OCT+    /    K3  LENGTH','Use up to 64 steps or loop off the grid.',[(200,'tap OCT+'),(1400,'spin K3 -34'),(2700,'spin K4 16')]),
    (10200,'K1  BEAT    /    SEQ  APPLY','Choose a beat. SEL cancels the change.',[(900,'spin K1 192'),(2800,'tap SEQ;spin K3 34')])]),
 ('hands on','wash','tap HOME;spin SELECT 2;tap SEL;spin ALGO 5;tap SEQ;spin PRESET 1;tap SEQ;tap PLAY',[
    (0,'PRESET  LOCKS    /    SELECT','Select the snare step without erasing it.',[(0,'spin PRESET 3;tap SEL'),(900,'spin SELECT 4')]),
    (4050,'K1  ROLL    /    K2  ODDS','Triple the hit. Leave room for chance.',[(0,'spin K1 2'),(2300,'spin K2 -1')]),
    (9300,'K3  MACRO    /    K4  LOCK','Give that step its own burst of burn.',[(0,'spin K3 3'),(700,'spin K4 62'),(3600,'tap SEL')])]),
 ('the snare','stomp','tap LFO;spin K4 -100',[
    (0,'LFO    /    ENV ×4    /    K4  MIX','Hear the snare dry, then Plate and Hall.',[(300,'tapkey w1'),(800,'tap ENV;tap ENV;tap ENV;tap ENV;spin K1 -1'),(1500,'spin K4 75'),(1800,'tapkey w1'),(3250,'spin K1 1;spin K2 15'),(3400,'tapkey w1')]),
    (5000,'ENV    /    K1  LANE    K2  TUNE','Choose the snare. Compare high and low.',[(0,'tap ENV;spin K1 1'),(700,'spin K2 24;tapkey w1'),(2100,'spin K2 -48;tapkey w1'),(3550,'tapkey w1')]),
    (9900,'ENV    /    PAN + SEND','Left, right, then into the pedalboard.',[(0,'tap ENV;tap ENV;spin K3 -50;tapkey w1'),(1700,'spin K3 100;tapkey w1'),(3200,'spin K3 -50;spin K4 50;tapkey w1'),(4450,'tapkey w1')])]),
 ('before fuzz','negative',load(8)+';tap ARP;tap SEL;tap FX;spin SELECT 1;spin K4 -100',[
    (0,'FX    /    K4  MIX = 0','Hear the band with the rack dry.',[]),
    (3900,'K4  MIX    /    K1  WET','Feed the reverse swell into distortion.',[(0,'spin K4 100'),(750,'spin K1 66')]),
    (9400,'K2  MOVE    /    SEL','Move Reverse after Fuzz and bypass it.',[(0,'spin K2 1'),(2400,'tap SEL'),(4300,'tap SEL')])]),
 ('two paths','offset',load(7)+';tap ARP;tap SEL;tap FX',[
    (0,'ALGO LOCAL    /    OCT+','Fork the board and split the input.',[(0,'spin ALGO 2;tap SEL'),(900,'tap OCT+'),(1650,'tap OCT+'),(2350,'tap OCT+')]),
    (4850,'SELECT    /    K2','Insert the final pedal at the front.',[(0,'spin SELECT 5'),(1250,'spin K2 -5'),(2400,'spin K1 32')]),
    (9600,'FX AGAIN    /    K3 + K4','Stretch the echo and raise feedback.',[(0,'tap FX'),(1000,'spin K3 2'),(2200,'spin K4 28')])]),
 ('live take','wash',load(4)+';tap HOME',[
    (0,'HOME    /    SELECT + SEL','Queue a new scene for the next bar.',[(900,'spin SELECT 4;tap SEL')]),
    (4500,'PRESET    /    SEL','Throw a fill, then drop the whole kit.',[(0,'spin PRESET 2;tap SEL'),(2900,'spin ALGO 5;spin PRESET -1;tap SEL')]),
    (9600,'PRESET    /    VOICING','Restore the drums. Change the voicing.',[(0,'tap SEL;spin PRESET 1;tap SEL'),(1500,'spin PRESET 4;tap SEL'),(3600,'tap SEL')])]),
 ('arpeggios','offset','spin PRESET -256;spin PRESET 164;tap ARP',[
    (0,'ARP    /    HOLD KEYS','A chord turns into a rising pulse.',[(100,'key 0 down;key 7 down;key 11 down;key 14 down')]),
    (4950,'K1  MODE    /    K2  RATE','Bounce through the notes in triplets.',[(0,'spin K1 2'),(1520,'spin K2 1')]),
    (10300,'K3  GATE    /    K4  OCTAVES','Shorter notes, twice the range.',[(0,'spin K3 -34;spin K4 1'),(4300,'key 0 up;key 7 up;key 11 up;key 14 up')])]),
 ('overdub','offset','tap HOME;tap SEL;tap HOME;tap PLAY',[
    (0,'REC    /    LEAD','Wait for the bar. Play, then REC to finish.',[(200,'tap REC'),(2250,'tapkey 4'),(2680,'tapkey 11'),(3150,'tapkey 7'),(3690,'tapkey 16'),(4010,'tap REC')]),
    (4700,'SEQ    /    OCT−','Step back to the second bar.',[(0,'tap SEQ'),(1550,'tap OCT-')]),
    (9700,'K1  NOTE    /    K2  GATE','Set a pitch and write a longer event.',[(0,'spin SELECT 13;spin K1 7'),(860,'spin K2 5'),(1760,'tap SEL'),(3200,'tap HOME')])]),
 ('write a song','petals',load(2)+';tap EDIT',[
    (0,'EDIT    /    SELECT','Choose a cue, then EDIT to change it.',[(300,'spin SELECT 3'),(1100,'tap EDIT'),(1700,'spin PRESET 1;tap SEL')]),
    (4450,'K2  BARS    /    K3  SHIFT','Give it two bars and transpose it.',[(0,'spin K2 1'),(1000,'spin K3 5'),(2350,'tap SEL')]),
    (9000,'ARP + SEL    /    HOME + SEL','Hold this section. Cue the next by hand.',[(0,'tap ARP;tap SEL'),(3850,'tap HOME;tap SEL')])]),
 ('hands free','negative',load(5),[
    (0,'MIDI    /    CC 64','Hold the section with a foot controller.',[(400,'midi B0 40 7F')]),
    (4800,'CC 16–19    /    MACROS','Ride the haze, glide, bloom and burn.',[(0,'midi B0 10 70'),(1300,'midi B0 11 60'),(2300,'midi B0 12 70'),(3300,'midi B0 13 68')]),
    (9900,'CC 65    /    NEXT','Advance on the downbeat.',[(600,'midi B0 40 00'),(720,'midi B0 41 7F')])]),
 ('USB return','stomp','tap GLO;tapkey 0',[
    (0,'GLO    /    K3  USB','Send host audio in. Disable monitoring.',[(100,'usb_play source.wav'),(350,'spin K3 93;spin K4 -100')]),
    (4500,'K4  MIX    /    FX','Hear the same part through the rack.',[(0,'spin K4 100'),(700,'tap FX'),(1400,'spin K1 51')]),
    (9600,'PRESET    /    FOCUS','Let the wet signal spread out.',[(0,'spin SELECT 5'),(450,'spin PRESET -16;spin PRESET 11'),(1250,'spin K1 33')])]),
 ('take it home','stomp',load(13)+';tap GLO',[
    (0,'GLO    /    K1  LEVEL','Rebalance the part and its FX send.',[(600,'spin K1 -22'),(2100,'spin K2 -36')]),
    (4200,'GLO AGAIN    /    K3  INK','Choose a colour and set song looping.',[(0,'tap GLO'),(600,'spin K3 1'),(1950,'spin K4 1')]),
    (8950,'STOP    /    SAVE    /    SEL ×2','Boot recalls the saved slot.',[(0,'tap PLAY;tap SAVE'),(1100,'spin K2 1'),(2000,'tap SEL'),(3550,'tap SEL')])]),
 ('afterimage','wash',load(32)+';tap LFO;tap LFO',[
    (0,'LFO TWICE    /    SELECT','Watch the film react to the band.',[(2400,'spin SELECT 1')]),
    (5100,'K3  BLOOM    /    K4  BURN','Turn the last chord into a wall.',[(0,'spin K3 36'),(1100,'spin K4 21'),(3000,'spin SELECT 2')]),
    (10500,'MBV-1     /     krachmaninoff','32 demos. Take one apart.',[(950,'spin SELECT -3'),(2650,'tap PLAY')])])]

if private:
    from classics import insert
    insert(chapters)

def capture(tmp,setup,steps):
    cue=[];commands=[];now=0
    def run(group):
        nonlocal now
        for cmd in group.split(';'):
            if cmd:
                commands.append(cmd);now+={'tap':80,'tapkey':90,'spin':1,'key':2,'midi':2,'usb_play':0,'packet':0,'press':2,'release':2}[cmd.split()[0]]
    if any(cmd.startswith('usb_play') for _,_,_,actions in steps for _,cmd in actions):
        source=tmp/'source.txt'
        source.write_text('tap GLO\nspin K4 -100\ntap HOME\nspin PRESET -256\nspin PRESET 160\nwait 500\nwav source.wav\n'+
            ''.join(f'key {k} down\nwait 610\nkey {k} up\nwait 186\n' for k in [0,7,12,16,11,7,4,9,14,16]*2)+'wavstop\n')
        subprocess.run([host,source,tmp],executable=host,check=True)
    if setup:run(setup);commands.append('wait 330')
    now=0;commands.append('wav audio.wav')
    for start,_,_,actions in steps:cue.extend((start+t,cmd) for t,cmd in actions)
    cue.sort(key=lambda c:c[0]);cue.reverse();paths=[]
    def wait(t):
        nonlocal now
        if t>now:commands.append(f'wait {t-now}');now=t
    for frame in range(frames):
        t=frame*1000//fps
        while cue and cue[-1][0]<=t:
            when,group=cue.pop();wait(when);run(group)
        wait(t);name=f'frame{now}.png'
        if not paths or paths[-1]!=tmp/name:commands.append('shot '+name)
        paths.append(tmp/name)
    wait(seconds*1000);commands.append('wavstop')
    script=tmp/'run.txt';script.write_text('\n'.join(commands)+'\n')
    subprocess.run([host,script,tmp],executable=host,check=True)
    with wave.open(str(tmp/'audio.wav')) as f:
        assert abs(f.getnframes()/f.getframerate()-seconds)<.01
        samples=array.array('h',f.readframes(f.getnframes()))
    peaks=[max(map(abs,samples[i*3528:(i+1)*3528])) for i in range(frames)]
    assert max(peaks)>300
    return paths,peaks

def artwork(name):
    img=ImageOps.fit(Image.open(name+'.png').convert('L'),(1920,1080))
    red=ImageOps.colorize(img,ink,'#d72b63','#601031')
    veil=Image.new('L',red.size,0)
    for x in range(1920):ImageDraw.Draw(veil).line((x,0,x,1080),int(215-146*min(1,x/1420)))
    return Image.composite(Image.new('RGB',red.size,ink),red,veil)

def text(d,x,y,s,size,col,limit=790):
    while d.textlength(s,font=face(size))>limit:size-=1
    d.text((x,y),s,font=face(size),fill=col,anchor='lt')

def panel(i,title,bg,step):
    img=bg.copy();d=ImageDraw.Draw(img)
    text(d,90,90,'M B V - 1',39,pink)
    text(d,90,153,f'M-VAVE FM-1     •     {i+1:02} / {len(chapters):02}',29,cream)
    for dx,dy,col in [(-5,3,'#27bebf'),(7,-2,'#d51458'),(0,0,cream)]:text(d,90+dx,229+dy,title,142,col)
    text(d,90,409,step[1],42,ice)
    text(d,90,486,step[2],41,cream)
    # Show the physical control groups for this take, including navigation
    # before the first note. MIDI packet streams never light panel buttons.
    group=step[3]
    commands=[cmd.split() for _,line in group for cmd in line.split(';') if cmd]
    hot={cmd[1] for cmd in commands if cmd[0] in ('spin','tap','press')}
    if step==chapters[i][3][0]:
        hot.update(k for k in ('FX','ENV','SEQ','ARP','SAVE','EDIT','GLO','LFO') if k in step[1].split())
    for row,names in enumerate((['SELECT','PRESET','ALGO','K1','K2','K3','K4'],
                                ['OCT-','FX','SEL','ENV','LFO','EDIT','GLO'],
                                ['OCT+','HOME','SAVE','ARP','SEQ','PLAY','REC'])):
        for col,key in enumerate(names):
            x=90+col*114;y=571+row*55
            hit=key in hot
            d.rounded_rectangle((x,y,x+103,y+43),radius=17 if not row else 7,
                fill=(ice if not row else pink) if hit else ink,outline=cream if hit else '#97657f',width=2)
            d.text((x+51,y+20),key,ink if hit else '#f7d8df',face(25),anchor='mm')
    if any(c[0]=='packet' for c in commands):
        text(d,90,745,'MIDI IN     /     external performance',24,ice)
    elif any(c[0] in ('key','tapkey') for c in commands):
        text(d,90,745,'KEYS     /     play notes or drums',24,ice)
    text(d,90,959,'krachmaninoff     /     simulator audio + screen',29,cream)
    d.rectangle((956,116,1803,963),outline=pink,width=2)
    d.rectangle((966,126,1793,953),fill=ink)
    return img

def render(i):
    title,stock,setup,steps=chapters[i];print('Chapter',i+1,title,flush=True)
    bg=artwork(stock);cards=[panel(i,title,bg,s) for s in steps]
    with tempfile.TemporaryDirectory(dir=out) as folder:
        tmp=Path(folder);paths,peaks=capture(tmp,setup,steps)
        # Pipe the simulated panel at its native size. Composite the backgrounds
        # with ffmpeg, keeping large RGB frames out of the Python pipe.
        for k,card in enumerate(cards):
            d=ImageDraw.Draw(card)
            for j in range(200):
                height=min(63,int(60*max(peaks[j*2:j*2+2])/max(peaks)))
                d.line((90+4*j,842-height,90+4*j,842+height),pink,2)
            card.save(tmp/f'plate{k}.png')
        files=[]
        for k,s in enumerate(steps):
            end=steps[k+1][0] if k+1<len(steps) else seconds*1000
            files.extend([f"file 'plate{k}.png'",f'duration {(end-s[0])/1000}'])
        files.append("file 'plate2.png'");(tmp/'art.txt').write_text('\n'.join(files)+'\n')
        graph=(f'[0:v]fps=25,format=yuv420p[bg];[1:v]scale=816:816:flags=neighbor[screen];'
               '[bg][screen]overlay=972:132:shortest=1[view];'
               f'[view]drawbox=x=90:y=918:w=798:h=3:color=0x9a315a:t=fill[card];'
               f'color=0x7befe8:size=798x4:rate=25,format=rgba[bar];'
               f'[card][bar]overlay=x=\'90-798+798*t/{seconds}\':y=918:shortest=1,'
               'drawbox=x=0:y=918:w=90:h=4:color=0x190c1b:t=fill,fade=in:d=0.16,fade=out:st=15.76:d=0.24[v]')
        video=out/f'{i:02}.mp4'
        cmd=['ffmpeg','-loglevel','error','-y','-f','concat','-safe','0','-i','art.txt','-f','rawvideo','-s','240x240',
             '-pix_fmt','rgb24','-framerate','25','-i','-','-i','audio.wav','-filter_complex',graph,'-map','[v]','-map','2:a',
             '-af','volume=9dB,alimiter=limit=0.93:level=false,afade=t=in:d=0.06,afade=t=out:st=15.55:d=0.45,apad',
             '-t','16','-pix_fmt','yuv420p','-c:v','libx264','-threads','4','-preset','veryfast','-crf','19','-c:a','aac','-b:a','192k',video]
        proc=subprocess.Popen(cmd,cwd=tmp,stdin=subprocess.PIPE)
        for path in paths:
            with Image.open(path) as im:proc.stdin.write(im.convert('RGB').tobytes())
        proc.stdin.close();assert proc.wait()==0
        subprocess.run(['ffmpeg','-loglevel','error','-y','-ss','7','-i',video,'-frames:v','1','-vf','scale=480:270',out/f'{i:02}.png'],check=True)

def finish():
    thumb=artwork('offset');d=ImageDraw.Draw(thumb)
    for x,c in [(79,ice),(103,'#ff1461'),(91,cream)]:text(d,x,223,'mbv-1',330,c,1040)
    text(d,100,620,'THE SHOEGAZE',112,cream,1100);text(d,100,761,'GROOVEBOX',112,pink,1100)
    text(d,100,108,'M-VAVE FM-1     /     FULL DEMO',46,ice,1100)
    thumb.paste(Image.open('docs/screens/pedals.png').resize((672,672),Image.Resampling.NEAREST),(1150,204))
    thumb.save(out/'cover.jpg' if private else 'docs/walkthrough.jpg',quality=93)
    contact=Image.new('RGB',(1440,270*((len(chapters)+2)//3)),ink);meta=[';FFMETADATA1','title=MBV-1','artist=krachmaninoff'];subs=[];index=[]
    def stamp(ms):return f'00:{ms//60000:02}:{ms//1000%60:02},{ms%1000:03}'
    for i,(title,_,_,steps) in enumerate(chapters):
        contact.paste(Image.open(out/f'{i:02}.png'),(i%3*480,i//3*270));start=i*16000
        meta.extend(['[CHAPTER]','TIMEBASE=1/1000',f'START={start}',f'END={start+16000}',f'title={title}'])
        index.append(f'{stamp(start)[3:8]} {title}')
        for k,(time,control,caption,_) in enumerate(steps):
            end=steps[k+1][0] if k+1<len(steps) else 16000
            subs.append(f'{len(subs)+1}\n{stamp(start+time)} --> {stamp(start+end-1)}\n{control}\n{caption}\n')
    contact.save(out/'review.jpg',quality=93)
    (out/'list.txt').write_text(''.join(f"file '{i:02}.mp4'\n" for i in range(len(chapters))))
    (out/'meta.txt').write_text('\n'.join(meta)+'\n',encoding='utf8')
    (out/'chapters.txt').write_text('\n'.join(index)+'\n',encoding='utf8')
    (out/'MBV-1.srt').write_text('\n'.join(subs),encoding='utf8')
    subprocess.run(['ffmpeg','-loglevel','error','-y','-f','concat','-safe','0','-i','list.txt','-i','meta.txt',
                    '-map','0:v','-map','0:a','-map_metadata','1','-map_chapters','1','-c','copy','-movflags','+faststart','MBV-1.mp4'],cwd=out,check=True)
    info=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_format','-show_chapters','-of','json',out/'MBV-1.mp4']))
    assert len(info['chapters'])==len(chapters) and abs(float(info['format']['duration'])-seconds*len(chapters))<.2

if __name__=='__main__':
    redo={int(n)-1 for n in sys.argv[1:] if n.isdigit()}
    for i in range(len(chapters)):
        if '--resume' in sys.argv and i not in redo and (out/f'{i:02}.png').exists():continue
        render(i)
        if '--test' in sys.argv:sys.exit(0)
    finish()
