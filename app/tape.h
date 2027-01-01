// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app.h"
#define EDITION 0x4d425608u
enum { DRUM_PLATE, DRUM_HALL, DRUM_SPACES, DEFAULT_DECAY=64, DEFAULT_TONE=57 };
enum { PARTS=5, DRUMS=5, TRACKS=6, SCENES=8, ORDERS=128, FXN=6, KITS=36, BEATS=200 };
enum { FILL_OFF, FILL_REPEAT, FILL_ARMED, FILL_ONCE };
// Append only: existing board assignments are stored by number in v7 tapes.
enum { SOFT_FOCUS=6, LUSH_STRINGS, ABYSS, PRISM, MIST, ROOMS };
enum { AUTO, CLASSIC, FELT, BREAK, METAL, DUB, GRAIN, SPRING, ROOM, MODELS };
typedef struct { uint8_t model, level, noise, snap, pan, send, colour, grit; } Pad;
typedef struct { int8_t colour, air, drift, edge; } Shape;
enum { FLUTE, ORGAN, GLIDER, BASS, DUST, CHOIR, BELL, TAPE, JANGLE, CRUSH, WASH, PULSE, SURF, HARM,
       BOW, REED, RING, OCTAVE, SHIMMER, FEEDBACK, OFFSET_GTR, FLATWOUND, CLOUD, PEDAL_TONE, STATIC_FM, SOLO,
       TONEWHEEL, AIR_LIBRARY, WAH_STACK, MODULAR, IRON_DI, SHEET, ENGINES };
enum { REVERSE, DRIVE, CHORUS, GATE, DELAY, BLOOM };
enum { HAZE, GLIDE, SWELL, BURN };
typedef struct { uint8_t note, len; } Event;
typedef struct {
    Event seq[PARTS][64];
    uint8_t hit[16][32]; // one nibble per step, 0 rest, 1..15 velocity
    uint8_t locks[64]; // per step: lane, chance and ratchet
    uint8_t motion[64]; // per step: target macro and value (0 = release)
    uint8_t kit, beat, mute, patch[PARTS], length[TRACKS];
    uint8_t root, shape, macro[4];
} Scene;
typedef struct { uint8_t scene, bars; int8_t shift; uint8_t mute; } Order;
typedef struct {
    uint8_t path[FXN], wet[FXN]; // path by slot; wet and bypass by pedal identity
    uint8_t bypass,split; // zero = serial, else start a second parallel branch here
} Board;
static inline void insert_pedal(Board *b,int src,int dst){
    int step=src<dst?1:-1;
    uint8_t id=b->path[src];
    for(int i=src;i!=dst;i+=step)b->path[i]=b->path[i+step];
    b->path[dst]=id;
}
static inline int board_ok(const Board *b){
    unsigned seen=0;
    for(int j=0;j<FXN;j++){
        if(b->path[j]>=FXN||b->wet[j]>100)return 0;
        seen|=1u<<b->path[j];
    }
    return seen==(1u<<FXN)-1&&b->split<FXN&&b->bypass<(1u<<FXN);
}
typedef struct {
    uint32_t version;
    Scene reel[SCENES];
    Order order[ORDERS];
    uint8_t count, bpm, swing, song, loop, gain[TRACKS], tone[PARTS], attack[PARTS], release[PARTS];
    Board shared;
    uint8_t room, reverse, rate, echo, regen, gate, drumSend;
    uint8_t boot, still, theme, input, mix, drumTune[16], decay[16];
    uint8_t local;
    Board boards[SCENES];
    Pad pad[16];
    Shape shape[SCENES][PARTS];
    // v5 appends assignments without moving any v2-v4 fields. Board.path
    // still routes six unique instances; only their algorithms may repeat.
    // Zero = original pedal (and the global room on the stock Bloom).
    uint8_t type[SCENES+1][FXN];
    uint8_t drumRoom;
    uint8_t drumSpace,drumDecay,drumTone;
    uint8_t send[PARTS]; // v8: percentage routed to the shared six-pedal bus
    uint8_t savedSends,priorSend[TRACKS],priorPad[16];
} Tape;
static inline void default_sends(Tape *t){
    for(int j=0;j<PARTS;j++)t->send[j]=j==3?12:100;
    t->savedSends=0;
    __builtin_memset(t->priorSend,0,sizeof t->priorSend);
    __builtin_memset(t->priorPad,0,sizeof t->priorPad);
}
static inline void default_pads(Tape *t){
    for(int k=0;k<16;k++)t->pad[k]=(Pad){AUTO,75,50,50,50,50,50,50};
    for(int i=0;i<SCENES;i++)for(int j=0;j<PARTS;j++)t->shape[i][j]=(Shape){0};
}
typedef char fits_generation[(sizeof(Tape)<=3*3840)?1:-1];
typedef struct {
    volatile int scene, step, repeat, playing, rec, queue, pos, hold, track, fill, solo, latch, cursor[TRACKS];
    volatile int cue,loopNext,loadScene,loaded,voicing;
    volatile Order sounding;
    volatile int countIn, recorded, undo;
    volatile uint32_t film, clock, stepStart, duration, impact[16];
    volatile float meter[TRACKS];
    volatile uint32_t limited,overload,midiNote;
    volatile unsigned guard,loadPeak,missed;
    volatile int arpOn,arpMode,arpRate,arpGate,arpSpan,arpIndex,arpPitch,arpOctave;
    volatile uint32_t arpKeys;
} Deck;
typedef struct { const char *name; uint8_t engine, colour, air, drift, edge; } Patch;
typedef struct { const char *name; uint8_t kick, snare, skin, wire, tail, dirt; } Kit;
typedef struct { uint16_t ms; uint8_t lane, level; uint32_t sample; } Cue;
// The editor prepares a replacement in the inactive tape. A bar change only
// exchanges pointers; no flash access or project copies in the callback.
extern Tape *currentTape,*stagingTape;
#define tape (*currentTape)
static inline uint8_t *part_send(int j){return j==DRUMS?&tape.drumSend:&tape.send[j];}
extern Deck deck;
static inline Board *board_at(int sc){return (tape.local>>sc&1)?&tape.boards[sc]:&tape.shared;}
static inline uint8_t *types_at(int sc){return tape.type[(tape.local>>sc&1)?sc:SCENES];}
static inline int pedal_type(int sc,int id){
    int code=types_at(sc)[id];
    return code?code-1:id==BLOOM?BLOOM+tape.room:id;
}
extern const Kit kits[];
extern const char *const modelName[];
int pad_model(int kit,int lane,int override);
extern const Patch bank[];
typedef struct { uint32_t sample; uint8_t kick,ride,crash; } Accent;
extern const Accent accent;
enum { CUTS=4, FILM_MS=5600,
       FILM_END=FILM_MS*441/10, SHORT_FILM=FILM_END-22050 };
