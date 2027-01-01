"""Check the ink on final RGB565 captures, including the narrow and wide BPM cases."""
import os,subprocess
from pathlib import Path
from PIL import Image,ImageChops

root=Path(__file__).resolve().parents[1]
os.chdir(root)
host=root/'app/build/host/mbv1_host'
out=root/'build/check'
out.mkdir(parents=True,exist_ok=True)
script=out/'layouts.txt'
cases=['spin SELECT -90','tap HOME','tap PLAY\ntap SEQ','tap EDIT','tap ARP\ntap ENV',
       'tap ENV\nspin SELECT -32\nspin SELECT 19','tap FX\ntap OCT+','tap FX','tap GLO',
       'tap GLO','tap PLAY\ntap SAVE','tap HOME\nspin SELECT 200',
       'tap ENV\nspin SELECT 1','spin ALGO 5\nspin PRESET 30\nspin K1 1\ntapkey w1',
       'tap ENV\nspin K1 7','tap ENV\nspin K4 50',
       'tap LFO\nexpect page 14','tap REC\nexpect rec 1','wait 720','tap PLAY\ntap SEQ\nexpect detail 1',
       'tap EDIT\ntap EDIT\nspin K4 128\nspin SELECT 128\nexpect editing 1',
       'tap EDIT\ntap PLAY\nspin SELECT -1\ntap SEL\nspin SELECT -1',
       'tap SAVE\nspin K1 1\nspin K2 1','spin K1 3\nspin SELECT 31\ntap SEL']
