"""Check release inputs and stage only public assets. No device or network access."""
import argparse, hashlib, json, os, re, shutil, subprocess, zipfile
from pathlib import Path

root=Path(__file__).resolve().parents[1]
os.chdir(root)
plan=json.loads(Path('release.json').read_text())
tag=plan['tag']
maker='krachmaninoff'
site=f'https://{maker}.github.io/MBV-1/'
out=Path('build/release')
notices=['LICENSE','THIRD_PARTY.md','midiverb/LICENSE','base/LICENSE','base/LICENSING.md',
         'base/bsp/LICENSE','base/bsp/NOTICE','base/bsp/LICENSING.md','base/bsp/LICENSES/Apache-2.0.txt',
         'base/assets/fonts/Barlow-OFL.txt']
pins={'base':'f5a9d4f89765a285c2d32b9acdf99bae33dc76ec',
      'base/bsp':'3b42718c7987da38df2fa1f74c78d764a286e0ab',
      'midiverb':'b92e133c5c7db8d7a2fcbbffe4eed41945a3da2b'}

def check(ok,why):
    if not ok:raise SystemExit(why)

def git(*args):return subprocess.check_output(['git',*args],encoding='utf8').strip()
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def metadata():
    import tomllib
    from PIL import Image
    app=tomllib.loads(Path('app/fm1.toml').read_text())
    hub=json.loads(Path('fmhub.json').read_text())
    fw=json.loads(Path('firmware.json').read_text())
    version=re.search(r'#define APP_VERSION "([^"]+)"',Path('app/app.h').read_text())[1]
    check(tag=='v'+version and re.fullmatch(r'v\d+\.\d+\.\d+',tag),'tag / version mismatch')
    check(plan['identity']==app['id_prefix']+'00' and re.fullmatch(r'FM-1_\d{3,8}',plan['identity']),'identity mismatch')
    check(hub['author']==fw['author']==app['author']==maker,'maker mismatch')
    check(hub['play']==fw['site']==app['site']==site and fw['name']=='MBV-1','site or name mismatch')
    # Firmware Hub currently uses the first kind for its category filter.
    kinds=hub['kinds']
    check(isinstance(kinds,list) and kinds and kinds[0]=='groove' and
          all(k in ('groove','synth','drums','chords','tracker','other') for k in kinds) and
          len(set(kinds))==len(kinds),'invalid or duplicate Hub categories')
    check(hub['devices']==['m-vave-fm-1'],'wrong device')
    check(set(hub)<=set('what author kinds devices play cheat image color sounds verify video'.split()),'unsupported Hub keys')
    check(20<=len(hub['what'])<=300 and not re.search(r'[<>{}`]|https?://',hub['what']),'invalid description')
    sounds=hub['sounds']
    check(sounds.startswith('CC0: Virtuosity Drums') and len(sounds)<=300 and
          all(term in sounds for term in ('Versilian Studios','Karoryfer Samples','MBV-1','supplied MIDI')) and
          not re.search(r'[<>{}`]|https?://',sounds),'review sound provenance')
    check(re.fullmatch('#[A-Fa-f0-9]{6}',hub['color']),'invalid colour')
    if 'verify' in hub:check(re.fullmatch(r'hub-[0-9a-f]+',hub['verify']),'invalid ownership code')
    card=Path('docs/card.png');check(hub['image']==fw['screenshot']==card.as_posix(),'card mismatch')
    with Image.open(card) as im:
        check(im.format=='PNG' and im.size==(240,240) and card.stat().st_size<=300000,'invalid card')
        im.verify()
    screens=list(Path('docs/screens').glob('*.png'))
    check(len(screens)==24 and len({digest(p) for p in screens})==24,'expected 24 distinct captures')
    for p in screens:
        with Image.open(p) as im:
            check(im.size==(240,240) and im.format=='PNG',f'bad screenshot: {p}')
            im.verify()
    check(digest(card)==digest(Path('docs/screens/boot.png')),'stale Hub card')
    check(hub['cheat']==site+'manuals.html' and Path('web/manuals.html').is_file(),'bad cheat link')
    check(hub['video']==site+'MBV-1.mp4' and Path('docs/MBV-1.mp4').is_file(),'bad video link')
    for name in ('MBV-1.pdf','MBV-1-quick-start.pdf','MBV-1-controls.pdf'):
        check((Path('docs')/name).is_file(),f'missing {name}')
    for directory,rev in pins.items():
        check(git('-C',directory,'rev-parse','HEAD')==rev and not git('-C',directory,'status','--porcelain'),f'check {directory} pin and working tree')
    blocked=[p for p in git('ls-files').splitlines() if p.lower().endswith(('.mid','.midi','.fwsc','.wav','.syx','.rom','.sf2','.env','.pem')) or p.startswith(('build/','midi-classics/'))]
    check(not blocked,f'Private or generated files tracked: {blocked}')
    check(fw['hardware']['flash']==['856014','B36014'],'flash parts need review')
    check(fw['source']==app['repo']==f'https://github.com/{maker}/MBV-1','source link mismatch')
    print(tag,plan['identity'],'Hub metadata, local links, dependencies and privacy checks passed')

