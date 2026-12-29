"""Two A4 faces: typeset controls and illustrated playing instructions."""
from io import BytesIO
import json
from pathlib import Path
from PIL import Image,ImageOps
from reportlab.lib.colors import HexColor
from reportlab.lib.pagesizes import A4
from reportlab.lib.utils import ImageReader
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen.canvas import Canvas

W,H=A4
ink='#1b0c1c';red='#9f124b';muted='#604251';paper='#fffaf6';ice='#91f9ec'

def sheet():
    version=json.loads(Path('release.json').read_text())['tag']
    for role,weight in [('book','Medium'),('bold','Bold')]:
        pdfmetrics.registerFont(TTFont(role,f'base/assets/fonts/BarlowSemiCondensed-{weight}.ttf'))
    doc=Canvas('docs/MBV-1.pdf',pagesize=A4,invariant=1,pageCompression=1)
    doc.setTitle(f'MBV-1 {version} • Panel and playing guide');doc.setAuthor('krachmaninoff')
    def rect(x,y,w,h,c):
        doc.setFillColor(HexColor(c));doc.rect(x,H-y-h,w,h,stroke=0,fill=1)
    def text(x,y,s,size=10,c=ink,font='book',limit=540):
        width=pdfmetrics.stringWidth(s,font,size)
        assert width<=limit and x+width<W-15,(s,width,limit)
        doc.setFillColor(HexColor(c));doc.setFont(font,size);doc.drawString(x,H-y,s)
    def header(page,title,plate):
        rect(0,0,W,H,paper)
        photo=ImageOps.fit(Image.open(plate+'.png').convert('L'),(1420,208),centering=(.5,.46))
        buf=BytesIO();ImageOps.colorize(photo,ink,'#8e1146','#531034').save(buf,'JPEG',quality=90)
        doc.drawImage(ImageReader(buf),0,H-87,W,87)
        text(27,30,f'MBV-1    /    {version}                                     M-VAVE  FM-1',10,ice,'bold')
        text(26,69,title,33,paper,'bold');text(516,65,f'0{page}    /    02',11,ice,'bold')
        rect(27,798,W-54,.7,red)
        text(27,817,'MBV-1    /    krachmaninoff',10,red,'bold')
        text(274,817,'F = first white key. Count white and black keys separately, left to right.',9,muted)
    def label(x,y,s):text(x,y,s,14,red,'bold')
    def screen(name,x,y,width):
        doc.drawImage('docs/screens/'+name+'.png',x,H-y-width,width,width)
    header(1,'the panel','offset')
    for i,(name,caption) in enumerate([('band','HOME / band'),('pads','LFO / drums'),('sequence','SEQ / band'),('record','REC / loop'),('pedals','FX / pedals')]):
        x=27+110*i;screen(name,x,102,100);text(x,215,caption,9,red,'bold')
    def column(x,title,entries):
        label(x,238,title);rect(x,245,261,.7,red)
        for i,(key,explanation) in enumerate(entries):
            y=260+i*21
            text(x,y,key,10,red,'bold');text(x+58,y,explanation,9.6,ink,limit=202)
    column(27,'A   /   Play and navigate',[
        ('MASTER','Overall volume. Start low before pressing PLAY.'),
        ('SELECT','Tempo on Band. Else browse the current page.'),
        ('ALGO','Lead, chords, guitar, bass, drone or drums.'),
        ('PRESET','Voice or kit. In FX: room. In Tapes: slot or demo.'),
        ('K1–K4','Edit the four values shown along the bottom.'),
        ('HOME','Return to Band. Tap on Band for Live scenes.'),
        ('PLAY','Start or stop. Stop also releases held voices.'),
        ('REC','One pass. Tap again to finish. SEL undoes.'),
        ('OCT− / +','Octave. In SEQ: bar. In FX: parallel split point.'),
        ('27 KEYS','Play notes or drums. White keys also edit steps.')])
    column(307,'B   /   Open a mode',[
        ('FX','Pedalboard. Tap again for pulse and echo.'),
        ('SEL','Context button: see the right column below.'),
        ('ENV','Voice. Tap again for bands, then instrument types.'),
        ('LFO','16 drum pads. Tap again for the film.'),
        ('EDIT','Browse cues. Press again to edit your pick.'),
        ('GLO','Mixer. Tap again for system and DSP readings.'),
        ('SAVE','White 1–4 load slots. White 5 browses demos.'),
        ('ARP','Hold keys to arpeggiate. Tap again to leave.'),
        ('SEQ','Loop scene. Toggle band grid / part detail.'),
        ('BOTH OCT','Panic: stop, clear tails and mute USB input.')])
    label(27,479,'C   /   What the knobs do on each page')
    rows=[('Band / Live / Film','Haze','Glide','Bloom','Burn','Next cue / Fill / Back'),
          ('Drum pads','Kit','Gain','Length','Swing','Mute kit'),('Band grid','Note / beat','Gate / hit','Length','Swing','Mute part'),
          ('Voice','Attack','Release','Tone','Level','Mute part'),('Shape','Colour','Air','Drift','Edge','Mute part'),
          ('Sleeves','Family','Voice','Tone','Level','Apply board¹'),('Sounds','Type','Sound','Attack','Tail','Apply and exit'),
          ('Drums: tune','Lane','Tune','Decay','Kit gain','Mute kit'),('Drums: shell','Model','Wire','Snap','Grit','Mute kit'),
          ('Drums: channel','Level','Tone','Pan','Send','Mute kit'),('Steps','Note / beat','Gate / hit','Length','Swing','Locks / cancel beat'),
          ('Step lock','Roll','Odds','Macro','Depth','Back to steps'),('Rack','Wet','Move','Rise','Mix','Bypass effect'),
          ('Space','Rate','Chop','Time','Regen','—'),('Arp','Direction','Rate','Gate','Octaves','Hold / resume cue'),
          ('Song: EDIT twice','Scene','Bars','Shift','Cue count','Queue / cancel'),('Mixer','Part level','Drum FX','USB in','Mix','Mute part'),
          ('System','Boot','Still','Colour','Loop','—'),('Tapes','Action','Slot / demo','—','—','Confirm twice')]
    for i,row in enumerate([('MODE','K1','K2','K3','K4','SEL BUTTON')]+rows):
        y=488+i*13.9
        if not i or i%2:rect(27,y,541,13.9,ink if not i else '#f7e6ea')
        for j,(x,s) in enumerate(zip((34,145,218,285,354,425),row)):
            text(x,y+11,s,9.6,paper if not i else red if not j else ink,'bold' if not i or not j else 'book')
    text(27,782,'¹ Sleeves 5–8 also change the global room, pulse and tape settings. On Voice, turn SELECT for Shape.',9.5,muted)
    doc.showPage()
    header(2,'play a take','wash')
    lessons=[('record','01   Record a loop',[
        'PLAY starts the band. Stop, SAVE → K1 Blank → SEL twice replaces edits with an empty loop.',
        'LFO for pads or ALGO for a part. REC counts four beats, or waits for the next bar if playing.',
        'Play one pass. It loops automatically. REC ends early; SEL undoes while shown.',
        'Stop, SAVE → K2 slot → SEL twice. Boot recalls the last saved or loaded slot.']),
        ('live','02   Play along',[
        'From Band press HOME. White 1–8 cue scenes A–H at the next bar.',
        '9–14 mute parts; 15 copies a scene and 16 pastes. SEL toggles the fill.',
        'Black 1–8 change voicing. Black 9 latches notes. PLAY stops a running take.',
        'To return to the timeline, press EDIT, turn SELECT and press SEL.']),
        ('locks','03   Build a break',[
        'LFO: white keys play the kit. SEQ opens the drum lanes. SELECT row, white keys toggle hits.',
        'Try kicks on 1, 5, 9, 13 and snares on 5, 13. OCT changes the 16-step page.',
        'K1 browses beats. SEQ replaces all drum lanes and locks; SEL cancels.',
        'For a roll: SEL, tap a snare step, set K1 roll and K2 odds. SEL exits.']),
        ('sequence','04   Write the band',[
        'From a pitched part, SEQ loops the scene. SELECT picks a row; SEL mutes it.',
        'Black 10 doubles a part up to 64 steps. Black 11 undoes one edit before leaving SEQ.',
        'Tap a white step to write or erase. Hold it: K1 pitch, K2 gate or hit strength.',
        'K3 length, K4 swing. SEQ zooms in. OCT changes bars. EDIT then SEL returns to the song.']),
        ('sleeves','05   Find a sound',[
        'On a pitched part press ENV twice. SELECT family, PRESET voice.',
        'Try Slowdive 6 or Curve 5. SEL applies the matching board.',
        'A third ENV opens guitar, bass, pad, drone, noise and lead. Twelve per type.',
        'On drums, tap ENV to cycle Tune, Shell and Channel. Play a pad to select it.']),
        ('parallel','06   Rewire the rack',[
        'FX: SELECT or white 1–6 picks a pedal. K1 wet, K2 move. SEL bypasses.',
        'White 9–14 inserts in slot 1–6. OCT splits pink and cyan paths. 0 is serial.',
        'White 15 forks a local board or discards it. White 16 resets order and split.',
        'PRESET: 40, 42, 45, 46, 47, 49, Focus, Strings. FX again edits pulse and echo.']),
        ('song','07   Arrange the set',[
        'EDIT: SELECT or white 1–8 browses. OCT pages. PLAY starts the pick if stopped.',
        'SEL queues for the next bar. Same pick cancels. EDIT again edits that cue.',
        'In edit: white 1–8 scene, 9–14 mute, 15 cut, 16 duplicate. K2 bars (0 holds).',
        'SAVE → white 1–4 for slots or 5 for demos. SELECT, SEL twice. Replaces unsaved edits.']),
        ('system','08   Set up the stage',[
        'GLO: K3 brings in USB audio. Disable host monitoring first. K4 blends FX.',
        'GLO again: boot 1 sound, 2 silent, 3 short, 4 skip. K2 reduces motion.',
        'K3 chooses film stock. K4 loops the song. Stop after a live load to remember its slot.',
        'DSP marks heavy load. If sound runs away, press both OCT buttons together.'])]
    for i,(name,title,lines) in enumerate(lessons):
        top=101+i*86.5
        screen(name,27,top,76)
        rect(117,top,451,.6,red);label(117,top+16,title)
        for k,line in enumerate(lines):text(117,top+31+k*13.4,line,10.6,ink,limit=448)
    doc.showPage();doc.save()
    import pymupdf
    with pymupdf.open('docs/MBV-1.pdf') as pdf:
        assert len(pdf)==2
        for i,page in enumerate(pdf):
            assert len(page.get_images())>=6
            page.get_pixmap(matrix=pymupdf.Matrix(1.25,1.25)).save(f'build/guide-{i+1}.png')
        front=pdf[0].get_text()
        assert all(key in front for key in 'MASTER SELECT ALGO PRESET K1 K2 K3 K4 OCT HOME PLAY REC ENV FX SEQ ARP LFO SEL EDIT GLO SAVE'.split())
    print('Two A4 faces • 13 screenshots • selectable text')
