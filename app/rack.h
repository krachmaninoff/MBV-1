// SPDX-License-Identifier: GPL-3.0-only
#include "room.h"
typedef struct { float l,r; } Pair;
static inline float sat(float a){return a/(1.f+fm_fabsf(a));}
static inline float lerp(float a,float b,float t){return a+(b-a)*t;}
// Linear interpolation in SRAM. Oscillators use turns, including negative
// phase modulation; a signed fraction needs the neighbour on the same side.
static float sine[1024];
static inline float wave(float p){
    float index=p*1024.f;
    int i=(int)index;
    i-=index<(float)i;
    return lerp(sine[i&1023],sine[(i+1)&1023],index-i);
}
static inline float fundamental(float p){
    float index=p*1024.f;unsigned i=(unsigned)index;
    return lerp(sine[i&1023],sine[(i+1)&1023],index-i);
}
static inline float cycle(float p){return p>=1.f?p-1.f:p;}
// Every physical pedal owns a bank. Routing and parameter edits never move DSP history.
static int16_t lines[FXN][16384] PLAT_POOL;
typedef struct {
    float damp[8],phase,fall,shadow,air,body,pressure,release,sink,throat,vowel;
    float delay[2],drift[2];
    Pair old,now;
    unsigned head;
} Abyss;
typedef struct {
    float age[4],offset[4],speed[4],length[4];
    float envelope,flutter,drift,feedback,base,air;
    uint32_t seed;
} Texture;
typedef struct {
    int type,clear,ptr;
    uint32_t phase,focusEcho;
    float depth,low1,low2,low3,damping;
    Pair old,now;
    float diffuse[4],mod1,mod2,dc,roomPower;
    Pair cabinet,velvet,cone,bass,reverse,reverseOld;
    float sag,reverseInput,reverseHP;
    union { Abyss tank; Texture texture; };
} Pedal;
static struct {
    Pedal unit[FXN];
    int order[FXN],split,rooms;
    uint32_t head;
    float feedback,flutter,time,route,drive,swirl,swirlSlow,activity,roomRate;
    uint16_t delays[16];
    unsigned rise;
    float drift,slow,blendLift,haze,bloom;
} rack;
static inline int16_t pack_sample(float a){return (int16_t)(fm_clampf(a,-2,2)*16000);}
// First-order allpass with an integer delay. The delay memory is shared
// with the other room programs, never with the physical string voices.
static inline float smear(int16_t *p,unsigned mask,unsigned h,unsigned delay,float x,float g){
    float y=p[(h-delay)&mask]*(1.f/16000)-g*x;
    p[h&mask]=pack_sample(x+g*y);return y;
}
static inline float slide(const int16_t *p,unsigned mask,unsigned h,float delay){
    unsigned n=(unsigned)delay;
    return lerp(p[(h-n)&mask],p[(h-n-1)&mask],delay-n)*(1.f/16000);
}
// 11,718.75 Hz dark field. Eight unequal lines, five entrance diffusers,
// two exit diffusers and an overlapping pair of descending read heads.
// Pitch is outside the recursive matrix: it cannot run away on a held chord.
// Layout in room[]: 0..8191 tank, 8192..10239 entrance, 10240..12287
// moving heads, 12288..14335 exits. Use the same RAM as every other room.
static PLAT_RAM_CODE Pair abyss_tick(Abyss *t,int16_t *p,float input){
    unsigned h=t->head++>>1;
    float x=input;
    t->air+=.63f*(x-t->air);
    if(!(t->head&1)){
        Pair y={.5f*(t->old.l+t->now.l),.5f*(t->old.r+t->now.r)};
        t->old=t->now;return y;
    }
    // Keep bass fundamentals out of long feedback. A new pick eases back
    // the return for a moment, so the swell comes through between attacks.
    t->body+=.071f*(t->air-t->body);x=t->air-t->body;
    float level=fm_fabsf(x);
    t->pressure+=(level-t->pressure)*(level>t->pressure?.017f:.00062f);
    x=smear(p+8192,127,h,71,x,.61f);
    x=smear(p+8320,127,h,113,x,-.56f);
    x=smear(p+8448,255,h,191,x,.57f);
    x=smear(p+8704,511,h,353,x,.54f);
    x=smear(p+9216,1023,h,617,x,-.51f);
    static const unsigned lag[8]={337,421,521,599,683,773,887,1009};
    float *d=t->damp;
    // Modulate two lines only. The orthogonal mix propagates the movement
    // to the others; each traversal loses high frequencies and energy.
    for(unsigned i=0;i<8;i++){
        const int16_t *line=p+1024*i;
        float tap;
        if(i<2){
            t->delay[i]+=.0034f*(t->drift[i]-t->delay[i]);
            tap=slide(line,1023,h,lag[i]+t->delay[i]);
        }else tap=line[(h-lag[i])&1023]*(1.f/16000);
        d[i]+=.76f*(tap-d[i]);
    }
    float a=d[0]+d[1],b=d[0]-d[1],c=d[2]+d[3],e=d[2]-d[3];
    float f=d[4]+d[5],g=d[4]-d[5],k=d[6]+d[7],m=d[6]-d[7];
    float v[8]={a+c+f+k,b+e+g+m,a-c+f-k,b-e+g-m,a+c-f-k,b+e-g-m,a-c-f+k,b-e-g+m};
    static const float send[8]={.43f,-.37f,.33f,.39f,-.31f,-.42f,.34f,-.38f};
    for(unsigned i=0;i<8;i++)p[1024*i+(h&1023)]=pack_sample(send[i]*x+v[i]*t->release);
    // Long, crossfaded tape heads read progressively further behind the
    // writer. The two triangular gains sum to 1 even as either head wraps.
    int16_t *history=p+10240;
    float middle=.34f*(a-c+g+m);
    history[h&2047]=pack_sample(middle+.17f*x);
    // As the source recedes, let the wet pitch slide down behind the note.
    t->sink+=.00029f*((1.f/(1+32*t->pressure))-t->sink);
    t->phase=cycle(t->phase+t->fall*(.55f+1.6f*t->sink));
    float z=t->phase,w=1-fm_fabsf(2*z-1);
    float deep=lerp(slide(history,2047,h,40+cycle(z+.5f)*1696),slide(history,2047,h,40+z*1696),w);
    t->shadow+=.38f*(deep-t->shadow);
    // A broad descending vowel trails the bent head. Keep this coloured
    // resonance outside the feedback path, where gain stays bounded.
    float formant=.71f-.51f*t->sink;
    t->throat+=formant*t->vowel;
    t->vowel+=formant*(t->shadow-t->throat-.54f*t->vowel);
    float cloud=.74f*t->shadow+.63f*t->vowel;
    float side=.27f*(b+e-f+k);
    float l=smear(p+12288,1023,h,227,middle+side+cloud,.49f);
    float r=smear(p+13312,1023,h,293,middle-side+cloud,-.53f);
    float wet=2.08f/(1+3.8f*t->pressure);
    t->now=(Pair){wet*(l+.32f*cloud),wet*(r+.32f*cloud)};
    return t->old;
}
// Original FX500-inspired returns. Reuse the 16K room memory at the rack clock:
// four damped, orthogonally coupled lines, a stereo double and a fixed echo.
static PLAT_RAM_CODE Pair focus_return(Pedal *u,int16_t *memory,float x){
    int lush=u->type==BLOOM+LUSH_STRINGS;
    const unsigned delays[4]={1031,1289,1553,1931};
    unsigned h=u->ptr;
    float *d=u->diffuse;
    // Smear the entrance before recursion; this softens isolated key attacks.
    x=smear(memory+16240,127,h,107,x,.55f);
    float sum=0;
    for(unsigned i=0;i<4;i++){
        float tap=memory[2048*i+((h-delays[i])&2047)]/16000.f;
        d[i]+=(tap-d[i])*(lush?.69f:.53f);sum+=d[i];
    }
    // Householder reflection: preserve energy before decay and damping.
    for(unsigned i=0;i<4;i++){
        float v=(d[i]-.5f*sum)*(lush?.82f:.924f)+x*(i==0?-.44f:.36f);
        memory[2048*i+(h&2047)]=pack_sample(v);
    }
    float tail=.58f*(d[0]-d[1]+d[2]+d[3]);
    int16_t *ensemble=memory+8192;
    ensemble[h&2047]=pack_sample(tail+x*(lush?.87f:.18f));
    u->mod1=cycle(u->mod1+(lush?.000024f:.000014f));
    u->mod2=cycle(u->mod2+.000037f);
    float a=wave(u->mod1)*(lush?31:16),b=wave(u->mod2)*11;
    float left=slide(ensemble,2047,h,493+a)+.47f*slide(ensemble,2047,h,789-b);
    float right=slide(ensemble,2047,h,571-a)+.47f*slide(ensemble,2047,h,918+b);
    int16_t *echo=memory+10240;
    // Independent wrap avoids a wide multiply beside a memory read on AC79.
    unsigned index=u->focusEcho;
    float repeat=echo[index]/16000.f;
    echo[index]=pack_sample(.46f*x+.37f*repeat+.19f*tail);
    u->focusEcho=index==5999?0:index+1;
    u->ptr=(h+1)&2047;
    float core=tail*(lush?.59f:.83f)+repeat*(lush?.17f:.62f);
    float width=lush?.77f:.54f;
    return (Pair){core+left*width,core+right*width};
}
// Prism and Mist share the slot's ring but never share state across slots.
// 0..8191 mono history; 8192..16383 input and stereo output diffusion.
// Run at half the room clock. Reset a grain's position only at zero weight.
static PLAT_RAM_CODE Pair texture_tick(Pedal *u,int16_t *mem,float input,int mist){
    Texture *g=&u->texture;
    if(u->focusEcho++&1u){
        Pair y={.5f*(u->reverse.l+u->reverseOld.l),.5f*(u->reverse.r+u->reverseOld.r)};
        u->reverseOld=u->reverse;return y;
    }
    unsigned h=u->ptr++&8191;u->ptr&=8191;
    g->seed=1664525u*g->seed+1013904223u;
    float rnd=(g->seed>>8)*(1.f/8388608)-1.f;
    float energy=fm_fabsf(input);
    g->envelope+=(energy-g->envelope)*(energy>g->envelope?.018f:.00082f);
    // Tape drift is continuous. Filtered breath follows actual input energy
    // and is outside the loop, so neither effect makes an idle noise floor.
    g->flutter+=.004f*(rnd-g->flutter);
    g->drift+=.009f*(g->flutter-g->drift);
    g->air+=.36f*(rnd-g->air);
    float wobble=(g->drift*220+wave(u->mod2)*7)*rack.haze;
    u->mod2=cycle(u->mod2+.000061f);
    float l,r,feedback;
    if(!mist){
        // Two pairs of complementary heads: up a fifth and down an octave.
        // The unshifted tap holds the rhythm while pitched echoes recirculate.
        float target=fm_clampf(.50f*rack.time,360,5970);
        g->base+=.0012f*(target-g->base);
        float p=u->mod1,q=cycle(p+.5f),w=4*p*(1-p);
        u->mod1=cycle(p+1.f/3072);
        float d=g->base+wobble;
        float up=lerp(slide(mem,8191,h,d+1536*(1-q)),slide(mem,8191,h,d+1536*(1-p)),w);
        float down=lerp(slide(mem,8191,h,d+1536*q),slide(mem,8191,h,d+1536*p),w);
        float repeat=slide(mem,8191,h,g->base+32);
        feedback=.55f*repeat+.27f*up+.18f*down;
        l=.71f*repeat+.86f*up+.15f*down;
        r=.71f*repeat+.24f*up+.72f*down;
    }else{
        // Stagger four overlapping windows. Each new grain takes its own
        // delay, duration and playback rate from the slot's local stream.
        input=smear(mem+8192,1023,h,337,input,.61f);
        float sum[2]={0,0};
        static const float speed[]={.994f,1.008f,.5f,-.998f};
        for(int i=0;i<4;i++){
            if(g->age[i]>=1||!g->length[i]){
                g->age[i]=g->length[i]?g->age[i]-1:i*.25f;
                g->seed=1664525u*g->seed+1013904223u;
                float random=(g->seed>>8)*(1.f/16777216);
                g->offset[i]=320+random*(850+2200*rack.haze);
                g->length[i]=1.f/(850+920*rack.bloom+260*random);
                g->speed[i]=1-speed[i]+(random-.5f)*.037f*rack.haze;
            }
            float t=g->age[i],w=4*t*(1-t);
            sum[i&1]+=w*w*slide(mem,8191,h,g->offset[i]+wobble);
            g->offset[i]+=g->speed[i];g->age[i]+=g->length[i];
        }
        float diffuse=smear(mem+9216,1023,h,701,slide(mem,8191,h,2347),-.63f);
        feedback=.72f*diffuse+.064f*(sum[0]+sum[1]);
        l=smear(mem+10240,2047,h,577,.91f*sum[0]+.43f*diffuse,.63f);
        r=smear(mem+12288,2047,h,883,.91f*sum[1]-.43f*diffuse,-.58f);
    }
    g->feedback+=.56f*(feedback-g->feedback);
    float regen=mist?.52f+.40f*rack.bloom:.18f+.68f*rack.feedback;
    mem[h]=pack_sample(input+sat(g->feedback)*regen);
    float breath=g->envelope*rack.haze*(g->air-.32f*rnd)*(mist?.63f:.23f);
    u->reverse=(Pair){l+breath,r-.65f*breath};return u->reverseOld;
}
// Clock the original fixed programs at 23437.5 Hz. Filter before decimating;
// interpolate between *completed* ticks rather than reading future input.
static Pair chamber(Pedal *u,int16_t *memory,float x,unsigned interval){
    // Keep pedal asymmetry and very low beating out of the long feedback paths.
    u->dc+=.0048f*(x-u->dc);x-=u->dc;
    float lp=interval==15625?.67f:.47f;
    u->low1+=lp*(x-u->low1);u->low2+=lp*(u->low1-u->low2);
    u->low3+=lp*(u->low2-u->low3);
    u->phase+=interval;
    if(u->phase>=29400){
        int program=u->type-BLOOM;
        u->phase-=29400;
        u->old=u->now;
        if(program==PRISM||program==MIST){
            u->now=PLAT_FAR(texture_tick)(u,memory,sat(u->low3),program==MIST);
        }else if(program==ABYSS){
            u->now=PLAT_FAR(abyss_tick)(&u->tank,memory,sat(u->low3));
        }else if(program>=SOFT_FOCUS){
            u->now=PLAT_FAR(focus_return)(u,memory,sat(u->low3));
        }else{
            int16_t l=0,r=0,a=(int16_t)(sat(u->low3)*4095);
            #define RUN(n) midiverb2_effect_##n(a,&l,&r,memory,u->ptr,0,0)
            #define BLOOM_RAM(n) PLAT_FAR(midiverb2_effect_##n)(a,&l,&r,memory,u->ptr,0,0)
            switch(program){
                case 0:RUN(40);break; case 1:RUN(42);break; case 2:BLOOM_RAM(45);break;
                case 3:RUN(46);break; case 4:RUN(47);break; default:BLOOM_RAM(49);break;
            }
            #undef BLOOM_RAM
            #undef RUN
            u->ptr=(u->ptr+1)&16383;
            u->now=(Pair){l/4096.f,r/4096.f};
        }
    }
    float t=u->phase*(1.f/29400.f);
    float l=lerp(u->old.l,u->now.l,t),r=lerp(u->old.r,u->now.r,t);
    // Stereo-linked return trim: rein in dense blooms, never raise a quiet tail.
    float level=fm_maxf(fm_fabsf(l),fm_fabsf(r));
    u->roomPower+=(level-u->roomPower)*(level>u->roomPower?.004f:.00012f);
    float trim=.78f/(1+3.4f*fm_maxf(0,u->roomPower-.18f));
    return (Pair){l*trim,r*trim};
}
static void reset_pedal(int id,int type,int clear){
    rack.unit[id]=(Pedal){.type=type,.clear=clear,.phase=4900u*id,.mod1=.13f*id,.mod2=.07f*id};
    if(type==BLOOM+PRISM||type==BLOOM+MIST){
        rack.unit[id].texture.seed=1991u+id*173u;
        rack.unit[id].texture.base=2800;
    }
}
static void rack_control(const float *m){
    rack.haze=m[HAZE];rack.bloom=m[SWELL];
    if(rack.rise!=tape.reverse+1u){
        static const int spacing[]={111,313,632,1081,1367,1751,2123,2551,2917,3203,3683,3907,4111,4481,4717,5009};
        for(int i=0;i<16;i++)rack.delays[i]=spacing[i]*(56+tape.reverse*3)>>7;
        rack.rise=tape.reverse+1u;
    }
    rack.flutter=cycle(rack.flutter+32*.0000091f);
    rack.drift=wave(rack.flutter)*96;
    rack.slow=wave(rack.flutter*2+.24f)*36;
    rack.swirl=cycle(rack.swirl+.000151f);
    rack.swirlSlow=cycle(rack.swirlSlow+.000283f);
    const Board *board=board_at(deck.scene);
    int swap=board->split!=rack.split;
    for(int i=0;i<FXN;i++)swap|=board->path[i]!=rack.order[i];
    // Drop into the clean path for a patch-cord change; keep the delay lines running.
    rack.route+=.11f*((swap?0.f:1.f)-rack.route);
    if(swap&&rack.route<.005f){
        for(int i=0;i<FXN;i++)rack.order[i]=board->path[i];
        rack.split=board->split;
    }
    rack.rooms=0;rack.activity=0;
    float loss[2]={0,0};
    for(int i=0;i<FXN;i++){
        int type=pedal_type(deck.scene,i);Pedal *u=rack.unit+i;
        // Count assignments, not wet levels: a stomp must not retune all
        // the other tails in a four-room chain.
        if(type>=BLOOM)rack.rooms++;
        // Type changes fade to dry, then clear in bounded slices. Moving
        // a pedal simply changes the routing, preserving the whole tail.
        if(type!=u->type){
            u->depth*=.81f;
            if(u->depth<.001f)reset_pedal(i,type,type==DRIVE||type==GATE?0:16384);
            continue;
        }
        if(u->clear){
            u->clear-=128;
            __builtin_memset(lines[i]+u->clear,0,128*sizeof(int16_t));continue;
        }
        float target=(board->bypass>>i&1)?0.f:board->wet[i]*.01f;
        if(type>=BLOOM){
            target*=.3f+1.5f*m[SWELL];
            if(type==BLOOM+ABYSS){
                float haze=m[HAZE],glide=m[GLIDE];
                u->tank.drift[0]=(3+8*haze)*wave(rack.swirl+.12f*i);
                u->tank.drift[1]=(2+7*haze)*wave(rack.swirlSlow+.19f*i);
                u->tank.release=(.896f+.077f*m[SWELL])*.35355339f;
                u->tank.fall=(.023f+glide*glide*.38f)*(1.f/1696);
            }
        }
        if(type==REVERSE||type==CHORUS)target*=.45f+1.25f*m[HAZE];
        if(!target&&!u->depth)continue;
        u->depth+=.036f*(fm_minf(1,target)-u->depth);
        if(u->depth<.00001f){
            // Flush a bypassed pedal once. Leaving its old delay contents
            // frozen would replay the previous chord on the next stomp.
            reset_pedal(i,type,type==DRIVE||type==GATE?0:16384);continue;
        }
        rack.activity=fm_maxf(rack.activity,u->depth);
    }
    // Linear crossfades into decorrelated reflections lose power, especially
    // in series. Count each branch separately and cap makeup at +4 dB.
    for(int j=0;j<FXN;j++){
        Pedal *u=rack.unit+rack.order[j];
        if(u->type==GATE||u->type==DRIVE)continue;
        loss[rack.split&&j>=rack.split]+=u->depth*(1-u->depth);
    }
    float lift=rack.split?.5f*(loss[0]+loss[1]):loss[0];
    rack.blendLift+=.04f*(fm_minf(.58f,.78f*lift)-rack.blendLift);
    rack.roomRate+=.026f*((rack.rooms>3?7812.5f:15625.f)-rack.roomRate);
    rack.drive=1.6f+29*m[BURN]*m[BURN];
    rack.feedback+=.03f*(tape.regen*.01f-rack.feedback);
    float d=(float[]){.125f,.25f,.333333f,.5f,.66667f,.75f,1,1.5f}[tape.echo]*2646000.f/tape.bpm;
    rack.time+=.013f*(fm_minf(16382,d*.5f)-rack.time);
}
// Three non-coincident diffusers thicken the rising reflections without
// adding feedback around the pedalboard. Interleave them at 22.05 kHz.
static PLAT_RAM_CODE Pair suction(Pedal *u,int16_t *memory,float x,unsigned guard){
    unsigned h=u->ptr;
    u->reverseInput+=.48f*(x-u->reverseInput);
    if(rack.head&1){
        Pair y={.5f*(u->reverseOld.l+u->reverse.l),.5f*(u->reverseOld.r+u->reverse.r)};
        u->reverseOld=u->reverse;return y;
    }
    u->reverseHP+=.026f*(u->reverseInput-u->reverseHP);
    float a=u->reverseInput-u->reverseHP;
    a=smear(memory+15360,255,h,103,a,.61f);
    a=smear(memory+15616,255,h,211,a,-.57f);
    a=smear(memory+15872,511,h,353,a,.63f);
    memory[h]=pack_sample(a);u->ptr=h==15359?0:h+1;
    float l=0,r=0;
    for(unsigned i=0;i<16;i+=guard?4:2){
        int ri=(int)h-rack.delays[i],li=(int)h-rack.delays[i+1];
        r+=memory[ri<0?ri+15360:ri]*(i+1.f);
        l+=memory[li<0?li+15360:li]*(i+2.f);
    }
    float scale=guard?1.f/350000.f:1.f/475000.f;
    u->reverse=(Pair){l*scale,r*scale};return u->reverseOld;
}
static Pair pedals(Pair p,float trem,unsigned guard){
    Pair dry=p,branch=p;
    rack.head++;
    for(int j=0;j<FXN;j++){
        if(j&&j==rack.split){branch=p;p=dry;}
        int id=rack.order[j];Pedal *u=rack.unit+id;
        if(u->clear||!u->depth)continue;
        int type=u->type;int16_t *memory=lines[id];
        float wet=u->depth,x=(p.l+p.r)*.5f;
        Pair y=p;
        switch(type){
        case REVERSE:y=PLAT_FAR(suction)(u,memory,x,guard);break;
        case DRIVE:{
            // Tighten the input before clipping, then soften the speaker top.
            // One supply envelope for both sides keeps the image stationary.
            u->bass.l+=.031f*(p.l-u->bass.l);u->bass.r+=.031f*(p.r-u->bass.r);
            u->velvet.l+=.46f*(p.l-.81f*u->bass.l-u->velvet.l);
            u->velvet.r+=.46f*(p.r-.81f*u->bass.r-u->velvet.r);
            float envelope=fm_fabsf(u->velvet.l)+fm_fabsf(u->velvet.r);
            u->sag+=(envelope-u->sag)*(envelope>u->sag?.0024f:.00017f);
            float gain=rack.drive/(1+2.6f*u->sag);
            u->cabinet.l+=.38f*(sat(u->velvet.l*gain)-u->cabinet.l);
            u->cabinet.r+=.38f*(sat(u->velvet.r*gain)-u->cabinet.r);
            u->cone.l+=.32f*(u->cabinet.l-u->cone.l);
            u->cone.r+=.32f*(u->cabinet.r-u->cone.r);
            y=(Pair){.49f*u->cone.l+.18f*u->bass.l,.49f*u->cone.r+.18f*u->bass.r};break;}
        case CHORUS:{
            memory[rack.head&2047]=pack_sample(x);
            y=(Pair){slide(memory,2047,rack.head,573+rack.drift),slide(memory,2047,rack.head,741-rack.drift)};
            if(!guard){
                y.l=.78f*y.l+.54f*slide(memory,2047,rack.head,1151-rack.slow);
                y.r=.78f*y.r+.54f*slide(memory,2047,rack.head,1499+rack.slow);
            }
            break;}
        case GATE:y=(Pair){p.l*trem,p.r*trem};break;
        case DELAY:{
            u->low1+=.55f*(x-u->low1);
            if(!(rack.head&1)){
                unsigned h=rack.head>>1;
                float a=slide(memory,16383,h,rack.time),b=slide(memory,16383,h,rack.time*.756f);
                u->damping+=.54f*(a-u->damping);
                memory[h&16383]=pack_sample(sat(u->low1+rack.feedback*u->damping));
                u->old=u->now;u->now=(Pair){a,b};y=u->old;
            }else y=(Pair){.5f*(u->old.l+u->now.l),.5f*(u->old.r+u->now.r)};
            break;}
        default:y=chamber(u,memory,x,guard>=2?7812:(unsigned)(rack.roomRate+.5f));break;
        }
        p=(Pair){lerp(p.l,y.l,wet),lerp(p.r,y.r,wet)};
    }
    if(rack.split)p=(Pair){(p.l+branch.l)*.5f,(p.r+branch.r)*.5f};
    float gain=1+rack.blendLift;
    return (Pair){lerp(dry.l,gain*p.l,rack.route),lerp(dry.r,gain*p.r,rack.route)};
}