def approved(review_main=False,report=False):
    required=['tested_from_v15','tested_from_custom','tested_return','tested_save_reboot','distribution_reviewed']
    record=plan
    if review_main:
        # A tagged build can be tested before sign-off. Only evidence and
        # the initial Hub verification code can follow the tag on main.
        main=git('rev-parse','refs/remotes/origin/main')
        git('merge-base','--is-ancestor','HEAD',main)
        if main!=git('rev-parse','HEAD'):
            changed=set(git('diff','--no-renames','--name-only','HEAD',main).splitlines())
            check(changed<={'fmhub.json','release.json','docs/RELEASE.md'},'main differs from the tagged release')
            record=json.loads(git('show',main+':release.json'))
            check(set(record)==set(plan) and all(record[k]==v for k,v in plan.items() if k not in required),
                  'candidate identity, tag or digest changed')
            hub=json.loads(git('show',main+':fmhub.json'))
            original=json.loads(Path('fmhub.json').read_text())
            if hub!=original:
                check('verify' not in original and re.fullmatch('hub-[0-9a-f]+',hub.pop('verify','')) and hub==original,
                      'only the Hub verification code may be added')
    missing=[k for k in required if record.get(k) is not True]
    check(re.fullmatch('[a-f0-9]{64}',plan['sha256']),'missing tested SHA-256')
    check(os.environ.get('GITHUB_REF_NAME',tag)==tag,'unexpected release tag')
    check(git('rev-list','--count','HEAD')=='1' or tag!='v1.0.0','initial public release needs one root commit')
    check(git('show','-s','--format=%an/%cn','HEAD')==maker+'/'+maker,'unexpected Git identity')
    if report:
        with open(os.environ['GITHUB_OUTPUT'],'a',encoding='utf8') as out:
            print('approved='+('false' if missing else 'true'),file=out)
        if missing:print('::warning::Release on hold. Pending release checks: '+', '.join(missing))
    else:check(not missing,'Pending release checks: '+', '.join(missing))

