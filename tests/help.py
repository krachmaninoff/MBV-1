"""Exercise the momentary map against the actual host, not a mock panel."""
from pathlib import Path
import subprocess
from PIL import Image,ImageChops

root=Path(__file__).resolve().parents[1]
host=root/'app/build/host/mbv1_host'
out=root/'build/help';out.mkdir(exist_ok=True,parents=True)
cases={
    'home':'wait 6100', 'live':'tap HOME', 'grid':'tap SEQ', 'song':'tap EDIT',
    'voice':'tap ENV', 'rack':'spin ALGO 2;tap FX', 'space':'tap FX;tap FX',
    'mixer':'tap GLO;spin ALGO 2', 'system':'tap GLO;tap GLO','files':'tap SAVE',
    'film':'tap LFO;tap LFO','sleeves':'tap ENV;tap ENV','sounds':'tap ENV;tap OCT+',
    'arp':'tap ARP','pads':'tap LFO','channel':'tap LFO;tap ENV;spin SELECT 2',
    'reverb':'tap LFO;tap ENV;tap OCT+','beat':'tap LFO;tap SEQ;spin K1 14',
    'locks':'tap LFO;tap SEQ;tap SEQ;spin PRESET 3;tap SEL','take':'tap REC',
    'confirm':'tap SAVE;tap SEL','focus':'tap FX;spin ALGO 4','shape':'tap ENV;spin SELECT 1',
    'detail':'tap LFO;tap SEQ;spin PRESET 1','tune':'tap LFO;tap ENV','shell':'tap LFO;tap ENV;tap ENV',
    'undo':'tap REC;wait 2450;tapkey w1;tap REC;expect undo 1','writing':'tap REC;wait 2400'}
sheet=Image.new('RGB',(4*248,7*248),'#362235')
cards=Image.new('RGB',(8*146,14*83),'#120618')
for i,(name,setup) in enumerate(cases.items()):
    script=out/'controls.txt'
    commands=setup.split(';')+['wait 280','press HOME','wait 450','expect help 1',f'shot {name}.png']
    for tip in range(1,4):
        commands+=['spin SELECT 1','wait 36',f'expect tip {tip}',f'shot {name}-{tip}.png']
    commands+=['spin SELECT 1','expect tip 0','spin SELECT -1','expect tip 3']
    if name=='mixer':commands+=['spin ALGO 1','spin K1 -45','tap SEL','expect track 2','expect partLevel 89','expect mute 0']
    if name=='rack':commands+=['tap SEL','spin PRESET 1','expect bypass 0','expect type 0']
    commands+=['release HOME','wait 80','expect help 0','expect tip 0','expect bpm 110']
    if i<15:commands+=[f'expect page {i}']
    if name=='song':commands+=['expect browse 0']
    if name=='grid':commands+=['expect bar 0','tap SEL','expect note 62']
    if name=='files':commands+=['tap SEL','tap SEL','expect bootSlot 0']
    if name=='home':commands+=['press HOME','spin SELECT 1','expect help 1','expect tip 1','release HOME','expect page 0','expect bpm 110','spin SELECT 1','expect bpm 111']
    script.write_text('\n'.join(commands)+'\n')
    result=subprocess.run([host,script,out],executable=host,stdout=subprocess.PIPE,text=True)
    assert not result.returncode,(name,result.stdout)
    with Image.open(out/f'{name}.png') as im:
        img=im.convert('RGB')
    assert img.size==(240,240)
    ink=ImageChops.difference(img,Image.new('RGB',img.size,img.getpixel((0,0))))
    l,t,r,b=ink.getbbox()
    assert l>=3 and r<=237 and t>0 and b<240,(name,l,t,r,b)
    sheet.paste(img,(4+248*(i%4),4+248*(i//4)))
    for tip in range(4):
        with Image.open(out/(name+(f'-{tip}' if tip else '')+'.png')) as frame:
            card=frame.convert('RGB').crop((94,76,232,151))
        cards.paste(card,(4+(i%2*4+tip)*146,4+i//2*83))
        inner=card.crop((0,3,138,55))
        l,_,r,_=ImageChops.difference(inner,Image.new('RGB',inner.size,inner.getpixel((0,0)))).getbbox()
        assert l>=4 and r<=134,(name,tip,l,r)
sheet.save(out/'review.png')
cards.save(out/'tips.png')
print('Hold and turn: 28 states, 112 cards. Wrap, release and editor isolation passed.')
