"""Develop a monochrome negative and select fixed MidiVerb programs at build time."""
import sys, random, os, math
from pathlib import Path
from PIL import Image, ImageOps, ImageFilter, ImageDraw

out = Path(sys.argv[1])
# Octave-banded pickup spectra. Build short tables in flash so the audio
# interrupt can interpolate two courses without summing a bank of oscillators.
with (out/'courses.h').open('w') as f:
    print('static const short courses[2][7][513]={',file=f)
    for pickup in (.19,.33):
        print('{',file=f)
        for limit in (64,32,16,8,4,2,1):
            weights=[math.sin(h*math.pi*pickup)*math.exp(-h/12)/h**1.15 for h in range(1,limit+1)]
            wave=[sum(w*math.sin(math.tau*i*h/512) for h,w in enumerate(weights,1)) for i in range(513)]
            peak=max(map(abs,wave))
            print('{'+','.join(str(round(x*30000/peak)) for x in wave)+'},',file=f)
        print('},',file=f)
    print('};',file=f)
assets=Path(os.environ.get('MBV_ASSETS','..'))
plates=[]
for source in ('offset','petals','stomp','wash','negative'):
    frame=Image.open(assets/(source+'.png')).convert('L').resize((160,160),Image.Resampling.LANCZOS)
    frame=ImageOps.autocontrast(frame,cutoff=3)
    # Ink on paper: compress to a few light stops, then soften the halftone edges.
    plates.append(frame.point(lambda x: round(x/36)*36).filter(ImageFilter.GaussianBlur(.42)))
grain=random.Random(91)
def texture(n):
    return Image.frombytes('L',(n,n),grain.randbytes(n*n)).resize((128,128),Image.Resampling.BICUBIC)
paper=Image.blend(Image.blend(texture(6),texture(13),.44),texture(34),.23)
# A second exposure from our offset artwork. Crop into the pickups and
# drag the bright strings across the negative before diffusing the highlights.
source=Image.open(assets/'offset.png').convert('L')
close=source.crop((136,132,1008,1004)).resize((160,160),Image.Resampling.LANCZOS)
soft=close.filter(ImageFilter.GaussianBlur(1.35))
trail=soft
for i in range(1,10):
    ghost=soft.transform(soft.size,Image.Transform.AFFINE,(1,0,i*2,0,1,-i))
    trail=Image.blend(trail,ghost,1/(i+1))
halo=soft.filter(ImageFilter.GaussianBlur(7))
# Let the pickup edges and a little of the original print texture resolve
# through the haze as the opening hands over to this final exposure.
emulsion=Image.blend(Image.blend(close,soft,.47),trail,.32)
emulsion=ImageOps.autocontrast(Image.blend(emulsion,halo,.21),cutoff=1)
# Letter the mark by hand at 4x. The b counter echoes the arch of the m.
mark = Image.new('L', (166*4, 48*4))
p = ImageDraw.Draw(mark)
def box(*xy): return tuple(4*a for a in xy)
for x in (2, 24):
    p.arc(box(x,13,x+29,41),180,360,255,32)
    for j in (x,x+22): p.rectangle(box(j,26,j+7,44),255)
p.rectangle(box(2,14,9,38),255)
p.rectangle(box(58,2,65,44),255)
p.ellipse(box(58,13,90,45),255)
p.ellipse(box(65,20,83,38),0)
p.polygon([(x*4,y*4) for x,y in [(90,14),(99,14),(107,34),(115,14),(124,14),(110,45),(104,45)]],255)
p.rectangle(box(125,25,142,31),255)
p.polygon([(x*4,y*4) for x,y in [(145,9),(155,3),(162,3),(162,44),(154,44),(154,12),(145,17)]],255)
mark = mark.resize((166,48),Image.Resampling.LANCZOS)
with (out/'silver.h').open('w') as f:
    for name,img in [('print'+str(i),p) for i,p in enumerate(plates)]+[('paper',paper),('wordmark',mark),('emulsion',emulsion)]:
        data = img.tobytes()
        print(f'static const unsigned char {name}[]={{',file=f)
        for i in range(0,len(data),32): print(*data[i:i+32],sep=',',end=',\n',file=f)
        print('};',file=f)
    print('static const unsigned char *const plates[]={print0,print1,print2,print3,print4};',file=f)
src = (assets/'midiverb/decompiled-midiverb2.h').read_text()
with (out/'room.h').open('w') as f:
    print('/* thement/midiverb_emulator, decompiled-midiverb2.h — GPL-3.0 */',file=f)
    for n in (40,42,45,46,47,49):
        start = src.index(f'/* Midiverb 2 effect {n}:')
        effect=src[start:src.index('/* Midiverb 2 effect', start+4)]
        # Bloom is the default feedback network and the busiest sustained return.
        if n in (45,49):effect=effect.replace('void midiverb2_effect_', 'PLAT_RAM_CODE void midiverb2_effect_',1)
        print(effect,file=f)
