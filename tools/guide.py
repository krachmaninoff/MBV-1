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
        text(274,817,'The keyboard always plays. SELECT turns the dial; SEL presses it.',9,muted)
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
        ('PRESET','Voice or kit. In FX: pedal type. In Tapes: song.'),
        ('K1–K4','Edit the four values shown along the bottom.'),
        ('HOME','Go home. Tap again for Live. Hold for help.'),
        ('PLAY','Start or stop. Stop also releases held voices.'),
        ('REC','One pass. Tap again to finish. SEL undoes.'),
        ('OCT− / +','Mix / Live: fill / solo. SEQ: bar. FX: split.'),
        ('27 KEYS','Notes, drum hits or held arpeggios on every page.')])
    column(307,'B   /   Open a mode',[
        ('FX','Pedalboard. Tap again for pulse and echo.'),
        ('SEL','Context button: see the right column below.'),
        ('ENV','Voice. Tap again for bands, then instrument types.'),
        ('LFO','16 drum pads. Tap again for the film.'),
        ('EDIT','Edit cues directly. Tap again for scenes.'),
        ('GLO','Mixer. Tap again for system and DSP readings.'),
        ('SAVE','K1 action, SELECT slot or demo. SEL twice.'),
        ('ARP','Hold keys to arpeggiate. Tap again to leave.'),
        ('SEQ','Loop scene. Toggle band grid / part detail.'),
        ('BOTH OCT','Panic: stop, clear tails and mute USB input.')])
    label(27,479,'C   /   What the knobs do on each page')
    rows=[('Band / Live / Film','Haze','Glide','Bloom','Burn','Next cue / Action / Back'),
          ('Drum pads','Kit','Gain','Length','Reverb','Mute kit'),('Band grid','Note / beat','Gate / hit','Length','Swing','Toggle / action'),
          ('Voice','Attack','Release','Tone','Level','Mute part'),('Shape','Colour','Air','Drift','Edge','Mute part'),
          ('Sleeves','Family','Voice','Tone','Level','Apply board¹'),('Sounds','Type','Sound','Attack','Tail','Apply and exit'),
          ('Drums: tune','Lane','Tune','Decay','Kit gain','Mute kit'),('Drums: shell','Model','Wire','Snap','Grit','Mute kit'),
          ('Drums: channel','Level','Tone','Pan','Send','Mute kit'),('Drums: reverb','Plate / Hall','Decay','Tone','Mix','Mute kit'),
          ('Steps','Note / beat','Gate / hit','Length','Swing','Toggle / cancel beat'),
          ('Step lock','Roll','Odds','Macro','Depth','Back to steps'),('Rack','Wet','Move','Rise','Mix','Apply ALGO action'),
          ('Space','Trem rate','Depth','Echo','Regen','—'),('Arp','Direction','Rate','Gate','Octaves','Hold / resume cue'),
          ('Song: EDIT','Scene','Bars','Shift','Cue count','Apply PRESET action'),('Mixer','Part level','FX send','USB in','FX mix','Mute part'),
          ('System','Boot','Still','Colour','Loop','—'),('Tapes','Action','Slot / demo','—','—','Confirm twice')]
    for i,row in enumerate([('MODE','K1','K2','K3','K4','SEL BUTTON')]+rows):
        y=488+i*13.2
        if not i or i%2:rect(27,y,541,13.2,ink if not i else '#f7e6ea')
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
        ('mixer','02   Hear one part',[
        'GLO opens the mixer. ALGO picks a part. K1 sets its level. SEL mutes or unmutes.',
        'OCT+ solos that part. Turn ALGO to compare. OCT+ restores the previous mix.',
        'OCT− cues a fill on the next final beat. Press again to cancel.',
        'From Home tap HOME for Live. SELECT a scene, SEL launches it on the next bar.']),
        ('locks','03   Build a break',[
        'LFO: K1 picks a kit, K2 kit level, K4 reverb. Kit changes keep your pad edits.',
        'SEQ: PRESET lane, SELECT step, SEL toggles a hit. OCT changes the 16-step page.',
        'K1 browses beats. SEQ replaces all drum lanes and locks; SEL cancels.',
        'For a roll: on the band grid choose PRESET Locks, SEL. K1 roll, K2 odds. SEL exits.']),
        ('sequence','04   Write the band',[
        'SEQ loops the scene. ALGO part, SELECT step. SEL adds or removes an event.',
        'On the band grid, PRESET chooses Toggle, Double, Undo, Locks or Mute. SEL applies.',
        'K1 pitch, K2 gate or strength, K3 length, K4 swing. OCT changes bars.',
        'White lights show steps. Bright: cursor or playhead. A lit OCT points to the playing bar.']),
        ('sleeves','05   Find a sound',[
        'Home: ALGO part, PRESET sound. Press ENV for attack, release, tone and level.',
        'OCT− opens bands. SELECT family, PRESET voice, SEL applies the matching board.',
        'ENV → OCT+ opens instrument types. SELECT type, PRESET voice, SEL accepts.',
        'Drums: ENV → OCT+ opens reverb. OCT− returns to Tune. K1 picks the lane.']),
        ('parallel','06   Rewire the rack',[
        'One board. Press GLO, turn ALGO to a part. K2 sends it to FX. K4 blends the rack.',
        'Press FX, turn ALGO fully right, press SEL for just that part. Repeat to restore sends.',
        'SELECT slot, PRESET effect, K1 wet, K2 move. ALGO picks an action; SEL applies it.',
        'OCT+ three times from serial splits 3 + 3. FX again opens pulse and echo.']),
        ('song','07   Arrange the set',[
        'EDIT: SELECT cue. K1 scene, K2 bars, K3 transpose, K4 count. EDIT changes view.',
        'SEL queues the cue for the next bar. Same pick cancels. PLAY starts a stopped pick.',
        'PRESET shows actions such as duplicate, fill and hold. SEL applies. Confirm deletion.',
        'SAVE: choose Load or Demo with K1. SELECT, SEL twice. Replaces unsaved edits.']),
        ('system','08   Set up the stage',[
        'GLO: ALGO part, K1 level, K2 FX send, K3 USB in, K4 mix. Disable host monitoring first.',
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
