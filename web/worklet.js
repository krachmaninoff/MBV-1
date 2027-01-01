class Band extends AudioWorkletProcessor {
  constructor({processorOptions:{module,tapes}}){
    super();
    const wasi_snapshot_preview1={
      environ_sizes_get:(a,b)=>{const v=new DataView(this.w.memory.buffer);v.setUint32(a,0,true);v.setUint32(b,0,true);return 0},
      environ_get:()=>0,clock_time_get:(_id,_precision,p)=>{new DataView(this.w.memory.buffer).setBigUint64(p,BigInt(Math.floor(currentTime*1e9)),true);return 0},
      fd_fdstat_get:()=>8,fd_write:()=>8, fd_close:()=>8, fd_seek:()=>8, proc_exit:()=>{throw Error('FM-1 stopped')}};
    const makeBoard=()=>{
      const instance=new WebAssembly.Instance(module,{wasi_snapshot_preview1}).exports;
      this.w=instance;instance._initialize();
      return instance;
    };
    this.preview=makeBoard();
    const w=makeBoard();
    this.mem=new Uint8Array(w.memory.buffer);
    tapes.forEach((s,i)=>{if(i!==28&&s&&s.length<=w.web_store_max()){
      this.mem.set(s,w.web_store(i));w.web_store_set_len(i,s.length);
    }});
    w.web_boot();this.volume=1300;w.web_master(this.volume);
    this.live=w;this.bind(w);
    const catalog=Array.from({length:4},(_,kind)=>{
      const entries=[];
      for(let i=0;;i++){
        const ptr=w.audition_label(kind,i);if(!ptr)break;
        let name='';for(let j=ptr;this.mem[j];j++)name+=String.fromCharCode(this.mem[j]);
        entries.push(name);
      }
      return entries;
    });
    this.port.postMessage({catalog});
    this.pending=[];this.buttons=0;this.blits=0;this.saves=0;
    this.port.onmessage=({data})=>{
      const [op,n,d]=data;
      if(op==='panic'){
        this.restore(false);this.pending=[];this.buttons=0;this.w.web_keys(0);
        this.w.web_buttons((1<<12)|(1<<13));this.until=this.w.web_now()+30;
        this.pending.push(['btn',12,0]);return;
      }
      if(op==='vol'){this.volume=n;this.w.web_master(n);return}
      if(op==='audition'){
        if(n<0){this.restore(false);return}
        if(this.w===this.live){
          this.pending=[];this.buttons=0;this.live.web_buttons(0);this.live.web_keys(0);
        }
        this.bind(this.preview);this.w.web_boot();this.w.web_master(this.volume);
        const tempo=this.w.audition_start(n,d);
        if(!tempo){this.restore(false);return}
        this.tail=44100;this.age=0;this.port.postMessage({audition:'playing',tempo});return;
      }
      if(this.w===this.live){
        // Combine consecutive detents, never across button edges or direction
        // changes: a fast scroll must not hold SEL behind a long dial queue.
        const last=this.pending[this.pending.length-1];
        if(op==='dial'&&last&&last[0]===op&&last[1]===n&&last[2]*d>0)
          last[2]=Math.max(-256,Math.min(256,last[2]+d));
        else this.pending.push(data);
      }
    };
  }
  bind(w){
    this.w=w;this.blits=-1;
    this.panelMemory=new Uint8Array(w.memory.buffer);this.legend='';
    this.screen=new Uint16Array(w.memory.buffer,w.web_fb(),57600);
    this.left=new Float32Array(w.memory.buffer,w.web_out_l(),128);
    this.right=new Float32Array(w.memory.buffer,w.web_out_r(),128);
  }
  restore(ended){
    this.bind(this.live);this.w.web_master(this.volume);
    this.port.postMessage({audition:ended?'ended':'stopped'});
  }
  process(_,outputs){
    const w=this.w;
    // Keep short taps across a simulated input poll. Preserve ordering, including fast mouse clicks.
    if(this.pending.length&&w.web_now()>=(this.until||0)){
      const [op,n,d]=this.pending.shift();
      if(op==='dial')w.web_enc(n,d);
      if(op==='note')w.web_key(n,d,0);
      if(op==='btn'){this.buttons=d?this.buttons|1<<n:this.buttons&~(1<<n);w.web_buttons(this.buttons)}
      this.until=w.web_now()+(op==='btn'?20:5);
    }
    w.web_render(128);outputs[0][0].set(this.left);outputs[0][1].set(this.right);
    if(this.blits!==w.web_blits()){
      this.blits=w.web_blits();const pixels=this.screen.slice();
      const state={pixels,buttons:w.web_lit_buttons(),keys:w.web_lit_keys(),
        dimButtons:w.web_dim_buttons(),dimKeys:w.web_dim_keys(),preview:w===this.preview};
      let legend='';
      for(let i=0;i<32;i++){
        const p=w.panel_label(i);
        for(let j=p;j<p+48&&this.panelMemory[j];j++)legend+=String.fromCharCode(this.panelMemory[j]);
        legend+='|';
      }
      if(legend!==this.legend){state.legend=legend;this.legend=legend}
      this.port.postMessage(state,[pixels.buffer]);
    }
    if(w===this.preview){
      const playing=w.audition_playing();
      for(let i=0;i<128;i++){
        const gain=Math.min(1,this.age++/220,this.tail/11025);
        outputs[0][0][i]*=gain;outputs[0][1][i]*=gain;
        if(!playing)this.tail--;
      }
      if(this.tail<=0)this.restore(true);
    }else if(this.saves!==w.web_store_writes()){
      this.saves=w.web_store_writes();
      const tapes=[];
      // Object 28 is device calibration. Object 29 remembers the boot slot.
      for(let i=0;i<30;i++)if(i!==28&&w.web_store_len(i)>0){const p=w.web_store(i);tapes[i]=this.mem.slice(p,p+w.web_store_len(i))}
      this.port.postMessage({tapes});
    }
    return true;
  }
}
registerProcessor('mbv-1',Band);
