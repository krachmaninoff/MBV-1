"""Dry kit comparisons with identical timing and velocity, rendered by MBV-1."""
import array, math, os, subprocess, sys, wave
from pathlib import Path
root=Path(__file__).resolve().parents[1];os.chdir(root)
host=root/'app/build/host/mbv1_host';out=root/'build/soundcheck';out.mkdir(exist_ok=True,parents=True)
version=sys.argv[1];assert version in ('before','after')
script=out/'kit-audit.txt';cmds=['master 3000','tap GLO','spin K4 -100','spin K2 -100','tap LFO','spin PRESET -36','spin K4 -100','wait 500']
for i in range(36):
    if i:cmds.append('spin PRESET 1')
    cmds.extend([f'expect kit {i}',f'wav kit-{i}.wav'])
    for step in range(16):
        if step in (0,7,10):cmds.append('packet 99 24 72')
        if step in (4,12):cmds.append('packet 99 25 6c')
        if step==11:cmds.append('packet 99 25 33')
        if step%2==0:cmds.append('packet 99 27 5e' if step==14 else 'packet 99 26 '+('58' if step%4==0 else '42'))
        cmds.append('wait 144')
    cmds+=['wavstop','wait 740']
script.write_text('\n'.join(cmds)+'\n');subprocess.run([host,script,out],executable=host,check=True,stdout=subprocess.DEVNULL)
def load(i):
    with wave.open(str(out/f'kit-{i}.wav')) as f:return f.readframes(f.getnframes())
def rms(a):return math.sqrt(sum(x*x for x in a)/len(a))
measured=[];clips=[]
for i in range(36):
    x=load(i);v=array.array('h',x);peak=max(map(abs,v));assert 500<peak<31000,(i,peak)
    measured.append(round(20*math.log10(rms(v)/32768),1));clips.append(x)
assert len(set(clips))==36
print('36 dry grooves, RMS dBFS range:',min(measured),max(measured))
def save(name,clips):
    with wave.open(str(out/name),'wb') as f:
        f.setparams((2,2,44100,0,'NONE',''));f.writeframes(b''.join(clips))
save('kits-'+version+'.wav',clips)
if version=='after':
    with wave.open(str(out/'kits-before.wav')) as f:raw=f.readframes(f.getnframes())
    offset=0;ab=[];selected=(1,3,4,9,16,17,20,22,29,33)
    for i,clip in enumerate(clips):
        if i in selected:
            for block in (raw[offset:offset+len(clip)],clip):
                a=array.array('h',block);gain=min(2600/rms(a),29000/max(map(abs,a)))
                ab.append(array.array('h',(round(x*gain) for x in a)).tobytes())
        offset+=len(clip)
    assert offset==len(raw);save('AB-kits.wav',ab)
for i in range(36):(out/f'kit-{i}.wav').unlink()
