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
static struct {
    int16_t room[16384], echo[32768], swell[16384], comb[2048];
} lines PLAT_POOL;
static struct {
    int program,clear,order[FXN],ptr,split;
    uint32_t head,phase,focusEcho;
    float depth[FXN], feedback, flutter, pulse, low1,low2,low3, roomMix, time, damping, route, drive;
    Pair old,now;
    float diffuse[4],mod1,mod2,dc,roomPower;
    Pair cabinet,velvet;
    uint16_t delays[16];
    unsigned rise;
    float drift,slow;
} rack;
static inline int16_t pack_sample(float a){return (int16_t)(fm_clampf(a,-2,2)*16000);}
static inline float tap_line(const int16_t *line,int mask,float distance){
    int delay=(int)distance; int k=(int)(rack.head&mask)-delay;
    return lerp(line[k&mask],line[(k-1)&mask],distance-delay)/16000.f;
}
// Original FX500-inspired returns. Reuse the 16K room memory at the rack clock:
// four damped, orthogonally coupled lines, a stereo double and a fixed echo.
static float ensemble_tap(unsigned head,float distance){
    unsigned n=(unsigned)distance;
    const int16_t *p=lines.room+8192;
    return lerp(p[(head-n)&2047],p[(head-n-1)&2047],distance-n)/16000.f;
}
static Pair focus_return(float x){
    int lush=rack.program==LUSH_STRINGS;
    const unsigned delays[4]={1031,1289,1553,1931};
    unsigned h=rack.ptr;
    float *d=rack.diffuse;
    float sum=0;
    for(unsigned i=0;i<4;i++){
        float tap=lines.room[2048*i+((h-delays[i])&2047)]/16000.f;
        d[i]+=(tap-d[i])*(lush?.69f:.53f);sum+=d[i];
    }
    // Householder reflection: preserve energy before decay and damping.
    for(unsigned i=0;i<4;i++){
        float v=(d[i]-.5f*sum)*(lush?.82f:.924f)+x*(i==0?-.44f:.36f);
        lines.room[2048*i+(h&2047)]=pack_sample(v);
    }
    float tail=.58f*(d[0]-d[1]+d[2]+d[3]);
    lines.room[8192+(h&2047)]=pack_sample(tail+x*(lush?.87f:.18f));
    rack.mod1=cycle(rack.mod1+(lush?.000024f:.000014f));
    rack.mod2=cycle(rack.mod2+.000037f);
    float a=wave(rack.mod1)*(lush?31:16),b=wave(rack.mod2)*11;
    float left=ensemble_tap(h,493+a)+.47f*ensemble_tap(h,789-b);
    float right=ensemble_tap(h,571-a)+.47f*ensemble_tap(h,918+b);
    int16_t *echo=lines.room+10240;
    // Independent wrap avoids a wide multiply beside a memory read on AC79.
    unsigned index=rack.focusEcho;
    float repeat=echo[index]/16000.f;
    echo[index]=pack_sample(.46f*x+.37f*repeat+.19f*tail);
    rack.focusEcho=index==5999?0:index+1;
    rack.ptr=(h+1)&2047;
    float core=tail*(lush?.42f:.83f)+repeat*(lush?.13f:.62f);
    return (Pair){core+left*.54f,core+right*.54f};
}
// Clock the original fixed programs at 23437.5 Hz. Filter before decimating;
// interpolate between *completed* ticks rather than reading future input.
static Pair chamber(float x){
    // Keep pedal asymmetry and very low beating out of the long feedback paths.
    rack.dc+=.0048f*(x-rack.dc);x-=rack.dc;
    rack.low1+=.67f*(x-rack.low1);rack.low2+=.67f*(rack.low1-rack.low2);
    rack.low3+=.67f*(rack.low2-rack.low3);
    rack.phase+=15625;
    if(rack.phase>=29400){
        int16_t l=0,r=0,a=(int16_t)(sat(rack.low3)*4095);
        rack.phase-=29400;
        rack.old=rack.now;
        if(rack.clear){
            for(int i=0;i<16;i++)lines.room[--rack.clear]=0;
            rack.now=(Pair){0};
        }else if(rack.program>=SOFT_FOCUS){
            rack.now=focus_return(sat(rack.low3));
        }else{
            #define RUN(n) midiverb2_effect_##n(a,&l,&r,lines.room,rack.ptr,0,0)
            #define BLOOM_RAM(n) PLAT_FAR(midiverb2_effect_##n)(a,&l,&r,lines.room,rack.ptr,0,0)
            switch(rack.program){
                case 0:RUN(40);break; case 1:RUN(42);break; case 2:BLOOM_RAM(45);break;
                case 3:RUN(46);break; case 4:RUN(47);break; default:BLOOM_RAM(49);break;
            }
            #undef BLOOM_RAM
            #undef RUN
            rack.ptr=(rack.ptr+1)&16383;
            rack.now=(Pair){l/4096.f,r/4096.f};
        }
    }
    float t=rack.phase*(1.f/29400.f);
    float l=lerp(rack.old.l,rack.now.l,t),r=lerp(rack.old.r,rack.now.r,t);
    // Stereo-linked return trim: rein in dense blooms, never raise a quiet tail.
    float level=fm_maxf(fm_fabsf(l),fm_fabsf(r));
    rack.roomPower+=(level-rack.roomPower)*(level>rack.roomPower?.004f:.00012f);
    float trim=.78f/(1+3.4f*fm_maxf(0,rack.roomPower-.18f));
    return (Pair){l*trim,r*trim};
}
static void rack_control(const float *m){
    if(rack.rise!=tape.reverse+1u){
        static const int spacing[]={111,313,632,1081,1367,1751,2123,2551,2917,3203,3683,3907,4111,4481,4717,5009};
        for(int i=0;i<16;i++)rack.delays[i]=spacing[i]*(56+tape.reverse*3)>>7;
        rack.rise=tape.reverse+1u;
    }
    rack.flutter=cycle(rack.flutter+32*.0000091f);
    rack.drift=wave(rack.flutter)*96;
    rack.slow=wave(rack.flutter*2+.24f)*36;
    const Board *board=board_at(deck.scene);
    int swap=board->split!=rack.split;
    for(int i=0;i<FXN;i++)swap|=board->path[i]!=rack.order[i];
    // Drop into the clean path for a patch-cord change; keep the delay lines running.
    rack.route+=.11f*((swap?0.f:1.f)-rack.route);
    if(swap&&rack.route<.005f){
        for(int i=0;i<FXN;i++)rack.order[i]=board->path[i];
        rack.split=board->split;
    }
    if(tape.room!=rack.program&&rack.roomMix<.005f){
        rack.program=tape.room;rack.clear=16384;rack.ptr=0;rack.focusEcho=0;
        for(int i=0;i<4;i++)rack.diffuse[i]=0;
    }
    rack.roomMix+=.1f*((rack.clear||tape.room!=rack.program?0.f:1.f)-rack.roomMix);
    for(int i=0;i<FXN;i++){
        float target=(board->bypass>>i&1)?0.f:board->wet[i]*.01f;
        if(i==BLOOM)target*=rack.roomMix*(.3f+1.5f*m[SWELL]);
        if(i==REVERSE||i==CHORUS)target*=.45f+1.25f*m[HAZE];
        rack.depth[i]+=.036f*(fm_minf(1,target)-rack.depth[i]);
        if(rack.depth[i]<.00001f)rack.depth[i]=0;
    }
    rack.drive=1+22*m[BURN]*m[BURN];
    rack.feedback+=.03f*(tape.regen*.01f-rack.feedback);
    float d=(float[]){.125f,.25f,.333333f,.5f,.66667f,.75f,1,1.5f}[tape.echo]*2646000.f/tape.bpm;
    rack.time+=.013f*(fm_minf(32766,d)-rack.time);
}
static Pair pedals(Pair p,float trem,unsigned guard){
    Pair dry=p,branch=p;
    rack.head++;
    for(int j=0;j<FXN;j++){
        if(j&&j==rack.split){branch=p;p=dry;}
        int id=rack.order[j]; float wet=rack.depth[id],x=(p.l+p.r)*.5f;
        if(!wet&&(id==GATE||id==DRIVE))continue;
        Pair y=p;
        switch(id){
        case REVERSE:{
            // An irregular cluster of reflections whose gain grows towards the cut.
            lines.swell[rack.head&16383]=pack_sample(x);
            if(!wet)continue;
            float l=0,r=0;
            for(int i=0;i<16;i+=guard?4:2){
                r+=lines.swell[(rack.head-rack.delays[i])&16383]*(i+1.f);
                l+=lines.swell[(rack.head-rack.delays[i+1])&16383]*(i+2.f);
            }
            float scale=guard?1.f/450000.f:1.f/640000.f;
            y=(Pair){l*scale,r*scale};break;}
        case DRIVE:{
            // Band-limit before breakup, then roll off the cabinet above the mids.
            rack.velvet.l+=.69f*(p.l-rack.velvet.l);rack.velvet.r+=.69f*(p.r-rack.velvet.r);
            rack.cabinet.l+=.42f*(sat(rack.velvet.l*rack.drive)*.56f-rack.cabinet.l);
            rack.cabinet.r+=.42f*(sat(rack.velvet.r*rack.drive)*.56f-rack.cabinet.r);
            y=rack.cabinet;break;}
        case CHORUS:{
            lines.comb[rack.head&2047]=pack_sample(x);
            if(!wet)continue;
            y=(Pair){tap_line(lines.comb,2047,573+rack.drift),tap_line(lines.comb,2047,741-rack.drift)};
            if(!guard){
                y.l=lerp(y.l,tap_line(lines.comb,2047,1021-rack.slow),.31f);
                y.r=lerp(y.r,tap_line(lines.comb,2047,1231+rack.slow),.31f);
            }
            break;}
        case GATE:y=(Pair){p.l*trem,p.r*trem};break;
        case DELAY:{
            float a=tap_line(lines.echo,32767,rack.time), b=tap_line(lines.echo,32767,rack.time*.756f);
            rack.damping+=.32f*(a-rack.damping);
            lines.echo[rack.head&32767]=pack_sample(sat(x+rack.feedback*rack.damping));
            y=(Pair){a,b};break;}
        case BLOOM:y=chamber(x);break;
        }
        p=(Pair){lerp(p.l,y.l,wet),lerp(p.r,y.r,wet)};
    }
    if(rack.split)p=(Pair){(p.l+branch.l)*.5f,(p.r+branch.r)*.5f};
    return (Pair){lerp(dry.l,p.l,rack.route),lerp(dry.r,p.r,rack.route)};
}