def package():
    firmware=Path('app/build/mbv1.fwsc')
    check(digest(firmware)==plan['sha256'],'Package differs from approved candidate; test the new hash before changing release.json')
    # Windows generators write CRLF; compare normalized line endings and ship the tracked file.
    check(Path('app/build/firmware.json').read_text(encoding='utf-8')==Path('firmware.json').read_text(encoding='utf-8'),'stale metadata')
    out.mkdir(parents=True,exist_ok=True)
    prefix='MBV-1-'+tag
    names={prefix+'.fwsc':firmware,'firmware.json':Path('firmware.json'),
           prefix+'-controls.pdf':Path('docs/MBV-1-controls.pdf'),prefix+'-manual.pdf':Path('docs/MBV-1.pdf'),
           prefix+'-quick-start.pdf':Path('docs/MBV-1-quick-start.pdf')}
    archive=prefix+'-notices.zip';gallery=prefix+'-screens.zip'
    check(not {p.name for p in out.iterdir()}-set(names)-{archive,gallery,'SHA256SUMS'},'unexpected file in build/release')
    for name,p in names.items():shutil.copyfile(p,out/name)
    with zipfile.ZipFile(out/archive,'w') as z:
        for name in notices:
            z.writestr(zipfile.ZipInfo(name),Path(name).read_bytes().replace(b'\r\n',b'\n'),compress_type=zipfile.ZIP_DEFLATED)
    with zipfile.ZipFile(out/gallery,'w') as z:
        for path in sorted(Path('docs/screens').glob('*.png')):
            z.writestr(zipfile.ZipInfo('screens/'+path.name),path.read_bytes())
        for path in sorted(Path('docs').glob('help-*.png')):
            if path.stem!='help-concept':z.writestr('help/'+path.name,path.read_bytes())
        for name in ['card.png','release.jpg','contact.png','pages.png','player.png','phone.png','listening.png','walkthrough.jpg','live-labels.png','panel.png','control-map.png','control-tasks.png']:
            z.writestr(zipfile.ZipInfo(name),(Path('docs')/name).read_bytes())
    lines=[f'{digest(out/name)}  {name}\n' for name in sorted([*names,archive,gallery])]
    (out/'SHA256SUMS').write_text(''.join(lines),encoding='ascii',newline='\n')
    print(''.join(lines))

def pages():
    if __package__:
        from . import manuals
    else:
        import manuals
    # Deploy only the named site assets, never a general build directory.
    dest=Path('build/pages');dest.mkdir(parents=True,exist_ok=True)
    media=('MBV-1.pdf','MBV-1-quick-start.pdf','MBV-1-controls.pdf','MBV-1.mp4','boot.mp4','card.png','walkthrough.jpg','release.jpg','contact.png')
    allowed={'index.html','manuals.html',*media,*('notices/'+p for p in notices)}
    # Keep the link in the original release and cached Hub cards playable.
    legacy=None
    if git('tag','--list','v1.0.0'):
        old=json.loads(git('show','v1.0.0:fmhub.json'))['video']
        legacy=old.removeprefix(site)
        check(re.fullmatch(r'[A-Za-z0-9_-]+\.mp4',legacy),'unexpected legacy video path')
        allowed.add(legacy)
    allowed.update('screens/'+p.name for p in Path('docs/screens').glob('*.png'))
    allowed.update('words/'+p.name for p in Path('build/site/words').glob('*.json'))
    for path in dest.rglob('*'):
        check(not path.is_symlink() and (path.is_dir() or path.relative_to(dest).as_posix() in allowed),f'unexpected Pages entry: {path}')
    shutil.copyfile('build/site/index.html',dest/'index.html')
    for name in media:
        shutil.copyfile(Path('docs')/name,dest/name)
    manuals.render(dest,tag)
    if legacy:shutil.copyfile('docs/MBV-1.mp4',dest/legacy)
    (dest/'screens').mkdir(exist_ok=True)
    for src in Path('docs/screens').glob('*.png'):shutil.copyfile(src,dest/'screens'/src.name)
    for name in notices:
        target=dest/'notices'/name;target.parent.mkdir(exist_ok=True,parents=True)
        shutil.copyfile(name,target)
    for p in Path('build/site/words').glob('*.json'):
        check(re.fullmatch(r'[0-9a-f]+\.json',p.name),'unexpected reader data')
        (dest/'words').mkdir(exist_ok=True);shutil.copyfile(p,dest/'words'/p.name)

if __name__=='__main__':
    args=argparse.ArgumentParser()
    args.add_argument('task',choices=('check','package','pages','approved'))
    args.add_argument('--review-main',action='store_true',help='check release evidence from origin/main at tag time')
    args.add_argument('--report-status',action='store_true',help='report approval as a GitHub Actions step output')
    opts=args.parse_args();op=opts.task
    if op=='approved':approved(opts.review_main,opts.report_status)
    else:
        metadata()
        if op=='package':package()
        if op=='pages':pages()
