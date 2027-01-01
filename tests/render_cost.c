// SPDX-License-Identifier: GPL-3.0-only
// Measure only the actual callback, without WAV writes, UI or simulated USB.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <math.h>
#include <time.h>
#include "sound.c"
int plat_midi_in(uint32_t *p,int *port){(void)p;(void)port;return 0;}
const int32_t *plat_usb_audio_in(void){return NULL;}
void plat_usb_audio_route(int on){(void)on;}
static int32_t audio[2*APP_BLOCK];
static void measure(int demo){
    deck=(Deck){0};
    if(demo<0)factory(&tape,0);else demo_song(&tape,demo);
    if(demo<=-3)for(int j=0;j<FXN;j++){
        tape.type[SCENES][j]=1+BLOOM+(demo==-3?SOFT_FOCUS:demo==-4?ABYSS:2);
        tape.shared.wet[j]=43;
    }
    tape.loop=1;mbv_audio_init();skip_film();
    if(demo!=-2)transport(1);
    int peak=0;double sum=0;
    clock_t start=clock();
    for(unsigned b=0;b<4096;b++){
        app_render(audio,APP_BLOCK,4096);
        for(unsigned i=0;i<APP_BLOCK*2;i++){
            int v=audio[i];if(v<0)v=-v;if(v>peak)peak=v;sum+=(double)v*v;
        }
    }
    double ms=1000.*(clock()-start)/CLOCKS_PER_SEC;
    printf("%-14s %6.1f ms per 4096 blocks; peak %.3f power %.6f\n",demo==-5?"6x Bloom":demo==-4?"6x Abyss":demo==-3?"6x Focus":demo==-2?"Idle":demo==-1?"Factory":demo_title(demo),ms,peak/8388608.,sum/(8388608.*8388608.*APP_BLOCK*2*4096));
    if(peak>8388607||(demo!=-2&&!peak))exit(1);
}
static void check_guard(void){
    factory(&tape,0);mbv_audio_init();skip_film();transport(1);
    for(int i=0;i<14;i++)play_key(i,48+i,90);
    for(int i=0;i<16;i++)strike(i,127);
    const unsigned caps[]={14,9,6,4};
    for(int level=0;level<4;level++){
        if(level)app_overload();
        assert(deck.guard==(unsigned)level);
        unsigned count=0;
        for(int i=0;i<POLY;i++)count+=amp.v[i].target>0;
        assert(count<=caps[level]);
        for(int block=0;block<500;block++){
            app_render(audio,APP_BLOCK,4096);
            for(int i=0;i<2*(int)APP_BLOCK;i++)assert(abs(audio[i])<=4600000);
        }
        assert(deck.playing&&deck.guard==(unsigned)level);
    }
    assert(amp.rackMix<.001f);
    transport(0);
    for(int i=0;i<1750;i++)app_render(audio,APP_BLOCK,4096);
    assert(!deck.guard&&!amp.clearWords);
    for(int i=0;i<2*(int)APP_BLOCK;i++)assert(abs(audio[i])<64);
    puts("Overload, dry fallback, transport and recovery passed");
}
static void check_pitch(void){
    for(int i=-20000;i<=20000;i++){
        float p=i*.00041f;
        assert(fabsf(wave(p)-sinf(p*FM_TWO_PI))<.00002f);
    }
    for(int mode=0;mode<2;mode++){
        factory(&tape,0);mbv_audio_init();skip_film();
        tape.reel[0].patch[0]=1; // drawbars with gate open
        tape.mix=tape.gate=tape.reel[0].macro[GLIDE]=0;
        if(mode)app_overload();
        play_key(1,69,100);
        unsigned crossings=0;int last=0;
        for(int i=0;i<44100;i++){
            app_render(audio,1,4096);
            if(last<=0&&audio[0]>0)crossings++;
            last=audio[0];
        }
        printf("A4: %u rising crossings per second\n",crossings);
        assert(crossings>=439&&crossings<=441);
    }
}
static void check_recorder(void){
    // Exercise partial bars, the shortest loop, and the 64-step limit at
    // both tempo extremes. Advance whole steps on the real sample clock.
    const unsigned lengths[]={1,7,16,31,64};
    for(unsigned n=0;n<sizeof lengths/sizeof lengths[0];n++){
        factory(&tape,0);mbv_audio_init();skip_film();
        tape.bpm=n&1?45:210;tape.swing=60;
        tape.reel[0].length[0]=lengths[n];
        record_toggle();
        for(unsigned step=0;step<16+lengths[n];step++){
            app_render(audio,1,4096);
            assert(deck.rec&&deck.scene==0&&deck.countIn==(step<16?4-(int)step/4:0));
            if(step==16)play_key(7,60,107);
            while(amp.remaining)app_render(audio,amp.remaining<APP_BLOCK?amp.remaining:APP_BLOCK,4096);
        }
        app_render(audio,1,4096);
        assert(deck.playing&&!deck.rec&&deck.undo&&!tape.song);
        assert(tape.reel[0].seq[0][0].len==lengths[n]);
        undo_take();assert(!tape.reel[0].seq[0][0].note);
    }
    puts("Sample-clock count-in, held notes, wrap and undo passed");
}
static void render_frames(unsigned frames){
    while(frames){unsigned n=frames>APP_BLOCK?APP_BLOCK:frames;app_render(audio,n,4096);frames-=n;}
}
static void check_launch_clock(void){
    const unsigned tempos[]={45,91,120,137,210};
    for(unsigned t=0;t<sizeof tempos/sizeof tempos[0];t++){
        unsigned bpm=tempos[t];
        deck=(Deck){0};factory(&tape,0);mbv_audio_init();skip_film();
        tape.bpm=bpm;tape.swing=60;tape.order[0].shift=4;tape.order[0].mute=5;
        transport(1);render_frames(1000);
        for(unsigned b=1;b<=8;b++){
            unsigned downbeat=(10584000u*b)/bpm;
            int old=deck.scene,requested=(old+1)%4;
            unsigned start=deck.stepStart,remaining=amp.remaining;
            song_cue(2);song_cue(2);assert(deck.cue<0);
            scene_jump(7);assert(tape.song&&deck.scene==old);
            song_cue(requested);
            assert(amp.remaining==remaining&&deck.stepStart==start&&deck.queue<0);
            render_frames(downbeat-deck.clock);
            assert(deck.scene==old&&deck.step==15&&deck.cue==requested);
            if(b==1)assert(deck.sounding.shift==4&&deck.sounding.mute==5);
            render_frames(1);
            assert(deck.scene==requested&&deck.pos==requested&&deck.step==0&&deck.cue<0);
            assert(deck.stepStart==downbeat&&deck.playing);
            for(int j=0;j<TRACKS;j++)assert(deck.cursor[j]==0);
        }
        scene_jump(3);unsigned end=10584000u*9/bpm;
        render_frames(end-deck.clock);assert(tape.song&&deck.queue==3);
        render_frames(1);assert(!tape.song&&deck.scene==3&&deck.stepStart==end);
        factory(stagingTape,1);deck.loadScene=0;
        end=10584000u*10/bpm;
        render_frames(end-deck.clock);assert(tape.bpm==bpm);
        render_frames(1);assert(deck.playing&&deck.loaded&&deck.stepStart==end&&tape.bpm==78);
        render_frames(10584000u/78);assert(deck.step==0&&deck.stepStart==end+10584000u/78);
        song_cue(2);transport(0);assert(deck.cue<0&&deck.queue<0);
        tape.loop=0;tape.order[tape.count-1].bars=1;song_cue(tape.count-1);transport(1);
        render_frames(10584000u/78+1);
        assert(!deck.playing&&deck.pos==0&&deck.scene==tape.order[0].scene);
    }
    puts("Cue, scene, project and end-of-song boundaries passed at 45-210 BPM with 60% swing");
}
static void check_pedal_banks(void){
    for(int type=0;type<BLOOM+ROOMS;type++){
        factory(&tape,0);deck=(Deck){0};mbv_audio_init();skip_film();
        tape.mix=100;tape.reverse=100;tape.regen=94;
        for(int i=0;i<FXN;i++){
            tape.type[SCENES][i]=type+1;tape.shared.wet[i]=type==BLOOM+SOFT_FOCUS?100:67;
        }
        render_frames(15000);
        for(int i=0;i<FXN;i++)assert(rack.unit[i].type==type&&!rack.unit[i].clear);
        play_key(1,54,112);play_key(2,61,97);play_key(3,68,90);
        render_frames(44100*2);
        for(int i=0;i<FXN;i++){
            Pedal *u=&rack.unit[i];
            assert(isfinite(u->now.l)&&isfinite(u->now.r)&&isfinite(u->depth));
            if(type==BLOOM+SOFT_FOCUS){
                double energy=0;for(int k=0;k<16384;k++)energy+=(double)lines[i][k]*lines[i][k];
                assert(energy>100&&u->focusEcho<6000);
            }
        }
        assert(isfinite(amp.peak));app_panic();render_frames(44100);
        for(int i=0;i<(int)APP_BLOCK*2;i++)assert(!audio[i]);
    }
    puts("Every algorithm repeated six times, independent Focus tails and panic passed");
}
static void check_string_clocks(void){
    // Measure pitch across the half-rate boundary. Self-correlation is less
    // sensitive than zero crossings to the wound string's upper harmonics.
    for(int key=24;key<=48;key+=4){
        factory(&tape,0);deck=(Deck){0};mbv_audio_init();skip_film();
        tape.reel[0].patch[0]=173;tape.reel[0].macro[GLIDE]=0;tape.mix=0;
        render_frames(6000);play_key(0,key,110);render_frames(6400);
        float x[4096];
        for(int i=0;i<4096;i+=APP_BLOCK){
            app_render(audio,APP_BLOCK,4096);
            for(unsigned k=0;k<APP_BLOCK;k++)x[i+k]=audio[2*k]/8388608.f;
        }
        float expected=44100.f/(440.f*exp2f((key-69)/12.f));
        float best=1.e6f;int lag=0;
        for(int n=(int)(.94f*expected);n<1.06f*expected;n++){
            float err=0;for(int i=0;i<2048;i++){float d=x[i]-x[i+n];err+=d*d;}
            if(err<best){best=err;lag=n;}
        }
        printf("String %d: %.1f Hz, expected %.1f\n",key,44100.f/lag,44100.f/expected);
        assert(fabsf(lag/expected-1)<.01f);
    }
}
static void check_sends(void){
    // Test actual stereo samples: a dry channel must not change when rack
    // blend changes, while a routed channel must respond to it.
    int32_t reference[2*APP_BLOCK];
    for(int j=0;j<TRACKS;j++)for(int routed=0;routed<=1;routed++){
        for(int wet=0;wet<=1;wet++){
            factory(&tape,0);deck=(Deck){0};tape.mix=wet*100;*part_send(j)=routed*100;
            mbv_audio_init();skip_film();render_frames(16000);
            if(j==DRUMS)strike(1,110);else note(j,1,j==3?43:60,1,0);
            render_frames(3072);
            if(!wet){
                memcpy(reference,audio,sizeof reference);
                int peak=0;for(int k=0;k<2*APP_BLOCK;k++)if(abs(audio[k])>peak)peak=abs(audio[k]);
                assert(peak>100);
            }else assert((memcmp(audio,reference,sizeof reference)!=0)==routed);
        }
    }
    puts("Six parts: dry isolation and audible rack paths verified");
}
static void check_monitor(void){
    factory(&tape,0);deck=(Deck){0};mbv_audio_init();skip_film();
    tape.reel[0].mute=1<<2;deck.track=2;deck.solo=1;
    transport(1);render_frames(18000);
    for(int i=0;i<TRACKS;i++)assert(i==2?amp.gain[i]>.2f:amp.gain[i]<.0001f);
    deck.track=3;render_frames(12000);
    assert(amp.gain[3]>.2f&&amp.gain[2]<.0001f);
    deck.solo=0;render_frames(12000);
    assert(amp.gain[2]==0||amp.gain[2]<.0001f);
    assert(amp.gain[0]>.2f&&amp.gain[DRUMS]>.2f&&tape.reel[0].mute==4);
    app_panic();puts("Solo and restore passed with a previously muted part");
}
static void check_glide(void){
    for(int depth=0;depth<=100;depth+=50){
        factory(&tape,0);deck=(Deck){0};mbv_audio_init();skip_film();
        tape.reel[0].patch[0]=166;tape.reel[0].macro[GLIDE]=depth;
        tape.mix=0;render_frames(12000);
        String *v=note(0,1,69,1,0);float prev=v->inc,second=prev;
        for(int i=0;i<5000;i++){
            render_frames(32);
            assert(v->stepA<=prev+1.e-8f&&v->stepB<=second+1.e-8f);
            assert(v->stepA<=v->inc&&v->stepB<=v->inc);
            prev=v->stepA;second=v->stepB;
        }
        printf("Glide %d: held A4 settles at %.2f Hz\n",depth,44100.*prev);
        if(!depth)assert(prev==v->inc);else assert(prev<v->inc*.99f);
        String *bass=note(3,3,40,1,0);render_frames(12000);assert(bass->pull==0);
    }
}
// Optional real-time-engine sweep, including the sparse intros and breaks.
// The approved performance measures -13.1 dBFS stereo RMS at master 4096.
static void check_catalog(void){
    for(int id=-4;id<FAMILIES;id++){
        if(id<0)factory(&tape,id+4);else demo_song(&tape,id);
        assert(valid(&tape));
        unsigned bars=0;
        for(int i=0;i<tape.count;i++)bars+=tape.order[i].bars;
        unsigned frames=(unsigned)round(bars*240.*44100/tape.bpm);
        deck.scene=tape.order[0].scene;tape.loop=0;mbv_audio_init();skip_film();
        render_frames(80*APP_BLOCK);transport(1);
        double energy=0;unsigned n=0,limited=0;
        while(deck.playing){
            assert(n<=frames+APP_BLOCK);
            app_render(audio,APP_BLOCK,4096);n+=APP_BLOCK;
            if(amp.peak>.844f)limited++;
            for(unsigned k=0;k<2*APP_BLOCK;k++){
                double x=audio[k]/8388608.;assert(fabs(x)<1);energy+=x*x;
            }
        }
        assert(n+APP_BLOCK>=frames);
        double level=10*log10(energy/(2*n)),pct=100.*limited*APP_BLOCK/n;
        if(id<0)printf("    Factory %c     ",'A'+id+4);
        else printf("%3d %-14s",id+1,demo_title(id));
        printf(" %5.2f dBFS RMS, %4.1f%% limited blocks\n",level,pct);
        assert(level>-17.5&&level<-11.5&&pct<20);
    }
}
int main(int argc,char **argv){
    if(argc==2&&!strcmp(argv[1],"--catalog")){check_catalog();return 0;}
    factory(&tape,0);mbv_audio_init();
    check_pitch();check_guard();check_recorder();check_launch_clock();check_pedal_banks();check_string_clocks();check_glide();check_monitor();check_sends();
    if(argc>1)return 0;
    for(int repeat=0;repeat<3;repeat++){
        measure(-2);measure(-1);measure(0);measure(1);measure(2);measure(7);measure(-3);measure(-4);measure(-5);
    }
    return 0;
}
