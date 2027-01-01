import os,subprocess,sys,wave,math,array
from pathlib import Path
from PIL import Image

root=Path(__file__).resolve().parents[1]
os.chdir(root)
host=root/'app/build/host/mbv1_host'
out=root/'build/check'
out.mkdir(exist_ok=True,parents=True)
def run(name):
    subprocess.run([host,name,out],executable=host,check=True)
run('tests/rehearsal.txt')
run('tests/cues.txt')
run('tests/stack.txt')
run('tests/workflow.txt')
# Every panel key is playable in the editors. Check for accidental changes
# to the project by comparing saved flash images after identical navigation.
def key_audit(play):
    script=out/'performance-only.txt';fixture='keys' if play else 'control'
    keys=''.join(f'tapkey {i}\n' for i in range(27)) if play else ''
    commands=['tap FX','tap FX','tap EDIT','tap EDIT','tap HOME','tap HOME','tap SEQ','tap SEQ','tap LFO','tap SEQ','tap ENV','tap GLO','tap SAVE']
    script.write_text(''.join(cmd+'\n'+keys for cmd in commands)+'tap SEL\ntap SEL\nexpect valid 1\nflash_dump out:'+fixture+'.bin\n')
    run(script);return (out/(fixture+'.bin')).read_bytes()
assert key_audit(True)==key_audit(False),'keyboard changed a project or save destination'
# Audition every kit with a custom shaker and a quiet drum fader. Returning
# to the original kit must preserve the entire saved project byte for byte.
def kit_audit(browse):
    script=out/'kit-controls.txt';fixture='switched' if browse else 'untouched'
    cmds=['tap LFO','spin K2 -53','spin K4 12','tap ENV','spin K1 5','spin K2 -8',
          'tap ENV','tap ENV','spin K1 -48','spin K2 13','spin K3 -17','spin K4 7','tap LFO']
    if browse:
        cmds+=['spin K1 -36']
        for i in range(36):
            if i:cmds+=['spin K1 1']
            cmds+=[f'expect kit {i}','tapkey w5']
        cmds+=['spin K1 -34']
    cmds+=['expect kit 1','tap SAVE','tap SEL','tap SEL','reboot','expect valid 1',
           'expect drumRoom 57',f'flash_dump out:{fixture}.bin']
    script.write_text('\n'.join(cmds)+'\n');run(script)
    return (out/(fixture+'.bin')).read_bytes()
assert kit_audit(True)==kit_audit(False),'kit browsing changed saved mix or pad edits'
def boot_motion():
    # Each hit has its own cut. Allow a display tick and one audio block
    # before the capture sees it. Detect a returned static title separately.
    from PIL import ImageChops,ImageStat
    script=out/'motion.txt'
    script.write_text('expect splash_lit.0.239 0\n'+''.join(f'wait 16\nshot motion{i}.png\n' for i in range(1,69)))
    run(script)
    def diff(a,b):return sum(ImageStat.Stat(ImageChops.difference(a,b)).mean)/3
    frames=[]
    for i in range(1,69):
        path=out/f'motion{i}.png'
        with Image.open(path) as frame:frames.append(frame.convert('RGB'))
        path.unlink()
    change={16*i:diff(a,b) for i,(a,b) in enumerate(zip(frames,frames[1:]),2)}
    for sample in (9702,17052,24402,31752,39102):
        hit=sample/44.1
        assert max(v for t,v in change.items() if hit<=t<hit+34)>20,hit
    a,b=[Image.open(out/name).convert('RGB') for name in ('title.png','hold.png')]
    assert diff(a,b)>5,'background stopped moving behind title'
    # Anti-aliased edges can cross the threshold over the moving plate.
    # A shifted glyph changes hundreds of pixels; allow a few edge pixels.
    ma,mb=[im.getchannel('G').point(lambda g:255 if g>180 else 0) for im in (a,b)]
    assert ma.getbbox()==mb.getbbox() and ma.histogram()[255]>3000
    assert ImageChops.difference(ma,mb).histogram()[255]<24,'title text moved with background'
    script.write_text('tap GLO\ntap GLO\nspin K2 1\ntap SAVE\ntap SEL\ntap SEL\nreboot\nwait 2200\nshot still1.png\nwait 2600\nshot still2.png\n')
    run(script)
    assert (out/'still1.png').read_bytes()==(out/'still2.png').read_bytes()
