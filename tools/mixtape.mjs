// Render the same public WASM auditions that the listening room runs.
// Node 20+ and ffmpeg. All outputs stay in build/mixtape.
import {readFileSync,mkdirSync,writeFileSync,existsSync} from 'node:fs';
import {spawnSync} from 'node:child_process';
import {fileURLToPath} from 'node:url';
import assert from 'node:assert/strict';
process.chdir(fileURLToPath(new URL('../',import.meta.url)));
const out='build/mixtape';
mkdirSync(out,{recursive:true});
const mod=new WebAssembly.Module(readFileSync('build/site/mbv1.wasm'));
const empty=()=>0;
const wasi_snapshot_preview1={environ_get:empty,environ_sizes_get:empty,clock_time_get:empty,
  fd_fdstat_get:()=>8,fd_write:()=>8,fd_close:()=>8,fd_seek:()=>8,proc_exit:()=>{throw Error('Simulator stopped')}};
const w=new WebAssembly.Instance(mod,{wasi_snapshot_preview1}).exports;
w._initialize();
const bytes=Buffer.from(w.memory.buffer);
function label(bank,id){
  const p=w.audition_label(bank,id);
  return p?bytes.toString('utf8',p,bytes.indexOf(0,p)):null;
}
function encode(args,input){
  const proc=spawnSync('ffmpeg',['-v','error','-y',...args],{cwd:out,input});
  if(proc.error)throw proc.error;
  assert.equal(proc.status,0,proc.stderr.toString());
}
const songs=[],rate=44100;
for(let i=0;i<32;i++){
  const title=label(0,i),family=label(3,i);
  const filename=`${String(i+1).padStart(2,'0')} - ${title}.m4a`;
  w.web_boot();w.web_master(3500);
  const tempo=w.audition_start(0,i);
  assert.ok(tempo>=45&&tempo<=210,title);
  const expected=12*240/tempo;
  const frames=Math.round((expected+1.6)*rate);
  if(process.argv.includes('--resume')&&existsSync(`${out}/${filename}`)){
    const check=spawnSync('ffprobe',['-v','error','-show_entries','format=duration','-of','csv=p=0',filename],{cwd:out});
    if(check.status===0&&Math.abs(Number(check.stdout)-frames/rate)<.05){
      songs.push({title,family,filename,tempo,frames});continue;
    }
  }
  const pcm=new Float32Array(frames*2);
  const left=new Float32Array(w.memory.buffer,w.web_out_l(),1024);
  const right=new Float32Array(w.memory.buffer,w.web_out_r(),1024);
  let peak=0,power=0,ended=0;
  for(let block=0;block<frames;block+=1024){
    const n=Math.min(frames-block,1024);
    w.web_render(n);
    if(!w.audition_playing()&&!ended)ended=(block+n)/rate;
    for(let j=0;j<n;j++){
      const a=left[j],b=right[j];
      peak=Math.max(peak,Math.abs(a),Math.abs(b));power+=a*a+b*b;
      pcm[(block+j)*2]=a;pcm[(block+j)*2+1]=b;
    }
  }
  const rms=Math.sqrt(power/pcm.length);
  assert.ok(Math.abs(ended-expected)<.04,`${title} duration ${ended} vs ${expected}`);
  assert.ok(rms>.005&&peak<1,`${title} rms ${rms} peak ${peak}`);
  const track=String(i+1).padStart(2,'0');
  encode(['-f','f32le','-ar',String(rate),'-ac','2','-i','pipe:0',
    '-af',`afade=t=out:st=${expected+.6}:d=1`,'-metadata',`title=${title}`,'-metadata','album=MBV-1 / First Light',
    '-metadata','artist=krachmaninoff','-metadata',`track=${track}`,'-c:a','aac','-b:a','192k',filename],Buffer.from(pcm.buffer));
  console.log(track,title,family,tempo,'BPM',expected.toFixed(1)+'s',Math.round(20*Math.log10(rms))+' dBFS');
  songs.push({title,family,filename,tempo,frames});
}
writeFileSync(`${out}/First Light.m3u8`,'#EXTM3U\n'+songs.map(s=>`#EXTINF:${Math.round(s.frames/rate)},${s.title} / ${s.family}\n${s.filename}`).join('\n')+'\n');
writeFileSync(`${out}/tracks.txt`,songs.map(s=>`file '${s.filename}'`).join('\n'));
let start=0;
writeFileSync(`${out}/chapters.txt`,';FFMETADATA1\ntitle=First Light / MBV-1\nartist=krachmaninoff\n'+songs.map(s=>{
  const from=start;start+=s.frames;
  return `[CHAPTER]\nTIMEBASE=1/${rate}\nSTART=${from}\nEND=${start}\ntitle=${s.title} / ${s.family}\n`;
}).join(''));
encode(['-f','concat','-safe','0','-i','tracks.txt','-f','ffmetadata','-i','chapters.txt','-map','0:a','-map_metadata','1','-map_chapters','1','-c:a','copy','../MBV-1-First-Light.m4a']);
console.log(`32 demos, ${(start/rate/60).toFixed(1)} minutes`);
