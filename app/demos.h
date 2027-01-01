// SPDX-License-Identifier: GPL-3.0-only
// B-sides: original miniature arrangements in sleeve order. Each score is
// expanded once at load into regular editable events. Nothing runs in the ISR.
typedef struct {
    const char *title;
    uint8_t tempo,swing,kit,beat,root;
    uint8_t changes[4],quality[4];
    uint16_t lead,strings,bass; // sixteenth masks, bit zero is the downbeat
    uint8_t motif[6];         // degrees in the current open voicing
    uint8_t players[4];       // patch on melody, chords, guitar, bass
    uint8_t form;             // arrangement / orchestration
} Score;

static const Score scores[]={
    {"Sky Ferry",124,8,4,3,48,{0,4,9,5},{2,1,5,3},0x2141,0x1145,0x4549,{3,2,1,4,3,1},{34,232,234,235},0},
    {"Still Tides",82,11,10,6,50,{0,7,5,2},{3,4,2,5},0x0442,0x0201,0x0101,{4,3,1,2,3,0},{38,237,236,11},1},
    {"Die Press",133,3,32,193,45,{0,3,0,8},{0,4,1,6},0x4924,0x0529,0x5953,{2,0,2,3,1,0},{242,243,241,240},2},
    {"Violet Jam",119,22,1,0,48,{5,0,2,7},{3,7,1,4},0x2249,0x1555,0x4911,{2,3,4,2,1,3},{250,249,248,35},3},
    {"Kiln Dust",112,9,28,13,47,{0,5,3,10},{1,6,2,4},0x1085,0x0949,0x1445,{4,2,1,3,1,0},{50,47,48,51},4},
    {"Ash Mattress",76,2,29,25,44,{0,8,5,3},{0,3,4,1},0x0409,0x0141,0x0901,{1,2,4,3,2,0},{55,54,52,53},5},
    {"Water Taxi",148,7,19,12,49,{0,10,5,7},{5,2,4,0},0x54a5,0x5155,0x2595,{3,1,2,4,1,0},{252,255,253,254},3},
    {"Peach Vox",105,24,5,7,48,{2,0,7,5},{1,2,6,3},0x0925,0x1109,0x4521,{4,3,2,1,3,2},{244,246,245,27},0},
    {"Frost Lace",97,12,12,15,51,{0,5,9,7},{7,3,1,4},0x4251,0x4515,0x4141,{1,4,2,3,2,0},{65,64,66,63},1},
    {"Bad Splice",126,35,13,132,46,{0,2,8,3},{4,5,3,0},0x4509,0x8445,0x450b,{0,2,3,2,0,4},{68,69,70,19},6},
    {"Bleach Bus",138,4,8,5,48,{0,5,0,7},{0,2,7,6},0x1125,0x5555,0x1115,{1,3,1,2,3,4},{73,74,72,3},4},
    {"Porch Light",68,18,16,19,50,{0,9,4,7},{3,5,1,4},0x0209,0x1041,0x0401,{3,2,4,1,0,2},{78,76,77,174},7},
    {"Glass Lift",116,31,6,16,49,{0,7,2,5},{6,2,1,3},0x4249,0x2525,0x5149,{2,0,1,3,4,2},{82,81,80,83},0},
    {"Underpass",142,11,0,24,45,{3,10,0,5},{2,4,1,0},0x1149,0x2925,0x5391,{1,2,1,4,3,0},{86,87,85,172},4},
    {"Pocket Lab",127,17,21,14,48,{0,2,7,9},{7,4,3,1},0x2929,0x49a5,0x4445,{4,2,0,3,2,1},{88,90,89,11},6},
    {"Faint Line",60,0,11,142,46,{0,5,8,0},{5,6,3,1},0x0101,0x0801,0x0001,{3,1,2,0,1,4},{93,94,95,92},7},
    {"Sea Loom",91,38,23,163,49,{0,3,5,8},{1,7,6,3},0x0489,0x2111,0x2051,{0,3,4,2,1,3},{98,99,96,178},6},
    {"High Beams",135,6,12,20,47,{5,0,7,9},{2,3,4,5},0x4545,0x0515,0x5151,{4,3,2,4,1,3},{100,103,102,19},3},
    {"Wet Plaster",81,5,14,28,43,{0,8,10,5},{1,3,2,4},0x1021,0x0415,0x0541,{1,2,3,0,2,1},{104,106,105,107},5},
    {"Soda Light",118,19,5,11,50,{0,4,7,5},{2,5,6,3},0x2115,0x4551,0x1509,{2,1,4,3,0,3},{109,110,108,173},0},
    {"Satin Wire",102,13,17,26,48,{0,5,2,9},{3,7,5,1},0x1251,0x2289,0x4841,{3,4,1,0,2,3},{114,112,113,176},1},
    {"Arc Flash",151,4,33,197,44,{0,7,3,1},{0,0,1,4},0x9249,0x5255,0x5551,{1,3,0,1,4,2},{117,119,116,118},2},
    {"Milk Teeth",87,16,10,22,46,{0,2,5,9},{4,5,3,1},0x0825,0x0249,0x0511,{2,4,1,3,2,4},{122,121,120,11},1},
    {"North Pier",99,26,18,17,47,{0,10,3,5},{1,6,3,2},0x2481,0x2155,0x4185,{1,3,4,0,2,3},{126,195,124,125},3},
    {"Oxide Sun",64,0,26,30,42,{0,1,0,7},{0,4,6,0},0x0401,0x0105,0x0041,{0,1,2,4,2,3},{128,131,129,130},5},
    {"Comet Tail",95,29,22,135,49,{0,5,7,0},{4,2,6,7},0x2491,0x5249,0x1141,{2,1,4,1,0,3},{134,133,132,178},6},
    {"Silver Rush",129,9,25,199,46,{0,6,8,3},{1,0,3,4},0x4855,0x4513,0x4935,{3,0,4,2,1,4},{136,138,137,139},2},
    {"Red Balcony",114,24,19,166,48,{0,9,5,10},{7,1,2,4},0x1509,0x5551,0x4415,{2,4,3,1,3,0},{140,142,141,179},3},
    {"Sleep Map",55,0,11,14,51,{0,4,2,5},{3,1,5,2},0x1001,0x0205,0x0100,{4,1,3,2,0,1},{145,144,146,147},7},
    {"Heat Snow",161,1,29,8,45,{0,3,8,5},{1,2,3,6},0x5295,0xdddd,0x5555,{1,4,3,2,3,0},{150,186,148,149},4},
    {"Citrus Cut",122,28,1,128,50,{0,7,9,2},{2,4,1,5},0x1905,0x2551,0x2545,{2,1,3,4,2,3},{153,152,154,3},0},
    {"Blue Engine",89,10,30,27,43,{0,10,5,8},{0,2,6,3},0x1209,0x1491,0x4901,{1,0,3,2,4,1},{158,159,157,156},5}
};
typedef char one_per_sleeve[sizeof scores/sizeof *scores==FAMILIES?1:-1];
// Full-band settings in sleeve order. Cue mutes still shape the form.
static const SongMix demoMix[]={
    // lead chd gtr bass fog kit    FX Hall
    {{ 25, 45, 93, 51, 18, 68}, 81, 45}, // Sky Ferry
    {{ 82, 72, 98, 79, 37, 91}, 74, 51}, // Still Tides
    {{ 40, 30, 34, 59, 14, 62}, 76, 31}, // Die Press
    {{ 49, 56, 95, 78, 28, 72}, 89, 42}, // Violet Jam
    {{ 31, 32, 27, 51, 14, 70}, 72, 40}, // Kiln Dust
    {{ 31, 32, 37, 53, 10, 82}, 76, 43}, // Ash Mattress
    {{ 58, 54, 64, 79, 27, 58}, 86, 39}, // Water Taxi
    {{ 59, 39, 56, 56, 20, 75}, 88, 46}, // Peach Vox
    {{ 91, 82, 84,100, 31, 85}, 76, 49}, // Frost Lace
    {{ 47, 59, 34, 49, 22, 71}, 75, 35}, // Bad Splice
    {{ 26, 19, 22, 47,  8, 81}, 59, 35}, // Bleach Bus
    {{ 38, 62, 71, 96, 40, 90}, 86, 49}, // Porch Light
    {{ 53, 54, 95, 55, 28, 72}, 85, 44}, // Glass Lift
    {{ 34, 28, 31, 52, 15, 56}, 73, 37}, // Underpass
    {{ 43, 35, 35, 62, 19, 77}, 74, 36}, // Pocket Lab
    {{ 65, 74, 90, 82, 36, 97}, 81, 51}, // Faint Line
    {{ 79, 97, 94, 75, 33, 73}, 80, 44}, // Sea Loom
    {{ 75, 92, 99, 52, 43, 69}, 75, 42}, // High Beams
    {{ 54, 48, 41, 50, 20, 78}, 76, 45}, // Wet Plaster
    {{ 51, 56, 92, 94, 23, 76}, 84, 39}, // Soda Light
    {{ 82, 66, 94, 90, 35, 78}, 83, 48}, // Satin Wire
    {{ 24, 21, 35, 59, 13, 69}, 65, 30}, // Arc Flash
    {{ 98, 96, 98, 77, 45, 98}, 74, 48}, // Milk Teeth
    {{ 84, 88, 84, 78, 27, 74}, 83, 46}, // North Pier
    {{ 45, 25, 55, 89, 15, 75}, 74, 46}, // Oxide Sun
    {{ 77, 67, 96, 76, 39, 78}, 81, 46}, // Comet Tail
    {{ 41, 38, 54, 66, 16, 57}, 75, 33}, // Silver Rush
    {{ 60, 44, 96, 50, 30, 68}, 83, 39}, // Red Balcony
    {{ 99, 95, 98, 98, 54, 97}, 59, 52}, // Sleep Map
    {{ 64, 76, 49, 62, 17, 66}, 85, 38}, // Heat Snow
    {{ 45, 41, 74, 51, 25, 71}, 79, 43}, // Citrus Cut
    {{ 41, 29, 31, 73, 16, 70}, 72, 43}  // Blue Engine
};
typedef char mix_per_demo[sizeof demoMix/sizeof *demoMix==FAMILIES?1:-1];
const char *demo_title(int i){return scores[i].title;}
int demo_bpm(int i){return scores[i].tempo;}

