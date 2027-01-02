"""Direct public simulator captures and a small set of press layouts."""
from pathlib import Path
import os, subprocess, tempfile
from PIL import Image, ImageDraw, ImageFont, ImageOps

root=Path(__file__).resolve().parents[1]
folder=root/'docs/screens'
host=root/'app/build/host/mbv1_host'
shots={
    'boot':'wait 2900',
    'band':'tap PLAY;wait 4750',
    'pads':'tap LFO;wait 680;tapkey w1',
    'sequence':'tap SEQ;spin ALGO 2;spin SELECT 2;tap PLAY;wait 1260',
    'count':'tap REC;wait 690',
    'record':'tap REC;wait 2140;key 7 down;wait 630;key 7 up;wait 700',
    'live':'tap PLAY;tap HOME;spin SELECT 4;tap SEL;wait 2400;spin SELECT -3;tap SEL;wait 270',
    'drums':'spin ALGO 5;tap SEQ;spin PRESET 1;spin SELECT 4;tap PLAY;wait 1120',
    'locks':'spin ALGO 5;tap SEQ;spin PRESET 1;spin SELECT 4;tap SEQ;spin PRESET 3;tap SEL;spin K1 2;spin K2 -1;spin K3 3;spin K4 55;wait 450',
    'notes':'tap SEQ;tap SEQ;tap PLAY;wait 1260',
    'arp':'tap ARP;spin K1 2;spin K2 1;spin K4 1;key 0 down;key 7 down;key 11 down;key 14 down;wait 870',
    'pedals':'tap PLAY;tap FX;spin SELECT 5;spin PRESET 16;expect type 15;wait 1460',
    'parallel':'tap PLAY;tap FX;spin ALGO 2;tap SEL;spin K2 1;spin SELECT 2;spin K1 34;spin SELECT 2;spin PRESET -2;tap OCT+;tap OCT+;tap OCT+;expect split 3;expect route 213456;expect focusCount 1;wait 740',
    'space':'tap PLAY;tap FX;tap FX;spin K4 18;wait 700',
    'sleeves':'spin PRESET -256;tap ENV;tap ENV;spin SELECT 1;spin PRESET 5;wait 600',
    'guitar':'tap ENV;tap ENV;tap ENV;spin SELECT -5;expect patch 160;wait 530',
    'voice':'tap ENV;spin SELECT 1;spin K3 21;spin K4 17;key 9 down;wait 390',
    'snare':'spin ALGO 5;tap ENV;spin K1 1;tapkey w1;tap ENV;spin K1 7;spin K2 16;wait 560;tapkey w1;wait 25',
    'mixer':'tap PLAY;tap GLO;spin ALGO 2;tap OCT+;expect solo 1;wait 810',
    'song':'tap PLAY;tap EDIT;spin SELECT 4;tap SEL;spin SELECT 1;wait 540',
    'tapes':'tap SAVE;spin K1 4;spin K2 7;wait 800',
    'system':'tap GLO;tap GLO;wait 620',
    'film':'tap PLAY;tap LFO;tap LFO;spin SELECT 1;wait 11500',
    'stage':'tap PLAY;tap LFO;tap LFO;spin SELECT 3;wait 18620',
}
ink='#100713';pink='#ff699f';cream='#fff0e5';ice='#82f6ef'
def font(size):return ImageFont.truetype(str(root/'base/assets/fonts/BarlowSemiCondensed-Bold.ttf'),size)
def art(name):
    return Image.open(folder/(name+'.png')).convert('RGB')

def render():
    help_shots={'home':'wait 6100','live':'tap HOME','seq':'tap SEQ','sleeves':'tap ENV;tap ENV',
                'mixer':'tap GLO;spin ALGO 2','rack':'spin ALGO 2;tap FX'}
    os.chdir(root);folder.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=root/'build') as temp:
        tmp=Path(temp);script=tmp/'photo.txt'
        maps={'help-'+name:cmd+';press HOME;wait 440;expect help 1' for name,cmd in help_shots.items()}
        for i in range(1,4):maps[f'help-rack-{i}']=maps['help-rack']+f';spin SELECT {i};wait 64;expect tip {i}'
        for name,commands in (shots|maps).items():
            script.write_text(commands.replace(';','\n')+'\nshot screen.png\n')
            subprocess.run([host,script,tmp],executable=host,check=True,stdout=subprocess.DEVNULL)
            with Image.open(tmp/'screen.png') as frame:
                assert frame.size==(240,240)
                dest=folder.parent if name in maps else folder
                frame.save(dest/(name+'.png'),optimize=True)
    assert len({art(name).tobytes() for name in shots})==len(shots)
    # Keep every original pixel. Numbering and labels are outside the captures.
    grid=Image.new('RGB',(1060,20+294*((len(shots)+3)//4)),ink);d=ImageDraw.Draw(grid)
    for i,name in enumerate(shots):
        x=20+(i%4)*260;y=20+(i//4)*294
        grid.paste(art(name),(x,y));d.text((x,y+248),f'{i+1:02}',pink,font(19));d.text((x+32,y+248),name,cream,font(19))
    grid.save('docs/contact.png',optimize=True)
    # 2:1 GitHub social preview. The screenshot is unaltered inside the mat.
    background=ImageOps.fit(Image.open('wash.png').convert('L'),(1280,640),centering=(.5,.51))
    banner=ImageOps.colorize(background,ink,'#a82252','#4b102c');d=ImageDraw.Draw(banner)
    for x,c in [(59,ice),(70,'#fa175b'),(64,cream)]:d.text((x,117),'mbv-1',c,font(182),anchor='lt')
    d.text((68,64),'K R A C H M A N I N O F F     /     01',ice,font(26),anchor='lt')
    d.text((68,330),'Shoegaze groovebox',cream,font(68),anchor='lt')
    d.text((70,418),'M-VAVE FM-1',pink,font(34),anchor='lt')
    d.text((70,537),'6 TRACKS     +     256 SOUNDS     +     32 SONGS',cream,font(23),anchor='lt')
    d.rectangle((700,60,1220,580),ink,outline=pink,width=2)
    banner.paste(art('pedals').resize((480,480),Image.Resampling.NEAREST),(720,80))
    banner.save('docs/release.jpg',quality=93,subsampling=0)
    (root/'docs/card.png').write_bytes((folder/'boot.png').read_bytes())
    print(len(shots),'unique native captures; contact sheet and 1280 × 640 release artwork')

if __name__=='__main__':render()
