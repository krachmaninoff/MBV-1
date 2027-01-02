"""Build the gallery, controls guide and alternate demo without replacing the Hub cut."""
import functools, json, os, shutil, subprocess, sys, tempfile, wave
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont,ImageOps,ImageFilter

root=Path(__file__).resolve().parents[1]
os.chdir(root)
host=root/'app/build/host/mbv1_host'
proof=Path('build/check')
docs=Path('docs');docs.mkdir(exist_ok=True)
ink='#190c1b';cream='#fff2e4';pink='#ff6296';ice='#7befe8'
@functools.cache
def face(px,weight='Bold'):
    return ImageFont.truetype(f'base/assets/fonts/BarlowSemiCondensed-{weight}.ttf',px)

# Each action runs on the simulator clock, including the time occupied by a button tap.
actions={5800:'tap PLAY',6030:'key 14 down',6700:'key 14 up',7100:'key 21 down',8100:'key 21 up',
    8250:'tap LFO',8420:'spin K4 25',8630:'tapkey w0',9240:'tap SEQ',9700:'spin PRESET 1',10400:'spin SELECT 10',10900:'tap SEL',11200:'spin SELECT 4',11500:'tap SEL',
    12000:'tap SEQ',12200:'spin PRESET 3',12300:'tap SEL',12800:'spin SELECT -4',13300:'spin K1 2',13800:'spin K2 -1',14600:'tap SEL',
    15300:'tap OCT+',15600:'spin K1 128',15800:'tap SEQ',16000:'spin PRESET 17',16300:'tap ENV',16500:'tap ENV',
    16600:'spin K1 7',16900:'tapkey w1',17300:'tap ENV',17800:'tap HOME',18200:'tap HOME',
    18800:'spin SELECT 3',19200:'tap SEL',20500:'spin PRESET 2',20900:'tap SEL',22900:'tap SEL',23200:'spin PRESET -1',23500:'tap SEL',24500:'tap FX',
    25600:'spin K1 55',26400:'spin K4 15',27400:'spin K2 2',28700:'spin K2 -2',
    29900:'spin SELECT 5',30900:'spin PRESET 16',31500:'spin K1 22',32800:'tap FX',34000:'spin K4 23',
    35200:'tap EDIT',35900:'spin SELECT 4',36200:'tap EDIT',36500:'spin PRESET 1',36900:'tap SEL',37900:'spin K3 5',38900:'tap SEL',
    39500:'tap HOME',40200:'tap ARP',40500:'tap SEL',40900:'key 0 down',41000:'key 7 down',41200:'key 12 down',42400:'key 0 up',42450:'key 7 up',42500:'key 12 up',42600:'tap ARP',42800:'tap SEL',43900:'spin ALGO -5',44600:'tap ENV',
    44800:'tap ENV',44900:'spin SELECT -32',44920:'spin PRESET -8',44940:'spin SELECT 1',44960:'spin PRESET 4',45000:'tap SEL',45200:'key 17 down',46800:'key 17 up',47100:'spin SELECT 5',47400:'key 19 down',48600:'key 19 up',
    49000:'tap HOME',49300:'tap PLAY',49600:'tap SAVE',49900:'spin K1 4',50300:'spin K2 7',
    51200:'tap SEL',52000:'tap SEL',53400:'tap LFO',53500:'tap LFO',55000:'spin SELECT 2',56600:'spin SELECT -3',57200:'tap PLAY'}
titles=[(0,'mbv-1','Power on  /  four impacts'),(5800,'the band','PLAY  /  a chord bends into fuzz'),
        (8250,'drum pads','LFO  /  K4 drum reverb'),(9240,'cut a beat','SEQ  /  SELECT step, SEL hit'),(12300,'three strikes','SEL  /  roll and probability'),
        (15300,'second bar','OCT+  /  a different break'),(16300,'spring snare','ENV twice  /  K1 model'),(17800,'take the stage','HOME  /  scene D and a live fill'),
        (24500,'reverse first','FX  /  move through the chain'),(29900,'mist','PRESET  /  scatter the chord'),
        (35200,'make a song','EDIT  /  double a cue, shift it up'),(39500,'stay here','ARP + SEL  /  hold this cue'),
        (43900,'sleeves','ENV twice  /  Slowdive to DIIV'),(49000,'32 demos','SAVE  /  K1 demo, K2 song'),
        (52000,'peach vox','SEL twice  /  edit the arrangement'),(53500,'afterimage','LFO twice  /  choose a film stock'),(57200,'goodnight','PLAY  /  leave the tail running')]

