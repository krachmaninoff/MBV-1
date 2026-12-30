// SPDX-License-Identifier: GPL-3.0-only
// Included by fm1-base after gfx.c. Only the main loop draws or writes storage.
#include "tape.h"
#include "fastmath.h"
#include "silver.h"
#include "storage.h"
enum { BAND, LIVE, GRID, SONG, VOICE, RACK, SPACE, MIX, SETUP, ARCHIVE, FILM, SLEEVES, CRATES, ARPEGGIO, PADS };
static const char *const pages[]={"band","live","seq","song","voice","rack","space","mixer","system","tapes","film","sleeves","sounds","arp","drums"};
static const char *const crates[]={"guitar","bass","pad","drone","noise","lead"};
static const char *const parts[]={"lead","chords","guitar","bass","drone","drums"};
static const char *const drumSpaces[DRUM_SPACES]={"Plate","Hall"};
static const char *const pads[]={"kick","snare","hat","open","rim","shaker","tom I","tom II","crash","ride","tamb","wood","clap","sub","bell","air"};
static const char *const notes[]={"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
static const uint8_t ivory[]=PLAT_WHITE_KEYS, ebony[]=PLAT_BLACK_KEYS;
static struct {
    int page,slot,oct,bar,lane,pitch,len,vel,order,fx,file,action,confirm,copy,hasCopy,lock;
    uint32_t buttons,keys,frame,changed,until;
    const char *msg;
    float dial[4],velocity[4],cx[FXN],cy[FXN],vx[FXN],vy[FXN],heat;
    uint32_t stomp;
    Board copiedBoard;
    uint8_t copiedTypes[FXN];
    int copiedLocal;
    int family,variant,category,choice,demo;
    Scene clipboard;
    Shape copiedShape[PARTS];
    int layer,detail,padReturn,command,scenePick;
    int cueEdit,browsed,project,bootSlot,remember,switching,recovered,occupied;
    int proposed,proposedScene,returnPage,returnTrack,stagedBeat;
    struct {
        int edited,undo,scene,part,bar,lane,slot;
    } grid;
} desk;
#define scratch (*stagingTape)
#define PRESS(b) (1u<<(b))
static int mb_equal(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
int app_expect(const char *what,int *got){
    if(mb_equal(what,"page"))*got=desk.page;
    else if(mb_equal(what,"playing"))*got=deck.playing;
    else if(mb_equal(what,"rec"))*got=deck.rec;
    else if(mb_equal(what,"countIn"))*got=deck.countIn;
    else if(mb_equal(what,"undo"))*got=deck.undo;
    else if(mb_equal(what,"song"))*got=tape.song;
    else if(mb_equal(what,"track"))*got=deck.track;
    else if(mb_equal(what,"detail"))*got=desk.detail;
    else if(mb_equal(what,"note"))*got=tape.reel[deck.scene].seq[0][0].note;
    else if(mb_equal(what,"gate"))*got=tape.reel[deck.scene].seq[0][0].len;
    else if(mb_equal(what,"length"))*got=tape.reel[deck.scene].length[deck.track];
    else if(mb_equal(what,"bar"))*got=desk.bar;
    else if(mb_equal(what,"barNote"))*got=tape.reel[deck.scene].seq[0][16*desk.bar].note;
    else if(mb_equal(what,"barGate"))*got=tape.reel[deck.scene].seq[0][16*desk.bar].len;
    else if(mb_equal(what,"barKick"))*got=hit(&tape.reel[deck.scene],0,16*desk.bar);
    else if(mb_equal(what,"laneHit"))*got=hit(&tape.reel[deck.scene],desk.lane,16*desk.bar+desk.slot);
    else if(mb_equal(what,"barSnare"))*got=hit(&tape.reel[deck.scene],1,16*desk.bar+4);
    else if(mb_equal(what,"barRoll"))*got=(tape.reel[deck.scene].locks[16*desk.bar+4]>>4)&3;
    else if(mb_equal(what,"snare5"))*got=hit(&tape.reel[deck.scene],1,4);
    else if(mb_equal(what,"scene"))*got=deck.scene;
    else if(mb_equal(what,"bpm"))*got=tape.bpm;
    else if(mb_equal(what,"position"))*got=deck.pos;
    else if(mb_equal(what,"browse"))*got=desk.order;
    else if(mb_equal(what,"editing"))*got=desk.cueEdit;
    else if(mb_equal(what,"queued"))*got=deck.cue;
    else if(mb_equal(what,"liveQueue"))*got=deck.queue;
    else if(mb_equal(what,"activeShift"))*got=deck.sounding.shift;
    else if(mb_equal(what,"step"))*got=deck.step;
    else if(mb_equal(what,"project"))*got=desk.project;
    else if(mb_equal(what,"bootSlot"))*got=desk.bootSlot;
    else if(mb_equal(what,"switching"))*got=desk.switching;
    else if(mb_equal(what,"cueCount"))*got=tape.count;
    else if(mb_equal(what,"firstfx"))*got=board_at(deck.scene)->path[0];
    else if(mb_equal(what,"route")){
        *got=0;for(int i=0;i<FXN;i++)*got=*got*10+board_at(deck.scene)->path[i]+1;
    }
    else if(mb_equal(what,"split"))*got=board_at(deck.scene)->split;
    else if(mb_equal(what,"bypass"))*got=board_at(deck.scene)->bypass;
    else if(mb_equal(what,"patch"))*got=tape.reel[deck.scene].patch[0];
    else if(mb_equal(what,"room"))*got=tape.room;
    else if(mb_equal(what,"type"))*got=pedal_type(deck.scene,board_at(deck.scene)->path[desk.fx]);
    else if(mb_equal(what,"wet"))*got=board_at(deck.scene)->wet[board_at(deck.scene)->path[desk.fx]];
    else if(mb_equal(what,"focusCount")){
        *got=0;for(int i=0;i<FXN;i++)*got+=pedal_type(deck.scene,i)==BLOOM+SOFT_FOCUS;
    }
    else if(mb_equal(what,"kit"))*got=tape.reel[deck.scene].kit;
    else if(mb_equal(what,"drumRoom"))*got=tape.drumRoom;
    else if(mb_equal(what,"drumSpace"))*got=tape.drumSpace;
    else if(mb_equal(what,"drumDecay"))*got=tape.drumDecay;
    else if(mb_equal(what,"drumTone"))*got=tape.drumTone;
    else if(mb_equal(what,"action"))*got=desk.command;
    else if(mb_equal(what,"beat"))*got=tape.reel[deck.scene].beat;
    else if(mb_equal(what,"snareModel"))*got=tape.pad[1].model;
    else if(mb_equal(what,"snarePan"))*got=tape.pad[1].pan;
    else if(mb_equal(what,"edge"))*got=tape.shape[deck.scene][0].edge;
    else if(mb_equal(what,"hold"))*got=deck.hold;
    else if(mb_equal(what,"arp"))*got=deck.arpPitch;
    else if(mb_equal(what,"lock"))*got=desk.lock;
    else if(mb_equal(what,"valid"))*got=valid(&tape);
    else if(mb_equal(what,"kick"))*got=hit(&tape.reel[deck.scene],0,0);
    else return 0;
    return 1;
}
void app_say(const char *a,const char *b){(void)b;desk.msg=a;desk.until=plat_ms()+1100;}
static void release_steps(void){desk.grid.edited=0;}
static const char *const gridCmd[]={"toggle","double","undo","locks","mute"};
static const char *const rackCmd[]={"bypass","copy right","local / all","reset"};
static const char *const liveCmd[]={"launch","mute","fill","copy","paste","latch","voicing"};
static const char *const songCmd[]={"queue","duplicate","delete","mute","voicing"};
// Storage and library operations run outside SEQ. Borrow their scratch space
// for one grid gesture, and discard the reference on every page change.
static void remember_grid(Scene *s){
    if(desk.grid.edited)return;
    scratch.reel[0]=*s;
    desk.grid.slot=desk.slot;
    desk.grid.undo=1;desk.grid.scene=deck.scene;desk.grid.part=deck.track;
    desk.grid.bar=desk.bar;desk.grid.lane=desk.lane;
}
static void undo_grid(Scene *s){
    if(!desk.grid.undo||desk.grid.scene!=deck.scene){app_say("nothing to undo",0);return;}
    int j=desk.grid.part;const Scene *old=scratch.reel;
    // Restore only pattern data, leaving mutes, kit, patch and live controls alone.
    s->length[j]=old->length[j];
    if(j==DRUMS){
        __builtin_memcpy(s->hit,old->hit,sizeof s->hit);s->beat=old->beat;
    }else{
        __builtin_memcpy(s->seq[j],old->seq[j],sizeof s->seq[j]);
        if(j==1)s->root=old->root;
    }
    __builtin_memcpy(s->locks,old->locks,sizeof s->locks);
    __builtin_memcpy(s->motion,old->motion,sizeof s->motion);
    deck.track=j;desk.bar=desk.grid.bar;desk.lane=desk.grid.lane;desk.slot=desk.grid.slot;
    desk.grid.undo=0;app_say("edit undone",0);
}
static void double_part(Scene *s,int j){
    int n=s->length[j];
    if(n>32){app_say("64 step limit",0);return;}
    // A shortened part can contain deliberately parked notes. Never silently
    // overwrite them when extending it, even at an odd nibble boundary.
    int occupied=0;
    for(int k=n;k<2*n;k++){
        if(j!=DRUMS)occupied|=s->seq[j][k].note;
        else{
            occupied|=s->locks[k];
            for(int lane=0;lane<16;lane++)occupied|=hit(s,lane,k);
        }
    }
    if(occupied&&(!desk.confirm||(int32_t)(desk.until-plat_ms())<=0)){
        desk.confirm=1;app_say("replace? SEL again",0);desk.until+=1500;return;
    }
    desk.confirm=0;remember_grid(s);
    if(j==DRUMS){
        for(int k=0;k<n;k++){
            s->locks[n+k]=s->locks[k];
            for(int lane=0;lane<16;lane++)punch(s,lane,n+k,hit(s,lane,k));
        }
    }else __builtin_memcpy(s->seq[j]+n,s->seq[j],n*sizeof(Event));
    // Macro motion belongs to the whole scene, not to the doubled part.
    s->length[j]=2*n;desk.bar=n/16;desk.slot=n%16;
    app_say("part doubled",0);
}
static void page_to(int p){
    if(desk.page==ARPEGGIO){
        uint32_t f=plat_lock();arp_clear();deck.arpOn=0;plat_unlock(f);
        if(desk.returnTrack==DRUMS&&p!=SLEEVES&&p!=CRATES)deck.track=DRUMS;
    }
    release_steps();desk.grid.undo=desk.command=0;
    if(p==LIVE)desk.scenePick=deck.scene;
    deck.undo=desk.stagedBeat=desk.lock=0;
    desk.changed=plat_ms();desk.page=p;desk.confirm=0;desk.msg=0;
    ann_say(pages[p],parts[deck.track],0);
}
enum { DEMO_ACTION=4,FACTORY_ID=4,BLANK_ID=8,DEMO_ID=12 };
static void project_ready(void){
    desk.order=desk.browsed=desk.cueEdit=desk.switching=0;
    desk.project=desk.action==DEMO_ACTION?DEMO_ID+desk.demo:
        (desk.action==3?BLANK_ID:desk.action==2?FACTORY_ID:0)+desk.file;
    if(desk.action==1)desk.remember=desk.file+1;
    page_to(BAND);app_say(desk.recovered?"recovered prior save":desk.action==DEMO_ACTION?demo_title(desk.demo):"loaded",0);
}
static void install_tape(int play,int scene){
    uint32_t f=plat_lock();
    transport(0);launch_tape(scene);desk.order=0;
    if(play)transport(1);
    plat_unlock(f);
}
static void file_op(void){
    if(deck.playing&&(!desk.action||desk.action==3)){app_say("PLAY to stop first",0);return;}
    if(!desk.confirm){desk.confirm=1;return;}
    desk.confirm=0;
    Reference ref;int loaded=0;
    if(!desk.action){
        if(!save_tape(desk.file,&scratch)){app_say("save failed",0);return;}
        desk.project=desk.file;desk.remember=desk.file+1;desk.occupied|=PRESS(desk.file);
        page_to(BAND);app_say("saved",0);
    }else{
        if(desk.action==1){
            loaded=load_tape(desk.file,&scratch,&ref);
            if(!loaded){
                app_say("empty / unreadable",0);return;
            }
        }else if(desk.action==DEMO_ACTION){
            demo_song(&scratch,desk.demo);
            scratch.boot=tape.boot;scratch.still=tape.still;scratch.theme=tape.theme;
            if(!valid(&scratch)){app_say("invalid demo",0);return;}
        }else{
            if(desk.action==3){
                factory_base(&scratch,desk.file);
                scratch.song=0;scratch.count=1;scratch.order[0]=(Order){0,4,0,0};
                for(int s=0;s<SCENES;s++)for(int j=0;j<TRACKS;j++)scratch.reel[s].length[j]=16;
                for(int s=0;s<8;s++)for(int k=0;k<64;k++){
                    scratch.reel[s].locks[k]=0;
                    for(int j=0;j<PARTS;j++)scratch.reel[s].seq[j][k]=(Event){0};
                    if(k<16)for(int j=0;j<32;j++)scratch.reel[s].hit[k][j]=0;
                }
            }else factory(&scratch,desk.file);
        }
        int scene=loaded?ref.scene:scratch.order[0].scene;
        desk.recovered=loaded==2;
        uint32_t f=plat_lock();
        if(deck.playing){
            deck.queue=deck.cue=-1;deck.loopNext=0;
            desk.switching=1;deck.loadScene=scene;
            plat_unlock(f);return;
        }
        plat_unlock(f);
        install_tape(desk.action==DEMO_ACTION,scene);project_ready();
    }
}
static void open_files(void){
    page_to(ARCHIVE);desk.action=0;
    desk.file=desk.project<4?desk.project:desk.bootSlot;
}
static void stomp(Board *board){
    int fx=board->path[desk.fx];
    if(!board->wet[fx]){board->wet[fx]=50;board->bypass&=~PRESS(fx);}
    else board->bypass^=PRESS(fx);
    desk.stomp=plat_ms();
}
static void move_pedal(Board *board,int dest){
    insert_pedal(board,desk.fx,dest);desk.fx=dest;
}
static int selected_sound(void){return FIRST_INSTRUMENT+desk.category*SOUNDS_PER_TYPE+desk.choice;}
static void browse_part(int part){
    static const int preferred[PARTS]={5,2,0,1,3};
    int n=tape.reel[deck.scene].patch[part]-FIRST_INSTRUMENT;
    int inCrate=n>=0&&n<EXTENDED-FIRST_INSTRUMENT;
    desk.category=inCrate?n/SOUNDS_PER_TYPE:preferred[part];
    desk.choice=inCrate?n%SOUNDS_PER_TYPE:0;
}
static void panel_action(void);
static void change_page(int b){
    if(desk.page==GRID){release_steps();if(b!=B_SEL)desk.confirm=0;}
    if(deck.rec&&b!=B_REC&&b!=B_PLAY&&b!=B_SEL&&b!=B_OCTUP&&b!=B_OCTDN){
        app_say("REC finish   SEL undo",0);return;
    }
    switch(b){
    case B_HOME:
        if(desk.page==PADS)deck.track=desk.padReturn;
        page_to(desk.page==BAND?LIVE:BAND);break;
    case B_EDIT:
        if(desk.page==SONG)desk.cueEdit=!desk.cueEdit;
        else{
            if(!desk.browsed)desk.order=deck.pos;
            desk.cueEdit=0;page_to(SONG);
        }
        desk.browsed=1;desk.command=0;desk.msg=0;break;
    case B_ENV:
        if(deck.track==DRUMS){
            desk.layer=desk.page==VOICE?(desk.layer+1)%4:0;
            page_to(VOICE);break;
        }
        if(desk.page==SLEEVES){
            browse_part(deck.track);page_to(CRATES);
        }else if(desk.page==VOICE){
            int p=tape.reel[deck.scene].patch[deck.track]-CORE_PATCHES;
            if(p>=0&&p<4*FAMILIES){desk.family=p/4;desk.variant=p%4;}
            else if(p+CORE_PATCHES>=EXTENDED){
                int ext=p+CORE_PATCHES-EXTENDED;
                for(int i=0;i<FAMILIES;i++)if(extra_side(i)==ext/4)desk.family=i;
                desk.variant=4+ext%4;
            }
            page_to(SLEEVES);
        }else{desk.layer=0;page_to(VOICE);}
        break;
    case B_SEQ:
        desk.command=0;
        if(desk.page==GRID&&desk.stagedBeat){
            uint32_t f=plat_lock();
            if(deck.scene==desk.proposedScene){
                remember_grid(tape.reel+deck.scene);pattern(tape.reel+deck.scene,desk.proposed);
            }
            plat_unlock(f);desk.stagedBeat=0;
        }else if(desk.page==GRID){desk.lock=0;desk.detail=!desk.detail;}
        else{
            page_to(GRID);desk.detail=deck.track==DRUMS;
            uint32_t f=plat_lock();loop_scene();
            desk.bar=deck.playing?deck.cursor[deck.track]/16:0;desk.slot=0;plat_unlock(f);
        }
        break;
    case B_FX:page_to(desk.page==RACK?SPACE:RACK);break;
    case B_LFO:
        if(desk.page==PADS){deck.track=desk.padReturn;page_to(FILM);}
        else{page_to(PADS);desk.padReturn=deck.track;deck.track=DRUMS;desk.layer=0;}
        break;
    case B_GLO:page_to(desk.page==MIX?SETUP:MIX);break;
    case B_SAVE:if(desk.page==ARCHIVE)file_op();else open_files();break;
    case B_PLAY:{
        if(desk.page==ARCHIVE){desk.confirm=0;desk.msg=0;}
        uint32_t f=plat_lock();
        if(!deck.playing&&desk.page==SONG)song_cue(desk.order);
        transport(!deck.playing);plat_unlock(f);break;}
    case B_REC:{
        if(deck.cue>=0||deck.queue>=0){app_say("wait for next bar",0);break;}
        if(!deck.rec&&desk.page!=ARPEGGIO&&desk.page!=PADS){
            if(deck.track==DRUMS){desk.padReturn=0;page_to(PADS);}else page_to(BAND);
        }
        uint32_t f=plat_lock();record_toggle();plat_unlock(f);desk.msg=0;break;}
    case B_ARP:
        if(desk.page==ARPEGGIO){page_to(desk.returnPage);break;}
        desk.returnPage=desk.page==ARCHIVE?BAND:desk.page;
        desk.returnTrack=deck.track;
        if(deck.track==DRUMS)deck.track=1;
        page_to(ARPEGGIO);deck.arpOctave=desk.oct;deck.arpOn=1;
        {uint32_t f=plat_lock();for(int k=0;k<27;k++)if(desk.keys&PRESS(k))play_key(k,0,0);
         deck.arpKeys=desk.keys;plat_unlock(f);}break;
    case B_OCTDN:case B_OCTUP:
        if(desk.page==SONG)desk.order=clamp(desk.order+(b==B_OCTUP?8:-8),0,tape.count-1);
        else if(desk.page==GRID)desk.bar=clamp(desk.bar+(b==B_OCTUP?1:-1),0,3);
        else if(desk.page==RACK){
            Board *board=board_at(deck.scene);
            board->split=clamp(board->split+(b==B_OCTUP?1:-1),0,5);
        }
        else{desk.oct=clamp(desk.oct+(b==B_OCTUP?1:-1),-3,3);deck.arpOctave=desk.oct;}
        break;
    case B_SEL:
        if(deck.rec||deck.undo){
            uint32_t f=plat_lock();undo_take();plat_unlock(f);app_say("take cancelled",0);
        }
        else if(desk.page==ARCHIVE)file_op();
        else if(desk.page==SONG||desk.page==LIVE||desk.page==GRID||desk.page==RACK){
            uint32_t f=plat_lock();panel_action();plat_unlock(f);
        }
        else if(desk.page==BAND){
            uint32_t f=plat_lock();
            if(tape.song)next_order();else app_say("EDIT + SEL for song",0);
            plat_unlock(f);
        }
        else if(desk.page==CRATES){
            tape.reel[deck.scene].patch[deck.track]=selected_sound();
            page_to(BAND);
        }
        else if(desk.page==SLEEVES){
            uint32_t f=plat_lock();int sc=deck.scene;
            int patch=sleeve_id(desk.family,desk.variant);
            if(patch>=EXTENDED){
                const Rig *r=&rigs[patch-EXTENDED];
                tape.boards[sc]=r->board;
                tape.room=r->room;tape.rate=r->rate;tape.gate=r->gate;tape.echo=r->echo;tape.regen=r->regen;
            }else tape.boards[sc]=families[desk.family].fx;
            __builtin_memset(tape.type[sc],0,FXN);
            tape.local|=1<<sc;
            for(int i=0;i<4;i++)tape.reel[sc].macro[i]=families[desk.family].macro[i];
            tape.reel[sc].patch[deck.track]=patch;
            plat_unlock(f);app_say(patch>=EXTENDED?"board + global FX":"voice + local board",0);
        }
        else if(desk.page==ARPEGGIO){
            if(tape.song)deck.hold=!deck.hold;else app_say("already looping",0);
        }
        else if(desk.page==PADS)tape.reel[deck.scene].mute^=1<<deck.track;
        else if(desk.page==MIX||desk.page==VOICE)tape.reel[deck.scene].mute^=1<<deck.track;
        else if(desk.page==FILM)page_to(BAND);
        break;
    }
}
static int move_by(int v,int d,int lo,int hi){return clamp(v+d,lo,hi);}
static void edit_value(int role,int d){
    Scene *s=&tape.reel[deck.scene];int j=deck.track,k=role-EN_K1;
    Order *o=&tape.order[desk.order];desk.confirm=0;
    if(desk.page==SONG){
        if(role==EN_SELECT||(!desk.cueEdit&&role==EN_PRESET)){desk.order=move_by(desk.order,d,0,tape.count-1);return;}
        if(role==EN_PRESET){desk.command=move_by(desk.command,d,0,4);return;}
        if(!desk.cueEdit&&role!=EN_ALGO)return;
    }
    if(desk.page==RACK&&role==EN_ALGO){desk.command=move_by(desk.command,d,0,3);return;}
    if(desk.page==LIVE){
        if(role==EN_SELECT){desk.scenePick=move_by(desk.scenePick,d,0,7);desk.command=0;return;}
        if(role==EN_PRESET){desk.command=move_by(desk.command,d,0,6);return;}
    }
    if(desk.page==GRID){
        if(role==EN_ALGO||role==EN_SELECT||role==EN_PRESET)release_steps();
        if(role==EN_SELECT){desk.slot=move_by(desk.slot,d,0,15);return;}
        if(role==EN_PRESET){
            if(desk.detail&&j==DRUMS)desk.lane=move_by(desk.lane,d,0,15);
            else desk.command=move_by(desk.command,d,0,4);
            return;
        }
    }
    if(desk.page==ARCHIVE){desk.msg=0;if(role==EN_ALGO)return;}
    if(deck.rec&&(role==EN_ALGO||(desk.page==PADS&&k==2)))return;
    if(deck.undo&&!deck.rec)deck.undo=0;
    if(desk.page==CRATES){
        if(role==EN_ALGO){deck.track=move_by(j,d,0,PARTS-1);browse_part(deck.track);return;}
        if(role==EN_SELECT||k==0){desk.category=move_by(desk.category,d,0,CATEGORIES-1);desk.choice=0;}
        if(role==EN_PRESET||k==1)desk.choice=move_by(desk.choice,d,0,SOUNDS_PER_TYPE-1);
        if(k==2)tape.attack[j]=move_by(tape.attack[j],d,0,100);
        if(k==3)tape.release[j]=move_by(tape.release[j],d,0,100);
        if(k<2)s->patch[j]=selected_sound();
        return;
    }
    if(desk.page==SLEEVES){
        if(role==EN_ALGO){deck.track=move_by(j,d,0,4);return;}
        if(role==EN_SELECT||k==0)desk.family=move_by(desk.family,d,0,FAMILIES-1);
        int maxVoice=extra_side(desk.family)<0?3:7;
        desk.variant=move_by(desk.variant,(role==EN_PRESET||k==1)?d:0,0,maxVoice);
        if(k==2)tape.tone[j]=move_by(tape.tone[j],d,0,100);
        if(k==3)tape.gain[j]=move_by(tape.gain[j],d,0,100);
        if(role==EN_SELECT||role==EN_PRESET||k==0||k==1)s->patch[j]=sleeve_id(desk.family,desk.variant);
        return;
    }
    if(role==EN_ALGO){
        if(desk.page==PADS){if(d>0)return;page_to(BAND);}
        if(desk.page==ARPEGGIO)arp_clear();
        deck.track=move_by(j,d,0,desk.page==ARPEGGIO?4:5);desk.layer=desk.lock=desk.stagedBeat=0;
        if(desk.page==GRID)desk.command=0;
        return;
    }
    #define ADJ(v,l,h) ((v)=move_by(v,d,l,h))
    if(role==EN_PRESET){
        if(desk.page==ARCHIVE){
            if(desk.action==DEMO_ACTION)ADJ(desk.demo,0,FAMILIES-1);else ADJ(desk.file,0,3);
        }
        else if(desk.page==RACK){
            int sc=deck.scene;Board *board=board_at(sc);int id=board->path[desk.fx];
            int was=pedal_type(sc,id),type=move_by(was,d,0,BLOOM+ROOMS-1);
            if(type!=was){
                types_at(sc)[id]=type+1;
                if(!board->wet[id]&&!(board->bypass&PRESS(id)))board->wet[id]=35;
            }
        }else if(desk.page==SPACE){
            // SPACE addresses the selected reverb. For a non-room pedal the
            // shortcut addresses the global, unassigned Bloom as before.
            int sc=deck.scene,id=board_at(sc)->path[desk.fx],type=pedal_type(sc,id);
            if(type>=BLOOM&&types_at(sc)[id])types_at(sc)[id]=1+move_by(type,d,BLOOM,BLOOM+ROOMS-1);
            else ADJ(tape.room,0,ROOMS-1);
        }
        else if(j==DRUMS)ADJ(s->kit,0,KITS-1);else ADJ(s->patch[j],0,patches-1);
        desk.changed=plat_ms();return;
    }
    if(role==EN_SELECT){
        if(desk.page==VOICE)ADJ(desk.layer,0,j==DRUMS?3:1);
        else if(desk.page==RACK)ADJ(desk.fx,0,5);
        else if(desk.page==ARCHIVE){
            if(desk.action==DEMO_ACTION)ADJ(desk.demo,0,FAMILIES-1);else ADJ(desk.file,0,3);
        }
        else if(desk.page==FILM)ADJ(tape.theme,0,3);
        else ADJ(tape.bpm,45,210);
        return;
    }
    switch(desk.page){
    case PADS:
        if(!k)ADJ(s->kit,0,KITS-1);else if(k==1)ADJ(tape.gain[DRUMS],0,100);
        else if(k==2)ADJ(s->length[DRUMS],1,64);else ADJ(tape.drumRoom,0,100);
        break;
    case ARPEGGIO:
        if(!k)ADJ(deck.arpMode,0,3);else if(k==1)ADJ(deck.arpRate,0,5);
        else if(k==2)ADJ(deck.arpGate,10,98);else ADJ(deck.arpSpan,1,3);
        break;
    case BAND:case LIVE:case FILM:ADJ(s->macro[k],0,100);break;
    case MIX:
        if(!k)ADJ(tape.gain[j],0,100);else if(k==1)ADJ(tape.drumSend,0,100);
        else if(k==2)ADJ(tape.input,0,100);else ADJ(tape.mix,0,100);break;
    case SETUP:
        if(!k)ADJ(tape.boot,0,3);else if(k==1)ADJ(tape.still,0,1);
        else if(k==2)ADJ(tape.theme,0,3);else ADJ(tape.loop,0,1);break;
    case SONG:
        if(!k)ADJ(o->scene,0,7);else if(k==1)ADJ(o->bars,0,64);else if(k==2)ADJ(o->shift,-12,12);
        else{
            int count=move_by(tape.count,d,1,ORDERS);
            if(deck.playing&&tape.song&&count<=deck.pos){app_say("stop to cut active cue",0);break;}
            for(int i=tape.count;i<count;i++)tape.order[i]=*o;
            tape.count=count;desk.order=clamp(desk.order,0,count-1);
            if(deck.cue>=count)deck.cue=-1;
            if(deck.pos>=count)deck.pos=count-1;
        }
        if(!deck.playing&&tape.song)song_cue(deck.pos);
        break;
    case VOICE:
        if(j==DRUMS&&desk.layer==3){
            if(!k)ADJ(tape.drumSpace,0,DRUM_SPACES-1);else if(k==1)ADJ(tape.drumDecay,0,100);
            else if(k==2)ADJ(tape.drumTone,0,100);else ADJ(tape.drumRoom,0,100);
        }else if(j==DRUMS&&desk.layer){
            Pad *p=&tape.pad[desk.lane];
            if(desk.layer==1){
                if(!k)ADJ(p->model,0,MODELS-1);else if(k==1)ADJ(p->noise,0,100);
                else if(k==2)ADJ(p->snap,0,100);else ADJ(p->grit,0,100);
            }else{
                if(!k)ADJ(p->level,0,100);else if(k==1)ADJ(p->colour,0,100);
                else if(k==2)ADJ(p->pan,0,100);else ADJ(p->send,0,100);
            }
        }else if(j==DRUMS){
            if(!k)ADJ(desk.lane,0,15);else if(k==1)ADJ(tape.drumTune[desk.lane],0,100);
            else if(k==2)ADJ(tape.decay[desk.lane],0,100);else ADJ(tape.gain[j],0,100);
        }else if(desk.layer){
            Shape *p=&tape.shape[deck.scene][j];
            if(!k)ADJ(p->colour,-50,50);else if(k==1)ADJ(p->air,-50,50);
            else if(k==2)ADJ(p->drift,-50,50);else ADJ(p->edge,-50,50);
        }else{
            if(!k)ADJ(tape.attack[j],0,100);else if(k==1)ADJ(tape.release[j],0,100);
            else if(k==2)ADJ(tape.tone[j],0,100);else ADJ(tape.gain[j],0,100);
        }
        break;
    case GRID:
        if(desk.lock){
            remember_grid(s);
            int step=desk.bar*16+desk.slot;
            uint8_t *lock=&s->locks[step],*m=&s->motion[step];
            if(!k)*lock=(*lock&192)|desk.lane|(move_by((*lock>>4)&3,d,0,3)<<4);
            if(k==1)*lock=(*lock&48)|desk.lane|(move_by(*lock>>6,-d,0,3)<<6);
            if(k==2)*m=(*m&63)|(move_by(*m>>6,d,0,3)<<6);
            if(k==3)*m=(*m&192)|move_by(*m&63,d,0,63);
            break;
        }
        if(k==1||(!k&&j!=DRUMS)){
            int step=16*desk.bar+desk.slot;
            if(step<s->length[j]&&(j==DRUMS?hit(s,desk.lane,step):s->seq[j][step].note)){
                remember_grid(s);desk.grid.edited=1;
                if(j==DRUMS){
                    desk.vel=move_by(hit(s,desk.lane,step),d,1,15);
                    punch(s,desk.lane,step,desk.vel);
                }else{
                    Event *e=&s->seq[j][step];
                    if(!k)ADJ(e->note,1,127);else ADJ(e->len,1,64);
                    desk.pitch=e->note;desk.len=e->len;
                    if(!k&&j==1)s->root=36+e->note%12;
                }
                break;
            }
        }
        if(!k){
            if(j==DRUMS){
                release_steps();
                desk.detail=1;desk.command=0;
                desk.proposed=move_by(desk.stagedBeat?desk.proposed:s->beat,d,0,BEATS-1);
                desk.proposedScene=deck.scene;desk.stagedBeat=1;
            }else ADJ(desk.pitch,24,96);
        }
        if(k==1){if(j==DRUMS)ADJ(desk.vel,1,15);else ADJ(desk.len,1,64);}
        if(k==2){
            int length=move_by(s->length[j],d,1,64);
            if(length!=s->length[j]){release_steps();remember_grid(s);s->length[j]=length;}
        }
        if(k==3)ADJ(tape.swing,0,60);
        break;
    case RACK:{
        Board *board=board_at(deck.scene);
        int id=board->path[desk.fx];
        if(!k)ADJ(board->wet[id],0,100);
        if(k==1)move_pedal(board,move_by(desk.fx,d,0,5));
        if(k==2)ADJ(tape.reverse,0,100);
        if(k==3)ADJ(tape.mix,0,100);
        break;}
    case SPACE:
        if(!k)ADJ(tape.rate,0,7);else if(k==1)ADJ(tape.gate,0,100);else if(k==2)ADJ(tape.echo,0,7);else ADJ(tape.regen,0,94);break;
    case ARCHIVE:
        if(k==0)ADJ(desk.action,0,DEMO_ACTION);
        if(k==1){if(desk.action==DEMO_ACTION)ADJ(desk.demo,0,FAMILIES-1);else ADJ(desk.file,0,3);}
        break;
    }
    #undef ADJ
}
// Actions are reached exclusively through the panel, never musical keys.
static void panel_action(void){
    int sc=deck.scene,j=deck.track,cmd=desk.command;Scene *s=&tape.reel[sc];
    desk.msg=0;
    if(desk.page==RACK){
        Board *board=board_at(sc);
        if(!cmd)stomp(board);
        else if(cmd==1){
            if(desk.fx==FXN-1){app_say("last slot",0);return;}
            int src=board->path[desk.fx],dst=board->path[++desk.fx];
            types_at(sc)[dst]=1+pedal_type(sc,src);board->wet[dst]=board->wet[src];
            board->bypass=(board->bypass&~PRESS(dst))|((board->bypass>>src&1)<<dst);
            if(desk.fx==FXN-1)desk.command=0;
        }else if(cmd==2){
            if(!(tape.local&PRESS(sc))){
                tape.boards[sc]=tape.shared;__builtin_memcpy(tape.type[sc],tape.type[SCENES],FXN);
            }
            tape.local^=PRESS(sc);
            desk.command=0;
        }else{
            if(!desk.confirm){desk.confirm=1;app_say("SEL confirm reset",0);return;}
            for(int i=0;i<FXN;i++)board->path[i]=i;
            __builtin_memset(types_at(sc),0,FXN);
            board->split=0;board->bypass=desk.confirm=desk.command=0;
        }
        return;
    }
    if(desk.page==LIVE){
        if(!cmd)scene_jump(desk.scenePick);
        else if(cmd==1)s->mute^=1<<j;
        else if(cmd==2)deck.fill=!deck.fill;
        else if(cmd==3){
            desk.clipboard=*s;desk.copiedLocal=(tape.local>>sc)&1;desk.copiedBoard=*board_at(sc);
            __builtin_memcpy(desk.copiedTypes,types_at(sc),FXN);
            for(int i=0;i<PARTS;i++)desk.copiedShape[i]=tape.shape[sc][i];
            desk.hasCopy=1;app_say("copied",0);
        }
        else if(cmd==4){
            if(!desk.hasCopy){app_say("copy a scene first",0);return;}
            *s=desk.clipboard;
            for(int i=0;i<PARTS;i++)tape.shape[sc][i]=desk.copiedShape[i];
            tape.local=(tape.local&~PRESS(sc))|(desk.copiedLocal<<sc);
            if(desk.copiedLocal){tape.boards[sc]=desk.copiedBoard;__builtin_memcpy(tape.type[sc],desk.copiedTypes,FXN);}
            app_say("pasted",0);
        }
        else if(cmd==5){deck.latch=!deck.latch;if(!deck.latch)for(int i=0;i<27;i++)play_key(i,0,0);}
        else s->shape=(s->shape+1)%8;
        return;
    }
    if(desk.page==SONG){
        if(!desk.cueEdit||!cmd){song_cue(desk.order);return;}
        Order *o=&tape.order[desk.order];
        if(cmd==3)o->mute^=1<<j;
        if(cmd==4)tape.reel[o->scene].shape=(tape.reel[o->scene].shape+1)%8;
        if(cmd==2&&tape.count>1){
            if(deck.playing&&tape.song&&desk.order==deck.pos){
                app_say("stop to cut active cue",0);return;
            }
            if(deck.cue==desk.order)deck.cue=-1;
            else if(deck.cue>desk.order)deck.cue--;
            if(deck.pos>desk.order)deck.pos--;
            for(int i=desk.order;i<tape.count-1;i++)tape.order[i]=tape.order[i+1];
            tape.order[--tape.count]=(Order){0};desk.order=clamp(desk.order,0,tape.count-1);
            if(deck.pos>=tape.count)deck.pos=tape.count-1;
        }
        if(cmd==1&&tape.count<128){
            if(deck.cue>desk.order)deck.cue++;
            if(deck.pos>desk.order)deck.pos++;
            for(int i=tape.count;i>desk.order;i--)tape.order[i]=tape.order[i-1];
            tape.count++;desk.order++;
        }
        if(cmd==1||cmd==2)desk.command=0;
        if(!deck.playing&&tape.song)song_cue(deck.pos);
        return;
    }
    if(desk.page==GRID){
        if(desk.stagedBeat){desk.stagedBeat=0;return;}
        if(desk.lock){desk.lock=desk.command=0;return;}
        if(cmd==1){double_part(s,j);if(!desk.confirm)desk.command=0;return;}
        desk.command=0;
        if(cmd==2){undo_grid(s);return;}
        if(cmd==3){desk.detail=desk.lock=1;return;}
        if(cmd==4){s->mute^=1<<j;return;}
        int w=desk.bar*16+desk.slot;
        remember_grid(s);
        if(w<s->length[j]&&(j==DRUMS?hit(s,desk.lane,w):s->seq[j][w].note)){
            if(j==DRUMS)punch(s,desk.lane,w,0);else s->seq[j][w]=(Event){0};
            return;
        }
        if(w>=s->length[j])s->length[j]=(desk.bar+1)*16;
        if(j==DRUMS)punch(s,desk.lane,w,desk.vel);
        else {
            s->seq[j][w]=(Event){desk.pitch,desk.len};
            if(j==1)s->root=36+desk.pitch%12;
        }
        if(!deck.playing)audition_step(desk.lane,desk.pitch,desk.vel*8);
    }
}
static void key_down(int key){
    int w=-1,b=-1,j=deck.track;
    for(int i=0;i<16;i++)if(ivory[i]==key)w=i;
    for(int i=0;i<11;i++)if(ebony[i]==key)b=i;
    uint32_t f=plat_lock();
    play_key(key,j==DRUMS?(w>=0?w:b):53+key+desk.oct*12,b>=0&&j==DRUMS?49:109);
    plat_unlock(f);
}
void app_input_only(void){
    uint32_t now=plat_buttons(),keys=plat_keys(),down=now&~desk.buttons,pressed=keys&~desk.keys;
    if(down||pressed)skip_film();
    const uint32_t panic=PRESS(B_OCTDN)|PRESS(B_OCTUP);
    if((now&panic)==panic){
        release_steps();desk.confirm=0;
        if(down&panic){
            uint32_t f=plat_lock();app_panic();tape.input=0;plat_unlock(f);
            app_say("panic / USB muted",0);
        }
        desk.buttons=now;desk.keys=keys;return;
    }
    // While staged, the inactive project belongs to the audio clock until
    // launch or cancellation. Never let grid undo or another load reuse it.
    if(desk.switching){
        uint32_t f=plat_lock();
        if(down&(PRESS(B_SEL)|PRESS(B_HOME)|PRESS(B_PLAY))){
            deck.loadScene=-1;
            if(down&PRESS(B_PLAY))transport(0);
        }
        int ready=deck.loaded,cancel=deck.loadScene<0;
        deck.loaded=0;plat_unlock(f);
        if(ready)project_ready();
        else if(cancel){desk.switching=0;page_to(BAND);app_say("load cancelled",0);}
        down=0;
    }
    if(desk.stagedBeat&&deck.scene!=desk.proposedScene)desk.stagedBeat=0;
    // The encoder and its push switch can arrive in the same scan. Browse
    // first so SEL targets the displayed cue and a changed slot disarms save.
    if((desk.page==SONG||desk.page==ARCHIVE||desk.page==LIVE||desk.page==GRID||desk.page==RACK)&&(down&(PRESS(B_SEL)|PRESS(B_SAVE)))){
        for(int i=0;i<NE;i++){
            int d=plat_enc(i);if(!d)continue;
            uint32_t f=plat_lock();edit_value(i,clamp(d,-256,256));plat_unlock(f);
        }
    }
    for(int i=0;i<NB&&!desk.switching;i++)if(down&PRESS(i))change_page(i);
    if(deck.arpOn&&keys!=desk.keys){
        uint32_t f=plat_lock();if(!keys)arp_clear();else deck.arpKeys=keys;plat_unlock(f);
    }
    for(int k=0;k<27;k++){
        if(!deck.arpOn&&(pressed&PRESS(k)))key_down(k);
        if((desk.keys&~keys)&PRESS(k)){uint32_t f=plat_lock();play_key(k,0,0);plat_unlock(f);}
    }
    desk.buttons=now;desk.keys=keys;
    for(int i=0;i<NE;i++){
        int d=plat_enc(i);if(!d||desk.switching)continue;skip_film();
        uint32_t f=plat_lock();edit_value(i,clamp(d,-256,256));plat_unlock(f);
    }
    // Flash writes are foreground-only. A live project change remembers its
    // slot when playback next stops, never during the bar transition.
    if(desk.remember&&!deck.playing){
        int slot=desk.remember-1;desk.remember=0;
        if(slot!=desk.bootSlot){
            if(remember_slot(slot))desk.bootSlot=slot;
            else app_say("boot slot unchanged",0);
        }
    }
}
void app_init(void){
#ifdef PLAT_HOST
    __builtin_memset(&desk,0,sizeof desk);
    deck=(Deck){0};
#endif
    desk.pitch=62;desk.len=4;desk.vel=12;
    desk.bootSlot=startup_slot();desk.file=desk.bootSlot;
    for(int i=0;i<4;i++)if(plat_store_size(i)>0)desk.occupied|=PRESS(i);
    Reference ref;int loaded=load_tape(desk.file,&tape,&ref);
    if(!loaded&&desk.file){desk.file=0;loaded=load_tape(OBJ_SONG,&tape,&ref);}
    desk.project=loaded?desk.file:FACTORY_ID;
    if(!loaded)factory(&tape,0);
    deck.scene=loaded?ref.scene:tape.order[0].scene;
    for(int i=0;i<FXN;i++){
        int id=board_at(deck.scene)->path[i];
        desk.cx[id]=10+38*i;
        desk.cy[id]=69;
    }
    mbv_audio_init();
    if(loaded==2||desk.file!=desk.bootSlot){app_say(loaded==2?"recovered prior save":"boot slot unavailable",0);desk.until+=FILM_MS;}
}
void app_ui_init(void){
    desk.frame=plat_ms();desk.changed=desk.frame-500;
    deck.film=tape.boot==3?FILM_END:tape.boot==2?SHORT_FILM:0;
}
#include "screen.h"

#if defined(PLAT_HOST) && !defined(PLAT_WEB)
// Queue simultaneous notes without the scripted midi command's 2 ms pause.
int app_host_cmd(const char *cmd,const char *a,const char *b,const char *c,const char *d){
    (void)d;
    if(!mb_equal(cmd,"packet")||mi_w-mi_r>=MQ)return 0;
    unsigned st=(unsigned)strtoul(a,0,16),note=(unsigned)strtoul(b,0,16),vel=(unsigned)strtoul(c,0,16);
    if(st<0x80||st>0xbf||note>127||vel>127)return 0;
    min_q[mi_w%MQ]=(st>>4)|(st<<8)|(note<<16)|(vel<<24);
    min_port[mi_w++%MQ]=PORT_USB;return 1;
}
#endif

#ifdef PLAT_WEB
// Web auditions use an independent simulator. No user tape is loaded there.
// plat_host.c masks device attributes until after it includes the application.
#pragma push_macro("__attribute__")
#undef __attribute__
// Current panel legend. K1–K4 use the values drawn by strip(), not a second
// model of parameter edits in JS. Each string is consumed before the next call.
__attribute__((export_name("panel_label")))
const char *panel_label(unsigned i){
    int page=desk.page,j=deck.track,sc=deck.scene,drums=j==DRUMS;
    const Scene *s=tape.reel+sc;const Board *board=board_at(sc);
    int type=pedal_type(sc,board->path[desk.fx]);
    const char *action=page==RACK?rackCmd[desk.command]:page==GRID?gridCmd[desk.command]:page==LIVE?liveCmd[desk.command]:page==SONG?songCmd[desk.command]:"";
    const char *file=desk.action==DEMO_ACTION?demo_title(desk.demo):letter(desk.file);
    const char *op=((const char*[]){"Save","Load","Factory","Blank","Demo"})[desk.action];
    if(i==0)return pages[page];
    if(i==1)return parts[j];
    if(i==2)return page==GRID?"Step":page==SONG?"Cue":page==LIVE?"Scene":page==RACK?"Slot":page==VOICE?"Layer":page==FILM?"Colour":page==ARCHIVE?"Project":page==SLEEVES?"Band":page==CRATES?"Category":"Tempo";
    if(i==3)return page==GRID?decimal(1+desk.bar*16+desk.slot):page==SONG?decimal(1+desk.order):page==LIVE?letter(desk.scenePick):page==RACK?decimal(1+desk.fx):page==VOICE?decimal(desk.layer+1):page==FILM?decimal(tape.theme+1):page==ARCHIVE?file:page==SLEEVES?families[desk.family].name:page==CRATES?crates[desk.category]:decimal(tape.bpm);
    if(i==4)return page==GRID?(desk.detail&&drums?"Lane":"Action"):page==LIVE||page==SONG&&desk.cueEdit?"Action":page==SONG?"Cue":page==RACK?"Type":page==SPACE?"Room":page==ARCHIVE?"Project":drums?"Kit":"Patch";
    if(i==5){
        if(page==GRID)return desk.detail&&drums?pads[desk.lane]:action;
        if(page==LIVE||(page==SONG&&desk.cueEdit))return action;
        if(page==SONG)return decimal(desk.order+1);
        if(page==RACK)return pedal_label(type);
        if(page==SPACE)return roomName[type>=BLOOM?type-BLOOM:tape.room];
        if(page==ARCHIVE)return file;
        return drums?kits[s->kit].name:bank[s->patch[j]].name;
    }
    if(i==6)return page==RACK?"Action":page==ARCHIVE||deck.rec?"":"Part";
    if(i==7)return page==RACK?action:page==ARCHIVE||deck.rec?"":parts[j];
    if(i>=8&&i<16){
        int k=(i-8)/2;
        if(page==ARCHIVE)return k>1?"":k?(i&1?file:"Project"):(i&1?op:"Action");
        if(page==FILM||page==BAND||page==LIVE)return i&1?decimal(s->macro[k]):((const char*[]){"Haze","Glide","Bloom","Burn"})[k];
        if(page==SONG&&!desk.cueEdit)return "";
        if(!mapLabels[k])return "";
        if(i&1){
            if(page==GRID&&!desk.lock&&!drums&&!k)return pitch_name(mapValues[k]);
            if(page==VOICE&&drums&&!desk.layer&&!k)return pads[desk.lane];
            if(page==VOICE&&drums&&desk.layer==3&&!k)return drumSpaces[tape.drumSpace];
            return decimal(mapValues[k]);
        }
        return mapLabels[k];
    }
    if(i==16){
        if(deck.rec||deck.undo)return "Undo take";
        if(page==GRID)return desk.stagedBeat?"Cancel beat":desk.lock?"Exit locks":action;
        if(page==RACK||page==LIVE)return action;
        if(page==SONG)return desk.command?action:deck.cue==desk.order?"Cancel cue":deck.playing?"Queue cue":"Ready cue";
        if(page==ARCHIVE)return desk.switching?"Cancel switch":desk.confirm?"Confirm":op;
        return ((const char*[]){"Next cue","","","","Mute","","","Mute","","","Return","Apply board","Apply sound","Hold cue","Mute"})[page];
    }
    if(i==17)return deck.playing?"Stop":"Play";
    if(i==18)return deck.rec?"Finish take":"Record pass";
    if(i==19)return page==SONG&&desk.cueEdit?"Browse cues":page==SONG?"Edit cue":"Song cues";
    if(i==20)return page==GRID?(desk.stagedBeat?"Apply beat":desk.detail?"Band grid":"Detail"):"Sequencer";
    if(i==21)return page==SONG?"Cue page":page==RACK?"Split":page==GRID?"Bar":"Octave";
    if(i==22)return page==GRID?decimal(desk.bar+1):page==RACK?decimal(board->split):page==SONG?decimal(1+desk.order/8):decimal(desk.oct);
    if(i==23)return page==VOICE?(drums?"Next layer":"Bands"):page==SLEEVES?"Sound banks":"Voice";
    return "";
}
__attribute__((export_name("audition_playing")))
int audition_playing(void){return deck.playing;}
__attribute__((export_name("audition_label")))
const char *audition_label(unsigned kind,unsigned id){
    if(kind==0&&id<FAMILIES)return demo_title(id);
    if(kind==1&&id<(unsigned)patches)return bank[id].name;
    if(kind==2&&id<KITS)return kits[id].name;
    if(kind==3&&id<FAMILIES)return families[id].name;
    return 0;
}
__attribute__((export_name("audition_start")))
int audition_start(unsigned kind,unsigned id){
    if(kind>2||!audition_label(kind,id))return 0;
    if(!kind)demo_song(&scratch,id);
    else{
        factory_base(&scratch,0);scratch.loop=0;scratch.count=1;
        scratch.order[0]=(Order){0,kind==1?2:4,0,kind==1?62:31};
        Scene *s=scratch.reel;
        if(kind==1){
            deck.track=0;
            int engine=bank[id].engine;
            int low=engine==BASS||engine==OCTAVE||engine==IRON_DI||engine==FLATWOUND;
            int root=low?38:62;
            s->patch[0]=id;s->length[0]=32;
            for(int i=0;i<64;i++)s->seq[0][i]=(Event){0};
            s->seq[0][0]=(Event){root,10};s->seq[0][12]=(Event){root+7,2};
            s->seq[0][15]=(Event){root+12,3};s->seq[0][20]=(Event){root+2,11};
            scratch.mix=0;scratch.attack[0]=2;scratch.release[0]=16;
        }else{
            deck.track=DRUMS;
            s->kit=id;pattern(s,16);scratch.drumSend=0;
        }
    }
    if(!valid(&scratch))return 0;
    desk.project=kind?FACTORY_ID:DEMO_ID+id;
    skip_film();install_tape(1,scratch.order[0].scene);
    return tape.bpm;
}
#pragma pop_macro("__attribute__")
#endif
