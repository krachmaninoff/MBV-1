"""Offline sustained-play and reverb stability test. No audio device needed."""
from array import array
from pathlib import Path
import math, os, subprocess, sys, wave

root=Path(__file__).resolve().parents[1]
os.chdir(root)
host=root/'app/build/host/mbv1_host'
out=root/'build/check'
out.mkdir(parents=True,exist_ok=True)
def measure(label,script):
    path=out/'stress.txt'
    path.write_text(script)
    subprocess.run([host,path,out],executable=host,check=True,stdout=subprocess.DEVNULL)
    with wave.open(str(out/'stress.wav')) as wav:
        levels=[];peak=0
        while raw:=wav.readframes(44100):
            data=array('h',raw)[::16]
            if len(data)<2600:break
            peak=max(peak,max(map(abs,data)))
            levels.append(round(10*math.log10(max(1,sum(v*v for v in data)/len(data))/32768**2)))
        print(label,'peak',peak,'dBFS per second',levels if len(levels)<30 else levels[:10]+['...']+levels[-20:],flush=True)
        return levels,peak

checks=[]
if '--quick' not in sys.argv:
    levels,peak=measure('factory','master 4096\ntap PLAY\nwav stress.wav\nwait 114000\ntap PLAY\nwait 12000\nwavstop\n')
    checks.append((max(levels[15:-12])<=max(levels[:15])+8 and levels[-1]<-65,'factory'))
for i in range(11):
    setup=f'master 4096\ntap FX\nspin SELECT 5\nspin PRESET -16\nspin PRESET {i+5}\nexpect type {i+5}\nspin K1 100\nspin K4 100\ntap HOME\nspin K3 100\n'
    levels,peak=measure(i,setup+'tap PLAY\nwav stress.wav\nwait 12500\ntap PLAY\nwait 14000\nwavstop\n')
    checks.append((levels[-1]<-65 and peak<31000,i))
assert all(ok for ok,_ in checks),checks
