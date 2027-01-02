"""Two landscape A4 faces: hardware and tasks. Points from the top left."""
from io import BytesIO
import math
import re

from PIL import Image, ImageChops, ImageFilter, ImageOps
from reportlab.lib.colors import HexColor
from reportlab.lib.pagesizes import A4, landscape
from reportlab.lib.utils import ImageReader
from reportlab.pdfbase.pdfmetrics import stringWidth

SIZE = landscape(A4)
BLACK, CREAM, ICE, ROSE = '#000000', '#fff5e3', '#91fff2', '#ff739f'
SILVER, RULE, CAP = '#e5dbe2', '#583444', '#36101f'
BUTTONS = 'FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT− OCT+'.split()
KNOBS = 'MASTER SELECT PRESET ALGO K1 K2 K3 K4'.split()

# Each route starts on Home. The last field is what one SEL press does on entry.
SECTIONS = {
    'perform': (
        ('Live', ('HOME',), 'Turn SELECT to a scene.', 'Launch / cancel'),
        ('Arp', ('ARP',), 'Hold a chord. Tap ARP to exit.', 'Hold / resume cue'),
        ('Drum pads', ('LFO',), 'Tap ENV to edit a pad.', 'Mute / unmute kit'),
    ),
    'sound': (
        ('Voice', ('ENV',), 'Turn SELECT for Shape.', 'Mute / unmute part'),
        ('Sleeves', ('ENV', 'ENV'), 'Tap HOME for voice alone.', 'Add pedals & macros'),
        ('Sounds', ('ENV', 'OCT+'), 'Turn PRESET to hear a sound.', 'Accept and exit'),
    ),
    'write': (
        ('SEQ: notes', ('SEQ',), 'Turn SELECT to a step.', 'Add / erase note'),
        ('SEQ: drums', ('LFO', 'SEQ'), 'PRESET: lane. SELECT: step.', 'Add / erase hit'),
        ('Song', ('EDIT',), 'Turn SELECT to a cue.', 'Select / queue cue'),
    ),
    'effects': (
        ('Rack', ('FX',), 'SELECT: slot. PRESET: effect.', 'Bypass / enable'),
        ('Space', ('FX', 'FX'), 'Tap FX to return to Rack.', 'Unused'),
        ('Reverb', ('LFO', 'ENV', 'OCT+'), 'Turn K1 for Plate or Hall.', 'Mute / unmute kit'),
    ),
    'setup': (
        ('Mixer', ('GLO',), 'Turn ALGO to a part.', 'Mute / unmute part'),
        ('Files', ('SAVE',), 'Set K1 to Save. Pick slot: K2.', 'Review, then confirm'),
        ('System', ('GLO', 'GLO'), 'Set K2 to 1 to stop motion.', 'Unused'),
    ),
}
GROUPS = tuple(tuple((page,keys,tip) for page,keys,tip,_ in group) for group in SECTIONS.values())


def exposure():
    """Use the original guitar plate in the header, fading into the black paper."""
    with Image.open('offset.png') as source:
        plate = ImageOps.fit(source.convert('L'), (2520, 214), centering=(.5, .37))
    blur = plate.filter(ImageFilter.GaussianBlur(7))
    image = ImageOps.colorize(Image.blend(plate, blur, .38), '#100314', '#e81259', '#690634')
    blue = ImageOps.colorize(ImageChops.offset(blur, 19, -6), '#110517', '#ff3370').getchannel(2)
    image = Image.merge('RGB', (image.getchannel(0), image.getchannel(1), blue))
    shade = Image.new('L', (2520, 1))
    shade.putdata([int(164*(abs(x-1260)/1260)**1.35) for x in range(2520)])
    fade = Image.new('L', (1, 214))
    fade.putdata([max(0, 255-(213-y)*6) for y in range(214)])
    image.paste(BLACK, (0,0,*image.size), ImageChops.lighter(shade.resize(image.size),fade.resize(image.size)))
    stream=BytesIO()
    image.save(stream,'JPEG',quality=95,subsampling=0)
    return ImageReader(stream)


