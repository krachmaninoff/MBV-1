"""Illustrated A4 manual. The opening spread also works as a standalone quick start."""
from io import BytesIO
import json, math, re
from pathlib import Path
from reportlab.lib.colors import HexColor
from reportlab.lib.pagesizes import A4
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen.canvas import Canvas
if __package__:
    from . import control_map
else:
    import control_map

W,H=A4
INK,RED,GREY,WHITE,ICE=control_map.CREAM,control_map.ROSE,control_map.SILVER,control_map.BLACK,control_map.ICE
PINK='#29101f'; TEAL=ICE; MINT='#0c2426'; RULE=control_map.RULE
PAGES=20
LEFT=27; SPAN=W-2*LEFT
BUTTONS='FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC'.split()
BASE=['Rack','Next cue','Voice','Drums','Song','Mixer','Live','Files','Arp','Steps','Start','Record']

def sheet(quick=False):
    import pymupdf
    Path('build').mkdir(exist_ok=True)
    version=json.loads(Path('release.json').read_text())['tag']
    for role,weight in [('book','Medium'),('bold','Bold')]:
        pdfmetrics.registerFont(TTFont(role,f'base/assets/fonts/BarlowSemiCondensed-{weight}.ttf'))
    output=Path('docs/MBV-1-quick-start.pdf' if quick else 'docs/MBV-1.pdf')
    count=2 if quick else PAGES
    buf=BytesIO()
    doc=Canvas(buf,pagesize=A4,invariant=1,pageCompression=1)
    doc.setTitle(f'MBV-1 {version} • '+('Quick start' if quick else 'Playing manual'));doc.setAuthor('krachmaninoff')
    banner=control_map.exposure()
    def rect(x,y,w,h,fill,stroke=None,r=0,pen=.8):
        doc.setFillColor(HexColor(fill));doc.setLineWidth(pen)
        if stroke:doc.setStrokeColor(HexColor(stroke))
        doc.roundRect(x,H-y-h,w,h,r,stroke=bool(stroke),fill=1)
    def line(x,y,x2,y2,c=INK,pen=.8):
        doc.setStrokeColor(HexColor(c));doc.setLineWidth(pen);doc.line(x,H-y,x2,H-y2)
    def text(x,y,s,size=11,c=INK,font='book',limit=SPAN,align='left'):
        width=pdfmetrics.stringWidth(s,font,size)
        if align=='center':x-=width/2
        if align=='right':x-=width
        assert width<=limit and 16<=x and x+width<W-16,(s,width,limit,x)
        doc.setFont(font,size)
        if c==INK and font=='book':
            for token in re.split(r'(OCT[−+]|\b[A-Z][A-Z0-9]+\b)',s):
                if not token:continue
                tone=ICE if token in control_map.KNOBS else RED if token in control_map.BUTTONS else c
                doc.setFillColor(HexColor(tone));doc.drawString(x,H-y,token)
                x+=pdfmetrics.stringWidth(token,font,size)
        else:
            doc.setFillColor(HexColor(c));doc.drawString(x,H-y,s)
    def center(x,y,s,sz=10,c=INK,limit=SPAN,font='bold'):
        text(x,y,s,sz,c,font,limit,'center')
    def screen(name,x,y,width):
        path=Path('docs' if name.startswith('help-') else 'docs/screens')/(name+'.png')
        doc.drawImage(str(path),x,H-y-width,width,width)
    def header(page,title):
        if page>1:doc.showPage()
        doc.bookmarkPage(str(page));doc.addOutlineEntry(f'{page:02}   {title}',str(page))
        rect(0,0,W,H,WHITE)
        doc.drawImage(banner,0,H-87,W,87)
        for dx,col in [(-1,ICE),(1,RED),(0,INK)]:text(27+dx,39,'mbv-1',31,col,'bold')
        text(117,25,'M-VAVE FM-1    /    '+version,10,ICE,'bold')
        text(117,39,'QUICK START' if quick else 'PLAYING MANUAL',10,INK,'bold')
        text(26,71,title,27,INK,'bold',475)
        text(W-27,38,f'{page:02}    /    {count:02}',12,ICE,'bold',60,'right')
        line(LEFT,798,W-LEFT,798,RED)
        text(LEFT,817,'MBV-1    /    '+('krachmaninoff' if quick else 'CONTENTS'),10,RED,'bold')
        if not quick and page>1:doc.linkRect('','1',(27,15,142,40),relative=0,thickness=0)
        text(W-27,817,'Hold HOME. Turn SELECT for tips. Release HOME to edit.',10.5,GREY,'book',362,'right')
    def heading(y,s):text(LEFT,y,s,15,RED,'bold')
    def number(x,y,n):
        rect(x,y-11,14,14,RED,r=7);center(x+7,y-1,str(n),9,WHITE)
    def steps(y,lines,spacing=22,x=LEFT,width=SPAN):
        for i,s in enumerate(lines):
            yy=y+spacing*i;number(x,yy,i+1);text(x+21,yy,s,11.5,limit=width-21)
    def note(y,label,lines):
        rect(LEFT,y,SPAN,32+15*len(lines),MINT);rect(LEFT,y,3,32+15*len(lines),TEAL)
        text(39,y+16,label,10,TEAL,'bold')
        for i,s in enumerate(lines):text(39,y+32+i*15,s,11,limit=SPAN-24)
    def table(y,columns,rows,widths,pitch=20):
        assert sum(widths)==541
        for i,row in enumerate([columns,*rows]):
            assert len(row)==len(columns)
            if not i or i%2:rect(LEFT,y,SPAN,pitch,'#391126' if not i else '#160e16')
            x=LEFT
            for j,(s,w) in enumerate(zip(row,widths)):
                text(x+6,y+pitch/2+3.6,s,10.5,ICE if not i else RED if not j else INK,
                     'bold' if not i or not j else 'book',w-10)
                x+=w
            y+=pitch
    def knobs(y,rows):
        table(y,['PAGE','K1','K2','K3','K4'],rows,[110,108,108,108,107])

    def panel(top,shot,turns,octaves,changes,active,full=False):
        # Match the FM-1 geometry used by web/index.html. Diagrams retain
        # printed names and positions; only the second line changes by page.
        height=317 if full else 178
        rect(LEFT,top,SPAN,height,'#0e090f','#bd98ab',13,1.05)
        def screw(x,y):
            rect(x-2.1,y-2.1,4.2,4.2,WHITE,GREY,2.1,.55);line(x-1,y-1,x+1,y+1,GREY,.6)
        for x in (37,W-37):
            screw(x,top+10);screw(x,top+height-10)
        rect(182,top+16,137,137,WHITE,'#84445f',5)
        screen(shot,187,top+21,127)
        center(250.5,top+166,'M-VAVE   FM-1',8.5,GREY)
        names=('MASTER','SELECT','PRESET','ALGO','K1','K2','K3','K4')
        for i,(name,job) in enumerate(zip(names,('Volume',*turns))):
            x=(76,139,76,139,365,424,483,542)[i];y=top+(105 if i in (2,3) else 42)
            center(x,y-22,name,10,ICE,56)
            for t in range(-135,136,45):
                a=math.radians(t);dx,dy=math.sin(a),-math.cos(a)
                line(x+16*dx,y+16*dy,x+19*dx,y+19*dy,ICE,.85)
            rect(x-13.8,y-13.8,27.6,27.6,ICE,r=13.8)
            line(x+5,y-10,x,y-2,WHITE,2.6)
            center(x,y+26,job,10,INK,57)
        def button(x,y,w,key,job):
            hot=key in active
            rect(x-w/2,y,w,19,RED if hot else control_map.CAP,RED,3.8,.8)
            center(x,y+13,key,9.3,WHITE if hot else INK,w-2)
            center(x,y+30,job,9.1,RED if hot else GREY,w+4)
        for i,(key,job) in enumerate(zip(BUTTONS,BASE)):
            button(352+39*(i%6),top+84+43*(i//6),33,key,changes.get(key,job))
        for x,key,job in zip((76,139),('OCT−','OCT+'),octaves):button(x,top+137,45,key,job)
        if full:
            rect(45,top+188,505,107,WHITE,'#79576b',7)
            # 27 musical keys start on F: groups of 3, 2, 3, 2, 1 black keys.
            for i in range(16):
                x=61+31.5*i
                rect(x-11,top+230,22,57,INK,r=11)
                center(x,top+276,'FGABCDE'[i%7],9.5,WHITE)
                if i%7 not in (2,6) and i<15:rect(x+5.25,top+196,21,28,'#2d1a2c','#c09aa9',10.5)
            center(W/2,top+309,'27 PLAYING KEYS     /     NOTES, DRUM HITS OR ARPEGGIOS',9,GREY)

    def overlay(page,title,entry,shot,turns,octaves,changes,active):
        header(page,title)
        text(LEFT,108,entry,11.4,RED,'bold')
        panel(121,shot,turns,octaves,{'HOME':'Home',**changes},active)

    header(1,'start with the band')
    text(LEFT,109,'HOME    /    BAND',12,RED,'bold')
    text(W-LEFT,109,'Cyan circles: turn a knob. Pink rectangles: tap one button at a time.',11,GREY,'book',408,'right')
    macros=('Haze','Glide','Bloom','Burn')
    pitch=('Down','Up')
    panel(122,'band',('Tempo','Sound','Part',*macros),pitch,{'PLAY':'Stop'},['HOME','SEL'],True)
    text(27,463,'Turn SELECT',15,ICE,'bold');text(302,463,'Tap SEL',15,RED,'bold')
    text(27,482,'The knob beside MASTER sets tempo on Home.',11.6,limit=260)
    text(27,498,'In SEQ it moves the cursor. In FX it picks a slot.',11.6,limit=260)
    text(302,482,'The button between FX and ENV changes jobs.',11.6,limit=264)
    text(302,498,'Home: next song cue. Mixer: mute or unmute.',11.6,limit=264)
    line(27,511,568,511,RULE)
    heading(533,'Hear just the guitar, then bring the band back')
    text(27,553,'Start on Home with a song. Turn MASTER down, tap PLAY, then raise MASTER slowly. Follow 1–4 in order.',11.4)
    for i,(verb,key,job) in enumerate([('PRESS','GLO','Open the mixer'),('TURN','ALGO','Choose guitar'),('PRESS','OCT+','Solo the guitar'),('PRESS','OCT+','Bring the band back')]):
        x=27+137*i;rect(x,565,130,56,MINT if i==1 else PINK);number(x+8,582,i+1)
        text(x+29,582,verb,9,TEAL if i==1 else RED,'bold');text(x+29,598,key,15,INK,'bold')
        text(x+8,614,job,10.5,INK,'book',115)
    text(27,642,'TAP',10.7,RED,'bold');text(108,642,'Press and release. “Twice” means two taps. OCT+ is one button.',11.3)
    text(27,660,'HOLD',10.7,RED,'bold');text(108,660,'Hold HOME to check SEL. Keep holding and turn SELECT for tips. Release HOME to edit.',11.3)
    text(27,678,'TOGETHER',10.7,RED,'bold');text(108,678,'Panic: press OCT− and OCT+ together to stop sound and mute USB input.',11.3)
    rect(27,693,SPAN,94,'#180d19')
    if quick:
        screen('help-mixer',34,700,80)
        text(128,715,'WHAT WOULD SEL DO RIGHT NOW?',11,ICE,'bold')
        text(128,736,'Hold HOME. The first card in the middle says “mute guitar” in this example.',11.6)
        text(128,754,'Release HOME, then tap SEL to mute guitar. Tap SEL again to unmute.',11.6)
        text(128,772,'Tap HOME to return to the band. Tap it again to open Live.',11.6)
    else:
        chapters=['First session','Voice & sleeves','Drum room','Sequencer','Live & song','Mixer','Pedalboard','Textures','Files & setup','First loop','Knob index','SEL explained','Steps & takes','Scenes & cues','Pedal options','Parts & kits','MIDI & USB','Browser & system','Troubleshooting']
        for i,s in enumerate(chapters):
            x=38+(i//5)*132;y=710+17*(i%5)
            text(x,y,f'{i+2:02}',10,ICE,'bold');text(x+18,y,s,10.7,INK,'bold',112)
            doc.linkRect('',str(i+2),(x,H-y-3,x+128,H-y+11),relative=0,thickness=0)

    header(2,'your first session')
    lessons=[('help-mixer','Check what SEL will do',[
        'In Mixer, turn ALGO to guitar. Hold HOME. The first card says mute guitar or unmute guitar.',
        'Keep holding HOME. Turn SELECT for three tips. Release HOME. Tap SEL to mute or unmute.',
        'Tap SEL again to restore the previous mute. Tap HOME to return to the band.']),
        ('record','Record one pass',[
        'On Home, turn ALGO to a part. Tap REC. Wait four clicks from stop or the next bar if running.',
        'Play a phrase. The loop repeats at the part length. Tap REC while writing to finish early.',
        'Want another try? Tap SEL while Undo is visible. Tap PLAY to stop. Save with step 08.']),
        ('drums','Add a snare hit',[
        'From Home, tap LFO, release it, then tap SEQ. The drum lanes appear.',
        'Turn PRESET to snare. Turn SELECT to an empty step. Press SEL to add the hit.',
        'Turn K2 to change its strength. Press SEL again to erase it. K1 browses whole beats.']),
        ('sequence','Make a different second bar',[
        'On Home, turn ALGO to a pitched part with 16 steps. Press SEQ.',
        'Turn PRESET to Double. Press SEL. The cursor moves to the copy.',
        'Turn SELECT to a note. Turn K1 to change pitch. Pressing SEL here erases the note.']),
        ('sleeves','Try a different instrument',[
        'On Home, choose guitar with ALGO. Press ENV. Release it. Press OCT− for Sleeves.',
        'Turn SELECT for a family, then PRESET for a voice. Play the keys as you browse.',
        'Press HOME to keep the voice alone. Press SEL instead to also apply its rig.']),
        ('parallel','Rewire the rack',[
        'Press FX. Turn SELECT to a slot. Turn PRESET to replace its effect.',
        'Turn K1 for wet level. Turn K2 to move the pedal. Press SEL to bypass or enable.',
        'From series, press OCT+ three separate times for two chains of three.']),
        ('song','Go from a loop back to the song',[
        'Tap EDIT. Turn SELECT to pick a cue. Tap SEL. From stop, tap PLAY to start there.',
        'If already playing, SEL queues the cue for the next bar. Tap it again before then to cancel.',
        'Tap HOME for the chords. In song mode, SEL on Home advances to the next cue.']),
        ('tapes','Save before trying another song',[
        'Stop playback. Press SAVE. Turn K1 to Save. Turn K2 to a spare slot.',
        'Press SEL once. Check the slot letter. Press SEL again to write or HOME to cancel.',
        'A saved slot is replaced. Loading a demo replaces unsaved edits.'])]
    for i,(name,title,lines) in enumerate(lessons):
        y=103+i*86.5
        screen(name,27,y,75);line(116,y,568,y,RULE,.7)
        text(116,y+16,f'{i+1:02}    {title}',14,RED,'bold')
        for k,s in enumerate(lines):
            yy=y+32+k*(13 if len(lines)==4 else 16)
            text(117,yy,str(k+1),10,TEAL,'bold');text(131,yy,s,10.7,limit=437)
    if quick:
        doc.showPage();doc.save();output.write_bytes(buf.getvalue());return

    overlay(3,'make a chord fall',
        'SLEEVES     /     On Home, choose a pitched part with ALGO. Press ENV, release it, then press ENV again.',
        'sleeves',('Family','Voice','Part','Family','Voice','Tone','Level'),pitch,
        {'ENV':'Sounds','SEL':'Apply rig'},['ENV','SEL'])
    heading(327,'A sound is one instrument. A rig changes the scene.')
    steps(350,[
        'Turn SELECT to choose a family. Turn PRESET to hear its voices. Play short chords between turns.',
        'Listen to the pick and the tail. The voice changes as you turn, even before you press SEL.',
        'For voice alone, press HOME. For the matching pedals and macros too, press SEL before leaving Sleeves.',
        'Voices 5–8 also change the shared room, tremolo and echo settings. Save first if you like your mix.'])
    heading(449,'Play a low note and a fifth. Leave space after each chord.')
    text(27,470,'On Home, start with the Factory A settings below. Change one control at a time, then play the chord again.',11.3)
    table(485,['HOME','START','TRY THIS','WHAT TO LISTEN FOR'],[
        ('K1   Haze','66','Raise it slowly.','Reverse and chorus become more prominent.'),
        ('K2   Glide','62','Compare 0 and 85.','The new attack starts in tune, then sinks.'),
        ('K3   Bloom','68','Release the keys.','Listen to the space left behind the chord.'),
        ('K4   Burn','54','Raise it with Fuzz on.','The edges roughen and the attack compresses.')],
        [76,50,123,292],23)
    heading(627,'Keep the attack, change the body')
    text(27,648,'Press ENV once from Home. Turn SELECT one click right for Shape. Start at 50 for the original patch.',11.4)
    knobs(661,[('Voice','Attack','Release','Tone','Level'),('Shape','Colour','Air','Drift','Edge')])
    note(733,'WHY DID THE PITCH STAY PUT?',[
        'Glide only bends down. Play a fresh note to hear it reset. Drift sets sensitivity; bass stays in tune.',
        'To choose by instrument type instead of family, press ENV from Home, then press OCT+.'])

    overlay(4,'give the drums a room',
        'DRUM PADS     /     Press LFO from Home. The 16 white keys play the pads in row order, left to right.',
        'pads',('Tempo','Kit','Part','Kit','Level','Steps','Reverb'),pitch,
        {'LFO':'Film','ENV':'Tune','SEL':'Mute','SEQ':'Lanes'},['LFO','ENV','SEQ'])
    heading(326,'A short snare in a long room')
    steps(350,[
        'Turn K1 to Oxford. Tap the second white key. Turn K4 down to zero to hear it without the drum room.',
        'Press ENV to open Tune. Turn K1 to snare. Shorten K3 until the drum stops almost as soon as it hits.',
        'Press OCT+ to open Reverb. Turn K1 to Hall. Set K2 to 53, K3 to 52, then K4 to 45.',
        'Play the snare again. Listen for the short hit in front and the longer sound that follows it.'])
    note(436,'COMPARE',[ 'Switch K1 to Plate. Listen for a brighter room that starts sooner. Turn K2 up to 88, then leave a gap.',
        'K2 changes how long the room lasts. K4 changes how much of it you hear. The room serves the whole kit.'])
    heading(526,'Get to the right drum before you edit')
    text(27,547,'Press OCT− in a drum editor to return to Tune. Turn K1 to pick a pad. Playing a key only auditions it.',11.4)
    text(27,565,'Press ENV repeatedly to step down this list. Stop on the page you want, then turn its knobs.',11.4)
    knobs(579,[('1   Tune','Pad','Pitch','Decay','Kit level'),('2   Shell','Model','Wire noise','Attack snap','Grit'),
        ('3   Channel','Pad level','Brightness','Pan','FX send'),('4   Reverb','Plate or Hall','Room decay','Tone','Room mix')])
    heading(707,'Why is the kick still going through Fuzz?')
    text(27,728,'Channel K4 is a per-pad offset. At 50 the pad follows the kit’s mixer send. At 0 it stays out of the rack.',11.4)
    text(27,746,'At 100 it goes fully through the rack. The room still works with the rack off. See page 7 for the signal path.',11.4)
    text(27,772,'Kit choice belongs to the scene. The pad edits and drum room belong to the whole project.',11.2,TEAL,'bold')

    overlay(5,'write a second ending',
        'SEQ     /     On Home, choose a pitched part with ALGO. Press SEQ. The current scene loops.',
        'sequence',('Step','Menu','Part','Pitch','Gate','Steps','Swing'),('Prev bar','Next bar'),
        {'SEQ':'Detail','SEL':'Erase','PLAY':'Stop'},['SEQ','SEL','OCT−','OCT+'])
    heading(325,'Turn one bar into two without playing it twice')
    steps(349,[
        'Try the 16-step guitar part in Factory A. Turn PRESET to Double, then press SEL. Look for 32 steps.',
        'The editor jumps to the copy. Turn SELECT to a filled step. Turn K1 up 12 semitones, one octave.',
        'Turn K2 down for a shorter ending. Press PLAY if stopped. The higher note should arrive every other bar.',
        'To revert one edit, turn PRESET to Undo, then press SEL before leaving SEQ.'])
    # Schematic: one beat per group. These are illustrative positions, not key commands.
    for row in range(2):
        y=440+row*23
        text(27,y+11,'BAR 1' if not row else 'BAR 2',10,RED,'bold')
        for i in range(16):
            x=75+i*22+(i//4)*5
            hit=i in (2,10);changed=row and i==10
            rect(x,y,19,15,TEAL if changed else RED if hit else PINK,r=2)
            if changed:center(x+9.5,y+11,'+12',8.5,WHITE)
        text(455,y+11,'original' if not row else 'one note higher',10.7,TEAL if row else GREY,'bold')
    note(493,'WATCH THE CURSOR',[ 'The bright white key follows playback. Turn SELECT to move the edit cursor independently.',
        'An empty step needs SEL to add a note. On a filled step, turn K1 or K2 to edit it. SEL erases it.'])
    heading(583,'Make a snare roll that sometimes misses')
    steps(607,[
        'From Home, press LFO, then SEQ. Turn PRESET to snare. Turn SELECT to a step with a hit.',
        'Press SEQ for the six-row grid. Turn PRESET to Locks and press SEL. The chosen pad stays selected.',
        'Set K1 to 3 and K2 to 75. You get three strikes when the hit fires, with a one-in-four chance of a rest.',
        'For a brief change in texture, turn K3 to Haze and set K4 above zero. K4 at zero releases that lock.',
        'Press SEL to leave Locks. Press SEQ to return to the overview.'])
    note(716,'BEFORE YOU TURN K1 ON DRUMS',[ 'Outside Locks, K1 browses whole beats. Press SEL to cancel, or SEQ to replace every drum lane and its locks.',
        'Double works on parts up to 32 steps. A second confirmation means hidden steps would be overwritten.'])

    overlay(6,'take the song apart',
        'LIVE     /     When the screen says Home, press HOME once. From another editor, return to Home first.',
        'live',('Scene','Menu','Part',*macros),('Fill','Solo'),
        {'SEL':'Cancel','PLAY':'Stop','REC':'Wait'},['HOME','SEL','EDIT','OCT−','OCT+'])
    heading(327,'A scene is the music. A cue tells it when to play.')
    text(27,348,'Think of A as a verse and B as a chorus. Two cues can play the same scene for different lengths of time.',11.4)
    for i,(scene,bars,caption) in enumerate([('A','2 bars','verse'),('A','1 bar','verse again'),('B','2 bars','chorus'),('C','0 bars','hold here')]):
        x=27+i*137;rect(x,364,130,48,PINK if i<2 else MINT)
        text(x+9,395,scene,22,RED if i<2 else TEAL,'bold');text(x+35,382,bars,11,INK,'bold');text(x+35,399,caption,10.5,GREY)
    heading(440,'Stay on a scene while you improvise')
    steps(462,[
        'Start playback. In Live, turn SELECT to B. The marker moves; the music has not switched yet.',
        'Press SEL. B starts on the next bar and loops. Until then SEL reads Cancel, as in the picture.',
        'Press OCT− before beat four for one tom fill. Press it again to cancel. The drum part must be audible.',
        'Press EDIT. Turn SELECT to a cue, then press SEL. The arrangement resumes at the next bar.'])
    screen('song',27,549,110)
    text(151,565,'Build the four cues above',14,RED,'bold')
    for i,s in enumerate(['Work on a copy. Stop playback. Turn K4 to 4. Reducing the count cuts off later cues.',
        'Turn SELECT to cue 1. Set K1 to A and K2 to 2. Repeat for the other three boxes.',
        'K3 transposes pitched parts for this cue. K2 at zero holds a cue indefinitely.',
        'Select cue 1 and press PLAY from stop. Watch NOW, PICK and NEXT.',
        'Press EDIT again for the scene view. The four knobs still edit the selected cue.']):
        text(151,585+i*16.5,s,10.9,limit=417)
    note(680,'A SECOND VERSE WITHOUT THE GUITAR',[ 'In Song, turn SELECT to cue 2. Choose guitar with ALGO. Turn PRESET to Mute and press SEL.',
        'Cue 1 still has guitar. A mixer mute would affect both visits to scene A. Repeat the cue mute to undo it.',
        'To hold a playing song cue, press ARP, then SEL. Press SEL again to resume. Press ARP to leave.'])

    overlay(7,'put the guitar in the fog',
        'MIXER     /     Press GLO from Home. Turn ALGO to choose the row you want to hear or change.',
        'mixer',('Tempo','Sound','Part','Level','FX send','USB in','FX mix'),('Fill','End solo'),
        {'SEL':'Mute','GLO':'Setup','PLAY':'Stop'},['GLO','FX','SEL','OCT+'])
    heading(326,'One pedalboard, six ways in')
    text(27,347,'K1 changes how loud a part is. K2 divides it between the dry path and the rack. K4 blends the rack output.',11.4)
    # The signal diagram is deliberately separate from the numbered instructions.
    def arrow(x,y,x2,c):
        line(x,y,x2,y,c,1.3);line(x2-4,y-3,x2,y,c,1.3);line(x2-4,y+3,x2,y,c,1.3)
    def block(x,y,w,s,fill=INK,c=WHITE):
        rect(x,y,w,25,fill,r=3);center(x+w/2,y+16,s,10.6,c,w-6)
    block(27,386,77,'K1   Level');arrow(104,398,122,INK);block(122,386,83,'K2   Send',RED)
    line(205,398,229,398);line(229,376,229,420)
    arrow(229,376,252,TEAL);block(252,364,128,'Dry signal',MINT,TEAL)
    arrow(229,420,252,RED);block(252,408,128,'Six pedals',PINK,RED)
    arrow(380,420,400,RED);block(400,408,76,'K4   Mix',RED)
    line(380,376,493,376,TEAL);line(493,376,493,420);line(476,420,493,420,RED)
    arrow(493,398,508,INK);block(508,386,60,'Out')
    heading(461,'Hear the difference between solo and guitar only')
    steps(484,[
        'With the band playing, select guitar on the mixer. Press OCT+. The other parts go quiet.',
        'Set K4 to 80. Turn K2 from 0 to 100. Listen to the pick soften as the swell comes forward. Leave K2 at 60.',
        'Press OCT+ again. The band comes back. Other parts with a send still share the same effects.',
        'Press FX. Turn ALGO fully right to Guitar only. Press SEL. The other parts keep playing dry.',
        'Turn ALGO fully right again. Press SEL on Restore sends. The guitar returns to 60.'])
    note(597,'WHAT GETS RESTORED?',[
        'The shortcut remembers the six sends and all pad offsets. Restoring replaces send edits made since then.',
        'The USB return can still enter the rack. Turn mixer K3 to zero if you want to hear only internal parts.'])
    heading(684,'Read the far-right column')
    text(27,706,'MUTE belongs to the scene. Press SEL to change it. CUE belongs to the song entry. Change it in EDIT.',11.4)
    text(27,727,'SOLO follows the selected row. Moving ALGO lets you compare parts. Press OCT+ again to return.',11.4)
    text(27,748,'Drums marked dry can still have their own room. The pads label means an individual pad has extra send.',11.4)
    text(27,771,'Before raising USB input, disable monitoring of the returned signal on the computer.',11.2,TEAL,'bold')

    overlay(8,'put the fuzz first',
        'RACK     /     Press FX from Home. Turn SELECT to choose a pedal. Press SEL to switch it on or off.',
        'parallel',('Slot','Effect','Menu','Wet','Move','Rise','Mix'),('Split left','Split right'),
        {'FX':'Space','SEL':'Bypass','GLO':'Sends','PLAY':'Stop'},['FX','SEL','GLO','OCT−','OCT+'])
    heading(327,'Play the same three short notes both ways')
    steps(350,[
        'Start with Factory A, guitar selected, and the rack in series. Turn SELECT to Reverse in slot 1.',
        'Set K1 to 75 and K3 to 55. Select Fuzz in slot 2 and set K1 to 55. Leave a gap after each note.',
        'Select Reverse again. Turn K2 one click right. Reverse moves to slot 2. Listen to the attack.',
        'Turn K2 one click left to put Reverse first again. The selection travels with the pedal.'])
    for y,a,b,what in [(437,'Reverse','Fuzz','The swell gets dirtier as it grows.'),(469,'Fuzz','Reverse','The reflections carry the grit of the first attack.')]:
        block(27,y,78,a,PINK,RED);arrow(105,y+12,127,RED);block(127,y,78,b,PINK,RED)
        text(222,y+16,what,11.4)
    heading(524,'Split the board into two paths')
    text(27,545,'Put Fuzz first. Press OCT+ three times from series. Both rows below receive the same input.',11.4)
    for row,names in enumerate([('Fuzz','Reverse','Chorus'),('Tremolo','Tape','Soft Focus')]):
        y=563+row*32;colour=RED if not row else TEAL
        for i,s in enumerate(names):
            x=120+121*i;block(x,y,93,s,PINK if not row else MINT,colour)
            if i<2:arrow(x+93,y+12,x+121,colour)
        arrow(93,y+12,120,colour);line(455,y+12,482,y+12,colour)
    line(93,575,93,607);line(482,575,482,607);arrow(58,591,93,INK);arrow(482,591,516,INK)
    text(27,595,'IN',11,INK,'bold');text(524,595,'OUT',11,INK,'bold')
    text(27,641,'For the setup shown, turn K1 up on Tremolo. Select slot 6. Turn PRESET to Soft Focus. Try 35 wet.',11.4)
    text(27,661,'Now the pulse and repeats sit beside the swell. Press OCT− three times to run all six in series again.',11.4)
    note(685,'BEFORE YOU CHANGE A SHARED BOARD',[
        'Turn ALGO to Scene only, then press SEL to give this scene its own board. Timing and mix stay shared.',
        'PRESET replaces a pedal immediately. Copy right replaces the next slot. Reset needs two SEL presses.',
        'Reset restores the stock pedal types and order, clears bypass and split, and keeps the six wet levels.'])

    overlay(9,'echoes that change pitch',
        'SPACE     /     Press FX to open Rack. Release FX, then press it again for the shared timing controls.',
        'space',('Tempo','Room','Part','Rate','Depth','Echo','Regen'),pitch,
        {'FX':'Rack','SEL':'—','GLO':'Sends','PLAY':'Stop'},['FX','GLO'])
    heading(326,'Make one note answer itself')
    text(27,347,'Start with guitar feeding the rack. Press FX from Space to return to the pedals. Pick a slot you can replace.',11.4)
    for y,title,shot,lines in [
        (366,'Prism    /    a pitched echo',None,[
            'Turn PRESET fully right to Mist, then one click left to Prism.',
            'Set K1 wet to 30. If the pedal is grey, tap SEL. Play one short note.',
            'Listen for a fifth above, an octave below and a repeat at the original pitch.',
            'Press FX for Space. Turn K3 for spacing and K4 for the number of repeats.']),
        (496,'Mist    /    a chord with no clear edge','pedals',[
            'On Rack, turn PRESET fully right. Set K1 wet to 35. Try Mist after Fuzz.',
            'Press HOME. Play a chord, lift your fingers and listen to the gaps.',
            'Raise K1 Haze for more scatter. Raise K3 Bloom for longer, overlapping grains.',
            'For a clearer attack, press FX and lower K1. The Home knobs keep their settings.'])]:
        if shot:screen(shot,27,y,108)
        else:
            rect(27,y,108,108,PINK)
            for k,(job,rise) in enumerate([('FIFTH UP',0),('ORIGINAL',1),('OCTAVE DOWN',2)]):
                yy=y+16+34*rise;text(35,yy,job,8.5,ICE,'bold')
                for n in range(4):
                    x=35+n*23;h=11-2*n
                    rect(x,yy+15-h,17,h,ICE if k==1 else '#f986ac')
        text(151,y+14,title,14,RED,'bold',416)
        for k,s in enumerate(lines):
            number(151,y+36+k*20,k+1);text(171,y+36+k*20,s,11.2,limit=397)
    heading(637,'Let the rhythm show through')
    text(27,659,'Set a rack slot to Tremolo. Raise its wet level, press FX for Space and set K1 to 4 for two pulses per beat.',11.4)
    text(27,679,'Raise K2 until you hear the gaps. Now lower the rack mix on Rack or Mixer to let the sustained sound back in.',11.4)
    note(707,'WHICH PRESET AM I TURNING?',[
        'Rack changes the pedal. Space changes the selected custom room or the stock room program.',
        'To hear complete arrangements, try demo 13 for Prism and demo 17 for Mist. Save your work first.'])

    overlay(10,'keep the take',
        'FILES     /     Stop playback. Press SAVE once. Turn K1 to choose the operation before choosing the slot.',
        'tapes',('Browse','Browse','—','Task','Slot / demo','—','—'),pitch,
        {'SEL':'Review','SAVE':'Review'},['SAVE','SEL','HOME'])
    heading(326,'Save a version you can come back to')
    steps(349,[
        'Turn K1 to Save. Turn K2 to choose a spare slot from A to D. Check the letter and the saved or empty label.',
        'Press SEL once to review. Press HOME to back out, or press SEL a second time to replace the slot.',
        'The next power-up recalls the last saved or loaded slot. Stop after a live load before switching off.'])
    table(422,['K1 ACTION','TURN K2 TO PICK','AFTER THE SECOND PRESS OF SEL'],[
        ('Save','A slot','Writes the current project. Stop first.'),
        ('Load','A saved slot','Replaces unsaved edits with that project.'),
        ('Factory','A, B, C or D','Opens a factory arrangement. Save to keep changes.'),
        ('Blank','A starting setup','Opens an empty 16-step loop. Stop first.'),
        ('Demo','One of 32 songs','Loads an editable song and starts playback.')],[92,129,320])
    note(558,'DON’T LOSE A GOOD TAKE',[ 'Load, Factory, Blank and Demo replace your working edits. A queued load can be cancelled with SEL.',
        'Version 1.1 uses the same v8 save format as 1.0.5. Keep a spare copy before switching firmware.'])
    heading(646,'Three more places to explore')
    knobs(658,[('Arp','Direction','Rate','Gate','Octaves'),('System','Startup','Still','Colour','Song loop'),
        ('Film','Haze','Glide','Bloom','Burn')])
    text(27,752,'Press ARP, then hold a chord. Try Bounce and shorten K3. Press ARP again to leave.',11.2)
    text(27,769,'Press GLO twice for System. Press LFO twice for Film. Turn SELECT in Film to change the colour.',11.2)

    overlay(11,'build your first loop',
        'ARP     /     From Home, choose a pitched part with ALGO. Press ARP. Hold a chord to hear the pattern.',
        'arp',('Tempo','Sound','Part','Direction','Rate','Gate','Octaves'),pitch,
        {'ARP':'Exit','SEL':'Hold cue'},['ARP','REC','PLAY'])
    heading(327,'Start with a blank bar')
    text(27,347,'Save anything you want to keep first. Blank clears the working song. It does not erase the saved slots.',11.4)
    steps(372,[
        'Stop playback. Press SAVE. Turn K1 to Blank. Turn K2 to A. Press SEL, check Blank, then press SEL again.',
        'Press LFO. Play the first white key for kick and the second for snare. Press REC and wait for four clicks.',
        'Play kick on beats 1 and 3, snare on 2 and 4. After one bar, listen to the loop. Press PLAY to stop.'])
    for i,job in enumerate(['KICK','SNARE','KICK','SNARE']):
        x=27+137*i;block(x,438,130,f'{i+1}     {job}',PINK if i%2 else MINT,RED if i%2 else TEAL)
    heading(494,'Let the arpeggiator write the next part')
    steps(518,[
        'Press HOME. Turn ALGO to lead. Press ARP. Hold three notes. You can listen with playback stopped.',
        'Turn K1 to Bounce, K2 to 1/8, K3 to 50 and K4 to 1. Release the keys.',
        'Press REC. Count four clicks, then hold the chord for a bar. Release the keys when the take ends.',
        'The pattern is now recorded as notes. Press SEL while Undo is shown if you want to try again.',
        'Press PLAY to stop. Press ARP to leave. Press SAVE and follow the steps on page 10.'])
    note(635,'TRY A DIFFERENT FEEL',[
        'Gate sets how long each note rings. A low value leaves more space for the snare. Turn it up for a smoother line.',
        'For a wider pattern, try two octaves. Changing ARP after recording does not rewrite the notes you captured.'])
    text(27,724,'When the band is already playing',14,RED,'bold')
    text(27,746,'Press REC and watch the count. Recording starts at the next bar, without a new four-click count-in.',11.4)
    text(27,767,'Press REC during the count to cancel. Once writing has started, press REC to finish early.',11.4)
    text(27,785,'ARP: Up, Down, Bounce or Outside. Rates: 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32. Gate: 10–98%. Span: 1–3 octaves.',11,ICE)

    header(12,'where is that control?')
    heading(116,'Find the page name on the screen. Read across for the four knobs.')
    text(27,138,'The last column describes a tap on SEL before you choose a command. Recording takes priority (p. 13).',11.4)
    rows=[('Home','Haze','Glide','Bloom','Burn','Next song cue'),
          ('Live','Haze','Glide','Bloom','Burn','Launch or cancel'),
          ('Voice','Attack','Release','Tone','Level','Mute part'),
          ('Shape','Colour','Air','Drift','Edge','Mute part'),
          ('Sleeves','Family','Voice','Tone','Level','Apply rig'),
          ('Sounds','Type','Sound','Attack','Release','Accept and exit'),
          ('Drum pads','Kit','Kit level','Steps','Reverb','Mute kit'),
          ('Tune','Pad','Pitch','Decay','Kit level','Mute kit'),
          ('Shell','Model','Wire','Snap','Grit','Mute kit'),
          ('Channel','Level','Tone','Pan','FX send','Mute kit'),
          ('Reverb','Room','Decay','Tone','Mix','Mute kit'),
          ('SEQ: notes','Pitch','Gate','Steps','Swing','Add or erase'),
          ('SEQ: drums','Beat','Strength','Steps','Swing','Hit or cancel beat'),
          ('Locks','Roll','Odds','Macro','Depth','Leave Locks'),
          ('Song','Scene','Bars','Transpose','Cue count','Ready or queue cue'),
          ('Mixer','Level','FX send','USB in','FX mix','Mute part'),
          ('Rack','Wet','Move','Rise','Mix','Bypass or enable'),
          ('Space','Rate','Depth','Echo','Regen','—'),
          ('Arp','Direction','Rate','Gate','Octaves','Hold song cue'),
          ('Files','Task','Slot or demo','—','—','Review or confirm'),
          ('System','Startup','Still','Colour','Loop','—'),
          ('Film','Haze','Glide','Bloom','Burn','Home')]
    table(152,['PAGE','K1','K2','K3','K4','SEL BUTTON'],rows,[99,73,82,82,77,128],18)
    heading(593,'The second press changes the page')
    text(27,614,'Start on Home. Press and release the named button once for the first page. Press it again for the second.',11.4)
    table(627,['BUTTON','FIRST PRESS','SECOND PRESS','WHAT CHANGES'],[
        ('ENV','Voice','Sleeves','Pitched parts only. A third press opens Sounds.'),
        ('LFO','Drum pads','Film','The display becomes a full-screen visual.'),
        ('SEQ','Grid or detail','Other view','Drums start in detail. A staged beat is an exception.'),
        ('EDIT','Cue strip','Scene view','Both views edit the selected song cue.'),
        ('GLO','Mixer','System','Set startup, motion, colour and looping.'),
        ('FX','Rack','Space','Set tremolo and echo timing.')],[64,101,108,268],19)
    text(27,782,'During a take, REC and SEL follow the recording prompts. The keyboard always plays music.',10.7,TEAL,'bold')

    # Each reference spread starts with a concrete panel situation, then
    # separates commands, consequences and a way to get back.
    def reference(page,title,lead,example,picture,description):
        header(page,title)
        text(27,111,lead,12,ICE,'bold')
        screen(picture,27,130,113)
        text(157,150,example,16,RED,'bold',409)
        for i,s in enumerate(description):text(157,174+i*18,s,11.4,limit=410)
        line(27,258,568,258,RULE)

    header(13,'what does SEL do here?')
    heading(115,'SELECT is a knob. SEL is a separate button between FX and ENV.')
    text(27,138,'Home has no SEL label. Hold HOME to check the first card. Release HOME before tapping SEL.',11.7)
    for i,(name,caption) in enumerate([('help-home','Home · next cue'),('help-mixer','Mixer · mute guitar'),
                                      ('help-seq','SEQ · add note'),('help-rack','Rack · bypass')]):
        x=27+i*137;screen(name,x,154,130);center(x+65,301,caption,11,ICE,130)
    heading(334,'Check the page and the current state')
    table(348,['WHERE YOU ARE','WHAT A TAP ON SEL DOES'],[
        ('Home · song','Running: queue the next cue for the next bar. Stopped: select it immediately.'),
        ('Home · scene loop','Show a hint. To rejoin the song, tap EDIT, turn SELECT to a cue, then tap SEL.'),
        ('Live / Song','Launch a scene or queue a cue. Tap the same choice again before the bar to cancel.'),
        ('Voice / Pads / Mixer','Mute or unmute this part in this scene. In a drum editor this affects the whole kit.'),
        ('Sleeves / Sounds','Sleeves: apply the matching rig. Sounds: accept the selected sound and go Home.'),
        ('SEQ · normal editing','Empty step: add the note or hit. Filled step: erase it. Turn a knob to edit in place.'),
        ('SEQ · beat or locks','Beat preview: cancel the replacement. Locks: return to step editing.'),
        ('Rack','Switch the selected pedal off or on. At zero wet, SEL enables it at 50.'),
        ('Files','First tap: review the choice. Second tap: carry it out. A queued load can be cancelled.'),
        ('Arp / Film','Arp: hold or resume a song cue. In a loop, show loop info. Film: return Home.'),
        ('Space / System','No SEL function on these pages. Tap FX or GLO to return to the previous controls.')],
        [126,415],21)
    note(614,'TWO THINGS OVERRIDE THE NORMAL BUTTON',[
        '1   A take: SEL cancels during count-in, ends and undoes a recorded pass, or undoes it while Undo is visible.',
        '2   A menu: SEL runs the selected command. The choice can outlast the pop-up. Check it with HOME first.'])
    heading(706,'Try it without making a change')
    steps(730,['Press FX. Hold HOME. Turn SELECT through all four cards. Release HOME. The pedal is still selected.',
               'Turn SELECT to another slot. Hold HOME again. The first card now names that pedal.'])

    reference(14,'edit one step or a whole bar','SEQ    /    A bar is 16 steps. Each part can repeat after 1–64 steps.',
        'Change a note without deleting it','notes',[
        'Turn ALGO to the part. Turn SELECT to a filled step. Change pitch with K1.',
        'K2 changes its gate in steps. On an empty step, set both first, then tap SEL.',
        'OCT− and OCT+ move between bars. Turn K3 for length. K4 sets swing for',
        'the whole project, from 0 to 60. A shorter loop can hide later notes.'])
    heading(284,'The six-row grid: turn PRESET, then tap SEL')
    table(298,['CHOICE','RESULT'],[
        ('Toggle','Write an empty step or erase a filled one. Writing past the end extends to the end of that bar.'),
        ('Double','Copy a 1–32 step part after itself. A second SEL permits overwriting hidden steps.'),
        ('Undo','Restore the last grid edit. Switching views keeps Undo. Leaving SEQ clears it.'),
        ('Locks','Open per-step changes. Select the drum lane in detail first, then return to the grid.'),
        ('Mute','Mute or unmute the part in this scene. A song cue can also mute it separately.')],[79,462],22)
    heading(456,'On drums, K1 can replace an entire beat')
    steps(479,['Tap LFO, then SEQ. Turn PRESET to a lane. Turn SELECT to a step. K2 sets strength from 1 to 15.',
               'Turn K1 to browse 200 beats. SEL cancels. SEQ replaces all drum lanes and their drum locks.',
               'To undo a replacement, tap SEQ for the grid. Turn PRESET to Undo, then tap SEL.'])
    note(543,'STEP LOCKS    /    ONE DRUM LANE AND ONE MACRO PER STEP',[
        'K1: 1–4 strikes. K2: 25, 50, 75 or 100% chance. K3: macro. K4: depth 1–63, or zero to clear the macro.',
        'Drum locks repeat with the kit part. Macro changes repeat every 64 steps. Double copies only the drum locks.'])
    heading(631,'What REC keeps')
    text(27,654,'REC stores notes and hits. A held key writes its gate. Timing snaps to sixteenths with the current swing.',11.5)
    text(27,674,'Each pitched step holds one note or one chord root. The last note wins. Different drum lanes can sound together.',11.5)
    text(27,694,'The first new event unmutes that part. Untouched steps survive. Recording loops the scene in its original key.',11.5)
    note(718,'FOLLOW THE LIGHTS',[
        'White keys show programmed steps. The bright key follows playback or the stopped edit cursor.',
        'A bright OCT button points towards the playing bar. Pressing a lit musical key still plays a note or hit.'])

    reference(15,'keep a verse, change the ending','LIVE & SONG    /    Turn PRESET to choose a command. Tap SEL to carry it out.',
        'Make a copy before changing a scene','live',[
        'Stop. On Home tap HOME for Live. Turn SELECT to A and tap SEL.',
        'Turn PRESET to Copy. Tap SEL. Turn SELECT to a spare scene, then tap SEL.',
        'Once the destination is active, turn PRESET to Paste and tap SEL.',
        'Paste replaces the active scene. A queued scene is not yet active.'])
    heading(284,'Live changes the scene itself')
    table(297,['LIVE','RESULT'],[
        ('Launch','Turn SELECT to restore Launch. Tap SEL to change now when stopped or on the next bar.'),
        ('Mute','Turn ALGO to the part first. SEL toggles the scene mute and ends solo.'),
        ('Repeat fill','Repeat the tom fill each bar. Tap SEL again to stop. OCT− alone requests one fill.'),
        ('Copy / Paste','Copy the active scene, its Shape edits and local board if present. Paste replaces the destination.'),
        ('Latch','Keep played notes held after release. Select Unlatch or stop playback to release them.'),
        ('Voicing','Cycle the chord shape: 5, m7, add9, maj7, sus2, m9, sus4 or 6.')],[91,450],20)
    heading(466,'Song changes the order of up to 128 cues')
    table(479,['SONG','RESULT'],[
        ('Queue','Turn SELECT to pick a cue. SEL readies it from stop or queues it while playing. OCT jumps 8.'),
        ('Duplicate','Insert a second cue after the pick. Both point to the same scene. Copy in Live to separate them.'),
        ('Delete','Press SEL again within three seconds. Stop before deleting the active cue. Keep at least one.'),
        ('Mute','Turn ALGO to a part. Mute applies to that cue only. The mixer marks it CUE.'),
        ('Voicing','Changes the referenced scene. Every cue using that scene hears the new voicing.'),
        ('Fill once','Queue one fill on beat four. Choose Stop fill to cancel. Check drum level and mutes.'),
        ('Hold','Keep repeating the current cue. Choose Resume to continue. A cue with zero bars still holds.')],[91,450],21)
    note(670,'THE CURSOR IS NOT THE PLAYHEAD',[
        'NOW is playing. PICK is what you edit. NEXT is queued. A new pick alone does not interrupt playback.',
        'Tap EDIT again for the scene view. K1 selects A–H, K2 sets 0–64 bars, K3 shifts pitched parts by up to',
        '12 semitones either way. Reducing the K4 cue count removes cues from the end. Save a copy first.'])

    reference(16,'six slots, two paths','RACK    /    SELECT chooses a slot. PRESET replaces its effect immediately. ALGO opens the pedal menu.',
        'Move a sound without losing its tail','parallel',[
        'Turn K2 to move the pedal. Its wet level, bypass and tail move with it.',
        'Turn K1 for the selected wet level. K3 changes Reverse rise across the rack.',
        'K4 blends the full rack. OCT+ moves the split from series through 1 + 5,',
        '2 + 4, 3 + 3, 4 + 2 and 5 + 1. OCT− moves it back.'])
    heading(284,'Turn ALGO in Rack, then tap SEL')
    table(298,['COMMAND','WHAT CHANGES'],[
        ('Bypass / Turn on','Skip or enable the pedal. Turning SELECT or editing a pedal returns SEL to this job.'),
        ('Copy right','Overwrite the next slot with the same type, wet level and bypass. SEL repeats the copy.'),
        ('Scene only','Start a local copy of the shared board. Use shared rejoins the main board.'),
        ('Reset','Press SEL twice for stock types and order, no bypass and no split. Wet levels stay put.'),
        ('One part','Only the selected part feeds the rack. Repeat for Restore sends. See page 7.')],[110,431],21)
    heading(451,'All 16 choices, in PRESET order')
    table(465,['TYPE','WHAT TO TRY'],[
        ('Reverse · Fuzz','Set Reverse before Fuzz for a swelling attack. Swap them for grit in the reflections.'),
        ('Chorus · Tremolo · Tape','Widen the note, cut it into pulses or add repeats. FX again opens timing.'),
        ('40 · 42 · 45 · 46 · 47 · 49','Six room programs. Compare the same short chord at equal wet levels.'),
        ('Soft Focus · Strings · Abyss','Listen for a diffuse wash, a string-like layer or a darker falling tail.'),
        ('Prism · Mist','Pitched repeats or scattered grains. Start at 30 or 35 wet. See page 9.')],[142,399],21)
    heading(616,'Space: match the repeats to the beat')
    table(628,['SETTING','1','2','3','4','5','6','7','8'],[
        ('K1 pulses per beat','1/4','1/2','1','2','3','4','6','8'),
        ('K3 echo in beats','1/8','1/4','1/3','1/2','2/3','3/4','1','3/2')],[125,52,52,52,52,52,52,52,52])
    text(27,701,'K2 sets tremolo depth. K4 sets echo feedback (0–94). Long delays are capped at about 743 ms.',10.6,GREY)
    note(716,'BUILD A SIX-ROOM STACK',[
        'In slot 1 turn PRESET fully right, back four clicks to Soft Focus. Set K1 to 36. Choose Copy right with ALGO.',
        'Tap SEL five times. Each slot has its own tail. At four or more rooms the processing clock slows.'])
    reference(17,'find the right instrument','SOUND BANKS    /    Start on Home. ALGO chooses the part. PRESET changes its sound immediately.',
        'Three ways to reach a voice','guitar',[
        'For all 256 patches, turn PRESET on a pitched part. For a shorter list,',
        'tap ENV, then OCT+. Turn SELECT for type and PRESET for sound.',
        'For a band family, tap ENV twice instead. Turn SELECT for the family.',
        'Tap HOME for voice alone, or SEL to bring in its rig. See page 3.'])
    heading(284,'Which part should play it?')
    table(298,['TURN ALGO','USE IT FOR'],[
        ('Lead','A single-note melody. Shorten the release in Voice to leave space between phrases.'),
        ('Chords','A step stores a root. The scene voicing turns it into a four-note chord during playback.'),
        ('Guitar','Try a bright attack, then bring up Glide. Try reversing the order of Fuzz and Reverse.'),
        ('Bass','This part ignores Glide. Its default 12% rack send leaves most of the low end direct.'),
        ('Drone','Hold a low note. Increase attack and release to soften the boundary between repeats.'),
        ('Drums','Choose one of 36 kits with PRESET. Tap LFO for the pad view. The kit follows the scene.')],[90,451],21)
    heading(470,'Build a hybrid kit')
    steps(493,['Tap LFO, then ENV. Turn K1 to snare. Press ENV again for Shell. Turn K1 to try a different model.',
               '0 follows the kit. The overrides are 1 skin, 2 felt, 3 chop, 4 alloy, 5 dub, 6 crush, 7 spring and 8 room.',
               'Tap ENV again for Channel. Turn K3 to pan, with 50 in the centre. Set K4 to 50 to follow the kit send.',
               'Tap OCT− for Tune. Try the kick next. Changing kits keeps your custom pad settings.'])
    heading(597,'Browse the 200 beats')
    text(27,620,'In drum SEQ, turn K1. The first 128 beats use 32 patterns in four treatments: core, dub, sticks and fills.',11.4)
    text(27,640,'129–192 cover cuts and rolls. 193–200 are industrial patterns. Tap SEL to cancel or SEQ to replace the beat.',11.4)
    note(667,'WHAT FOLLOWS THE SCENE?',[
        'Scene: patches, kit choice, chord shape, macros, Shape offsets, sequences, mutes and any local pedalboard.',
        'Project: part levels, tone, attack and release, sends, pad settings, drum reverb, tempo, swing and rack timing.',
        'Live only: solo, pending launches, the scene clipboard and ARP settings. Save the project to keep your edits.'])

    reference(18,'connect a controller','MIDI IN    /    Send notes over USB or TRS MIDI. The FM-1 runs its own clock.',
        'Put the kit and bass on different channels','mixer',[
        'Send note 36 on channel 10 for kick, then 37 for snare. Send a low note',
        'on channel 4 to hear bass. In Mixer, turn ALGO to bass and adjust K1.',
        'For recording, select the target part before REC. Only the armed part is',
        'written. Incoming notes on other parts can still sound.'])
    heading(282,'Note routing')
    table(296,['MIDI CHANNEL','DESTINATION'],[
        ('1 / 2 / 3 / 4 / 5','Lead / chords / guitar / bass / drone. Channels are numbered from 1.'),
        ('10','Kit. Notes 36–51 cover all 16 pads. The mapping repeats every 16 notes.'),
        ('6–9, 11–16','Follow the part selected on the FM-1.')],[110,431],20)
    heading(405,'Drum notes in pad order')
    for i,name in enumerate('Kick Snare Hat Open Rim Shaker Tom-I Tom-II Crash Ride Tamb Wood Clap Sub Bell Air'.split()):
        x=27+i%8*68;y=418+(i//8)*35
        rect(x,y,65,32,MINT if i<8 else PINK,r=2)
        center(x+32,y+12,str(i+36),10,ICE if i<8 else RED)
        center(x+32,y+25,name,10.5,INK)
    heading(514,'Control changes and transport')
    table(528,['SEND','RESULT'],[
        ('CC 16–19','Haze, Glide, Bloom and Burn. Values 0–127 map to 0–100 in the current scene.'),
        ('CC 64','64–127 holds the current song cue. 0–63 releases it.'),
        ('CC 65','64–127 requests the next song cue. Send once for each advance.'),
        ('CC 123 / CC 120','123 stops transport. 120 clears voices and tails. Both OCT buttons also mute USB input.'),
        ('FA / FC','Start / stop. Clock pulses do not set the tempo. Turn SELECT on Home for 45–210 BPM.')],[111,430],21)
    note(676,'PROCESS COMPUTER AUDIO THROUGH THE RACK',[
        'First disable software monitoring of the FM-1 return. Send audio to the unit, tap GLO and raise K3 slowly.',
        'Compare K4 at zero and above zero. The USB return feeds the same pedals as the parts. Lower K3 to disconnect.',
        'The browser uses simulated ports. Use the physical FM-1 for external audio and MIDI.'])

    reference(19,'set up the instrument','SYSTEM    /    From Home, tap GLO twice. Tap GLO once more to return to the mixer.',
        'A quiet start for a live set','system',[
        'Turn K1 to 2 for the silent opening. Turn K2 to 1 to reduce motion.',
        'Stop and save the project. Power up again to recall these settings.',
        'For a full-screen visual, tap LFO twice from Home. Turn SELECT for colour.',
        'In Film the four knobs still change the sound. Tap SEL to go Home.'])
    table(276,['SYSTEM','OPTIONS'],[
        ('K1   Startup','1 audible, 2 silent, 3 short, 4 skip. A note or knob turn also skips the opening.'),
        ('K2   Still','0 motion, 1 still. The transport, step cursor and key feedback continue.'),
        ('K3   Ink','1 Afterglow, 2 Undertow, 3 Honeyburn, 4 Lilac.'),
        ('K4   Loop','1 restarts the song after the last cue. 0 stops there. Scene loops keep repeating.')],[109,432],20)
    heading(403,'In the browser')
    steps(428,['Choose Power on. Click the display to enlarge it. Drag a dial vertically or scroll over it to turn it.',
               'Live labels shows each control’s current job. Hold 7 and use the left or right arrow for more tips.',
               'The letter keys play notes or drums. Browser slots belong to this browser profile and site.'])
    table(498,['KEYBOARD','PANEL'],[
        ('1  2  3  4  5  6','FX, SEL, ENV, LFO, EDIT, GLO in physical order.'),
        ('7  8  9  0','HOME, SAVE, ARP, SEQ. Tap 7 to change page. Hold 7 for the map.'),
        ('Space / R','PLAY / REC. Press Escape for panic.'),
        ('Minus / Plus','OCT− / OCT+. Their jobs change with the page.')],[111,430],21)
    heading(635,'Listen without replacing your work')
    text(27,659,'Below the keys, choose 32 songs, 256 sounds or 36 kits. Listen previews one item. Play all runs through the bank.',11.3)
    text(27,679,'Previous and Next change the audition. Stop returns to your working session. Clearing site data removes slots.',11.3)
    note(705,'EDIT A DEMO INSTEAD',[
        'Save your edits first. Tap SAVE. Turn K1 to Demo, then turn SELECT to a song. Tap SEL twice to load and start.',
        'Try 13 for Prism or 17 for Mist. Save a demo to a slot if you want it to return on startup.'])

    reference(20,'when something sounds wrong','FIRST CHECK    /    Turn MASTER down. To stop runaway sound, press both OCT buttons together.',
        'The screen says SOLO, MUTE or CUE','mixer',[
        'If SOLO is lit, tap OCT+ in Mixer to hear the other parts again.',
        'If MUTE is lit, select the row with ALGO and tap SEL to unmute the scene.',
        'If CUE is lit, edit that cue’s mute in Song. Check the row’s level too.',
        'A delay or room may keep ringing after the input stops.'])
    heading(284,'Find the cause before changing the patch')
    table(300,['SYMPTOM','CHECK'],[
        ('No pedal effect','Mixer K2: part send. Rack K1: pedal wet. Rack K4: total blend. Check the bypass light.'),
        ('The whole kit echoes','LFO K4 blends drum reverb. Mixer K2 sends the kit to the pedals. Check both.'),
        ('A scene keeps looping','SEQ and recording loop a scene. Tap EDIT, turn SELECT to a cue, then tap SEL.'),
        ('The song will not move','Check Hold and zero bars. Set K2 above zero in Song, or choose Resume.'),
        ('REC will not start','Wait for the queued scene or cue to land. Recording starts at the next bar if running.'),
        ('Notes stay on','In Live choose Unlatch with PRESET and tap SEL. Stop playback to release held notes.'),
        ('Wrong SEL command','Hold HOME and read card 1. Release HOME. In Rack, turn SELECT to return to bypass.'),
        ('Saved slot missing','Check the letter. Browser saves and device saves are separate. Avoid overwriting it.')],[127,414],23)
    heading(536,'Check for dropped audio on the FM-1')
    text(27,559,'Tap GLO twice. Note Drops, play for 30 seconds and compare. A rising count means audio missed its deadline.',11.4)
    text(27,578,'DSP is current load. Peak is the highest since boot. LIM means limiting. The simulator shows dashes for CPU data.',11.3)
    table(593,['GUARD','VOICE LIMIT','WHAT CHANGES'],[
        ('Full','14','Normal processing.'),('Light','9','Fewer reverse and chorus taps.'),
        ('Lean','6','Shorter percussion tails. The drum room fades out.'),('Dry','4','The pedalboard fades out so the transport and keys can continue.')],[80,98,363],20)
    note(711,'RECOVER',[
        'Stop, release the keys and set Mixer K3 to zero. Allow about three quiet seconds. Reduce stacked rooms.',
        'For installation or return, back up your projects and follow the firmware instructions in the repository README.'])
    doc.showPage();doc.save()
    with pymupdf.open(stream=buf.getvalue(),filetype='pdf') as pdf:
        assert len(pdf)==PAGES and len(pdf.get_toc())==PAGES
        for i,page in enumerate(pdf):
            assert len(page.get_images())>=(1 if i==11 else 2)
            words=page.get_text()
            assert '\ufffd' not in words and '\x00' not in words
            page.get_pixmap(matrix=pymupdf.Matrix(1.25,1.25)).save(f'build/guide-{i+1}.png')
        front=pdf[0].get_text()
        assert all(key in front for key in ['MASTER','SELECT','PRESET','ALGO','K1','K2','K3','K4','OCT−','OCT+',*BUTTONS])
        assert [link['page'] for link in pdf[0].get_links()]==list(range(1,PAGES))
        # Use the same labelled Home panel in the README and both PDFs.
        panel_area=pymupdf.Rect(20,115,W-20,446)
        pdf[0].get_pixmap(matrix=pymupdf.Matrix(2,2),clip=panel_area).save('docs/panel.png')
    output.write_bytes(buf.getvalue())
    doc=Canvas('docs/MBV-1-controls.pdf',pagesize=control_map.SIZE,invariant=1,pageCompression=1)
    control_map.draw(doc,version,rows)
    with pymupdf.open('docs/MBV-1-controls.pdf') as pdf:
        assert len(pdf)==2 and all(page.rect.width>page.rect.height for page in pdf)
        pdf[0].get_pixmap(matrix=pymupdf.Matrix(1.7,1.7)).save('docs/control-map.png')
        pdf[1].get_pixmap(matrix=pymupdf.Matrix(1.7,1.7)).save('docs/control-tasks.png')
    sheet(quick=True)
    print(f'{PAGES} A4 pages, illustrated overlays, linked index and two-page quick start')

if __name__=='__main__':sheet()
