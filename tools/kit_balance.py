"""Offline pad and in-band kit audit. Build the host first; requires NumPy.

Run with 'before' on the untrimmed host and 'after' on the candidate.
Use 'generate' only when replacing the calibration from the 'before' audit.
Uses panel operations and individual strikes; no external music or samples.
"""
import argparse, functools, json, re, subprocess, wave
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np

ROOT=Path(__file__).resolve().parents[1]
HOST=ROOT/'app/build/host/mbv1_host'
OUT=ROOT/'build/kit-balance'
RATE=44100
OXFORD=4
PADS='kick snare hat open rim shaker tom1 tom2 crash ride tamb wood clap sub bell air'.split()
VELOCITIES=(62,105)

def db(power):return 10*np.log10(np.maximum(power,1.e-14))

def power(x):return np.mean(x*x)

@functools.cache
def weights(n):
    # Frequency response of the two K weighting biquads at 44.1 kHz.
    z=np.exp(-2j*np.pi*np.fft.rfftfreq(n))
    shelf=(1.53084123-2.650979995*z+1.16907908*z*z)/(1-1.66365511*z+.71259543*z*z)
    low=(1-z)**2/(1-1.98916967*z+.98919904*z*z)
    return abs(shelf*low)**2

def hit_level(x):
    # Retain short attacks and bass weight without matching long and short
    # decays to the same energy. x begins immediately before the hit.
    x=x[:16384];p=abs(np.fft.rfft(x))**2
    weighted=db(2*np.dot(p,weights(len(x)))/len(x)**2)
    attack=db(power(x[:1536]))
    return [.55*weighted+.30*attack+.15*db(power(x)),attack,db(max(abs(x))**2)]

