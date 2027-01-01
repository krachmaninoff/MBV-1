"""Render the same held chord dry and through each new pedal. Local WAVs only."""
import array, math, subprocess, wave
from pathlib import Path

root=Path(__file__).resolve().parents[1]
host=root/'app/build/host/mbv1_host'
out=root/'build/soundcheck';out.mkdir(parents=True,exist_ok=True)
clips=[]
for name,effect in [('dry',0),('prism',14),('mist',15)]:
    commands=['master 3400','spin PRESET -256','spin PRESET 160','spin K1 15','spin K3 9','tap FX','spin K4 100']
    for i in range(6):
        if i:commands.append('spin SELECT 1')
        commands.append('spin K1 -100')
    commands+=['spin SELECT -6','spin PRESET -16',f'spin PRESET {effect}',f'expect type {effect}',
               'spin K1 -100',f'spin K1 {66 if effect else 0}','tap FX','spin K4 25','wait 720',
               f'wav texture-{name}.wav','wait 220','key 0 down','key 7 down','key 14 down','wait 1650',
               'key 0 up','key 7 up','key 14 up','wait 5400','wavstop','expect valid 1']
    script=out/'textures.txt';script.write_text('\n'.join(commands)+'\n')
    subprocess.run([host,script,out],executable=host,check=True,stdout=subprocess.DEVNULL)
    with wave.open(str(out/f'texture-{name}.wav')) as f:
        assert f.getframerate()==44100 and f.getnchannels()==2
        data=array.array('h',f.readframes(f.getnframes()))
    def rms(x):return math.sqrt(sum(v*v for v in x)/len(x))
    assert 500<max(map(abs,data))<30000
    print(name,'peak',max(map(abs,data)),'tail',round(rms(data[264600:352800]),1),'end',round(rms(data[-22050:]),1))
    clips.append(data)
with wave.open(str(out/'dry-prism-mist.wav'),'wb') as f:
    f.setparams((2,2,44100,0,'NONE',''))
    for data in clips:f.writeframes(data.tobytes())