def film(run):
    script=run/'take.txt';lines=['wav take.wav'];now=0;events=iter(sorted(actions.items()));item=next(events,None)
    frames=[]
    for t in range(0,60000,40):
        while item and item[0]<=t:
            when,cmd=item
            if when>now:lines.append(f'wait {when-now}');now=when
            lines.append(cmd);now+={'tap':80,'tapkey':90,'spin':1,'key':2}[cmd.split()[0]]
            item=next(events,None)
        if t>now:lines.append(f'wait {t-now}');now=t
        name=f'f{now:05}.png'
        if not frames or name!=frames[-1]:lines.append('shot '+name)
        frames.append(name)
    lines.extend([f'wait {60000-now}','wavstop']);script.write_text('\n'.join(lines)+'\n')
    subprocess.run([host,script,run],executable=host,check=True)
    with wave.open(str(run/'take.wav')) as f:assert abs(f.getnframes()/44100-60)<.01
    bg=ImageOps.fit(Image.open('wash.png').convert('L'),(1280,720)).filter(ImageFilter.GaussianBlur(2))
    bg=ImageOps.colorize(bg,'#100615','#731539','#360d24');bg=bg.convert('RGB')
    proc=subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','rawvideo','-s','1280x720','-pix_fmt','rgb24','-framerate','25','-i','-',
        '-i',run/'take.wav','-c:v','libx264','-preset','veryfast','-crf','20','-pix_fmt','yuv420p','-af','volume=9dB,alimiter=limit=0.93:level=false,afade=t=out:st=59:d=1',
        '-c:a','aac','-b:a','192k','-movflags','+faststart',root/'build/MBV-1-tour.mp4'],stdin=subprocess.PIPE)
    for i,name in enumerate(frames):
        ms=i*40;start,title,subtitle=max(row for row in titles if row[0]<=ms)
        card=bg.copy();d=ImageDraw.Draw(card)
        d.text((66,63),'MBV-1',pink,font=face(28))
        d.text((66,107),'M-VAVE FM-1     +     krachmaninoff',cream,font=face(24,'Medium'))
        fade=min(1,(ms-start+40)/240)
        d.text((71,262),title,'#cb1051',font=face(86))
        d.text((66,262),title,tuple(round(255*fade) for _ in range(3)),font=face(86))
        d.text((69,393),subtitle,ice,font=face(36,'Medium'))
        d.line((68,615,560,615),'#7a274a',2);d.line((68,615,68+492*i/1500,615),pink,4)
        d.text((68,636),f'00 : {ms//1000:02}     /     SIMULATOR AUDIO + DISPLAY',cream,font=face(22))
        frame=Image.open(run/name).convert('RGB');card.paste(frame.resize((600,600),Image.Resampling.NEAREST),(620,60))
        proc.stdin.write(card.tobytes())
    proc.stdin.close();assert proc.wait()==0
def boot_clip(run):
    # Capture the simulator's 16 ms ticks directly. The 25 fps tour used to
    # discard most of the opening frames before the preview was even encoded.
    script=run/'boot.txt';lines=['wav boot.wav']
    transport={363:'press PLAY',368:'release PLAY'}
    for i in range(500):
        lines.append('shot boot%03d.png'%i)
        if i in transport:lines.append(transport[i])  # button edge takes 2 ms
        lines.append('wait 14' if i in transport else 'wait 16')
    script.write_text('\n'.join(lines+['wavstop'])+'\n')
    subprocess.run([host,script,run],executable=host,check=True)
    subprocess.run(['ffmpeg','-loglevel','error','-y','-framerate','125/2','-i',run/'boot%03d.png',
        '-i',run/'boot.wav','-t','8','-vf','fps=60,scale=720:720:flags=neighbor',
        '-af','volume=9dB,alimiter=limit=0.93:level=false:latency=1,afade=t=out:st=7:d=1',
        '-c:v','libx264','-preset','veryfast','-crf','17','-pix_fmt','yuv420p','-c:a','aac','-b:a','192k',
        '-movflags','+faststart',docs/'boot.mp4'],check=True)

if __name__=='__main__':
    from gallery import render
    from guide import sheet
    render()
    shutil.copyfile(proof/'layouts.png',docs/'pages.png')
    for name in ('player','listening','phone','live-labels'):
        shutil.copyfile('build/'+name+'.png',docs/(name+'.png'))
    sheet()
    if '--video' in sys.argv or '--boot' in sys.argv:
        with tempfile.TemporaryDirectory(dir=root/'build') as temp:
            if '--video' in sys.argv:film(Path(temp))
            boot_clip(Path(temp))
    hub=json.loads(Path('fmhub.json').read_text())
    assert 20<=len(hub['what'])<=300 and Path(hub['image']).stat().st_size<300000
    assert Image.open(hub['image']).size==(240,240)
