"""Render repeatable panel gestures for A/B listening. Host build required.

Run once before changing the engine with 'before', then again with 'after'.
Only the listening copies are level matched. Analysis uses the raw output.
"""
import json, math, os, subprocess, sys, wave
from pathlib import Path
import numpy as np

root=Path(__file__).resolve().parents[1]
os.chdir(root)
host=root/'app/build/host/mbv1_host'
out=root/'build/soundcheck'
rate=44100
gesture='key 0 down;key 7 down;key 14 down;wait 2200;key 7 up;key 14 up;key 5 down;key 12 down;wait 2200;key 0 up;key 5 up;key 12 up;wait 6000'
single='key 9 down;wait 2700;key 9 up;wait 3600'
exposed='tap GLO;spin K4 -100;tap HOME;spin PRESET -256;'
cases={
    'band':('spin SELECT 1;spin SELECT -1','tap PLAY;wait 14700;tap PLAY;wait 5200',14.7),
    'guitar':(exposed+'spin PRESET 160',single,2.7),
    'lead':(exposed+'spin PRESET 244',single,2.7),
    'chord':('spin PRESET -256;spin PRESET 160',gesture,4.4),
    'wash':('spin PRESET -256;spin PRESET 246;spin K1 36;spin K2 43;spin K3 32;spin K4 26',gesture,4.4),
    'fuzz':('spin PRESET -256;spin PRESET 245;tap ENV;tap ENV;tap SEL;tap HOME',gesture,4.4),
    'bloom':('spin PRESET -256;spin PRESET 160;tap FX;spin SELECT 5;spin PRESET -16;spin PRESET 10;spin K1 23;tap HOME',gesture,4.4),
}
def db(x):return 20*math.log10(max(1.e-9,float(x)))
def rms(a):return np.sqrt(np.mean(a*a))
def read(path):
    with wave.open(str(path)) as f:
        assert f.getframerate()==rate and f.getnchannels()==2
        return np.frombuffer(f.readframes(f.getnframes()),dtype='<i2').reshape(-1,2)/32768.
def report(audio,duration):
    end=round(duration*rate);a=audio[:end];mid=a.mean(1);side=(a[:,0]-a[:,1])*.5
    blocks=mid[:len(mid)//4096*4096].reshape(-1,4096)*np.hanning(4096)
    f=np.fft.rfftfreq(4096,1/rate);p=np.mean(abs(np.fft.rfft(blocks))**2,axis=0);p/=max(1e-20,p.sum())
    # Keep the sign of the mono fold-down: width via phase cancellation is not a win.
    return {k:round(float(v),2) for k,v in dict(peak=db(abs(audio).max()),rms=db(rms(a)),
        side_mid=db(rms(side)/max(1e-10,rms(mid))),mono_loss=db(rms(mid)/rms(a)),
        high_ratio=db(np.sqrt(p[f>=6000].sum())),mid_ratio=db(np.sqrt(p[(f>=500)&(f<3000)].sum())),
        centroid_hz=(p*f).sum(),tone_peak_pct=p.max()*100,
        tail1=db(rms(audio[end+rate:end+rate*2])/rms(a)),tail3=db(rms(audio[end+rate*3:end+int(3.5*rate)])/rms(a))).items()}
def match(name):
    # Use one constant gain per clip (including its entire tail), no limiting.
    a,b=[read(out/f'{ver}-{name}.wav') for ver in ('before','after')]
    end=round(cases[name][2]*rate)
    gains=[1/rms(x[:end]) for x in (a,b)]
    ref=min(.115,.89/max(g*abs(x).max() for x,g in zip((a,b),gains)))
    with wave.open(str(out/f'AB-{name}.wav'),'wb') as f:
        f.setparams((2,2,rate,0,'NONE',''))
        for x,g in zip((a,b),gains):
            x[-2205:]*=np.linspace(1,0,2205)[:,None]
            f.writeframes((x*(g*ref*32767)).astype('<i2').tobytes());f.writeframes(bytes(rate*2))
def run(ver):
    assert ver in ('before','after');out.mkdir(exist_ok=True,parents=True)
    stats={}
    for name,(setup,notes,duration) in cases.items():
        if ver=='before' and name=='bloom':
            setup='spin PRESET -256;spin PRESET 160;tap FX;spin PRESET 3;spin SELECT 5;spin K1 23;tap HOME'
        clip=f'{ver}-{name}.wav';script=out/'panel.txt'
        script.write_text(f'master 4096;{setup};wait 780;wav {clip};{notes};wavstop;expect valid 1;'.replace(';','\n'))
        subprocess.run([host,script,out],executable=host,check=True,stdout=subprocess.DEVNULL)
        stats[name]=report(read(out/clip),duration);print(name,stats[name],flush=True)
        if ver=='after' and (out/f'before-{name}.wav').exists():match(name)
    (out/f'{ver}.json').write_text(json.dumps(stats,indent=2))
    if ver=='after':
        # An audible rack example, with the exact settings in the guide.
        script=out/'six-focus.txt'
        route='tap FX;spin SELECT -6;spin PRESET -32;spin PRESET 11;spin K1 -100;spin K1 36;spin ALGO 1;'+5*'tap SEL;'
        route+='expect focusCount 6;tap OCT+;tap OCT+;tap OCT+;wait 640;shot six-focus.png;tap HOME;'
        script.write_text(('master 4096;spin PRESET -256;spin PRESET 160;'+route+'wait 430;wav six-focus.wav;'+gesture+';wavstop;').replace(';','\n'))
        subprocess.run([host,script,out],executable=host,check=True,stdout=subprocess.DEVNULL)
        print('six-focus',report(read(out/'six-focus.wav'),4.4))
        (out/'listen.txt').write_text('AB files: v1.0.2 first, a half-second gap, then v1.0.3. Constant gain per take; playing RMS matched, not peak normalized.\n'
            'Start with AB-band (Factory A), AB-chord (offset 62), AB-wash (high macros) and AB-fuzz (glide EQ).\n'
            'The dry guitar and lead tests isolate the voice engine. The band and wet tests include changes to the factory board.\n'
            'six-focus.wav: the same open voicing through six Soft Focus pedals at 36%, arranged in two parallel branches.\n')
if __name__=='__main__':run(sys.argv[1])