extern const Cue cuts[CUTS];
extern const char *const beats[], *const fxName[], *const roomName[], *const chordName[];
extern const int patches;
enum { CORE_PATCHES=32, FAMILIES=32, FIRST_INSTRUMENT=CORE_PATCHES+4*FAMILIES,
       CATEGORIES=6, SOUNDS_PER_TYPE=12, EXTENDED=FIRST_INSTRUMENT+CATEGORIES*SOUNDS_PER_TYPE };
// Additional sides of existing sleeves. Keep every earlier preset index stable.
static inline int extra_side(int family){
    switch(family){case 0:return 0;case 1:return 1;case 2:return 2;case 7:return 3;
        case 3:return 4;case 6:return 5;default:return -1;}
}
static inline int sleeve_id(int family,int variant){
    return variant<4?CORE_PATCHES+4*family+variant:EXTENDED+4*extra_side(family)+variant-4;
}
typedef struct {const char *name;Board fx;uint8_t macro[4];} Family;
extern const Family families[FAMILIES];
typedef struct { Board board; uint8_t room,rate,gate,echo,regen; } Rig;
extern const Rig rigs[];
static inline int hit(const Scene *s,int lane,int step){return (s->hit[lane][step>>1]>>(4*(step&1)))&15;}
static inline void punch(Scene *s,int lane,int step,int vel){
    uint8_t *p=&s->hit[lane][step>>1]; int n=4*(step&1);
    *p=(*p&~(15<<n))|(vel<<n);
}
void factory(Tape *t,int song);
void factory_base(Tape *t,int song);
void demo_song(Tape *t,int index);
const char *demo_title(int index);
int demo_bpm(int index);
void pattern(Scene *s,int n);
int valid(const Tape *t);
void mbv_audio_init(void);
void transport(int on);
void record_toggle(void);
void undo_take(void);
void play_key(int id,int note,int velocity);
void skip_film(void);
void next_order(void);
void song_cue(int n);
void loop_scene(void);
void launch_tape(int scene);
void scene_jump(int n);
void arp_clear(void);
void audition_step(int lane,int pitch,int vel);
