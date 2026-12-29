"""Compile fm1-base's actual simulated board as a WASI reactor and inline it."""
import base64, os, shutil, subprocess
from pathlib import Path
import ziglang
from PIL import Image,ImageOps
from io import BytesIO

zig=Path(ziglang.__file__).parent/('zig.exe' if os.name=='nt' else 'zig')
here=Path(__file__).parent
root=here.parent
os.chdir(root)
dest=Path('build')
app=Path('app')
out=dest/'site';out.mkdir(parents=True,exist_ok=True)
wasm=out/'mbv1.wasm'
subprocess.run([zig,'cc','-target','wasm32-wasi','-mexec-model=reactor','-O3','-ffp-contract=off',
    '-std=gnu99','-DPLAT_HOST','-DPLAT_WEB','-DFM1B_UAC=1','-DFM1B_UAC_OUT=1',
    '-Ibase/host','-Ibase/include','-Ibase/device','-Ibase/lib',f'-I{app}',f'-I{app}/build/gen',
    '-Wl,--export-dynamic','-Wl,-z,stack-size=1048576','-Wl,--strip-all',
    'base/web/emu/emu_web.c',app/'sound.c','-o',wasm],check=True)

def inline(data):return base64.b64encode(data).decode('ascii')
art=BytesIO()
ImageOps.colorize(Image.open('offset.png').convert('L'),'#100618','#ffaccd','#be1756').resize((900,900)).save(art,'JPEG',quality=84)
html=(here/'index.html').read_text(encoding='utf8').replace('@@ART@@',inline(art.getvalue())).replace('@@WASM@@',inline(wasm.read_bytes()))
html=html.replace('@@WORKLET@@',(here/'worklet.js').read_text(encoding='utf8'))
(out/'index.html').write_text(html,encoding='utf8')
shutil.copyfile(out/'index.html',dest/'MBV-1.html')
shutil.copytree(app/'web/words',out/'words',dirs_exist_ok=True)
print('Player:',out,len(html),'characters')