def program_level(x):
    # Continuous four-bar windows at a common master level. No peak matching.
    n=4096;x=x[:len(x)//n*n].reshape(-1,n,2)
    p=np.mean(abs(np.fft.rfft(x,axis=1))**2,axis=(0,2))
    return db(2*np.dot(p,weights(n))/n**2)

def load(path):
    with wave.open(str(path)) as f:
        assert f.getframerate()==RATE and f.getsampwidth()==2 and f.getnchannels()==2
        return np.frombuffer(f.readframes(f.getnframes()),'<i2').reshape(-1,2)/32768.

def record(folder,name,commands):
    script=folder/(name+'.txt')
    script.write_text('\n'.join(['master 4096',*commands,'expect valid 1'])+'\n')
    subprocess.run([HOST,script,folder],cwd=ROOT,executable=HOST,check=True,stdout=subprocess.DEVNULL)

def measure(pair):
    version,kit=pair;folder=OUT/version/f'{kit+1:02}'
    folder.mkdir(parents=True,exist_ok=True)
    choose=['tap LFO','spin K1 -36',f'spin K1 {kit}',f'expect kit {kit}']
    # A blank project gives every pad the same nominal level, with no room.
    cmds=['tap SAVE','spin K1 3','tap SEL','tap SEL',*choose,'spin K4 -100','wait 500']
    for lane in range(16):
        for velocity in VELOCITIES:
            cmds.extend([f'wav {lane}-{velocity}.wav',f'packet 99 {36+lane:02x} {velocity:02x}','wait 400','wavstop','wait 1300'])
    record(folder,'pads',cmds)
    hits=[]
    for lane in range(16):
        levels=[]
        for velocity in VELOCITIES:
            path=folder/f'{lane}-{velocity}.wav';levels.append(hit_level(load(path)[:,0]));path.unlink()
        hits.append(levels)
    # Factory A, scene E. Run the same four-bar beat with and without
    # the accompaniment, including the same number of panel detents.
    intro=['tap HOME','spin SELECT 4','tap SEL','expect scene 4',*choose]
    groove=['tap SEQ','spin K1 16','tap SEQ','expect beat 16', 'wait 600']
    for name in ('band','dry'):
        stem=['spin K4 -100' if name=='dry' else 'wait 1','tap GLO','spin ALGO -5']
        for j in range(5):stem+=['spin K1 -100' if name=='dry' else 'wait 1','spin ALGO 1']
        stem+=['expect track 5']
        record(folder,name,intro+stem+groove+[f'wav {name}.wav','tap PLAY','wait 8640','wavstop'])
    band=load(folder/'band.wav');dry=load(folder/'dry.wav')
    assert .001<power(band)<.3 and abs(band).max()<.99 and abs(dry).max()<.99
    return dict(pads=hits,dry=program_level(dry),band=program_level(band))

def save(path,clips):
    with wave.open(str(path),'wb') as f:
        f.setparams((2,2,RATE,0,'NONE',''))
        for clip in clips:
            n=2205;clip[:n]*=np.linspace(0,1,n)[:,None];clip[-n:]*=np.linspace(1,0,n)[:,None]
            f.writeframes((clip*32767).astype('<i2').tobytes());f.writeframes(bytes(RATE))

def report(version,results):
    pads=np.array([r['pads'] for r in results]);levels=pads[:,:,0,0]*.3+pads[:,:,1,0]*.7
    print(version,'pad spread (dB)',dict(zip(PADS,np.round(np.ptp(levels,axis=0),1).tolist())))
    for key in ('dry','band'):
        a=np.array([r[key] for r in results]);print(key,'range %.2f dB; Oxford %.2f; min %.2f max %.2f'%(np.ptp(a),a[OXFORD],a.min(),a.max()))
    if version=='before':return
    assert np.all(pads[:,:,1,1]>pads[:,:,0,1]),'lost velocity response'
    if version=='after' and (OUT/'before.json').exists():
        previous=json.loads((OUT/'before.json').read_text())
        # The half-open layer is deliberately quieter for ghost strokes.
        for lane in range(16):
            assert np.allclose(pads[OXFORD,lane,1],previous[OXFORD]['pads'][lane][1],atol=.01)
        for key in ('dry','band'):
            assert np.ptp([r[key] for r in results])<np.ptp([r[key] for r in previous]),key
        for name in ('dry','band'):
            save(OUT/f'AB-{name}.wav',(load(OUT/v/f'{i+1:02}'/(name+'.wav'))[:4*RATE] for i in [1,9,11,17,22,29,33] for v in ['before','after']))

def generate(results):
    # Keep one quarter of the kit's natural contrast. The open hat needs a
    # separate offset: its half-open recording is hotter than the open one.
    pads=np.array([r['pads'] for r in results]);level=pads[:,:,0,0]*.3+pads[:,:,1,0]*.7
    delta=level[OXFORD]-level
    delta[:,3]=pads[OXFORD,3,1,0]-pads[:,3,1,0]
    half=delta[:,3]<-3
    delta[half,3]+=6.4
    # Give the short, dry kits some latitude. Avoid forcing a brushed hit
    # or intentionally muted shaker to sound like a hard stick.
    correction=np.clip(.75*delta,-5,10.5)
    dry=np.array([r['dry'] for r in results])
    correction+=np.clip(.24*(dry[OXFORD]-dry),-.3,.3)[:,None]
    trims=np.rint(64*10**(correction/20)).astype(int)
    assert np.all(trims[OXFORD]==64) and 0<trims.min() and trims.max()<=255
    bank=(ROOT/'app/bank.h').read_text(encoding='utf8').split('const Kit kits[]={')[1].split('};')[0]
    names=re.findall(r'\{"([^"]+)"',bank);assert len(names)==len(results)
    with (ROOT/'app/kit_levels.h').open('w',encoding='ascii',newline='\n') as f:
        print('// SPDX-License-Identifier: GPL-3.0-only',file=f)
        print('// Generated from host measurements by tools/kit_balance.py. 64 = unity.',file=f)
        print('// Pad order:',', '.join(PADS),file=f)
        print('static const uint8_t kitLevels[][16]={',file=f)
        for row,name in zip(trims,names):print('    {'+','.join(f'{v:3}' for v in row)+'}, // '+name,file=f)
        print('};\ntypedef char kit_level_count[sizeof kitLevels/sizeof *kitLevels==KITS?1:-1];',file=f)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('version',choices=['before','after','generate']);version=parser.parse_args().version
    if version=='generate':
        generate(json.loads((OUT/'before.json').read_text()));raise SystemExit
    with ThreadPoolExecutor(5) as pool:results=list(pool.map(measure,[(version,i) for i in range(36)]))
    (OUT/(version+'.json')).write_text(json.dumps(results))
    report(version,results)
