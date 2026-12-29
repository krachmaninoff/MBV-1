"""Dry-run by default. Only prune known, ignored MBV-1 intermediates."""
from pathlib import Path
from collections import defaultdict
import argparse, filecmp, os, shutil, subprocess

root=Path(__file__).resolve().parents[1]
os.chdir(root)
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--apply',action='store_true')
parser.add_argument('--final',action='store_true',help='also discard compiler extraction, staged sources, proof renders and debug binaries')
args=parser.parse_args()
groups=defaultdict(list)
def collect(directory,*patterns):
    base=Path(directory)
    for glob in patterns:
        for path in base.glob(glob):
            if not path.is_file() or path.suffix.lower() in ('.mid','.midi','.fwsc','.html'):continue
            if any(d.is_symlink() or d.is_junction() for d in (path,*path.parents)):continue
            if path.resolve()!=root/path:continue
            groups[directory].append(path)

for d in ['build/tools/zigcache','build/tools/ziglocal','tools/__pycache__']:
    collect(d,'**/*')
collect('build/film','f[0-9][0-9][0-9][0-9][0-9].png','take.wav','take.txt','midi_out.txt')
collect('build/private','b[0-9][0-9][0-9].png','boot.txt','midi_out.txt','sim.exe','sim.pdb')
collect('build','mbv1-test.*','plates.png','thumbnail.png','boot-review.png','watch.png')
collect('build/check','p[0-9][0-9][0-9].wav','stress.wav','stress.txt','mute.wav','silent.wav','panic.wav','impulse.wav','fuzz-first.wav','series.wav','parallel.wav','snare.wav','room?.wav')
collect('build/check','band.wav','count.wav','repeat.wav','pitched.wav','undone.wav','two.bin','damaged.bin','repaired.bin','flash-test.txt')
collect('build/check','baseline.txt','oldgrid.png','oldrec.png','oldkit.wav','ride_stats.py')
collect('build/check','straight.wav','straight.txt','jump.wav','jump.txt')
for d in ['build/walkthrough','build/private/walkthrough']:
    if (Path(d)/'MBV-1.mp4').is_file():collect(d,'[0-9][0-9].mp4','[0-9][0-9].png','meta.txt','list.txt','review.jpg')
if args.final:
    collect('build/tools','tc/**/*','fribidi.dll','cc.cmd','rt.a')
    stage=Path('build/private/instrument')
    collect(str(stage),'build/**/*','web/words/*.json','docs/card.png','performance.h')
    for original in Path('app').iterdir():
        candidate=stage/original.name
        if original.is_file() and candidate.is_file() and filecmp.cmp(original,candidate,shallow=False):
            collect(str(stage),original.name)
    # Retire the separate staging build only if the standard build matches.
    package=Path('app/build/mbv1.fwsc')
    for duplicate in [stage/'build/mbv1.fwsc',Path('build/private/MBV-1.fwsc')]:
        if duplicate.is_file() and package.is_file() and duplicate.resolve()==root/duplicate and filecmp.cmp(duplicate,package,shallow=False):
            groups[str(duplicate.parent)].append(duplicate)
    old=Path('build/private/site');wasm=old/'mbv1.wasm';current=Path('build/site/mbv1.wasm')
    if wasm.is_file() and current.is_file() and filecmp.cmp(wasm,current,shallow=False):
        collect(str(old),'mbv1.wasm','words/*.json')
        page=old/'index.html';copy=old.parent/'MBV-1.html'
        if page.is_file() and copy.is_file() and Path('build/MBV-1.html').is_file() and filecmp.cmp(page,copy,shallow=False):
            for path in (page,copy):
                if path.resolve()==root/path:groups[str(path.parent)].append(path)
    collect('app/build','**/*.o','**/*.ll','**/*.pdb','**/*.dis','**/*.elf','gen/*.h','gen/store_probe.c','*.bin','loader/*.bin','host/mbv1_host')
    shots='arp band channel demos diiv hold kit layouts live rack ready review roll shape shell sleeve sleeves snare song sounds strings tear title'
    collect('build/check',*(name+'.png' for name in shots.split()),'page[0-9].png','page[0-9][0-9].png','audition.txt','layouts.txt','series.txt','parallel.txt','fuzz-first.txt','room?.txt','mute.txt','silent.txt','midi_out.txt')
    collect('build','sheet.png','sheet-back.png','listening.png','phone.png','player.png')
    collect('build','guide-1.png','guide-2.png',*(stem+ext for stem in ('before','after','pre-audit','post-audit','render-cost') for ext in ('.exe','.pdb')))
    collect('build/showcase','MBV-1-Ride-cover.jpg','review.jpg')
    collect('build/private','listening.png','phone.png','player.png')
paths={p for files in groups.values() for p in files}
if not paths:print('No intermediates found');raise SystemExit
ignored=subprocess.run(['git','check-ignore','--stdin','-z'],input=b''.join(p.as_posix().encode()+b'\0' for p in paths),capture_output=True,check=True)
if {Path(s.decode()) for s in ignored.stdout.split(b'\0') if s}!=paths:raise SystemExit('Refusing to touch non-ignored files')
total=0;free=shutil.disk_usage(root).free
for directory,files in groups.items():
    size=sum(p.stat().st_size for p in set(files));total+=size
    print(directory,len(set(files)),round(size/1048576,2),'MiB')
if args.apply:
    for p in paths:p.unlink()
    for d in sorted({p for f in paths for p in f.parents if p!=Path('.')},key=lambda p:-len(p.parts)):
        if len(d.parts)>1 and d!=Path('app/build'):
            try:d.rmdir()
            except OSError:pass
    print('Disk free delta:',round((shutil.disk_usage(root).free-free)/1048576,1),'MiB')
print('Removed' if args.apply else 'Would remove',len(paths),'files,',round(total/1048576,2),'MiB')