void demo_song(Tape *t,int index){
    const Score *p=&scores[index];
    const Family *fam=&families[index];
    // Per-form exposed intro, first verse, break and exit. Bits mute parts.
    static const uint8_t mute[][4]={{29,17,38,41},{45,8,44,45},{19,2,7,19},{25,16,37,42},
        {27,1,14,11},{11,1,37,43},{22,2,15,54},{42,36,47,46}};
    static const uint8_t order[]={0,1,2,3,4,5,6,7,4,5,2,0};
    factory_base(t,0);t->bpm=p->tempo;t->swing=p->swing;t->shared=fam->fx;
    t->room=index==7?ABYSS:2;
    t->loop=0;t->count=12;song_mix(t,&demoMix[index]);
    t->attack[0]=4;t->attack[2]=2;t->attack[1]=p->form==1?35:6;
    t->release[0]=p->form==2?9:30;t->release[1]=p->form==7?69:32;
    // Let the sparse parts ring between hits instead of driving their faders
    // into the ceiling. Keep the faster arrangements clear of bass overlaps.
    t->release[3]=p->form==7?36:p->form==1?23:14;
    if(p->form==7){t->release[0]=53;t->release[2]=61;}
    int extra=extra_side(index);
    if(extra>=0){
        const Rig *r=&rigs[4*extra];t->shared=r->board;t->room=r->room;
        t->rate=r->rate;t->gate=r->gate;t->echo=r->echo;t->regen=r->regen;
    }
    // Replace the ambience in the existing board, respecting its routing.
    if(index==12){t->room=PRISM;t->shared.wet[BLOOM]=29;} // Glass Lift
    if(index==16){t->room=MIST;t->shared.wet[BLOOM]=40;}  // Sea Loom
    for(int k=0;k<8;k++){
        Scene *s=&t->reel[k];*s=(Scene){0};
        int chord=k%4,r=p->root+p->changes[chord];
        s->root=r;s->shape=p->quality[chord];s->kit=p->kit;
        pattern(s,p->beat);
        for(int j=0;j<TRACKS;j++)s->length[j]=16;
        for(int j=0;j<4;j++){s->patch[j]=p->players[j];s->macro[j]=fam->macro[j];}
        s->patch[4]=196+p->form;
        const int *voicing=harmony[s->shape];
        s->seq[1][0]=(Event){r,16};
        s->seq[4][0]=(Event){p->root,16};
        int phrase=0,strum=0,low=0;
        for(int i=0;i<16;i++){
            unsigned bit=1u<<i;
            if(p->lead&bit){
                int degree=p->motif[(phrase++ + chord + (k>=4?2:0))%6];
                int pitch=r+12+(degree==4?12:voicing[degree]);
                s->seq[0][i]=(Event){pitch,p->form==7?9:(k>=4?3:5)};
            }
            if(p->strings&bit){
                int interval=voicing[(strum++ + (k>=4))%4];
                s->seq[2][i]=(Event){r+interval,p->form==2?2:5};
            }
            if(p->bass&bit){
                int next=low++%4;
                s->seq[3][i]=(Event){r-12+(next==1?7:next==3?12:0),p->form==5?8:4};
            }
        }
        if(k>=4){
            s->macro[SWELL]=clamp(s->macro[SWELL]+17,0,100);
            s->macro[BURN]=clamp(s->macro[BURN]+11,0,100);
            s->motion[12]=(HAZE<<6)|59;
            punch(s,8,0,9);punch(s,1,11,5);
        }
        if(chord==3){punch(s,6,13,8);punch(s,7,15,11);s->locks[13]=0x16;}
    }
    for(int i=0;i<t->count;i++){
        int m=i==0?mute[p->form][0]:i<3?mute[p->form][1]:i==6?mute[p->form][2]:i==11?mute[p->form][3]:0;
        t->order[i]=(Order){order[i],1,0,m};
    }
}
