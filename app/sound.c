// SPDX-License-Identifier: GPL-3.0-only
#include "tape.h"
#include "fastmath.h"
#include "bank.h"
#include "demos.h"
#include "rack.h"
#include "courses.h"
#include "drum_hits.h"
#include "kit_levels.h"

static Tape projects[2];
Tape *currentTape=projects,*stagingTape=projects+1;
Deck deck;
typedef struct {
    int key,track,left,bandIndex,patch;
    uint32_t timed;
    float phase,sub,inc,env,target,lp,pluck,fold,body,comb,half,band,low;
    float loss,previous,travel,tension,friction,pressure,neck;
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
    float wireEnv,wireDecay,hitLP,slap,dropRate;
} Skin;
enum { CAPTURES=14 };
typedef struct {
    const uint8_t *pcm;
    unsigned end,lane;
    float phase,rate,env,decay,colour,low,soft,attack,pan,send,bite,room,bodyLP,punch;
} Capture;
static struct {
    int16_t path[4][768],scatter[768],predelay[512],diffuse[4][128];
    float damp[4],lo,hi,amount,feedback,hall,tone,colour;
    unsigned h,clock;
    Pair a,b;
} booth;
enum { POLY=14 };
// Fractional, damped string loops. Never clear a long delay on the audio thread:
// filled marks how much history belongs to this note instead of its predecessor.
enum { STRING_LEN=736 };
static int16_t strings[POLY][STRING_LEN] PLAT_POOL;
static struct {
    String v[POLY]; Skin d[16];
    Capture capture[CAPTURES];unsigned ringing,hitsPlayed[16];
    float overlapL,overlapR;
    uint32_t rng,remaining,carry,barstep,activeDrums,click;
    int cut,started,rolls,interval,countdown,lane,level;
    uint32_t chance;
    uint8_t motion;
    float macro[4],gain[TRACKS],tone[PARTS],atk[PARTS],rel[PARTS];
    float colour[PARTS],airTrim[PARTS],drift[PARTS],edge[PARTS];
    float master,wow,gate,air,trem,usb,mix,drumSend,dcL,dcR,peak,colourL,colourR;
    float noiseLow,noiseHigh,veil,cloud,bassLow;
    unsigned clearWords,idle,guard,streak,quietBlocks,previousXruns;
    uint8_t slots[POLY];
    float rackMix,send[PARTS];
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
static void acoustic_hit(int k,int vel,int number,int model,float tune,float level){
    const Kit *kit=kits+number;const Pad *p=tape.pad+k;
    unsigned count=amp.hitsPlayed[k]++;
    int hat=k==2||k==3,metal=hat||k==8||k==9,soft=vel<75;
    float v=vel/127.f;
    int sample=k==0?(model==ROOM||model==FELT||soft?1:0):
               k==1?(soft||model==FELT||number==17?3:model==BREAK||model==METAL||model==GRAIN?4:2):
               k==2?5+((count+soft)&1):k==3?(soft||model==BREAK||kit->tail<43?7:8):
               k==8?9:k==9?10:k==6?11:k==7?12:13;
    // Let each stroke carry its original decay. Fade an open hat on a closed
    // stroke and progressively damp older copies on repeated eighths/16ths.
    unsigned slot=CAPTURES;float quiet=1.e6f;int tails=0;
    for(unsigned i=0;i<CAPTURES;i++){
        Capture *d=amp.capture+i;
        if(!(amp.ringing&(1u<<i))){if(quiet>0){slot=i;quiet=0;}continue;}
        if(k==2&&d->lane==3)d->decay=.9945f;
        if(d->lane==(unsigned)k){
            if(d->env>.015f)tails++;
            d->decay=fm_minf(d->decay,hat?.99962f:metal?.99991f:.99933f);
        }
        float score=d->env*(1-d->phase/d->end);
        if(score<quiet){quiet=score;slot=i;}
    }
    Capture *d=amp.capture+slot;
    if(amp.ringing&(1u<<slot)){
        amp.overlapL+=d->soft*d->env*(1-d->pan);amp.overlapR+=d->soft*d->env*(1+d->pan);
    }
    float variance=((int)((amp.rng>>17)&255)-128)*(1.f/128);
    float accent=metal?((count&1)?.917f:1.f):1.f;
    float pitch=k==0?.58f+.0055f*kit->kick:k==1?.56f+.0021f*kit->snare:.78f+.00255f*kit->wire;
    if(k==6||k==7)pitch=.84f+.0013f*kit->skin;
    float brightness=.19f+.0035f*kit->wire+.0029f*p->colour+.135f*v;
    float life=(.25f+tape.decay[k]*.015f)*(.32f+.011f*kit->tail);
    if(model==FELT){life*=.64f;brightness*=.75f;}
    if(model==DUB){pitch*=.84f;life*=1.22f;}
    if(model==BREAK)life*=.57f;
    if(amp.guard>=2)life*=.62f;
    // Let more recorded top end through the two smoothing stages. The pad's
    // tone still reaches the darker settings at the bottom of its range.
    if(k)brightness+=(1-brightness)*fm_minf(.92f,.012f*p->colour);
    float seconds=(k==0?.30f:k==1?.31f:k==2?.115f:k==3?.54f:k==8?1.55f:1.04f)*life;
    float gain=(k==0?1.47f+.003f*kit->skin:k==1?1.22f:k==2?.56f:k==3?.55f:k==8?.44f:.55f);
    // Recorded stick attacks over the tunable rim and tom shells. Keep the
    // lower tom forward on fast rolls without extending its low decay.
    if(k==4){seconds=.056f*life;gain=.92f;}
    if(k==6||k==7){seconds=.17f*life;gain=k==6?1.22f:1.48f;}
    // The short half-open take has a much denser attack than the open take.
    if(sample==7)gain*=.44f;
    if(metal)gain*=accent/(1+.092f*tails);
    *d=(Capture){.pcm=hit_pcm+hits[sample].start,.end=hits[sample].length,.lane=k,
        .rate=hits[sample].rate*(1.f/44100)*fm_clampf(pitch*tune*(1+variance*(metal?.025f:.006f)),.44f,1.35f),
        .env=gain*v*level/75.f,.decay=fm_expf(-1.f/(44100*seconds)),
        .colour=fm_clampf(brightness,.12f,.93f),.attack=.006f*(p->snap-50),
        .pan=(p->pan-50)*.02f,.send=(p->send-50)*.02f,.room=k==0?.075f:metal?.68f:1.f,
        .punch=k?(metal?.012f:.022f)*p->colour:(.04f+.10f*v)*(.008f*p->snap+.006f*p->noise),
        .bite=k==0?.003f*p->grit:metal?.09f:.15f+kit->dirt*p->grit*.00016f};
    amp.ringing|=1u<<slot;
}
static void strike(int k,int vel){
    int number=tape.reel[deck.scene].kit;
    const Kit *kit=&kits[number];
    const Pad *p=&tape.pad[k];
    int model=pad_model(number,k,p->model);
    // Apply the kit's acoustic reference only at note-on. The pad fader is
    // still the user's; changing kits doesn't rewrite it or retune old tails.
    float level=p->level*(kitLevels[number][k]*(1.f/64));
    float pitch=(float[]){kit->kick,kit->snare,5820,4740,332,7210,151,98,3210,2830,2780,475,206,64,876,4400}[k];
    float time=(float[]){165,98,23,151,31,37,173,227,503,240,88,64,180,302,52,124}[k];
    float ring=(float[]){1,.72f,.06f,.06f,.7f,0,1,1,.04f,.24f,.08f,.75f,.5f,1,.88f,.1f}[k];
    float v=vel/127.f;
    // Ghost notes soften contact and wire response, not just output level.
    // A small deterministic round-robin variation prevents identical flams.
    float variance=((int)((amp.rng>>17)&255)-128)*(1.f/128);
    float tuning=fm_exp2f((tape.drumTune[k]-50)*.02f);
    float hardness=.26f+.74f*v;
    if(k<=9&&k!=5){
        acoustic_hit(k,vel,number,model,tuning,level);deck.impact[k]=deck.clock+1;
        if(k!=1&&k!=4&&k!=6&&k!=7)return;
    }
    Skin *d=&amp.d[k];
    *d=(Skin){.inc=pitch*tuning*(1+.004f*variance)/44100,
        .drop=.145f*p->snap*.02f*hardness,.dropRate=.997f,
        .noise=1,.env=v*(k==1?.16f:.38f),.tone=ring*(.28f+kit->skin*.0086f),
        .wire=(1.f-ring*.92f)*kit->wire*.00032f*p->noise*hardness,.dirt=kit->dirt*.00036f*p->grit,
        .model=model,.snap=.0042f*p->snap,.brightness=fm_minf(.98f,.05f+.012f*p->colour*(.72f+.28f*v)),
        .wireEnv=1,.wireDecay=k==1?.99939f+.000004f*kit->tail:.99972f,
        .pan=(p->pan-50)*.02f,.send=(p->send-50)*.02f,.level=level/75.f,
        .ratio=model==METAL?2.714f:model==SPRING?1.54f:1.817f,.seed=amp.rng^(0x65a55a5u*(k+1)),
        .decay=fm_expf(-1.f/(time*44.1f*(.36f+kit->tail*.011f)*(.25f+tape.decay[k]*.015f)))};
    // Match the supporting pads to the close mics, with separate trims for
    // short stick sounds, sustained metal, and low-frequency percussion.
    static const float padTrim[16]={0,1,0,0,.57f,1.48f,.78f,.81f,0,0,1.38f,1.57f,2.14f,1.12f,1.33f,1.32f};
    d->level*=padTrim[k];
    if(k==6||k==7){d->snap*=.32f;d->decay*=.99995f;}
    if(k==1){d->snap*=.1f;d->wire*=.42f;d->decay*=.99992f;d->tone*=.73f;}
    if(k==12){d->tone*=.22f;d->wire*=.67f;}
    if(number==17&&!p->model&&k==1){d->wireDecay=.99992f;d->tone*=.46f;d->wire*=.65f;}
    if(model==FELT){d->brightness*=.48f;d->decay*=.99989f;d->wire*=.66f;}
    if(model==DUB){d->inc*=.78f;d->drop*=.42f;d->wire*=.48f;d->decay=1-(1-d->decay)*.66f;}
    if(amp.guard>=2&&k>=2)d->decay=fm_minf(.9996f,d->decay);
    amp.activeDrums|=1u<<k;
    deck.impact[k]=deck.clock+1;
}
static inline void drum_route(Pair *dry,Pair *wet,float sample,float send,float pan){
    float mix=amp.drumSend+send*(send<0?amp.drumSend:1-amp.drumSend);
    float left=sample*(1-fm_maxf(pan,0)),right=sample*(1+fm_minf(pan,0));
    wet->l+=left*mix;wet->r+=right*mix;
    dry->l+=left*(1-mix);dry->r+=right*(1-mix);
}
static PLAT_RAM_CODE void shells(Pair *dry,Pair *wet){
    float room=0;
    for(unsigned mask=amp.ringing;mask;mask&=mask-1){
        unsigned i=__builtin_ctz(mask);Capture *d=amp.capture+i;
        unsigned pos=(unsigned)d->phase;
        if(pos>=d->end||d->env<.00014f){amp.ringing&=~(1u<<i);continue;}
        const uint8_t *p=d->pcm+pos;
        float a=lerp(decode_hit[p[0]],decode_hit[p[1]],d->phase-pos)*(1.f/32768);
        d->low+=d->colour*(a-d->low);
        d->soft+=d->colour*(d->low-d->soft);
        float contact=d->soft+d->attack*(a-d->soft);
        float sample,send;
        if(!d->lane){
            // Both the beater and the low head are recorded. Keep the
            // fundamental clean and shape only the early mic detail.
            d->bodyLP+=.083f*(contact-d->bodyLP);
            send=sample=d->env*(contact+(d->punch+d->bite)*(contact-d->bodyLP));
            d->punch*=.9986f;
        }else{
            // Pull the close mics forward independently of the reverb.
            // Give hats and ride extra stick definition, less on the crash.
            send=d->env*sat(contact*(1+d->bite));
            d->bodyLP+=.18f*(send-d->bodyLP);
            float presence=send+d->punch*(send-d->bodyLP);
            sample=presence*(d->lane==1?1.23f:d->lane==8?1.f:1.39f);
        }
        drum_route(dry,wet,sample,d->send,d->pan);
        room+=send*d->room*(1-fm_fabsf(d->pan));
        d->phase+=d->rate;d->env*=d->decay;
    }
    dry->l+=amp.overlapL;dry->r+=amp.overlapR;
    amp.overlapL=fm_flush(amp.overlapL*.97f);amp.overlapR=fm_flush(amp.overlapR*.97f);
    for(unsigned mask=amp.activeDrums;mask;mask&=mask-1){
        int k=__builtin_ctz(mask);
        Skin *d=&amp.d[k];
        if(d->env<.00014f){amp.activeDrums&=~(1u<<k);continue;}
        d->seed=d->seed*1664525u+1013904223u;
        float random=(d->seed>>8)*(1.f/8388608.f)-1.f;
        d->phase=cycle(d->phase+d->inc*(1+d->drop)); d->drop*=d->dropRate;
        d->lp+=.23f*(random-d->lp);
        d->hitLP+=.67f*(random-d->hitLP);
        float n=d->hitLP-d->lp;
        if(k==2||k==3||k==5||k==8||k==9||k==10)n=random-d->lp;
        float skin=fundamental(d->phase);
        if(d->noise>0)skin+=.22f*d->noise*wave(2*d->phase);
        if(k==1||k==6||k==7){
            d->shellMode=cycle(d->shellMode+d->inc*1.593f);
            skin+=.39f*fundamental(d->shellMode);
        }
        if(k==12&&(d->age==483||d->age==1021||d->age==1684))d->slap=1;
        if(k==12)d->slap*=.994f;
        float x=skin*d->tone+n*(d->wire*d->wireEnv+d->snap*d->noise+d->slap);
        if(d->model!=CLASSIC){
            d->overtone=cycle(d->overtone+d->inc*d->ratio);
            float overtone=wave(d->overtone);
            switch(d->model){
            case FELT:x+=.23f*overtone*d->tone;break;
            case BREAK: // hard tape cut, punch the first 12 ms
                x*=d->age<530?1.75f:.81f;if(d->age>3480)d->decay=.986f;break;
            case METAL:x=.87f*x+.29f*overtone*skin+.14f*wave(3*d->phase+d->overtone);break;
            case DUB:x+=.31f*overtone*d->tone+.17f*skin;break;
            case GRAIN: // Parallel tape grit keeps the uncrushed attack.
                if(!(d->age&1))d->stored=(int)(sat(x)*192)/128.f;
                x=.59f*x+.54f*d->stored;break;
            case SPRING:x+=.47f*wave(d->overtone+d->noise*.8f*skin);break;
            case ROOM:x+=.24f*overtone*d->tone+.18f*d->wire*d->lp;
                break;
            }
        }
        d->filter+=d->brightness*(x-d->filter);
        float sample=d->level*d->env*sat(d->filter*(1+d->dirt));
        drum_route(dry,wet,sample,d->send,d->pan);
        room+=sample*(1-fm_fabsf(d->pan))*(k==13?.055f:.7f);
        d->age++;d->env*=d->decay;d->noise*=.994f;d->wireEnv*=d->wireDecay;
        if(d->age==4096)d->noise=d->drop=0;
        if(d->age==6000)d->slap=0;
    }
    // Independent stereo drum return at 11.025 kHz. Plate builds density
    // quickly; Hall has a longer pre-delay and more widely spaced returns.
    booth.lo+=.28f*(room-booth.lo);booth.hi+=.026f*(booth.lo-booth.hi);
    if(!(deck.clock&3)){
        unsigned h=booth.h,t=booth.clock++;
        float hall=booth.hall;
        booth.predelay[t&511]=pack_sample(booth.lo-booth.hi);
        float pre=lerp(booth.predelay[(t-133)&511],booth.predelay[(t-353)&511],hall)*(1.f/16000);
        booth.colour+=booth.tone*(pre-booth.colour);
        float a=smear(booth.scatter,255,t,71,booth.colour,.67f);
        a=smear(booth.scatter+256,255,t,149,a,-.63f);
        a=smear(booth.scatter+512,255,t,233,a,.59f);
        static const int plate[]={229,307,379,449},wide[]={431,529,617,743},diff[]={47,73,97,113};
        float sum=0,*d=booth.damp;
        for(int i=0;i<4;i++){
            int p=(int)h-plate[i],w=(int)h-wide[i];
            float v=lerp(booth.path[i][p<0?p+768:p],booth.path[i][w<0?w+768:w],hall)*(1.f/16000);
            v=smear(booth.diffuse[i],127,t,diff[i],v,(i&1?-.61f:.61f)*(1-.32f*hall));
            d[i]+=booth.tone*(v-d[i]);sum+=d[i];
        }
        for(int i=0;i<4;i++)booth.path[i][h]=pack_sample((d[i]-.5f*sum)*booth.feedback+a*(i==1?-.46f:.41f));
        booth.a=booth.b;booth.b=(Pair){d[0]-d[1]+.5f*d[3],d[2]-d[3]+.5f*d[1]};
        booth.h=h==767?0:h+1;
    }
    float frac=(deck.clock&3)*.25f;
    dry->l+=lerp(booth.a.l,booth.b.l,frac)*booth.amount;
    dry->r+=lerp(booth.a.r,booth.b.r,frac)*booth.amount;
}
static void prepare(String *v){
    const Patch *patch=&bank[v->patch];int j=v->track;
    v->engine=patch->engine;
    v->c=fm_clampf(patch->colour*.01f+amp.colour[j],0,1);
    v->edge=fm_clampf(patch->edge*.01f+amp.edge[j],0,1);
    v->breath=fm_clampf(patch->air*.01f+amp.airTrim[j],0,1);
    // A stroke only presses the loose arm down. Its depth follows attack
    // strength and string compliance; a new note starts at concert pitch.
    // sqrt(1 - strain) approximated to second order for strain < 0.15.
    float strain=amp.macro[GLIDE]*fm_clampf(patch->drift+amp.drift[j],0,128)*v->tension*v->pressure;
    float goal=-strain*(.5f+.125f*strain);
    if(goal<v->pull)v->pull+=.006f*(goal-v->pull);
    v->c*=1+3.1f*v->pull;
    int strings=v->engine==OFFSET_GTR||v->engine==FLATWOUND;
    // Low strings keep a fixed clock for their full lifetime. Halving the
    // rate below 69 Hz gives the delay enough room even under deep bends.
    int soft=v->engine==TONEWHEEL||v->engine==ORGAN||v->engine==CLOUD||v->engine==PEDAL_TONE||v->engine==SHEET;
    v->stride=strings?(v->inc<.00156f?2:1):v->inc<.021f&&(soft||amp.guard)?2:1;
    float rate=v->inc*v->stride;
    v->stepA=rate*(1+v->pull);
    v->stepB=rate*(1+v->pull*1.12f-.0017f-.005f*v->c);
    int slow=v->engine==WASH||v->engine==BOW||v->engine==SHIMMER||v->engine==FEEDBACK||v->engine==CLOUD||v->engine==SHEET;
    v->pluckDecay=slow?.99990f:.99961f;
    if(v->stride==2)v->pluckDecay*=v->pluckDecay;
    if(strings){
        v->period=fm_clampf(1.f/(rate*(1+v->pull))-.5f,3,STRING_LEN-2);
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
        .tension=tr==3?0.f:.74f+.044f*((pitch+3*tr)%11),
        .pressure=.00094f*fm_minf(1,level*(tr==1&&key==-1?2.1f:1.16f)),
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
    cancel_jump();deck.scene=scene;deck.pos=deck.repeat=deck.hold=deck.fill=deck.undo=deck.latch=deck.solo=0;
    deck.sounding=tape.order[0];deck.voicing=tape.reel[scene].shape;deck.loadScene=-1;
    amp.rolls=amp.motion=amp.barstep=amp.carry=0;
    for(int k=0;k<POLY;k++)amp.v[k].target=0;
    for(int k=0;k<16;k++)if(amp.d[k].env>.00014f)amp.d[k].decay=.985f;
    for(int k=0;k<CAPTURES;k++)amp.capture[k].decay=.985f;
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
    // Keep every unmuted part running behind solo so returning mid-bar
    // restores held notes. A solo can also audition a muted part.
    int mute=s->mute|(tape.song?o.mute:0);
    if(deck.solo)mute&=~(1<<deck.track);
    if(i==12&&deck.fill==FILL_ARMED)deck.fill=FILL_ONCE;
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
        if(i>=12&&(deck.fill==FILL_ONCE||deck.fill==FILL_REPEAT)&&j==6+(i&1))v=i;
        if(v&&(lock&15)==(unsigned)j){
            if((amp.chance>>30)<(lock>>6))continue;
            amp.rolls=(lock>>4)&3;amp.interval=amp.countdown=amp.remaining/(amp.rolls+1);
            amp.lane=j;amp.level=8*v;
        }
        if(v)strike(j,8*v+4);
    }
    if(i==15&&deck.fill==FILL_ONCE)deck.fill=FILL_OFF;
    take.skip=0;amp.barstep++;
}
static void control(void){
    Scene *s=&tape.reel[deck.scene];
    for(int j=0;j<4;j++){
        float target=(amp.motion&63)&&(amp.motion>>6)==j?((amp.motion&63)-1)/62.f:s->macro[j]*.01f;
        amp.macro[j]=lerp(amp.macro[j],target,.025f);
    }
    for(int j=0;j<TRACKS;j++){
        // Keep the calibrated gains independent of routing.
        static const float trim[TRACKS]={1.51f,1.35f,1.10f,1.41f,1.32f,.82f};
        int silent=deck.solo?j!=deck.track:(s->mute>>j&1);
        amp.gain[j]=lerp(amp.gain[j],silent?0:tape.gain[j]*.01f*trim[j],.06f);
        deck.meter[j]=fm_flush(deck.meter[j]*.995f);
        if(j==DRUMS)continue;
        float send=tape.send[j]*.01f;
        amp.send[j]=fm_fabsf(send-amp.send[j])<.00001f?send:lerp(amp.send[j],send,.06f);
        const Shape *shape=&tape.shape[deck.scene][j];
        amp.colour[j]=lerp(amp.colour[j],shape->colour*.012f,.04f);
        amp.airTrim[j]=lerp(amp.airTrim[j],shape->air*.012f,.04f);
        amp.drift[j]=lerp(amp.drift[j],shape->drift*1.2f,.04f);
        amp.edge[j]=lerp(amp.edge[j],shape->edge*.012f,.04f);
        float a=tape.attack[j],r=tape.release[j],tone=tape.tone[j]*.01f;
        amp.tone[j]=lerp(amp.tone[j],.014f+tone*tone*.81f,.04f);
        amp.atk[j]=1.f/((j==3?102:48)+2*a*a);amp.rel[j]=1.f/(189+5*r*r);
    }
    amp.usb=lerp(amp.usb,tape.input*.01f,.03f);amp.mix=lerp(amp.mix,tape.mix*.01f,.03f);
    amp.drumSend=lerp(amp.drumSend,tape.drumSend*.01f,.03f);
    booth.amount=lerp(booth.amount,amp.guard>=2?0:tape.drumRoom*.0045f,.04f);
    booth.hall=lerp(booth.hall,tape.drumSpace==DRUM_HALL?1.f:0.f,.083f);
    booth.tone=lerp(booth.tone,.36f+.0059f*tape.drumTone-.055f*booth.hall,.06f);
    // Time to -60 dB from the mean loop length (including its diffuser).
    // The mix is outside the feedback matrix, so it cannot change decay.
    float decay=.52f+.00062f*tape.drumDecay*tape.drumDecay;
    booth.feedback=lerp(booth.feedback,fm_expf(-(.265f+.15f*booth.hall)/decay),.06f);
    amp.wow=cycle(amp.wow+.000172f);
    amp.air=wave(amp.wow)*.6f+wave(amp.wow*3)*.28f+wave(amp.wow*13)*.12f;
    amp.cloud=amp.macro[HAZE]*amp.macro[HAZE]*(.17f+.61f*amp.macro[BURN]);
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
        drive=bass?.74f*wave(a)+c*.15f*wave(2*a):.72f*course(0,v->bandIndex,a)+.23f*wave(3*a);
        drive+=(bass?.028f*breath:.06f+breath*.8f)*random;
        v->travel+=1.f/(period+1);
    }
    // A second, slightly untuned bridge excites the fading string. Its
    // level follows string colour so a palm mute is still a palm mute.
    if(!bass){
        v->friction+=.18f*(random-v->friction);
        drive+=(.001f+.007f*c)*v->friction*breath;
    }
    float value=drive+v->damping*loop;
    line[v->head]=pack_sample(value);
    if(++v->head==STRING_LEN)v->head=0;
    if(v->filled<STRING_LEN)v->filled++;
    if(bass){
        // A damped coil and a sustained fundamental underneath the string.
        // Derive the core from the played pitch, never a detuned course.
        v->loss+=(.048f+.063f*c)*v->stride*(value-v->loss);
        float coil=v->loss+.12f*c*wave(2*v->phase);
        return .63f*fundamental(v->phase)+.36f*coil+.42f*sat(coil*(1+4*edge));
    }
    v->loss+=(.24f+.55f*c)*(value-v->loss);
    float pickup=.77f*value+.62f*(value-v->loss);
    float second=course(1,v->bandIndex,v->sub);
    v->comb+=(.11f+.26f*c-1.1f*v->pull)*(second-v->comb);
    pickup+=c*(.32f+.18f*edge)*(second-.66f*v->comb);
    return .44f*pickup+sat(pickup*(1+edge*8))*.91f;
}
static PLAT_RAM_CODE float voice(String *v,float random){
    int j=v->track;
    float c=v->c,edge=v->edge,breath=v->breath,pull=v->pull;
    float inc=v->inc*v->stride;
    v->phase=cycle(v->phase+v->stepA);
    v->sub=cycle(v->sub+v->stepB);
    float p=v->phase,q=v->sub,z;
    float x=fundamental(p),y=fundamental(q);
    switch(v->engine){
    case TONEWHEEL:{
        // Keep the body moving through the trough. Let the bright drawbars
        // recede faster, leaving the lead's midrange clear between pulses.
        float bars=.89f*x+.13f*y;
        float upper=.38f*c*wave(2*p)+.24f*wave(3*p)+.13f*c*wave(4*q);
        float rotor=.12f*wave(2*q+amp.air*.045f);
        float gate=lerp(1,amp.trem,edge);
        z=bars*gate+(upper+rotor)*gate*gate+.52f*v->pluck*random*breath;break;}
    case AIR_LIBRARY:{
        float throat=wave(2*q+.16f*x)+.58f*wave(3*q+.11f*y);
        float overtone=wave(4*q+.12f*amp.air)*(1-v->pluck);
        v->body+=.13f*(random-v->body);
        float air=course(0,v->bandIndex,q);
        v->comb+=.022f*(v->body-v->comb);
        z=.32f*x+.42f*air+(.16f+.26f*edge)*throat+.23f*c*overtone+
          breath*(v->body-v->comb)*(.85f+v->pluck);break;}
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
        v->half=cycle(v->half+inc*(.989f+.83f*pull));
        v->body+=.19f*(random-v->body);
        z=(.25f*(x+y)+.38f*course(1,v->bandIndex,v->half)+.34f*course(0,v->bandIndex,q)+.26f*c*wave(2*q)+breath*.42f*v->body)*(1-.82f*v->pluck);
        z=sat(z*(1+edge*3))*1.47f;break;
    case OFFSET_GTR:case FLATWOUND:
        z=picked(v,v->engine==FLATWOUND,c,breath,edge,random);break;
    case CLOUD:
        v->half=cycle(v->half+inc*(.995f-.007f*c+.5f*pull));
        v->body+=.18f*(random-v->body);
        z=(.24f*(x+y)+.47f*course(1,v->bandIndex,v->half)+.35f*c*wave(2*q+edge*.11f*y)+breath*v->body*.47f)*(.18f+.82f*(1-v->pluck));break;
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
    case BASS:{
        // A centred neck pickup plus a separate, driven bridge. Keep the
        // octave out of the drive to avoid intermodulating the low string.
        v->half=cycle(v->half+.5f*v->stepA);
        float sub=fm_clampf((v->inc-.00112f)*1460,0,1);
        float core=(1.02f-.12f*sub)*x+.49f*sub*wave(v->half);
        float second=wave(2*p),third=wave(3*p);
        float winding=(.34f+.38f*c)*second+(.24f+.22f*edge)*third;
        float bridge=winding+(.23f+.29f*c+.25f*breath)*wave(5*p)+.18f*x;
        float growl=sat(bridge*(1.1f+2.35f*edge));
        float touch=v->pluck*v->pluck;
        v->body+=(.115f+.13f*c+.10f*touch)*(growl-v->body);
        // A rounded finger attack from the string's lower harmonics. Let
        // the sub fill in behind the note rather than accenting its onset.
        z=core+(.54f+.38f*touch)*winding+(.92f+.19f*touch)*v->body+.12f*touch*x;break;}
    case DUST:
        v->body+=(.022f+c*.16f)*(random-v->body);
        v->comb+=.008f*(v->body-v->comb);
        z=.31f*x+.27f*y+breath*(v->body-v->comb)*(.67f+edge)+c*.13f*wave(q*5);break;
    case TAPE:{
        float worn=course(1,v->bandIndex,p)+.63f*course(0,v->bandIndex,q);
        v->body+=(.085f+.33f*c)*(worn+breath*.27f*random-v->body);
        z=sat(v->body*(1+edge*3))+.16f*y;break;}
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
    if(j==3){
        float fc=fm_minf(.86f,(.029f+.077f*c+.055f*edge)*v->stride+inc*6);
        v->neck+=fc*(z-v->neck);z=v->neck;
    }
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
    for(int i=0;i<FXN;i++)reset_pedal(i,pedal_type(deck.scene,i),0);
    amp.noiseLow=amp.noiseHigh=amp.veil=0;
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
    int active=0;float bass=0;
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
        float pan=j==3?0:(k&1?.34f:-.34f);
        float send=amp.send[j];
        if(j==3){bass+=a;a*=send;}
        float l=a*(1+pan),r=a*(1-pan);
        if(j!=3&&send<1.f){
            direct->l+=l*(1-send);direct->r+=r*(1-send);
            l*=send;r*=send;
        }
        bus->l+=l;bus->r+=r;
    }
    // Centre the clean bass and warm its lower register (~180 Hz shelf).
    // Saturate the summed low band once, even when several notes overlap.
    amp.bassLow=fm_flush(amp.bassLow+.025f*(bass-amp.bassLow));
    float body=.84f*bass+.044f*sat(2.6f*amp.bassLow);
    // At the original 12% setting, preserve the calibrated clean body exactly.
    body*=(1.f-amp.send[3])/.88f;
    direct->l+=body;direct->r+=body;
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
        else if(amp.idle<441000&&++amp.idle==441000)discard_returns();
        Pair dry=bus;
        if(!guard&&active&&amp.cloud>.001f&&rack.activity>0){
            // Friction is driven by actual signal energy, never an idle hiss.
            float energy=fm_fabsf(bus.l)+fm_fabsf(bus.r);
            amp.veil+=(energy-amp.veil)*(energy>amp.veil?.0017f:.00031f);
            amp.noiseHigh+=.29f*(random-amp.noiseHigh);
            amp.noiseLow+=.039f*(amp.noiseHigh-amp.noiseLow);
            float fog=amp.cloud*amp.veil*(amp.noiseHigh-amp.noiseLow)*rack.activity;
            bus.l+=fog;bus.r+=.67f*fog;
        }else if(!active)amp.veil=0;
        if(guard){
            direct.l+=amp.steal.l;direct.r+=amp.steal.r;
            amp.steal.l=fm_flush(amp.steal.l*.98f);amp.steal.r=fm_flush(amp.steal.r*.98f);
        }
        // Last resort: keep the transport, keys and drums alive at dry level.
        float targetMix=(guard>=3||amp.clearWords)?0.f:amp.mix;
        amp.rackMix+=.018f*(targetMix-amp.rackMix);
        Pair wet=amp.clearWords||amp.idle==441000||(guard>=3&&amp.rackMix<.001f)?dry:pedals(bus,amp.trem,guard);
        if(amp.idle>308700){
            float tail=(441000-amp.idle)*(1.f/132300.f);wet.l*=tail;wet.r*=tail;
        }
        float l=direct.l+lerp(dry.l,wet.l,amp.rackMix),r=direct.r+lerp(dry.r,wet.r,amp.rackMix);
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
    __builtin_memset(&booth,0,sizeof booth);
    __builtin_memset(&take,0,sizeof take);
    deck=(Deck){.scene=deck.scene};
    __builtin_memset(&rack,0,sizeof rack);
    __builtin_memset(&lines,0,sizeof lines);
    __builtin_memset(&logo,0,sizeof logo);
#endif
    amp.rng=1991;cancel_jump();deck.loadScene=-1;deck.sounding=tape.order[0];deck.film=FILM_END;
    for(int j=0;j<PARTS;j++)amp.send[j]=tape.send[j]*.01f;
    for(unsigned i=0;i<POLY;i++)amp.slots[i]=i;
    for(int i=0;i<1024;i++)sine[i]=fm_sin_turns(i*(1.f/1024));
    deck.arpPitch=-1;deck.arpRate=1;deck.arpSpan=1;deck.arpGate=68;
    rack.time=5512;rack.route=1;rack.roomRate=15625;
    Board *b=board_at(deck.scene);rack.split=b->split;
    for(int i=0;i<FXN;i++){
        rack.order[i]=b->path[i];reset_pedal(i,pedal_type(deck.scene,i),0);
    }
    plat_usb_audio_route(1);
}
void app_panic(void){
    transport(0);skip_film();deck.solo=0;
    for(int i=0;i<POLY;i++)amp.v[i]=(String){0};
    for(int i=0;i<16;i++)amp.d[i]=(Skin){0};
    amp.activeDrums=amp.ringing=amp.click=0; amp.overlapL=amp.overlapR=0;
    __builtin_memset(&booth,0,sizeof booth);
    amp.master=amp.usb=amp.dcL=amp.dcR=amp.peak=amp.colourL=amp.colourR=amp.bassLow=0;
    amp.steal=(Pair){0};logo.gate=logo.env=0;deck.midiNote=0;
    discard_returns();
}
void app_overload(void){
    deck.overload=deck.clock+1;
    // Let the cheaper path settle before reducing further.
    if(!amp.streak){reduce_load();amp.streak=4;}
}