def draw(doc, version, manual_rows):
    w,h=SIZE
    left=24
    right=w-left
    middle=w/2
    doc.setTitle(f'MBV-1 {version} • FM-1 control map')
    doc.setAuthor('krachmaninoff')
    doc.setLineCap(1)

    def rect(x,y,width,height,fill,stroke=None,r=0,pen=.75):
        doc.setFillColor(HexColor(fill));doc.setLineWidth(pen)
        if stroke:doc.setStrokeColor(HexColor(stroke))
        doc.roundRect(x,h-y-height,width,height,r,stroke=bool(stroke),fill=1)

    def line(x,y,x2,y2,colour=RULE,pen=.65):
        doc.setStrokeColor(HexColor(colour));doc.setLineWidth(pen)
        doc.line(x,h-y,x2,h-y2)

    def text(x,y,s,size=11.5,colour=CREAM,bold=False,limit=400,align='left'):
        font='bold' if bold else 'book'
        width=stringWidth(s,font,size)
        start=x-{'left':0,'centre':width/2,'right':width}[align]
        assert width<=limit and 16<=start and start+width<=w-16,(s,width,limit)
        doc.setFillColor(HexColor(colour));doc.setFont(font,size)
        doc.drawString(start,h-y,s)
        return width

    def centre(x,y,s,size=11.5,colour=CREAM,limit=400,bold=True):
        return text(x,y,s,size,colour,bold,limit,'centre')

    def cap(cx,cy,name,width=34,height=13,sz=10):
        assert name in BUTTONS
        rect(cx-width/2,cy-height/2,width,height,CAP,ROSE,2.7)
        centre(cx,cy+sz*.34,name,sz,CREAM,width-3)

    def dial(cx,cy,r):
        rect(cx-r,cy-r,2*r,2*r,ICE,r=r)
        line(cx,cy,cx+.39*r,cy-.77*r,BLACK,max(1.3,r*.2))

    def phrase(x,y,s,limit,sz=11.4):
        # A fixed baseline, no inline boxes to disrupt the line of text.
        pen=x
        for token in re.split(r'(OCT[−+]|\b[A-Z][A-Z0-9]+\b)',s):
            if not token:continue
            colour=ICE if token in KNOBS else ROSE if token in BUTTONS else SILVER
            pen+=text(pen,y,token,sz,colour,colour!=SILVER)
        assert pen-x<=limit,(s,pen-x,limit)

    def route(cx,cy,keys):
        for i,key in enumerate(keys):
            x=cx+i*44
            if i:
                line(x-24,cy-2.4,x-21.5,cy,SILVER,1.1)
                line(x-24,cy+2.4,x-21.5,cy,SILVER,1.1)
            cap(x,cy,key)

    art=exposure()
    def header(page,title):
        doc.bookmarkPage(title);doc.addOutlineEntry(title,title)
        doc.setLineCap(1);rect(0,0,w,h,BLACK)
        doc.drawImage(art,0,h-71,w,71)
        for dx,dy,col in [(-1.6,.6,ICE),(1.6,-.6,ROSE),(0,0,CREAM)]:
            text(left+dx,47+dy,'mbv-1',46,col,True)
        text(156,26,'M-VAVE FM-1    /    '+version,11.5,ICE,True)
        text(156,48,f'0{page}    /    {title}',20,CREAM,True)
        text(right,30,'HOLD HOME ON ANY PAGE FOR HELP',16,CREAM,True,align='right')
        text(right,49,'Turn SELECT for tips. Release HOME to edit.',12.5,ICE,align='right')

    def box(x,y,width,height,colour,title,*lines):
        rect(x,y,width,height,'#100b11',RULE,5)
        line(x+1,y+7,x+1,y+height-7,colour,2)
        text(x+11,y+18,title,12.5,colour,True,width-18)
        for i,s in enumerate(lines):text(x+11,y+35+i*14,s,11.4,CREAM,False,width-18)

    def leader(colour,*points):
        for a,b in zip(points,points[1:]):line(*a,*b,colour,.85)
        x,y=points[-1];rect(x-2,y-2,4,4,colour,r=2)

    header(1,'the panel')

    # All three blocks use the same top, bottom and vertical centre. Keep the
    # instrument on the page centreline, as in the firmware's held panel.
    top=142
    panel_w=464
    px=middle-panel_w/2
    side=px-left-19
    end=px+panel_w
    rect(px,top,panel_w,290,'#0e090f','#bd98ab',11,1.05)
    for sx in (px+9,px+panel_w-9):
        for sy in (top+9,top+281):
            rect(sx-2,sy-2,4,4,BLACK,'#957385',2,.6)
            line(sx-1,sy+1,sx+1,sy-1,'#957385',.6)
    rect(px+132,top+17,122,122,BLACK,'#84445f',4)
    doc.drawImage('docs/screens/band.png',px+136,h-top-135,114,114)
    centre(px+193,top+153,'M-VAVE   FM-1',10,SILVER)
    knobs=['Volume','Tempo','Sound','Part','Haze','Glide','Bloom','Burn']
    positions=(41,98,41,98,291,340,389,438)
    for i,name in enumerate(KNOBS):
        x=px+positions[i];y=top+(92 if i in (2,3) else 39)
        centre(x,y-17,name,9.5,ICE,48)
        for a in range(-135,136,45):
            dx,dy=math.sin(math.radians(a)),-math.cos(math.radians(a))
            line(x+13*dx,y+13*dy,x+15*dx,y+15*dy,ICE,.6)
        dial(x,y,10.8)
        centre(x,y+21,knobs[i],9.8,CREAM,48,False)
    buttons=('Rack','Next cue','Voice','Pads','Song','Mixer','Live','Files','Arp','Steps','Stop','Record','Down','Up')
    for i,(name,job) in enumerate(zip(BUTTONS,buttons,strict=True)):
        if i<12:x,y=px+284+32*(i%6),top+89+39*(i//6)
        else:x,y=px+41+57*(i-12),top+136
        cap(x,y,name,28 if i<12 else 37,15,9)
        centre(x,y+18,job,8.9,CREAM,32,False)

    rect(px+13,top+168,438,101,BLACK,'#79576b',6)
    for i in range(16):
        x=px+29.5+27*i
        rect(x-10.5,top+205,21,55,CREAM,r=10.5)
        centre(x,top+250,'FGABCDE'[i%7],10,BLACK)
        if i%7 not in (2,6) and i<15:
            rect(x+3.5,top+176,20,23,'#2d1a2c','#c09aa9',10)
    centre(middle,top+282,'M  B  V  -  1',9,ROSE)
    rx=end+19
    box(px,78,224,45,ICE,'SELECT   /   turn the knob','Set tempo on Home. Pick steps in SEQ.')
    box(px+240,78,224,45,ICE,'K1–K4   /   turn the four knobs','Follow the four values from left to right.')
    leader(ICE,(px+98,123),(px+98,top+11))
    leader(ICE,(px+364,123),(px+364,top+10))
    line(px+284,top+10,px+444,top+10,ICE)
    box(left,142,side,82,ICE,'MASTER','Set the output level.','Start low before you','press PLAY.')
    leader(ICE,(left+side,181),(px+21,181))
    box(left,246,side,82,ICE,'ALGO & PRESET','On Home, turn ALGO','to choose a part. Turn','PRESET for its sound.')
    leader(ICE,(left+side,287),(px-10,287),(px-10,234),(px+21,234))
    box(left,350,side,82,ROSE,'OCT− & OCT+','Change octave on Home','or bar in SEQ. In Mixer','or Live: OCT− for fill,','OCT+ for solo.')
    leader(ROSE,(left+side,391),(px-4,391),(px-4,278),(px+16,278))
    box(rx,142,side,82,ROSE,'SEL   /   tap the button','Home: next song cue.','Mixer: mute or unmute.','SEQ: add or erase a note.','Rack: bypass a pedal.')
    leader(ROSE,(rx,181),(end+9,181),(end+9,top+70),(px+316,top+70),(px+316,top+78))
    box(rx,246,side,82,ROSE,'PLAY & REC','PLAY starts or stops.','From stop, tap REC.','Wait four clicks, then','play one pass.')
    leader(ROSE,(rx,287),(end+10,287),(end+10,top+128),(end-3,top+128))
    box(rx,350,side,82,ROSE,'HOME','Tap to go back. Tap','again to open Live.','Hold for the panel map.','Turn SELECT for tips.')
    leader(ROSE,(rx,391),(end+5,391),(end+5,top+158),(px+284,top+158),(px+284,top+151))
    box(px,452,224,63,CREAM,'27 keys   /   musical input','Play notes on any page. In ARP, hold a','chord to hear it one note at a time.')
    box(px+240,452,224,63,CREAM,'16 white keys   /   drum pads','Tap LFO. Start at the left: kick, snare, hat.','The black keys play softer hits.')
    leader(CREAM,(px+110.5,452),(px+110.5,top+262))
    leader(CREAM,(px+353.5,452),(px+353.5,top+262))
    line(left,535,right,535,ROSE)
    phrase(left,554,'Home has no SEL label. Tap SEL to advance a song at the next bar. In a loop, tap EDIT, then SEL to return to the song.',786,12.2)
    phrase(left,575,'Panic: press both OCT buttons together to stop sound.',360,12.2)
    text(right,575,'02   /   Find your page and check what SEL does.',12.2,ICE,True,align='right')
    doc.showPage()
    header(2,'tasks & controls')

    # One grid, no per-row offsets. Each group has exactly three destinations.
    page_x=93; keys_x=164; task_x=294; sel_x=449; dial_x=559
    pitch=(right-dial_x)/4
    dial_centres=[dial_x+pitch*(i+.5) for i in range(4)]
    text(left,92,'Start on Home',16,CREAM,True,140)
    route(keys_x+17,87,('LFO','SEQ'))
    text(task_x,92,'Tap LFO, release it, then tap SEQ.',12,CREAM,limit=250)
    dial(dial_x+6,87,6);text(dial_x+19,92,'Turn a knob',12,ICE,True)
    cap(dial_x+140,87,'SEL');text(dial_x+166,92,'Tap a button',12,ROSE,True)
    phrase(left,114,'Turn ALGO to choose a part. Voice, Sleeves, Sounds and SEQ notes need a pitched part.',530,12)
    phrase(dial_x,114,'Stop playback before saving.',253,12)
    rect(left,127,right-left,23,'#26121e')
    for x,s in [(left,'GROUP'),(page_x,'PAGE'),(keys_x,'TAP IN ORDER'),(task_x,'TRY THIS'),(sel_x,'SEL BUTTON')]:
        text(x,142,s,11,ROSE if x in (keys_x,sel_x) else CREAM,True)
    for i,x in enumerate(dial_centres):
        centre(x,142,'K'+str(i+1),12,ICE)
    jobs={name:values[:4] for name,*values in manual_rows}
    for section,(title,entries) in enumerate(SECTIONS.items()):
        y=150+section*76
        if section:line(left,y,right,y)
        text(left,y+42,title,15,ROSE,True,68)
        for n,(page,keys,tip,sel) in enumerate(entries):
            cy=y+38+(n-1)*23
            text(page_x,cy+4,page,12.6,CREAM,True,keys_x-page_x-6)
            route(keys_x+17,cy,keys)
            phrase(task_x,cy+4,tip,sel_x-task_x-5,11.3)
            text(sel_x,cy+4,sel,11.2,ROSE if sel!='Unused' else SILVER,True,dial_x-sel_x)
            for x,label in zip(dial_centres,jobs[page],strict=True):
                centre(x,cy+4,'Slot/demo' if label=='Slot or demo' else label,11.8,CREAM,pitch-5,False)
    line(left,530,right,530,ROSE)
    phrase(left,551,'Mixer or Live: tap OCT− for a fill. Tap OCT+ to solo.',277)
    phrase(left,570,'Tap OCT+ again to restore the previous mix.',277)
    phrase(task_x,551,'In a menu, SEL runs the highlighted command.',250)
    phrase(task_x,570,'During a take, SEL cancels or undoes it.',250)
    phrase(dial_x,551,'Stop before saving. Tap SEL once to review.',253)
    phrase(dial_x,570,'Check the slot. Tap SEL to write or HOME to exit.',253)
    doc.showPage();doc.save()
