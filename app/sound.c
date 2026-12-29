// SPDX-License-Identifier: GPL-3.0-only
#include "tape.h"
#include "fastmath.h"
#include "bank.h"
#include "demos.h"
#include "rack.h"
#include "courses.h"

static Tape projects[2];
Tape *currentTape=projects,*stagingTape=projects+1;
Deck deck;
typedef struct {
    int key,track,left,bandIndex,patch;
    uint32_t timed;
    float phase,sub,inc,env,target,lp,pluck,fold,body,comb,half,band,low;
    float loss,previous,travel;
    unsigned head,filled;
    int engine;
    float c,edge,breath,pull,stepA,stepB,pluckDecay,period,damping;
    float lastOut;
    unsigned stride;
} String;
typedef struct {
    float phase,inc,drop,noise,env,decay,tone,wire,dirt,lp;
    float overtone,ratio,snap,filter,brightness,stored,pan,send,level,shellMode;
    unsigned age,model,seed;
} Skin;
enum { POLY=14 };
// Fractional, damped string loops. Never clear a long delay on the audio thread:
// filled marks how much history belongs to this note instead of its predecessor.
enum { STRING_LEN=1536 };
static int16_t strings[POLY][STRING_LEN] PLAT_POOL;
static struct {
    String v[POLY]; Skin d[16];
    uint32_t rng,remaining,carry,barstep,activeDrums,click;
    int cut,started,rolls,interval,countdown,lane,level;
    uint32_t chance;
    uint8_t motion;
    float macro[4],gain[TRACKS],tone[PARTS],atk[PARTS],rel[PARTS];
    float colour[PARTS],airTrim[PARTS],drift[PARTS],edge[PARTS];
    float master,wow,gate,air,trem,usb,mix,drumSend,dcL,dcR,peak,colourL,colourR;
    unsigned clearWords,idle,guard,streak,quietBlocks,previousXruns;
    uint8_t slots[POLY];
    float rackMix;
    Pair steal;
    unsigned arpWait,arpCount,arpCarry;
} amp;
// Transient one-pass recorder. Snapshot only the armed part; never copy a
// project or touch flash in the audio callback.
static struct {
    union { Event notes[64]; uint8_t pads[16][32]; } before;
    int track,scene,muted,lead,held,down,slot,skip;
} take;
static inline float course(int pickup,int band,float phase){
    float f=phase*512.f;int i=(int)f;
    const short *table=courses[pickup][band];
    return lerp(table[i],table[i+1],f-i)*(1.f/30000.f);
}
static float noise(void){
    amp.rng=amp.rng*1664525u+1013904223u;
    return (float)(amp.rng>>8)*(1.f/8388608.f)-1.f;
}
static void strike(int k,int vel){
    int number=tape.reel[deck.scene].kit;
    const Kit *kit=&kits[number];
    const Pad *p=&tape.pad[k];
    int model=pad_model(number,k,p->model);
    float pitch=(float[]){kit->kick,kit->snare,5820,4740,332,7210,151,98,3210,2830,2780,475,206,64,876,4400}[k];
    float time=(float[]){165,98,23,151,31,37,173,227,503,240,88,64,180,302,52,124}[k];
    float ring=(float[]){1,.72f,.06f,.06f,.7f,0,1,1,.04f,.24f,.08f,.75f,.5f,1,.88f,.1f}[k];
    float v=vel/127.f;
    Skin *d=&amp.d[k];
    *d=(Skin){.inc=pitch*fm_exp2f((tape.drumTune[k]-50)*.02f)/44100,
        .drop=(k==0?2.7f:.19f)*p->snap*.02f,.noise=1,.env=v*(k<2?.83f:.38f),.tone=ring*kit->skin*.012f,
        .wire=(1.f-ring*.92f)*kit->wire*.00032f*p->noise,.dirt=kit->dirt*.00042f*p->grit,
        .model=model,.snap=.0084f*p->snap,.brightness=.04f+.0096f*p->colour,
        .pan=(p->pan-50)*.02f,.send=(p->send-50)*.02f,.level=p->level/75.f,
        .ratio=model==METAL?2.714f:model==SPRING?1.54f:1.817f,.seed=amp.rng^(0x65a55a5u*(k+1)),
        .decay=fm_expf(-1.f/(time*44.1f*(.36f+kit->tail*.011f)*(.25f+tape.decay[k]*.015f)))};
    if(model==FELT){d->brightness*=.32f;d->decay*=.99989f;d->wire*=.66f;}
    if(model==DUB){d->inc*=.78f;d->drop*=.42f;d->wire*=.48f;d->decay=1-(1-d->decay)*.66f;}
    if(amp.guard>=2&&k>=2)d->decay=fm_minf(.9996f,d->decay);
    if(k==2)amp.d[3].decay=.985f;
    amp.activeDrums|=1u<<k;
    deck.impact[k]=deck.clock+1;
}
static PLAT_RAM_CODE void shells(Pair *dry,Pair *wet){
    // Visit only ringing pads in original summation order. A retrigger
    // replaces the same bit, including while choking an open hi-hat.
    for(unsigned mask=amp.activeDrums;mask;mask&=mask-1){
        int k=__builtin_ctz(mask);
        Skin *d=&amp.d[k];
        if(d->env<.00014f){amp.activeDrums&=~(1u<<k);continue;}
        d->seed=d->seed*1664525u+1013904223u;
        float random=(d->seed>>8)*(1.f/8388608.f)-1.f;
        d->phase=cycle(d->phase+d->inc*(1+d->drop)); d->drop*=.9965f;
        d->lp+=.32f*(random-d->lp);
        float n=(k==2||k==3||k==5||k==9)?random-d->lp:random;
        float skin=fundamental(d->phase);
        if(d->noise>0)skin+=.22f*d->noise*wave(2*d->phase);
        if(k==1||k==6||k==7){
            d->shellMode=cycle(d->shellMode+d->inc*1.593f);
            skin+=.32f*fundamental(d->shellMode);n=.68f*n+.32f*d->lp;
        }
        float x=skin*d->tone+n*(d->wire+d->snap*d->noise);
        if(d->model!=CLASSIC){
            d->overtone=cycle(d->overtone+d->inc*d->ratio);
            float overtone=wave(d->overtone);
            switch(d->model){
            case FELT:x+=.23f*overtone*d->tone;break;
            case BREAK: // hard tape cut, punch the first 12 ms
                x*=d->age<530?1.75f:.81f;if(d->age>3480)d->decay=.986f;break;
            case METAL:x=.53f*x+.67f*overtone*skin+.34f*wave(3*d->phase+d->overtone);break;
            case DUB:x+=.31f*overtone*d->tone+.17f*skin;break;
            case GRAIN: // 11 kHz sample-and-hold and a coarse signed quantizer
                if(!(d->age&3))d->stored=(int)(sat(x)*24)/16.f;
                x=d->stored;break;
            case SPRING:x+=.47f*wave(d->overtone+d->noise*.8f*skin);break;
            case ROOM:x+=.32f*overtone*d->tone+.33f*d->wire*d->lp;
                if(d->age>550&&d->age<970)x*=1.43f;break;
            }
        }
        d->filter+=d->brightness*(x-d->filter);
        float sample=d->level*d->env*sat(d->filter*(1+d->dirt));
        float mix=amp.drumSend+d->send*(d->send<0?amp.drumSend:1-amp.drumSend);
        float left=sample*(1-fm_maxf(d->pan,0)),right=sample*(1+fm_minf(d->pan,0));
        wet->l+=left*mix;wet->r+=right*mix;
        dry->l+=left*(1-mix);dry->r+=right*(1-mix);
        d->age++;d->env*=d->decay;d->noise*=.994f;
        if(d->age==3072)d->noise=d->drop=0;
    }
}
static void prepare(String *v){
    const Patch *patch=&bank[v->patch];int j=v->track;
    v->engine=patch->engine;
    v->c=fm_clampf(patch->colour*.01f+amp.colour[j],0,1);
    v->edge=fm_clampf(patch->edge*.01f+amp.edge[j],0,1);
    v->breath=fm_clampf(patch->air*.01f+amp.airTrim[j],0,1);
    v->pull=amp.macro[GLIDE]*fm_clampf(patch->drift+amp.drift[j],0,128)*.00031f*(amp.air-.47f);
    int strings=v->engine==OFFSET_GTR||v->engine==FLATWOUND;
    // Slow, low-register layers are band-limited by their voicings. Interleave
    // them at half rate. Leave pick delay loops and high-register notes at 44.1k.
    int soft=v->engine==TONEWHEEL||v->engine==ORGAN||v->engine==CLOUD||v->engine==PEDAL_TONE||v->engine==SHEET;
    v->stride=!strings&&v->inc<.021f&&(soft||amp.guard)?2:1;
    float rate=v->inc*v->stride;
    v->stepA=rate*(1+v->pull*(.84f+v->inc*7));
    v->stepB=rate*(1+v->pull*1.22f+.006f*v->c);
    int slow=v->engine==WASH||v->engine==BOW||v->engine==SHIMMER||v->engine==FEEDBACK||v->engine==CLOUD||v->engine==SHEET;
    v->pluckDecay=slow?.99990f:.99961f;
    if(v->stride==2)v->pluckDecay*=v->pluckDecay;
    if(strings){
        v->period=fm_clampf(1.f/(v->inc*(1+v->pull))-.5f,3,STRING_LEN-2);
        float dark=1-v->c;
        v->damping=1.f-(v->engine==FLATWOUND?.002f:.0006f)-.15f*dark*dark*dark;
    }
}
static unsigned voice_limit(void){return amp.guard>=3?4:amp.guard==2?6:amp.guard?9:POLY;}
static float priority(const String *v){
    if(!v->target)return v->env;
    return v->env+2.f+(v->key>=0||v->key==-2?4.f:v->track==3?3.f:v->track==0?1.f:0.f);
}
static String *note(int tr,int key,int pitch,float level,int length){
    String *v=amp.v;float best=1e6f;
    for(unsigned i=0;i<voice_limit();i++){
        String *u=&amp.v[amp.slots[i]];
        float score=priority(u);
        if(key>=0&&u->key==key&&u->target>0){u->target=0;score=u->env;}
        if(score<best){v=u;best=score;}
    }
    float old=v->lp*v->env+v->fold;
    *v=(String){.key=key,.track=tr,.left=length,.target=level,.pluck=1,.fold=old,
        .bandIndex=clamp((pitch-62+11)/12,0,6),.patch=tape.reel[deck.scene].patch[tr],
        .inc=440.f*fm_exp2f((clamp(pitch,12,108)-69)/12.f)/44100.f};
    prepare(v);
    return v;
}
// Keep the ident independent of a saved project's mutes, wet level and tempo.
static struct {
    float body,wire,click,drop,phase,snap,lo,hi,a,b,c,d,gate,env,air;
    float shellHz,snareHz,thump,skin,buzz,rim,wood,mesh,kick,kphase,ride,crash;
    int16_t room[2048];
} logo;
static Pair ident(uint32_t pos,float white){
    if(amp.cut<CUTS&&pos==cuts[amp.cut].sample){
        const Cue *cue=&cuts[amp.cut++];
        logo.body=cue->level/127.f;logo.wire=logo.body;logo.click=logo.body;
        // Slightly different stick positions; the last stroke catches more shell.
        logo.phase=logo.snap=logo.thump=logo.rim=0;
        logo.wood=logo.body*(float[]){.70f,.47f,.58f,.81f}[amp.cut-1];
        logo.drop=.84f;
        logo.shellHz=(float[]){168,175,171,162}[amp.cut-1];
        logo.snareHz=logo.shellHz*1.78f;
        logo.skin=logo.body*(amp.cut==CUTS?.78f:.54f);
        deck.impact[cue->lane]=deck.clock+1;
    }
    if(!amp.cut)return (Pair){0};
    logo.lo+=.22f*(white-logo.lo);logo.hi+=.65f*(white-logo.hi);
    logo.phase=cycle(logo.phase+logo.shellHz*(1+logo.drop)/44100);
    logo.snap=cycle(logo.snap+logo.snareHz*(1+.27f*logo.drop)/44100);
    logo.thump=cycle(logo.thump+(96+73*logo.drop)/44100);
    logo.rim=cycle(logo.rim+logo.shellHz*(3.74f+.22f*logo.drop)/44100);
    float shell=(wave(logo.phase)+.41f*wave(logo.snap))*logo.body+logo.skin*wave(logo.thump)+logo.wood*wave(logo.rim);
    logo.wood*=.9978f;
    // Let the wires open a moment after the stick, then close against the head.
    logo.buzz+=.45f*((logo.hi-logo.lo)-logo.buzz);
    logo.mesh+=.035f*(fm_fabsf(shell)-logo.mesh);
    float crack=(logo.buzz+.68f*(logo.hi-logo.lo))*logo.wire*(.72f+logo.mesh)+white*logo.click*.62f;
    float dry=.76f*sat(2.7f*shell+2.15f*crack);
    // Two short, unequal room reflections behind the centre hit. No feedback.
    float early=logo.room[(pos-531)&2047]/16000.f,late=logo.room[(pos-1297)&2047]/16000.f;
    logo.room[pos&2047]=pack_sample(dry);
    float drum=dry+.17f*early-.095f*late;
    logo.drop*=.991f;logo.body*=.99946f;logo.skin*=.99931f;logo.wire*=.99955f;logo.click*=.990f;
    if(pos>=accent.sample){
        if(pos==accent.sample){
            logo.kick=accent.kick/127.f;logo.ride=accent.ride/127.f;logo.crash=accent.crash/127.f;
        }
        float s=(pos-accent.sample)/44100.f;
        logo.kphase=cycle(logo.kphase+(.0012f+.004f*logo.kick*logo.kick));
        float plate=logo.crash*(white-logo.lo)*.31f+logo.ride*.21f*wave(2147*s+.27f*wave(3381*s));
        drum+=.58f*logo.kick*wave(logo.kphase)+plate;
        logo.kick*=.99947f;logo.ride*=.99986f;logo.crash*=.99993f;
        float life=fm_clampf((2.72f-s)*.52f,0,1);
        float swell=fm_clampf(s*14,0,1)*life*life;
        float bend=.001f*wave(s*5.7f)-.036f*wave(s*.81f);
        logo.a=cycle(logo.a+.00333f*(1+bend));logo.b=cycle(logo.b+.005f*(1+1.18f*bend));
        logo.c=cycle(logo.c+.00669f*(1+.73f*bend));logo.d=cycle(logo.d+.0199f*(1+1.5f*bend));
        float wall=wave(logo.a)+.82f*wave(logo.b)+.58f*wave(logo.c)+.42f*wave(logo.d)+1.4f*logo.lo;
        logo.air+=.29f*(sat(wall*4)-logo.air);
        float roar=swell*(logo.air*.49f+(logo.hi-logo.lo)*.28f);
        return (Pair){drum+roar*(.83f+.17f*wave(s*5)),drum+roar*(.83f+.17f*wave(s*7.3f))};
    }
    return (Pair){drum+.081f*early,drum+.081f*late};
}
void skip_film(void){deck.film=FILM_END;}
static void cancel_jump(void){deck.queue=deck.cue=-1;deck.loopNext=0;}
static void enter_cue(int n){
    tape.song=1;deck.pos=n;deck.scene=tape.order[n].scene;
    deck.sounding=tape.order[n];deck.voicing=tape.reel[deck.scene].shape;deck.repeat=deck.hold=0;
}
void song_cue(int n){
    if(n<0||n>=tape.count||deck.rec||deck.loadScene>=0)return;
    int cancel=deck.cue==n;cancel_jump();
    if(!deck.playing)enter_cue(n);
    else if(!cancel)deck.cue=n;
}
void scene_jump(int n){
    if(deck.rec||deck.loadScene>=0)return;
    int cancel=deck.queue==n;cancel_jump();
    if(!deck.playing){tape.song=0;deck.scene=n;deck.hold=deck.repeat=0;}
    else if(!cancel)deck.queue=n;
}
void loop_scene(void){
    cancel_jump();
    if(deck.playing&&tape.song)deck.loopNext=1;
    else{tape.song=0;deck.hold=deck.repeat=0;}
}
void next_order(void){
    if(!tape.song||deck.rec||deck.loopNext||deck.loadScene>=0)return;
    int n=(deck.pos+1)%tape.count;
    if(deck.cue!=n)song_cue(n);
}
void launch_tape(int scene){
    Tape *old=currentTape;currentTape=stagingTape;stagingTape=old;
    cancel_jump();deck.scene=scene;deck.pos=deck.repeat=deck.hold=deck.fill=deck.undo=deck.latch=0;
    deck.sounding=tape.order[0];deck.voicing=tape.reel[scene].shape;deck.loadScene=-1;
    amp.rolls=amp.motion=amp.barstep=amp.carry=0;
    for(int k=0;k<POLY;k++)amp.v[k].target=0;
    for(int k=0;k<16;k++)if(amp.d[k].env>.00014f)amp.d[k].decay=.985f;
}
void audition_step(int lane,int pitch,int vel){
    if(deck.track==DRUMS)strike(lane,vel);
    else note(deck.track,-3,pitch,.68f,0)->timed=6800;
}
void arp_clear(void){
    deck.arpKeys=0;deck.arpPitch=-1;
    amp.arpWait=amp.arpCarry=amp.arpCount=0;
    for(int i=0;i<POLY;i++)if(amp.v[i].key==-2)amp.v[i].target=0;
}
static int nearest_step(void){
    return deck.recorded-1+(amp.remaining*2<deck.duration);
}
static void release_take(void){
    if(take.held<0)return;
    Event *e=&tape.reel[take.scene].seq[take.track][take.slot];
    e->len=clamp(nearest_step()-take.down,1,64);take.held=-1;
}
static void capture(int id,int pitch,int vel){
    if(!deck.rec||deck.track!=take.track)return;
    Scene *s=tape.reel+take.scene;
    int tr=take.track,ahead=amp.remaining*2<deck.duration;
    // Let a slightly early downbeat land on one. Ignore arp pre-roll.
    if(deck.countIn&&(!ahead||deck.step!=15||id<0))return;
    s->mute&=~(1<<tr);
    int step=amp.started?(deck.cursor[tr]+ahead)%s->length[tr]:0;
    // An early strike is already sounding. Don't double it at the next tick.
    if(tr==DRUMS){
        punch(s,pitch&15,step,1+vel*14/127);
        if(ahead)take.skip|=1<<(pitch&15);
    }else{
        release_take();
        s->seq[tr][step]=(Event){clamp(pitch,1,127),1};
        take.slot=step;take.down=nearest_step();take.held=id;
        if(ahead)take.skip=1;
    }
    deck.undo=1;
}
static void finish_take(void){
    if(!deck.rec)return;
    release_take();
    deck.rec=deck.countIn=take.lead=0;amp.click=0;
}
void undo_take(void){
    if(deck.rec&&deck.countIn&&!amp.started)transport(0);
    finish_take();
    if(!deck.undo)return;
    Scene *s=tape.reel+take.scene;
    if(take.track==DRUMS)__builtin_memcpy(s->hit,take.before.pads,sizeof s->hit);
    else __builtin_memcpy(s->seq[take.track],take.before.notes,sizeof take.before.notes);
    s->mute|=take.muted;deck.undo=take.skip=0;
}
void record_toggle(void){
    if(deck.rec){
        if(deck.countIn)undo_take();else finish_take();
        return;
    }
    int tr=deck.track,stopped=!deck.playing;
    if(stopped)transport(1);
    Scene *s=tape.reel+deck.scene;
    take.track=tr;take.scene=deck.scene;take.muted=s->mute&(1<<tr);
    if(tr==DRUMS)__builtin_memcpy(take.before.pads,s->hit,sizeof s->hit);
    else __builtin_memcpy(take.before.notes,s->seq[tr],sizeof take.before.notes);
    take.skip=0;take.held=-1;take.lead=stopped?16:0;
    cancel_jump();deck.fill=deck.undo=deck.recorded=0;
    if(deck.latch){
        deck.latch=0;
        for(int i=0;i<POLY;i++)if(amp.v[i].key>=0&&amp.v[i].key<27)amp.v[i].target=0;
    }
    deck.rec=1;deck.countIn=stopped?4:4-deck.step/4;
}
static void arpeggiate(void){
    // Independent sample clock lets a musician play without starting the band.
    if(amp.arpWait){amp.arpWait--;return;}
    uint32_t mask=deck.arpKeys;
    int keys[27],count=0;
    for(int i=0;i<27;i++)if(mask&(1u<<i))keys[count++]=i;
    if(!count)return;
    unsigned division=(unsigned[]){1,2,3,4,6,8}[deck.arpRate];
    unsigned denom=tape.bpm*division,total=2646000u+amp.arpCarry;
    unsigned span=total/denom;
    amp.arpCarry=total%denom; amp.arpWait=span-1;
    int size=count*deck.arpSpan,idx=amp.arpCount%size;
    if(deck.arpMode==1)idx=size-1-idx;
    if(deck.arpMode==2&&size>1){
        idx=amp.arpCount%(2*size-2);if(idx>=size)idx=2*size-2-idx;
    }
    if(deck.arpMode==3)idx=(idx&1)?size-1-idx/2:idx/2;
    int key=keys[idx%count];amp.arpCount++;
    int pitch=clamp(53+key+12*(idx/count+deck.arpOctave),12,108);
    deck.arpIndex=key;deck.arpPitch=pitch;
    String *v=note(deck.track,-2,pitch,.74f,0);
    v->timed=(unsigned)(span*(deck.arpGate*.01f));
    capture(-2,pitch,0);
}
void transport(int on){
    finish_take();take.skip=0;
    cancel_jump();deck.loadScene=-1;deck.playing=on;deck.repeat=0;deck.step=0;
    for(int i=0;i<TRACKS;i++)deck.cursor[i]=0;
    amp.remaining=amp.carry=amp.barstep=amp.started=0;
    if(on){amp.gate=0;amp.arpWait=amp.arpCount=amp.arpCarry=0;}
    amp.motion=amp.rolls=0;amp.chance=0x1991;
    if(tape.song){deck.sounding=tape.order[deck.pos];deck.scene=deck.sounding.scene;deck.voicing=tape.reel[deck.scene].shape;}
    if(!on){deck.rec=deck.latch=deck.fill=deck.hold=0;arp_clear();for(int i=0;i<POLY;i++)amp.v[i].target=0;}
}
void play_key(int id,int pitch,int vel){
    if(!vel){
        if(deck.rec&&take.held==id)release_take();
        if(id>=64||!deck.latch)for(int i=0;i<POLY;i++)if(amp.v[i].key==id)amp.v[i].target=0;
        return;
    }
    if(deck.track==DRUMS)strike(pitch&15,vel);
    else note(deck.track,id,pitch,vel/127.f,0);
    capture(id,pitch,vel);
}
// A single owner for all downbeat transitions. Don't restart the clock or
// retrigger live keys when changing cues. Release only old sequenced notes.
static void boundary(void){
    if(deck.loadScene>=0){launch_tape(deck.loadScene);deck.loaded=1;return;}
    if(deck.loopNext){tape.song=0;deck.loopNext=deck.hold=deck.repeat=0;return;}
    if(deck.queue>=0){
        tape.song=0;deck.scene=deck.queue;deck.queue=-1;deck.hold=deck.repeat=0;
    }else if(deck.cue>=0){
        enter_cue(deck.cue);deck.cue=-1;
    }else if(tape.song){
        Order o=tape.order[deck.pos];
        if(o.scene!=deck.scene)enter_cue(deck.pos);
        else if(!deck.hold&&o.bars&&++deck.repeat>=o.bars){
            if(deck.pos+1>=tape.count&&!tape.loop){deck.pos=0;transport(0);return;}
            enter_cue((deck.pos+1)%tape.count);
        }else{deck.sounding=o;deck.voicing=tape.reel[deck.scene].shape;return;}
    }else return;
    amp.barstep=0;
    for(int k=0;k<POLY;k++)if(amp.v[k].key==-1)amp.v[k].target=0;
}
static void tick(void){
    int i=take.lead?16-take.lead:amp.barstep%16;
    if(!i&&amp.started&&!deck.rec){boundary();if(!deck.playing)return;}
    int swing=i%2?-tape.swing:tape.swing;
    uint32_t n=661500u*(200+swing)+amp.carry,den=200*tape.bpm;
    amp.remaining=n/den;amp.carry=n%den;
    deck.stepStart=deck.clock;deck.duration=amp.remaining;deck.step=i;
    if(take.lead){
        if(!(i&3))amp.click=660;
        deck.countIn=4-i/4;take.lead--;return;
    }
    if(deck.rec){
        if(deck.countIn&&i==0){
            tape.song=0;deck.hold=deck.repeat=deck.countIn=0;
            amp.arpWait=amp.arpCarry=amp.arpCount=0;
        }
        if(deck.countIn)deck.countIn=4-i/4;
        else if(deck.recorded>=tape.reel[take.scene].length[take.track]){
            // End at the loop boundary even with a key still depressed.
            deck.recorded++;finish_take();
        }else deck.recorded++;
    }
    amp.started=1;
    Scene *s=&tape.reel[deck.scene];Order o=deck.sounding;
    int mute=s->mute|(tape.song?o.mute:0);
    for(int j=0;j<TRACKS;j++)deck.cursor[j]=amp.barstep%s->length[j];
    for(int j=0;j<POLY;j++){
        String *v=&amp.v[j]; if(v->left>0&&!--v->left)v->target=0;
    }
    int shape=tape.song?deck.voicing:s->shape;
    for(int j=0;j<PARTS;j++)if(!(mute>>j&1)){
        if(take.skip&&take.track==j)continue;
        Event ev=s->seq[j][deck.cursor[j]];
        if(!ev.note)continue;
        for(int k=0;k<(j==1?4:1);k++)note(j,-1,ev.note+(tape.song?o.shift:0)+harmony[shape][k],j==1?.44f:.82f,ev.len?ev.len:1);
    }
    int cursor=deck.cursor[DRUMS];
    unsigned lock=s->locks[cursor];
    amp.motion=s->motion[amp.barstep&63];amp.rolls=0;
    amp.chance=amp.chance*1664525u+1013904223u;
    if(!(mute>>DRUMS&1))for(int j=0;j<16;j++){
        if(take.track==DRUMS&&(take.skip>>j&1))continue;
        int v=hit(s,j,cursor);
        if(deck.fill&&i>=12&&j==6+(i&1))v=i;
        if(v&&(lock&15)==(unsigned)j){
            if((amp.chance>>30)<(lock>>6))continue;
            amp.rolls=(lock>>4)&3;amp.interval=amp.countdown=amp.remaining/(amp.rolls+1);
            amp.lane=j;amp.level=8*v;
        }
        if(v)strike(j,8*v+4);
    }
    take.skip=0;amp.barstep++;
}
static void control(void){
    Scene *s=&tape.reel[deck.scene];
    for(int j=0;j<4;j++){
        float target=(amp.motion&63)&&(amp.motion>>6)==j?((amp.motion&63)-1)/62.f:s->macro[j]*.01f;
        amp.macro[j]=lerp(amp.macro[j],target,.025f);
    }
    for(int j=0;j<TRACKS;j++){
        amp.gain[j]=lerp(amp.gain[j],(s->mute>>j&1)?0:tape.gain[j]*.01f,.06f);
        deck.meter[j]=fm_flush(deck.meter[j]*.995f);
        if(j==DRUMS)continue;
        const Shape *shape=&tape.shape[deck.scene][j];
        amp.colour[j]=lerp(amp.colour[j],shape->colour*.012f,.04f);
        amp.airTrim[j]=lerp(amp.airTrim[j],shape->air*.012f,.04f);
        amp.drift[j]=lerp(amp.drift[j],shape->drift*1.2f,.04f);
        amp.edge[j]=lerp(amp.edge[j],shape->edge*.012f,.04f);
        float a=tape.attack[j],r=tape.release[j],tone=tape.tone[j]*.01f;
        amp.tone[j]=lerp(amp.tone[j],.014f+tone*tone*.81f,.04f);
        amp.atk[j]=1.f/(48+2*a*a);amp.rel[j]=1.f/(189+5*r*r);
    }
    amp.usb=lerp(amp.usb,tape.input*.01f,.03f);amp.mix=lerp(amp.mix,tape.mix*.01f,.03f);
    amp.drumSend=lerp(amp.drumSend,tape.drumSend*.01f,.03f);
    amp.wow=cycle(amp.wow+.000172f);
    amp.air=wave(amp.wow)*.6f+wave(amp.wow*3)*.28f+wave(amp.wow*13)*.12f;
    amp.gate=cycle(amp.gate+tape.bpm*(float[]){.25f,.5f,1,2,3,4,6,8}[tape.rate]*(32.f/2646000));
    float cut=fm_clampf(.5f+6*wave(amp.gate),0,1);
    amp.trem=lerp(amp.trem,1-tape.gate*.01f*(1-cut),.29f);
    for(int k=0;k<POLY;k++){
        String *v=amp.v+k;
        if(v->target||v->env>=.00012f||fm_fabsf(v->fold)>=.00012f){
            if(v->pluck<1e-8f)v->pluck=0;
            if(fm_fabsf(v->fold)<1e-8f)v->fold=0;
            prepare(v);
        }
    }
    rack_control(amp.macro);
}
static PLAT_RAM_CODE float picked(String *v,int bass,float c,float breath,float edge,float random){
    int16_t *line=strings[v-amp.v];
    float period=v->period;
    unsigned delay=(unsigned)period;
    int ix=(int)v->head-(int)delay;if(ix<0)ix+=STRING_LEN;
    float loop=0;
    if(v->filled>delay){
        float hist=lerp(line[ix],line[ix?ix-1:STRING_LEN-1],period-delay)/16000.f;
        loop=.5f*(hist+v->previous);v->previous=hist;
    }
    float drive=0;
    if(v->travel<1){
        // One period of pick excitation; the flatwound course favours the fundamental.
        float a=v->travel;
        drive=.64f*wave(a)+c*(bass?.19f:.38f)*wave(2*a)+(.06f+breath*.8f)*random;
        v->travel+=1.f/(period+1);
    }
    float value=drive+v->damping*loop;
    line[v->head]=pack_sample(value);
    if(++v->head==STRING_LEN)v->head=0;
    if(v->filled<STRING_LEN)v->filled++;
    v->loss+=((bass?.10f:.24f)+.55f*c)*(value-v->loss);
    float pickup=bass?v->loss:.8f*value+.6f*(value-v->loss);
    return .44f*pickup+sat(pickup*(1+edge*8))*(bass?1.12f:.91f);
}
static PLAT_RAM_CODE float voice(String *v,float random){
    int j=v->track;
    float c=v->c,edge=v->edge,breath=v->breath,pull=v->pull;
    float inc=v->inc*v->stride;
    v->phase=cycle(v->phase+v->stepA);
    v->sub=cycle(v->sub+v->stepB);
    float p=v->phase,q=v->sub,x=fundamental(p),y=fundamental(q),z;
    switch(v->engine){
    case TONEWHEEL:{
        // All drawbars share one pulsing bus. High partials close more deeply;
        // held notes and newly added notes therefore breathe in phase.
        float bars=x+.52f*c*wave(2*p)+.37f*wave(3*p)+.21f*c*wave(4*q);
        float rotor=.19f*y*(1-edge)+.15f*wave(2*q+amp.air*.045f);
        float gate=lerp(1,amp.trem,edge);
        z=.86f*bars*gate+rotor*gate*gate+v->pluck*random*breath;break;}
    case AIR_LIBRARY:{
        float throat=wave(2*q+.16f*x)+.58f*wave(3*q+.11f*y);
        float overtone=wave(4*q+.04f*amp.air)*(1-v->pluck);
        v->body+=.13f*(random-v->body);
        z=.74f*x+.29f*edge*throat+.32f*c*overtone+breath*(random-v->body)*(.22f+v->pluck);break;}
    case WAH_STACK:{
        // Moving midrange with gentle nonlinearity before and after the peak.
        float fc=.144f+.077f*c*amp.air+.057f*v->pluck;
        float source=sat((x+y+.62f*wave(3*p)+breath*random*.32f)*(2+edge*6));
        v->low+=fc*v->band;
        v->band+=fc*(source-v->low-.39f*v->band);
        z=sat(source*.72f+v->band*(1+3*c))*1.36f;break;}
    case MODULAR:{
        v->half=cycle(v->half+inc*.5f);
        float pulse=amp.trem*amp.trem;
        float source=wave(p+.26f*c*wave(3*q)*pulse)+.34f*wave(v->half)+random*breath*.28f;
        v->comb+=(.03f+.51f*pulse)*(source-v->comb);
        z=v->comb*lerp(1,pulse,edge);break;}
    case IRON_DI:{
        // Low string stays centered as the top is driven, re-picked and decimated.
        float bright=wave(2*p)+.51f*wave(3*q)+v->pluck*(random*breath+wave(5*p));
        v->comb+=.34f*(sat(bright*(1+edge*8))-v->comb);
        z=.81f*x+.61f*c*v->comb;break;}
    case SHEET:
        v->half=cycle(v->half+inc*(.989f+.006f*amp.air));
        z=(.46f*(x+y+wave(v->half))+.29f*c*wave(2*q)+breath*.11f*random)*(1-.82f*v->pluck);
        z=sat(z*(1+edge*3))*1.47f;break;
    case OFFSET_GTR:case FLATWOUND:
        z=picked(v,v->engine==FLATWOUND,c,breath,edge,random);break;
    case CLOUD:
        v->half=cycle(v->half+inc*(.995f-.007f*c+.5f*pull));
        z=(.39f*(x+y+wave(v->half))+.29f*c*wave(2*q+edge*.11f*y)+breath*random*.14f)*(.18f+.82f*(1-v->pluck));break;
    case PEDAL_TONE:
        v->half=cycle(v->half+inc*.5f*(1+pull));
        z=.53f*wave(v->half)+sat((x+.48f*y+c*wave(3*v->half)+breath*random*.45f)*(1+edge*3));break;
    case STATIC_FM:
        v->body+=(.012f+c*c*.68f)*(random-v->body);
        v->comb+=.006f*(v->body-v->comb);
        z=(v->body-v->comb)*(.35f+breath*1.95f)*(1+edge*y)+.19f*x*wave(q+v->body*edge);break;
    case SOLO:
        v->half=cycle(v->half+.00012f*v->stride);
        z=.32f*y+sat((wave(p+c*.16f*wave(2*q)+.028f*wave(v->half)*(1-v->pluck))+random*breath*v->pluck)*(1+6*edge));break;
    case FLUTE:z=x+.34f*c*wave(2*p)+.24f*edge*wave(3*q)+breath*random*(.24f+v->pluck)+.17f*(1-v->pluck)*wave(4*q);break;
    case ORGAN:z=(x+.61f*c*wave(2*p)+.37f*wave(3*p)+.32f*edge*wave(4*p))*amp.trem;break;
    case GLIDER:{
        float pair=course(0,v->bandIndex,p)+course(1,v->bandIndex,q);
        float pick=v->pluck*(random*breath+.43f*wave(3*p));
        v->body+=.31f*((pair+.29f*x+pick)-v->body);
        z=1.28f*sat((v->body+.26f*c*wave(2*q))*(1+edge*3));break;}
    case BASS:z=.89f*x+sat((x+c*wave(2*p)+v->pluck*wave(5*p))*(1+5*edge))*.62f;break;
    case DUST:
        v->body+=(.022f+c*.16f)*(random-v->body);
        v->comb+=.008f*(v->body-v->comb);
        z=.31f*x+.27f*y+breath*(v->body-v->comb)*(.67f+edge)+c*.13f*wave(q*5);break;
    case CHOIR:z=.48f*(x+y)+.32f*wave(3*q+c*x*.25f)+.23f*wave(5*p)+random*.24f*breath;break;
    case BELL:z=wave(p+wave(3*q)*v->pluck*c*.39f)*(.35f+v->pluck);break;
    case JANGLE: // paired courses: a short pick and an independently beating octave
        z=.55f*(course(0,v->bandIndex,p)+course(1,v->bandIndex,q))+(.19f+.28f*c)*wave(2*q)+v->pluck*(.52f*edge*wave(5*p)+breath*random);
        z*=.46f+.54f*v->pluck;break;
    case CRUSH: // asymmetrical speaker breakup with a parallel clean fundamental
        v->body+=.14f*(x+y-v->body);
        z=.27f*x+sat((v->body*.62f+c*wave(3*p)+random*breath*.36f+.13f)*(4+edge*15));break;
    case WASH: // upper octave blooms as the pick disappears
        z=(.4f*(x+y)+.42f*c*wave(2*q+.022f*amp.air)+breath*.29f*random)*
            (.09f+.91f*(1-v->pluck))+.24f*edge*wave(3*q);break;
    case PULSE: // gated phase distortion, softened independently of the pedal gate
        v->body+=.21f*(wave(p+edge*.2f*wave(2*p))+breath*.49f*random-v->body);
        z=(v->body+.41f*wave(2*q))*lerp(1,amp.trem,c);break;
    case SURF: // damped spring-like pick followed by hollow parallel strings
        v->comb+=.086f*(v->pluck*(random*breath+wave(4*q))-v->comb);
        z=.58f*x+.45f*y+.28f*c*wave(3*p)+v->comb*(1+3*edge);break;
    case HARM: // overtone at the touch point rises through a breathy fundamental
        z=x*(1-.53f*c)+.45f*wave(2*q)+(.18f+.36f*edge)*wave(4*p+c*.13f*y)+breath*random*.31f;break;
    case BOW: // asymmetric friction and a slowly opening pair of strings
        v->comb+=.065f*(random-v->comb);
        z=sat((x+y+.39f*wave(3*q)+breath*v->comb)*(1+edge*2))*(1.34f-c*v->pluck);break;
    case REED: // soft-edged pulse mixed with breath at the reed
        z=sat((x+.41f*c*wave(3*p)+random*.24f*breath)*(1+4*edge))+.24f*y;break;
    case RING: // tune a free ring modulator between a fifth and a metallic ratio
        v->half=cycle(v->half+inc*(1.5f+c*1.21f));
        z=x*(1-edge)+wave(v->half)*(x+.49f*y+random*.29f*breath)*edge;break;
    case OCTAVE:
        v->half=cycle(v->half+.5f*inc*(1+pull));
        z=.67f*wave(v->half)+sat((x+.56f*c*wave(2*q)+random*v->pluck*breath)*(1+6*edge));break;
    case SHIMMER:
        z=.55f*x+.29f*y+(1-v->pluck)*(.57f*c*wave(2*q)+.35f*edge*wave(4*p))+breath*random*.16f;break;
    case FEEDBACK: // bounded phase feedback; edge controls the loop, not output volume
        v->comb+=.24f*(wave(3*q+.31f*edge*v->comb+breath*random*.08f)-v->comb);
        z=sat((x+.5f*y+c*(1-v->pluck)*v->comb*3)*(1+edge*4));break;
    default:z=.64f*(x+y)+.31f*c*wave(2*q)+breath*random*.18f;break;
    }
    v->pluck*=v->pluckDecay;
    // A common post-oscillator layer also makes trims audible on pure oscillators.
    if(amp.edge[j])z+=amp.edge[j]*.34f*wave(2*p);
    z+=amp.airTrim[j]*random*.09f+amp.colour[j]*.22f*y;
    float rate=v->target?amp.atk[j]:amp.rel[j],tone=amp.tone[j];
    if(v->stride==2){rate*=2-rate;tone*=2-tone;v->fold*=.982f;}
    v->env=lerp(v->env,v->target,rate);
    v->lp=lerp(v->lp,z,tone);v->fold*=.982f;
    return (v->lp*v->env+v->fold)*amp.gain[j]*.26f;
}
static void midi(void){
    uint32_t pkt;
    for(int i=0;i<64&&plat_midi_in(&pkt,0);i++){
        int st=(pkt>>8)&255,a=(pkt>>16)&127,b=(pkt>>24)&127;
        if(st==0xfa||st==0xfc){skip_film();transport(st==0xfa);}
        if((st&240)==0xb0){
            if(a>=16&&a<=19)tape.reel[deck.scene].macro[a-16]=b*100/127;
            if(a==64)deck.hold=b>=64;
            if(a==65&&b>=64)next_order();
            if(a==123)transport(0);
            if(a==120)app_panic();
        }
        if((st&224)==128){
            skip_film();int prev=deck.track;
            deck.midiNote=deck.clock+1;
            if((st&15)==9)deck.track=DRUMS;else if((st&15)<PARTS)deck.track=st&15;
            play_key(64+(st&15)*128+a,deck.track==DRUMS?(a+12)%16:a,st&16?b:0);
            deck.track=prev;
        }
    }
}
// Stay at the reduced cost for the rest of the take. Restoring full polyphony
// while the same chord is still playing would keep retriggering overloads.
static void reduce_load(void){
    if(amp.guard>=3)return;
    unsigned prev=voice_limit();
    deck.guard=++amp.guard;
    unsigned limit=voice_limit();
    // Compact indices, not delay lines. Keep held keys and bass ahead of
    // releases, even when they happened to occupy the last physical slots.
    while(prev>limit){
        unsigned weakest=0;
        for(unsigned i=1;i<prev;i++){
            if(priority(&amp.v[amp.slots[i]])<priority(&amp.v[amp.slots[weakest]]))weakest=i;
        }
        unsigned slot=amp.slots[weakest];
        amp.slots[weakest]=amp.slots[--prev];amp.slots[prev]=slot;
        String *v=amp.v+slot;
        if(!v->target&&v->env<.00012f)continue;
        // Moving a picked note would mean copying its entire delay history
        // in an already late block. Fade the displaced sample instead.
        float a=v->lastOut;
        amp.steal.l+=a*(slot&1?1.24f:.76f);amp.steal.r+=a*(slot&1?.76f:1.24f);
        v->target=v->env=v->fold=v->lastOut=0;v->timed=0;
    }
    if(amp.guard>=2)for(int i=2;i<16;i++)amp.d[i].decay=fm_minf(.9996f,amp.d[i].decay);
}
static void discard_returns(void){
    amp.clearWords=sizeof lines; amp.rackMix=0;
    rack.old=rack.now=rack.cabinet=rack.velvet=(Pair){0};
    rack.low1=rack.low2=rack.low3=rack.dc=rack.damping=rack.roomPower=0;
    for(int i=0;i<4;i++)rack.diffuse[i]=0;
}
static void watch_budget(void){
#ifndef PLAT_HOST
    unsigned xruns=plat_xruns(),pct=plat_cpu_pct();
    if(pct>deck.loadPeak)deck.loadPeak=pct;
    deck.missed=xruns;
    if(xruns!=amp.previousXruns){
        if(!amp.streak)reduce_load();
        amp.previousXruns=xruns;
    }
    if(pct>=78&&!amp.guard)reduce_load();
#endif
    if(amp.streak)amp.streak--;
    if(deck.playing||deck.arpKeys||tape.input)amp.quietBlocks=0;
    else if(amp.guard&&++amp.quietBlocks>=512){
        int playing=0;
        for(int i=0;i<POLY;i++)if(amp.v[i].target||amp.v[i].env>.001f)playing=1;
        if(!playing){
            if(amp.guard==3)discard_returns();
            amp.guard=deck.guard=0; amp.quietBlocks=0;
        }
    }
}
// Render the whole pitched pool per call into fast memory. Hoist the far
// addresses out of the sample loop on the FM-1. The host calls directly.
static PLAT_RAM_CODE int strings_mix(Pair *direct,Pair *bus,float random,unsigned limit,unsigned clock){
    int active=0;
    for(unsigned slot=0;slot<limit;slot++){
        unsigned k=amp.slots[slot];
        String *v=amp.v+k;if(!v->target&&v->env<.00012f&&fm_fabsf(v->fold)<.00012f)continue;
        if(v->timed&&!--v->timed)v->target=0;
        active++;
        int j=v->track;
        float a=v->lastOut;
        if(v->stride==1||((clock^k)&1)==0){
            float next=voice(v,random);
            a=v->stride==2?.5f*(a+next):next;
            v->lastOut=next;
        }
        if(!(clock&7))deck.meter[j]=fm_maxf(deck.meter[j],fm_fabsf(a));
        float pan=j==3?0:(k&1?.24f:-.24f);
        if(j==3){direct->l+=a*.72f;direct->r+=a*.72f;a*=.28f;}
        bus->l+=a*(1+pan);bus->r+=a*(1-pan);
    }
    return active;
}
void app_render(int32_t *lr,uint32_t n,uint32_t master){
    watch_budget();
    midi();const int32_t *in=plat_usb_audio_in();
    // Clear large histories in bounded slices, never in a UI critical section.
    if(amp.clearWords){
        unsigned char *p=(unsigned char*)&lines;
        unsigned nclear=amp.clearWords>8192?8192:amp.clearWords;
        amp.clearWords-=nclear;
        for(unsigned j=0;j<nclear;j++)p[amp.clearWords+j]=0;
    }
    const unsigned limit=voice_limit(),guard=amp.guard;
    void (*drums)(Pair*,Pair*)=PLAT_FAR(shells);
    int (*pitched)(Pair*,Pair*,float,unsigned,unsigned)=PLAT_FAR(strings_mix);
    for(uint32_t i=0;i<n;i++){
        if(deck.playing){
            if(!amp.remaining)tick();
            else if(amp.rolls&&!--amp.countdown){
                amp.rolls--;amp.countdown=amp.interval;strike(amp.lane,amp.level);amp.level=amp.level*3/4;
            }
            if(amp.remaining)amp.remaining--;
        }
        if(deck.arpOn&&deck.arpKeys&&deck.track<PARTS)arpeggiate();
        if(!(deck.clock&31))control();
        float random=noise(),gain=amp.gain[DRUMS];
        Pair bus={0},direct={0};drums(&direct,&bus);
        bus.l*=gain;bus.r*=gain;direct.l*=gain;direct.r*=gain;
        // A 15 ms dry count independent of kit, pad levels, mutes and FX.
        if(amp.click){
            unsigned left=--amp.click;
            float click=wave(left*(1.f/33.f))*left*(.19f/660);
            direct.l+=click;direct.r+=click;
        }
        Pair intro={0};
        if(deck.film<FILM_END){
            if(!tape.boot)intro=ident(deck.film,random);
            deck.film++;
        }
        logo.gate=lerp(logo.gate,deck.film<FILM_END?1.f:0.f,.008f);
        if(deck.film<FILM_END)logo.env=intro.l;
        float peak=fm_maxf(fm_fabsf(bus.l+direct.l),fm_fabsf(bus.r+direct.r));
        deck.meter[DRUMS]=fm_maxf(deck.meter[DRUMS],peak);
        if(in){bus.l+=in[2*i]*(amp.usb/8388608.f);bus.r+=in[2*i+1]*(amp.usb/8388608.f);}
        int active=pitched(&direct,&bus,random,limit,deck.clock);
        if(active||deck.playing||peak>.0001f||fm_fabsf(bus.l)+fm_fabsf(bus.r)>.0001f)amp.idle=0;
        else if(amp.idle<441000)amp.idle++;
        if(guard){
            direct.l+=amp.steal.l;direct.r+=amp.steal.r;
            amp.steal.l=fm_flush(amp.steal.l*.98f);amp.steal.r=fm_flush(amp.steal.r*.98f);
        }
        // Last resort: keep the transport, keys and drums alive at dry level.
        float targetMix=(guard>=3||amp.clearWords)?0.f:amp.mix;
        amp.rackMix+=.018f*(targetMix-amp.rackMix);
        Pair wet=amp.clearWords||(guard>=3&&amp.rackMix<.001f)?bus:pedals(bus,amp.trem,guard);
        if(amp.idle>308700){
            float tail=(441000-amp.idle)*(1.f/132300.f);wet.l*=tail;wet.r*=tail;
        }
        float l=direct.l+lerp(bus.l,wet.l,amp.rackMix),r=direct.r+lerp(bus.r,wet.r,amp.rackMix);
        if(deck.film<FILM_END){l+=intro.l;r+=intro.r;}
        else if(logo.gate>.00001f){l+=logo.env*logo.gate;r+=logo.env*logo.gate;}
        amp.dcL+=.0019f*(l-amp.dcL);amp.dcR+=.0019f*(r-amp.dcR);
        amp.colourL+=.72f*(l-amp.dcL-amp.colourL);amp.colourR+=.72f*(r-amp.dcR-amp.colourR);
        float top=fm_maxf(fm_fabsf(amp.colourL),fm_fabsf(amp.colourR));
        amp.peak=fm_maxf(top,amp.peak*.99983f);
        float trim=amp.peak>.81f?.81f/amp.peak:1.f;
        if(trim<.96f)deck.limited=deck.clock+1;
        amp.master+=.004f*(master*(7900000.f/4096)-amp.master);
        lr[2*i]=(int32_t)(sat(1.54f*trim*amp.colourL)*amp.master);
        lr[2*i+1]=(int32_t)(sat(1.54f*trim*amp.colourR)*amp.master);
        deck.clock++;
    }
}
void mbv_audio_init(void){
#ifdef PLAT_HOST
    // The simulator invokes app_init again without clearing application memory.
    __builtin_memset(&amp,0,sizeof amp);
    __builtin_memset(&take,0,sizeof take);
    deck=(Deck){.scene=deck.scene};
    __builtin_memset(&rack,0,sizeof rack);
    __builtin_memset(&lines,0,sizeof lines);
    __builtin_memset(&logo,0,sizeof logo);
#endif
    amp.rng=1991;cancel_jump();deck.loadScene=-1;deck.sounding=tape.order[0];deck.film=FILM_END;
    for(unsigned i=0;i<POLY;i++)amp.slots[i]=i;
    for(int i=0;i<1024;i++)sine[i]=fm_sin_turns(i*(1.f/1024));
    deck.arpPitch=-1;deck.arpRate=1;deck.arpSpan=1;deck.arpGate=68;
    rack.program=tape.room;rack.time=11025;rack.route=1;
    Board *b=board_at(deck.scene);rack.split=b->split;
    for(int i=0;i<FXN;i++)rack.order[i]=b->path[i];
    plat_usb_audio_route(1);
}
void app_panic(void){
    transport(0);skip_film();
    for(int i=0;i<POLY;i++)amp.v[i]=(String){0};
    for(int i=0;i<16;i++)amp.d[i]=(Skin){0};
    amp.activeDrums=amp.click=0;
    amp.master=amp.usb=amp.dcL=amp.dcR=amp.peak=amp.colourL=amp.colourR=0;
    amp.steal=(Pair){0};logo.gate=logo.env=0;deck.midiNote=0;
    discard_returns();
}
void app_overload(void){
    deck.overload=deck.clock+1;
    // Let the cheaper path settle before reducing further.
    if(!amp.streak){reduce_load();amp.streak=4;}
}
