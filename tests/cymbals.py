"""Fast repeated notes, transport-free: check rendered signal and decay."""
import array,math,subprocess,wave
from pathlib import Path
root=Path(__file__).resolve().parents[1]
host=root/'app/build/host/mbv1_host';out=root/'build/soundcheck';out.mkdir(parents=True,exist_ok=True)
def record(name,body):
    script=out/'metal.txt';script.write_text('master 3000\ntap GLO\nspin K4 -100\nspin K2 -100\ntap LFO\nspin K4 -100\nwait 500\nwav '+name+'.wav\n'+body+'wavstop\n')
    subprocess.run([host,script,out],executable=host,check=True,stdout=subprocess.DEVNULL)
    with wave.open(str(out/(name+'.wav'))) as f:return array.array('h',f.readframes(f.getnframes()))
def rms(a):return math.sqrt(sum(x*x for x in a)/len(a))
def strokes(lane,bpm,div,n):
    spacing=240000/(bpm*div)
    return ''.join(f'packet 99 {36+lane:02x} 60\nwait {round((i+1)*spacing)-round(i*spacing)}\n' for i in range(n))
for bpm in (90,120,165):
    for div in (8,16):
        sections=[]
        for lane in (2,3,9,8):sections.append(strokes(lane,bpm,div,16)+'wait 2400\n')
        audio=record(f'plates-{bpm}-{div}',''.join(sections))
        assert 100<max(map(abs,audio))<30000
        span=240000*16/(bpm*div);start=0
        for lane in (2,3,9,8):
            cut=lambda t:round((start+t)*44.1)*2
            beats=[rms(audio[cut(span*j/16):cut(span*(j+1)/16)]) for j in range(16)]
            assert min(beats)>10 and max(beats)/min(beats)<6,(bpm,div,lane,beats)
            assert rms(audio[cut(span+2100):cut(span+2340)])<5,(bpm,div,lane)
            start+=span+2400
        print(bpm,div,'four sustained runs OK, peak',max(map(abs,audio)))
dry=record('room-dry',strokes(1,120,8,1)+'wait 1900\n')
wet=record('room-wet','spin K4 100\nwait 400\n'+strokes(1,120,8,1)+'wait 1900\n')
assert max(map(abs,dry[88200:]))<15 and rms(wet[88200:116000])>8
assert wet[::2]!=wet[1::2]
print('Independent stereo drum reverb with guitar rack off')

def tail(name,space,decay,tone,mix):
    setup=f'tap ENV\nspin SELECT 3\nspin K1 -1\nspin K1 {space}\nspin K2 -100\nspin K2 {decay}\nspin K3 -100\nspin K3 {tone}\nspin K4 {mix}\nwait 500\n'
    x=record(name,setup+strokes(1,120,8,1)+'wait 6500\n')[44100:]
    assert max(map(abs,x))<30000 and x[::2]!=x[1::2]
    return x
for i,space in enumerate(('plate','hall')):
    long=tail(space,i,88,68,80);short=tail(space+'-short',i,12,68,80)
    for t in (1,2,3,5):print(space,t,'s RMS',round(rms(long[88200*t:88200*t+22050]),2))
    assert rms(long[88200:110250])>max(5,5*rms(short[88200:110250]))
    assert rms(long[-44100:])<2
    dark=tail(space+'-dark',i,88,0,80)
    def treble(a):
        s=a[44100:88200:2];return rms([x-y for x,y in zip(s,s[1:])])/rms(s)
    assert treble(long)>treble(dark)*1.25
    quiet=tail(space+'-quiet',i,88,68,40)
    for start in [44100,88200]:
        assert 1.8<rms(long[start:start+22050])/rms(quiet[start:start+22050])<2.1
