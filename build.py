"""MBV-1 build entry. Local tool archives are inputs only; all outputs stay here."""
import os, sys, subprocess, hashlib, tarfile, zipfile, shutil, argparse, importlib.util
from pathlib import Path, PureWindowsPath

root = Path(__file__).resolve().parent
os.chdir(root)
tools = root/'build'/'tools'
tools.mkdir(parents=True,exist_ok=True)
env = dict(os.environ, PYTHONUTF8='1', PYTHONDONTWRITEBYTECODE='1')
win = sys.platform=='win32'
parser=argparse.ArgumentParser()
parser.add_argument('target',nargs='?',default='host',choices=('host','device','web'))
opts=parser.parse_args()
target=opts.target
app=Path('app')
cache = Path(env.get('MBV_CACHE','build/downloads'))
def archive(name, digest):
    path = cache/name
    with path.open('rb') as f:
        if hashlib.file_digest(f,'sha256').hexdigest()!=digest: sys.exit(f'Wrong digest: {path}')
    return path

if win:
    env['PATH']=str(tools)+os.pathsep+env['PATH']
    with tarfile.open(archive('mingw-w64-ucrt-x86_64-fribidi-1.0.18-1-any.pkg.tar.zst',
         '4837d3626349c617aaa2db3d116f9b7ea208b11644f507a6a83eab36bb3ac920')) as tar:
        (tools/'fribidi.dll').write_bytes(tar.extractfile('ucrt64/bin/libfribidi-0.dll').read())
    if target=='device':
        with zipfile.ZipFile(archive('pi32v2-llvm-23.1.8-4-windows-x64.zip',
             'c6369ece528bdb768f5bd70401b0ac028955f0260e4672794bebc80da9a6c5cb')) as z:
            if not (tools/'tc').exists(): z.extractall(tools/'tc')
        tc = next((tools/'tc').glob('*/bin/clang.exe')).parent
        for name in ['clang','ld.lld']:
            if not (tc/name).exists(): os.link(tc/(name+'.exe'),tc/name)
        env['FM1B_OPEN_TC']=str(tc)
if target=='device':
    tc = Path(env['FM1B_OPEN_TC'])
    rt = tc.parent/'lib/clang/23/lib/pi32v2/libclang_rt.builtins.a'
    shutil.copyfile(rt,tools/'rt.a')
    env.update(FM1B_OPEN_LDFLAGS='build/tools/rt.a',FM1B_OPEN_CFLAGS='-DLCD_BAUD=4u -ffp-contract=off')
    env['AC79_SDK']=str(Path(env['AC79_SDK']).resolve())
args = ['--host'] if target!='device' else ['--sdk',env['AC79_SDK']]
# Keep the platform's Windows-style build label stable on the Linux release
# runner. Archive checkouts may use CRLF, including the nested submodules.
if target=='device' or win:
    sys.path.insert(0,str(root/'base/tools'))
    spec=importlib.util.spec_from_file_location('fm1_build',root/'base/tools/build.py')
    platform=importlib.util.module_from_spec(spec)
    spec.loader.exec_module(platform)
    os.environ.update(env)
    if target=='device':
        def source_id():
            digest=hashlib.sha1()
            for folder in (app,root/'base/device',root/'base/include',root/'base/bsp/chip'):
                for path in sorted(folder.rglob('*'),key=PureWindowsPath):
                    rel=path.relative_to(folder)
                    if path.suffix in ('.c','.h','.S','.toml','.ld','.py') and 'build' not in rel.parts:
                        digest.update(str(PureWindowsPath(rel)).encode())
                        digest.update(path.read_bytes().replace(b'\r\n',b'\n'))
            return int.from_bytes(digest.digest()[:4],'little')
        platform.build_id=source_id
        for name,digest in platform.SDK_SHA256.items():
            data=(Path(env['AC79_SDK'])/'cpu/wl82/tools'/name).read_bytes()
            if hashlib.sha256(data).hexdigest()!=digest:sys.exit('Wrong SDK file: '+name)
if win and target!='device':
    # Invoke zig directly on Windows. The platform CC option only accepts one
    # filename; using a cmd shim here can leave the host link waiting on pipes.
    import ziglang
    def native_host():
        dest=platform.OUT/'host'
        dest.mkdir(exist_ok=True)
        includes=[root/'base/device',root/'base/include',root/'base/lib',app,platform.GEN]
        exe=dest/'mbv1_host.exe'
        subprocess.run([Path(ziglang.__file__).parent/'zig.exe','cc','-g0','-O2','-ffp-contract=off',
            '-std=c99','-DPLAT_HOST',*platform.opt_flags(),*platform.usb_audio_flags(),
            f'-DFM1B_BUILD={platform.build_id():#010x}u',*[f'-I{d}' for d in includes],
            '-o',exe,'base/host/plat_host.c',*platform.o2_files(),'-lm'],check=True,env=env)
        exe.replace(dest/'mbv1_host')
    platform.build_host=native_host
if target=='device' or win:
    sys.argv=['build.py',str(app),*args]
    platform.main()
else:
    subprocess.run([sys.executable,'-B','base/tools/build.py',app,*args],env=env,check=True)
if target=='web': subprocess.run([sys.executable,'-B','web/player.py'],env=env,check=True)
