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
    print(i,bounds)
    assert bounds[0][0]==80-bounds[2][2]==10
    assert abs(bounds[1][0]+bounds[1][2]-2*(120-92))<=1
    assert all(abs(t+b-24)<=1 for _,t,_,b in bounds)
    sheet.paste(img,(i%4*240,i//4*240))
sheet.save(out/'layouts.png')