boot_motion()
assert (out/'ready.png').read_bytes()!=(out/'hold.png').read_bytes()
sheet=Image.new('RGB',(960,960),'#11051d')
for i,name in enumerate(('tear','hold','band','live','kit','rack','song','sleeves','shape','roll','shell','channel','demos','sounds')):
    img=Image.open(out/(name+'.png'))
    sheet.paste(img,(i%4*240,i//4*240))
def analyze(name):
    with wave.open(str(out/name)) as f:
        assert f.getframerate()==44100 and f.getsampwidth()==2
        data=array.array('h',f.readframes(f.getnframes()))
    peak=max(map(abs,data)); rms=math.sqrt(sum(v*v for v in data)/len(data))
    print(name,len(data)/88200,'seconds, peak',peak,'RMS',round(rms,1))
    assert peak<32000
    return data
audio=analyze('band.wav')
assert not any(analyze('panic.wav'))
snare=analyze('snare.wav')
assert max(map(abs,snare[0::2]))>250 and not any(snare[1::2]), 'dry, hard-left snare after reboot'
# Catch kicks whose low tail masks the recorded attack. Check the first
# 15 ms for beater detail and a sustained, then decaying, drum body.
for kit in (1,4):
    script=out/'kick.txt'
    script.write_text(f'master 3000\ntap LFO\nspin K1 -36\nspin K1 {kit}\nspin K4 -100\nwait 500\nwav kick{kit}.wav\npacket 99 24 59\nwait 450\nwavstop\n')
    run(script)
    signal=analyze(f'kick{kit}.wav')[::2]
    def power(x):return sum(i*i for i in x)/len(x)
    onset=signal[:662];body=signal[1102:3528]
    assert power([b-a for a,b in zip(onset,onset[1:])])>.002*power(onset),kit
    assert power(onset)>power(body)>20*power(signal[8820:13230]),kit
# Compare Oxford's tom attacks with its snare at equal velocity. Check the
# upper-band stick transient as well as the shell, so a louder sine won't pass.
attacks=[]
for lane in (1,6,7):
    script=out/'pad.txt'
    script.write_text(f'master 3000\ntap LFO\nspin K1 3\nexpect kit 4\nspin K4 -100\nwait 500\nwav pad{lane}.wav\npacket 99 {36+lane:02x} 60\nwait 400\nwavstop\n')
    run(script)
    x=analyze(f'pad{lane}.wav')[::2][:882]
    attacks.append((power(x),power([b-a for a,b in zip(x,x[1:])])))
for onset,stick in attacks[1:]:
    assert .35*attacks[0][0]<onset<2.5*attacks[0][0] and stick>.12*attacks[0][1],attacks
assert max(audio[:15000])==0 and max(audio[22000:110000])>500 and max(audio[400000:])>1000
def rms_at(ms):
    samples=audio[ms*882//10:(ms+32)*882//10]
    return math.sqrt(sum(x*x for x in samples)/len(samples))
for sample in [9702,17052,24402,31752,39102]:
    before=max(map(abs,audio[2*(sample-300):2*sample]))
    after=max(map(abs,audio[2*sample:2*(sample+300)]))
    assert after>max(250,2*before),(sample,before,after)
assert rms_at(1210)>rms_at(2750)*3
run('tests/loop.txt')
count=analyze('count.wav')
for ms in range(0,2000,500):
    assert max(map(abs,count[ms*882//10:(ms+65)*882//10]))>100,'muted-kit count-in'
    assert max(map(abs,count[(ms+80)*882//10:(ms+270)*882//10]))<20
for name in ['repeat.wav','pitched.wav']:
    replay=analyze(name)
    # Two distinct second passes with hands off the panel at 120 BPM.
    for i in [0,176400]:assert max(map(abs,replay[i:i+176400]))>250
assert max(map(abs,analyze('undone.wav')))<30

# Compare real stereo output. An audition or clock reset before the requested
# downbeat changes the prefix; a dropped launch leaves the suffix identical.
def cue_audio(label,commit):
    script=out/(label+'.txt')
    script.write_text('spin SELECT 10\nwait 500\nwav '+label+'.wav\ntap PLAY\nwait 500\ntap EDIT\nspin SELECT 3\n'+
                      ('tap SEL' if commit else 'wait 80')+'\nwait 1900\nwavstop\n')
    run(script);return analyze(label+'.wav')
straight=cue_audio('straight',False);jump=cue_audio('jump',True)
assert straight[:175000]==jump[:175000], 'cue disturbed the playing bar'
assert straight[178000:]!=jump[178000:], 'cue failed to launch'
run('tests/variations.txt')
loop=analyze('variation.wav')
# Only drums are audible here. Both copies and the wrap must hit on time
# after reboot, with the same backbeat in the two different bars.
for ms in (0,500,2000,2500,4000):
    onset=loop[ms*882//10:(ms+65)*882//10]
    assert max(map(abs,onset))>300,ms

# Simulate a damaged sheet after two complete saves. A subsequent failed
# save must not overwrite the only valid side.
def flash_case(script):
    path=out/'flash-test.txt';path.write_text(script.replace('flash_dump ','flash_dump out:').replace('flash_load ','flash_load out:'));run(path)
save='tap SAVE\ntap SEL\ntap SEL\n'
flash_case('spin SELECT 7\n'+save+'spin SELECT 9\n'+save+'flash_dump two.bin\n')
image=bytearray((out/'two.bin').read_bytes())
image[0xae000+256]^=1
(out/'damaged.bin').write_bytes(image)
flash_case('flash_load damaged.bin\nreboot\nexpect bpm 117\nspin SELECT 8\nflash_fail 1\n'+save+
           'flash_fail 0\nreboot\nexpect bpm 117\nspin SELECT 6\n'+save+'reboot\nexpect bpm 123\nflash_dump repaired.bin\n')
image=bytearray((out/'repaired.bin').read_bytes());image[0xae000+256]^=1
(out/'damaged.bin').write_bytes(image)
flash_case('flash_load damaged.bin\nreboot\nexpect bpm 117\n')
for mode in ('mute','silent'):
    path=out/(mode+'.txt')
    path.write_text(('master 0\n' if mode=='mute' else 'tap GLO\ntap GLO\nspin K1 1\ntap SAVE\ntap SEL\ntap SEL\nreboot\n')+f'wav {mode}.wav\nwait 5800\nwavstop\n')
    run(path)
    assert not any(analyze(mode+'.wav'))

# Verify the audio, not just the layout: feed the same sustained key to three routings.
def take(label,route):
    script=out/(label+'.txt')
    script.write_text('spin K4 50\ntap FX\nspin K1 62\nspin SELECT 1\nspin K1 62\nspin SELECT -1\n'+route+'tap HOME\nwait 850\nwav '+label+'.wav\nkey 9 down\nwait 800\nkey 9 up\nwait 500\nwavstop\n')
    run(script)
    return analyze(label+'.wav')
serial=take('series','wait 160\n')
swapped=take('fuzz-first','spin K2 1\nwait 159\n')
parallel=take('parallel','tap OCT+\ntap OCT+\n')
for bus in (swapped,parallel):
    assert sum(abs(a-b) for a,b in zip(serial,bus))>sum(map(abs,serial))*.05

# Audition one held key at a time through the ordinary preset selector. The
# short release and dry path prevent the previous patch's tail masking a silent one.
script=out/'audition.txt'
lines=['tap GLO','spin K4 -100','tap ENV','spin K1 -100','spin K2 -100','spin PRESET -256','spin PRESET 159']
for index in range(160,256):
    lines.extend(['spin PRESET 1',f'expect patch {index}','key 9 down',f'wav p{index}.wav','wait 360','wavstop','key 9 up','wait 40'])
lines.extend(['expect patch 255','tap ENV','wait 250','shot diiv.png','tap SEL','expect room 6',
              'spin SELECT -5','spin PRESET -3','tap SEL','expect patch 236','expect room 6',
              'spin PRESET 1','tap SEL','expect patch 237','expect room 7','expect valid 1',
              'tap FX','wait 350','shot strings.png'])
script.write_text('\n'.join(lines)+'\n');run(script)
for i,name in enumerate(('diiv','strings')):sheet.paste(Image.open(out/(name+'.png')),(480+i*240,720))
sheet.save(out/'review.png')
for index in range(160,256):
    with wave.open(str(out/f'p{index}.wav')) as f:
        data=array.array('h',f.readframes(f.getnframes()))
    assert 60<max(map(abs,data))<32000,index
print('96 newly selectable patches rendered')

# Feed the same impulse to each native wet-only room and check stereo and decay.
with wave.open(str(out/'impulse.wav'),'wb') as f:
    f.setparams((2,2,44100,0,'NONE',''))
    f.writeframes(array.array('h',[31000,31000]*10+[0]*88200).tobytes())
for n in (6,7,8,9,10):
    commands=['tap GLO','spin K3 100','spin K4 100','tap FX','spin SELECT 5','spin PRESET -16',f'spin PRESET {n+5}',f'expect type {n+5}']
    for i in range(6):
        commands.extend(['spin SELECT -6',f'spin SELECT {i}',f'spin K1 {100 if i==5 else -100}'])
    commands.extend(['wait 600',f'wav room{n}.wav','usb_play impulse.wav','wait 1300','wavstop'])
    script.write_text('\n'.join(commands)+'\n');run(script)
    wet=analyze(f'room{n}.wav')
    assert wet[::2]!=wet[1::2] and max(map(abs,wet[16000:]))>1
