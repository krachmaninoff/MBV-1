// SPDX-License-Identifier: GPL-3.0-only
// Measure only the actual callback, without WAV writes, UI or simulated USB.
#include <stdio.h>
#include <stdlib.h>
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
    printf("%-14s %6.1f ms per 4096 blocks; peak %.3f power %.6f\n",demo==-2?"Idle":demo==-1?"Factory":demo_title(demo),ms,peak/8388608.,sum/(8388608.*8388608.*APP_BLOCK*2*4096));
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
int main(int argc,char **argv){
    (void)argv;factory(&tape,0);mbv_audio_init();
    check_pitch();check_guard();check_recorder();check_launch_clock();
    if(argc>1)return 0;
    for(int repeat=0;repeat<3;repeat++){
        measure(-2);measure(-1);measure(0);measure(1);measure(2);measure(7);
    }
    return 0;
}