script.write_text(''.join(f'{action}\nwait 380\nshot page{i}.png\n' for i,action in enumerate(cases)))
subprocess.run([host,script,out],executable=host,check=True)
sheet=Image.new('RGB',(960,240*((len(cases)+3)//4)))
for i in range(len(cases)):
    img=Image.open(out/f'page{i}.png').convert('RGB')
    header=img.crop((0,0,240,24))
    ink=ImageChops.difference(header,Image.new('RGB',header.size,header.getpixel((0,0))))
    # A transient LIM/DSP badge straddles x=80. Check it independently
    # rather than treating its pixels as part of the transport label.
    badge=ink.crop((68,0,92,24)).getbbox()
    if badge:
        l,t,r,b=badge
        assert 0<l<r<24 and abs(l+r-24)<=1 and abs(t+b-24)<=1,(i,badge)
    bounds=[ink.crop((l,0,r,24)).getbbox() for l,r in [(0,68),(92,160),(160,240)]]
    assert bounds[0][0]==80-bounds[2][2]==10
    assert abs(bounds[1][0]+bounds[1][2]-2*(120-92))<=1
    # A descender in bpm or system is below the shared type baseline.
    # Check the numeral cap height separately from the bpm suffix.
    assert abs(bounds[1][1]+bounds[1][3]-24)<=1
    assert 7<=bounds[0][1]<=10 and bounds[0][3] in (18,21),(i,bounds)
    assert bounds[2][1:4:2]==(7,21)
    assert ink.crop((160,0,200,24)).getbbox()[1:4:2]==bounds[1][1:4:2]
    # Every editor, even during count-in and take playback, ends at the
    # same full-width divider and two aligned rows of controls.
    rail=img.crop((0,198,240,199)).getchannel('R').point(lambda r:255 if r>200 else 0)
    assert rail.getbbox()==(10,0,230,1),(i,rail.getbbox())
    for y in (209,228):
        row=img.crop((0,y-7,240,y+8)).getchannel('G').point(lambda v:255 if v>100 else 0)
        bounds=row.getbbox()
        assert bounds and bounds[0]>=10 and bounds[2]<=230,(i,y,bounds)
    sheet.paste(img,(i%4*240,i//4*240))
sheet.save(out/'layouts.png')

# Compare glyph baselines rather than the height of the entire bounding box.
script.write_text('tap GLO\nspin ALGO 2\ntap FX\nwait 400\nshot route.png\n'
                  'spin ALGO 4\nwait 350\nshot algo.png\nwait 1650\nshot only.png\ntap SEL\nwait 350\nshot target.png\n'
                  'spin ALGO 4\nwait 2000\nshot restore.png\ntap SEL\ntap GLO\nwait 400\nshot mixer.png\n')
subprocess.run([host,script,out],executable=host,check=True)
proof=Image.new('RGB',(3*248,2*248),'#321528')
for i,name in enumerate(('mixer','route','algo','target','restore','page7','only')):
    img=Image.open(out/f'{name}.png').convert('RGB')
    if i<6:proof.paste(img,(4+248*(i%3),4+248*(i//3)))
    if name=='algo':
        border=img.getchannel('R').point(lambda p:255 if p>200 else 0)
        l,t,r,b=border.crop((0,24,240,240)).getbbox()
        assert l+r==240 and t+b+48==240,(l,t,r,b)
    if name in ('route','only','restore'):
        # Include the dark keycap itself when measuring the whole pair.
        source=img.crop((0,219,240,237)).getchannel('G')
        band=source.point(lambda p:255 if p>15 else 0)
        # A longer SEL description must never shift the button, its baseline
        # or the next column. Compare the keycaps with those on Home.
        l,_,r,_=band.getbbox()
        assert abs(l+r-240)<=2,(name,l,r)
        for i in range(3):
            x=l+73*i;right=min(x+73,240)
            cap=band.crop((x,3,right,4))
            assert cap.getbbox()==(0,0,32,1),(name,x,cap.getbbox())
            key=source.crop((x,0,x+32,18)).point(lambda p:255 if p>40 else 0).getbbox()
            job=band.crop((x+32,0,right,18)).getbbox()
            assert job and job[0] in (4,5) and job[2]<right-x-32,(name,x,job)
            # 'restore' has no ascenders; compare its baseline instead.
            assert job[1]==key[1] or job[3]==key[3],(name,x,key,job)
        if name=='route':caps=band.crop((0,3,240,4))
        else:assert not ImageChops.difference(caps,band.crop((0,3,240,4))).getbbox()
for y in (209,228):
    line=sheet.crop((0,y-6,240,y-5)).getchannel('G').point(lambda g:255 if g>15 else 0)
    if y==209:upper=line
    else:assert not ImageChops.difference(upper,line).getbbox(),'Home keycap columns drifted'
proof.save(out/'routing.png')

# Check host LED outputs after hardware remapping, including page changes
# with no shortcut text and the restricted transport during a take or load.
panel='FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+'.split()
def lights(steps,off=()):
    mask=sum(1<<n for n,b in enumerate(panel) if b not in off)
    return steps.replace(';','\n')+f'\nwait 260\nexpect panelLEDs {mask}\n'
checks=[lights('wait 6100;shot home-full.png'),lights('tap HOME'),lights('tap EDIT'),
        lights('tap EDIT;spin PRESET 1;wait 260;shot song-actions.png'),lights('tap SEQ'),lights('tap SEQ'),
        lights('tap ENV'),lights('tap ENV'),lights('tap ENV'),lights('tap ARP'),lights('tap ARP'),
        lights('tap FX'),lights('spin ALGO 1'),lights('press HOME;wait 410'),
        lights('release HOME;tap FX',['SEL']),lights('tap GLO'),lights('tap GLO',['SEL']),
        lights('tap SAVE'),lights('tap SEL'),lights('tap HOME;tap LFO'),
        lights('tap ENV'),lights('tap ENV'),lights('tap ENV'),lights('tap ENV'),
        lights('tap LFO;tap SEQ;spin K1 1'),lights('tap SEL;tap LFO;tap LFO'),
        lights('tap HOME;tap REC','FX ENV LFO EDIT GLO SAVE ARP SEQ'.split()),
        lights('tap SEL;tap PLAY'),lights('tap EDIT;spin SELECT 1;tap SEL',['REC']),
        lights('tap SAVE;spin K1 4;tap SEL;tap SEL','FX ENV LFO EDIT GLO SAVE ARP SEQ REC OCT- OCT+'.split())]
script.write_text(''.join(checks))
subprocess.run([host,script,out],executable=host,check=True)
home=Image.open(out/'home-full.png').convert('RGB')
assert all(len(home.crop((0,y,240,y+1)).getcolors())>15 for y in range(24,102))
print(f'Panel: {len(checks)} states × 14 buttons; 78 full rows of Home art')
