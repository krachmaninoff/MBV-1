// SPDX-License-Identifier: GPL-3.0-only
// fm1-base verifies CRC per object. Commit the small manifest last so an
// interrupted save never points into a partially written set of sheets.
typedef struct { uint32_t version,side,stamp; } Directory;
// Keep the legacy directory prefix. Each reference
// names a complete committed generation, never a guess at the other side.
typedef struct { Directory dir; uint32_t scene; } Reference;
typedef struct { Reference current,previous; } Catalogue;
// Small, independent A/B record. Older installations have no preference.
static int startup_slot(void){
    uint32_t word;
    if(plat_store_load(OBJ_START,&word,sizeof word)!=sizeof word||(word&~3u)!=0x4d425300u)return 0;
    return word&3;
}
static int remember_slot(int slot){
    uint32_t word=0x4d425300u+(unsigned)slot;
    return plat_store_save(OBJ_START,&word,sizeof word)==0;
}
static uint32_t tape_stamp(const Tape *t,unsigned bytes){
    const uint8_t *p=(const uint8_t*)t;
    uint32_t stamp=0;
    for(unsigned i=0;i<bytes;i++)stamp=stamp*33u+p[i];
    return stamp;
}
static int read_generation(unsigned slot,Tape *t,Directory dir){
    if(dir.version<0x4d425602u||dir.version>EDITION||dir.side>1)return 0;
    unsigned bytes=sizeof *t;
    if(dir.version==0x4d425602u)bytes=(__builtin_offsetof(Tape,local)-2+3)&~3u;
    else if(dir.version==0x4d425603u)bytes=(__builtin_offsetof(Tape,pad)+3)&~3u;
    else if(dir.version==0x4d425604u)bytes=(__builtin_offsetof(Tape,type)+3)&~3u;
    else if(dir.version==0x4d425605u)bytes=(__builtin_offsetof(Tape,drumRoom)+3)&~3u;
    else if(dir.version==0x4d425606u)bytes=(__builtin_offsetof(Tape,drumSpace)+3)&~3u;
    else if(dir.version==0x4d425607u)bytes=(__builtin_offsetof(Tape,send)+3)&~3u;
    unsigned obj=OBJ_DATA+slot*6+dir.side*3;
    for(unsigned offset=0;offset<bytes;offset+=3840,obj++){
        uint8_t *p=(uint8_t*)t+offset;
        int n=bytes-offset;if(n>3840)n=3840;
        if(plat_store_load(obj,p,n)!=n)return 0;
    }
    if(dir.stamp!=tape_stamp(t,bytes)||t->version!=dir.version)return 0;
    if(dir.version==0x4d425602u){
        // v2 had only the global order and six wet levels. Expand in RAM only.
        uint8_t *raw=(uint8_t*)t;
        for(unsigned i=__builtin_offsetof(Tape,local);i>__builtin_offsetof(Tape,room);i--)raw[i-1]=raw[i-3];
        t->shared.bypass=t->shared.split=0;
        for(unsigned i=__builtin_offsetof(Tape,local);i<sizeof *t;i++)raw[i]=0;
    }
    if(dir.version<0x4d425604u)default_pads(t);
    if(dir.version<0x4d425605u)__builtin_memset(t->type,0,sizeof t->type);
    if(dir.version<0x4d425606u)t->drumRoom=0;
    if(dir.version<0x4d425607u){
        t->drumSpace=DRUM_PLATE;t->drumDecay=DEFAULT_DECAY;t->drumTone=DEFAULT_TONE;
    }
    if(dir.version<EDITION){default_sends(t);t->version=EDITION;}
    return valid(t);
}
static int load_tape(unsigned slot,Tape *t,Reference *ref){
    Catalogue cat={0};
    int n=plat_store_load(slot,&cat,sizeof cat);
    if(n!=sizeof(Directory)&&n!=sizeof cat)return 0;
    *ref=cat.current;int status=1;
    if(!read_generation(slot,t,ref->dir)){
        *ref=cat.previous;status=2;
        if(!read_generation(slot,t,ref->dir))return 0;
    }
    if(n==sizeof(Directory)||t->song||ref->scene>=SCENES)ref->scene=t->order[0].scene;
    return status;
}
static int save_tape(unsigned slot,Tape *work){
    // Validate before choosing which side to overwrite. After recovery the
    // damaged side, not the sole good copy, must be the next write target.
    Catalogue cat={0};
    int present=load_tape(slot,work,&cat.previous);
    if(!present)cat.previous=(Reference){0};
    uint32_t f=plat_lock();*work=tape;cat.current.scene=deck.scene;plat_unlock(f);
    if(!valid(work))return 0;
    unsigned side=present?1-cat.previous.dir.side:0;
    cat.current.dir=(Directory){EDITION,side,tape_stamp(work,sizeof *work)};
    unsigned obj=OBJ_DATA+slot*6+side*3;
    for(unsigned off=0;off<sizeof *work;off+=3840,obj++){
        unsigned n=sizeof *work-off;if(n>3840)n=3840;
        if(plat_store_save(obj,(uint8_t*)work+off,n)!=0)return 0;
    }
    return plat_store_save(slot,&cat,sizeof cat)==0;
}
