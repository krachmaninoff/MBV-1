// SPDX-License-Identifier: GPL-3.0-only
#define INK RGB(18,6,24)
#define MILK RGB(255,244,227)
#define ROSE RGB(255,97,153)
#define PETAL RGB(255,183,199)
#define ICE RGB(117,251,242)
#define SHADOW RGB(69,32,61)
#define SMALL &FONT_XS
#define BOLD &FONT_B
#define MID &FONT_M
#define BIG &FONT_L
static const char *decimal(int v){
    static char buf[12][9]; static unsigned slot;
    char *p=buf[slot++%12]+8;int a=v<0?-v:v;*p=0;
    do{*--p='0'+a%10;}while((a/=10));if(v<0)*--p='-';return p;
}
enum { EDGE=10, RIGHT=240-EDGE, CENTER=120, TOP_H=24 };
// Measure the ink rather than the advance. Barlow has different side bearings
// on e.g. '1', 's' and 'm'. Cache per glyph, independent of the current text.
typedef struct {int16_t left,right,top,bottom;} Bounds;
static Bounds ink_bounds(const felucca_font_t *font,const char *s){
    static Bounds metrics[4][96];
    Bounds *table=metrics[font==SMALL?0:font==BOLD?1:font==MID?2:3];
    int x=0,l=255,r=0,t=64,b=0;
    for(;*s;s++){
        unsigned gi=glyph(font,(unsigned char)*s);
        Bounds *g=table+gi;
        if(!g->bottom){
            int width=font->bw[gi];const uint8_t *data=font->data+font->off[gi];
            g->left=64;g->top=64;g->bottom=-1;
            for(int y=0;y<font->h;y++)for(int k=0;k<width;k++){
                int alpha=data[y*((width+1)/2)+k/2];
                if(!((k&1)?alpha&15:alpha>>4))continue;
                int u=k-font->pad;
                if(u<g->left)g->left=u;
                if(u>=g->right)g->right=u+1;
                if(y<g->top)g->top=y;
                g->bottom=y+1;
            }
        }
        if(g->bottom>0){
            if(x+g->left<l)l=x+g->left;
            if(x+g->right>r)r=x+g->right;
            if(g->top<t)t=g->top;
            if(g->bottom>b)b=g->bottom;
        }
        x+=font->adv[gi];
    }
    return (Bounds){l,r,t,b};
}
static void center_at(int x,int y,const felucca_font_t *f,const char *s,int c){
    Bounds m=ink_bounds(f,s);cv_text(x-(m.left+m.right)/2,y,f,s,c);
}
static void end_at(int x,int y,const felucca_font_t *f,const char *s,int c){
    Bounds m=ink_bounds(f,s);cv_text(x-m.right,y,f,s,c);
}
static void row_label(int anchor,int centerY,int align,const felucca_font_t *font,const char *s,int color){
    Bounds m=ink_bounds(font,s);
    int inset=align<0?m.left:align>0?m.right:(m.left+m.right)/2;
    cv_text(anchor-inset,centerY-(m.top+m.bottom)/2,font,s,color);
}
static void header(int panel){
    int midiIn=deck.midiNote&&deck.clock+1-deck.midiNote<44100;
    const char *state=deck.countIn?"COUNT":deck.rec?"REC":deck.playing?deck.hold?"HOLD":tape.song?"PLAY":"LOOP":midiIn?"MIDI":deck.arpOn&&deck.arpKeys?"ARP":"STOP";
    cv_rect(0,0,240,TOP_H,INK);
    row_label(EDGE,TOP_H/2,-1,BOLD,pages[panel],PETAL);
    row_label(CENTER,TOP_H/2,0,BOLD,state,deck.rec?ROSE:ICE);
    row_label(RIGHT,TOP_H/2,1,BOLD,"bpm",PETAL);
    Bounds m=ink_bounds(BOLD,"bpm");
    row_label(RIGHT-(m.right-m.left)-5,TOP_H/2,1,BOLD,decimal(tape.bpm),MILK);
}
static const char *letter(int i){static const char *const id[]={"A","B","C","D","E","F","G","H"};return id[i];}
static float ease(float v){v=fm_clampf(v,0,1);return v*v*(3-2*v);}
static uint16_t ink_mix(int a,int b,int t){
    int u=256-t;
    return (((a&0xf800)*u+(b&0xf800)*t)>>8&0xf800)|(((a&0x7e0)*u+(b&0x7e0)*t)>>8&0x7e0)|(((a&31)*u+(b&31)*t)>>8);
}
static float follow(float x,float *v,float target,float time){
    float dx=x-target,j=*v+dx*24,fade=fm_expf(-24*time);
    *v=(*v-24*j*time)*fade;return target+(dx+j*time)*fade;
}
static void logotype(int x,int y,int scale,int alpha){
    for(int j=0;j<48;j+=scale)for(int i=0;i<166;i+=scale){
        int a=wordmark[166*j+i]*alpha>>8;if(!a)continue;
        int k=(y+j/scale)*240+x+i/scale;
        cv_px[k]=swap16(ink_mix(swap16(cv_px[k]),MILK,a));
    }
}
static inline int develop_sample(const uint8_t *plate,int x,int y){
    // 8 fractional bits. Blend across columns so that even a slow bend is visible.
    x=clamp(x,0,158*256+255);
    const uint8_t *p=plate+clamp(y>>8,0,159)*160+(x>>8);
    return p[0]+(((p[1]-p[0])*(x&255))>>8);
}
static void film_palette(uint16_t *lut,float light,int base){
    static const uint16_t stock[][5]={
        {INK,RGB(96,6,53),RGB(215,11,83),RGB(255,73,125),RGB(255,195,173)},
        {RGB(2,9,24),RGB(17,42,99),RGB(23,117,166),RGB(45,209,221),RGB(242,255,194)},
        {RGB(26,3,14),RGB(102,17,26),RGB(219,61,23),RGB(254,149,43),RGB(255,244,163)},
        {INK,RGB(47,32,71),RGB(102,70,171),RGB(200,143,237),RGB(250,237,252)}};
    const uint16_t *dye=stock[tape.theme];
    int exposure=clamp((int)(light*256),0,256);
    for(int i=0;i<256;i++){
        int j=i>>6;
        lut[i]=ink_mix(base,ink_mix(dye[j],dye[j+1],(i&63)*4),exposure);
    }
}
static void develop(int h,float light){
    uint32_t now=tape.still?0:plat_ms();
    float phase=(now%32000)*.00019634954f;
    int reel=(now%32000)/6400;
    int a=reel,b=(reel+1)%5;
    float f=ease(((int)(now%6400)-570)/5270.f);
    float flare=desk.heat*.62f,bleed=desk.heat*.31f,focus=1-ease((now-desk.changed)/310.f);
    if(tape.still){flare=bleed=focus=f=0;a=b=0;}
    float swell=4*f*(1-f),wind=fm_sinf(phase*3),bend=fm_sinf(phase*7);
    uint16_t lut[256];film_palette(lut,light+.036f*wind,INK);
    int energy=(int)(swell*188),blend=(int)(f*256);
    int dx=(int)(156-6*wind-18*swell-21*bleed);
    int bx=dx+(int)(31*swell);
    int offset=(int)(256*(1.9f+10*flare+4*swell+1.25f*bend));
    uint32_t grain=tape.still?7:deck.clock/3200;
    int field[240];
    for(int x=0;x<240;x++)field[x]=(int)((410+1000*swell)*fm_sinf(x*.029f+phase*6));
    int center=h==240?120:h==124?74:49;
    for(int y=0;y<h;y++){
        float ripple=fm_sinf(y*.047f+phase*8),wave=fm_sinf(y*.081f-phase*11);
        int tear=(int)(256*(ripple*(2+bleed*7+focus*6)+wave*swell*8+4*bend));
        if((y+(int)(now/7))%79<5)tear+=(int)(flare*5500);
        int u=80*256-120*dx+tear,v=80*256-120*bx+(int)(tear*(1-1.82f*swell));
        int sy=80*256+(y-center)*dx+(int)(1200*wind+800*ripple);
        int ty=80*256+(y-center)*bx+(int)(1200*wind+800*ripple-1000*swell*wave);
        int row=((y/2+(int)(now/81))&127)*128;
        int shade=h==74?82:h==124?clamp((63-y)*4,0,131):0;
        for(int x=0;x<240;x++){
            int l=develop_sample(plates[a],u,sy+field[x]);
            int r=develop_sample(plates[a],u+offset,sy+field[x]);
            if(blend){
                int incoming=develop_sample(plates[b],v,ty+field[x]);
                int echo=develop_sample(plates[b],v+offset,ty+field[x]);
                int p=paper[row+((x/2+(int)(now/122))&127)];
                int reveal=clamp(blend+(((p-128+(incoming-128)/3)*energy)>>7),0,256);
                l+=((incoming-l)*reveal)>>8;r+=((echo-r)*reveal)>>8;
            }
            u+=dx;v+=bx;
            grain=grain*1664525u+1013904223u;
            int noise=(int)(grain>>27)-16;
            int col=(lut[clamp(l+noise,0,255)]&0xf800)|(lut[clamp(r+noise,0,255)]&0x7ff);
            if(shade)col=ink_mix(col,INK,shade);
            cv_px[y*240+x]=swap16(col);
        }
    }
}
// Subpixel radial streaks: share the light between adjacent pixels and
// taper both ends as the cymbal wash spreads out from the title.
static void title_rays(int elapsed){
    if(elapsed<=0||elapsed>=1180)return;
    float t=elapsed/1180.f,travel=ease(t);
    int light=(int)(142*ease(t*5)*(1-ease((t-.38f)/.62f)));
    for(int j=0;j<68;j++){
        float angle=j*2.39996f,cs=fm_cosf(angle),sn=fm_sinf(angle);
        int steep=fm_fabsf(sn)>fm_fabsf(cs);
        float major=steep?sn:cs,minor=steep?cs:sn;
        float end=travel*(110+(j*73)%170)*fm_fabsf(major),start=end*(.23f+.71f*t);
        if(start>=119)continue;
        int slope=(int)(256*minor/fm_fabsf(major)),color=j%3?MILK:ICE;
        for(int i=(int)start;i<119&&i<end;i++){
            int u=CENTER+(major<0?-i:i),v=CENTER*256+i*slope;
            int k=steep?u*240+(v>>8):(v>>8)*240+u;
            int a=light*clamp((int)(32*fm_minf(i-start,end-i)),0,256)>>8;
            int b=a*(v&255)>>8;
            cv_px[k]=swap16(ink_mix(swap16(cv_px[k]),color,a-b));
            k+=steep?1:240;
            cv_px[k]=swap16(ink_mix(swap16(cv_px[k]),color,b));
        }
    }
}
// Dissolve the negatives one scanline at a time. Interpolate vertically
// once per source row and horizontally in 16.16 to avoid one-pixel jumps.
static void title_film(int ms){
    float time=tape.still?1.f:ease(ms/(float)TITLE_SETTLED_MS);
    float drift=1-time,phase=3.6f*time;
    float pulse=0;
    if(!tape.still)for(int i=0;i<CUTS;i++){
        int dt=ms-cuts[i].ms;
        if(dt>=0&&dt<410)pulse+=cuts[i].level*(1.f/127)*ease(dt/75.f)*(1-ease((dt-75)/335.f));
    }
    float reveal=tape.still?1:ease((ms-310)/1510.f);
    float fade=tape.still?1:ease(ms/520.f);
    float exposure=tape.still?.74f:fade*(.83f+.135f*reveal+.135f*pulse);
    uint16_t lut[256];film_palette(lut,exposure,ink_mix(0,INK,(int)(256*fade)));
    float shadeIn=ease((ms-940)/810.f);
    int scale=(int)((150-23*drift)*256);
    int fringe=(int)(65536*(1+drift*2.2f+.6f*pulse));
    uint32_t grain=41;
    for(int y=0;y<240;y++){
        float wave=fm_sinf(y*.039f+phase),billow=fm_sinf(y*.022f-phase);
        int blend=clamp((int)(256*reveal+reveal*(1-reveal)*98*billow),0,256);
        int sy=clamp(80*256+(((y-CENTER)*scale)>>8)+(int)(940*time+650*wave+780*drift*billow),0,159*256-1);
        const uint8_t *petals=plates[1]+(sy>>8)*160,*guitar=plates[0]+(sy>>8)*160;
        int fy=sy&255;uint8_t row[160];
        if(blend==0||blend==256){
            const uint8_t *p=blend?guitar:petals;
            for(int i=0;i<160;i++)row[i]=p[i]+(((p[i+160]-p[i])*fy)>>8);
        }else for(int i=0;i<160;i++){
            int a=petals[i]+(((petals[i+160]-petals[i])*fy)>>8);
            int b=guitar[i]+(((guitar[i+160]-guitar[i])*fy)>>8);
            row[i]=a+(((b-a)*blend)>>8);
        }
        int u=80*65536-CENTER*scale+(int)(65536*((2+drift*3)*wave-4*drift*billow-3*time));
        // Bound both reads once per row, including their right neighbours.
        u=clamp(u,0,159*65536-1-239*scale-fringe);
        int shade=(int)(shadeIn*clamp(151-(y-123)*(y-123)/28,0,151));
        for(int x=0;x<240;x++,u+=scale){
            int i=u>>16,j=(u+fringe)>>16;
            int l=row[i]+(((row[i+1]-row[i])*(u&65535))>>16);
            int r=row[j]+(((row[j+1]-row[j])*((u+fringe)&65535))>>16);
            // Fixed paper grain stays still as the emulsion moves beneath.
            grain=grain*1664525u+1013904223u;
            int noise=(int)(grain>>27)-16;
            int col=(lut[clamp(l+noise,0,255)]&0xf800)|(lut[clamp(r+noise,0,255)]&0x7ff);
            if(shade)col=ink_mix(col,INK,shade);
            cv_px[y*240+x]=swap16(col);
        }
    }
    if(!tape.still)title_rays(ms-(int)(accent.sample*10u/441u));
}
// Override the platform's default title while it initializes the display.
// The opening animation supplies the only wordmark.
void app_splash(void){cv_begin(240,240,0);cv_blit(0,0);}
static void opening(int ms){
    if(ms>TITLE_SETTLED_MS)ms=TITLE_SETTLED_MS;
    title_film(ms);
    int ink=(int)(ease((ms-1100)/780.f)*256);
    if(ink){
        // The visible mark occupies x=2..162, y=2..45 of the original plate.
        logotype(CENTER-82,CENTER-36,1,ink);
        if(ms>1640)row_label(CENTER,CENTER+29,0,SMALL,"v" APP_VERSION,ink_mix(INK,ICE,(int)(256*ease((ms-1640)/520.f))));
    }
}
static int chord_at(int x,int y,const Scene *s,int shift,int color){
    int r=s->root+shift;
    int a=cv_text(x,y,BIG,notes[r%12],color);
    return cv_text(a+1,y+4,BOLD,chordName[s->shape],color);
}
static void chord_pair(const Scene *from,int shift,const Scene *to,int nextShift){
    // Keep the scene letter separate. Centre the entire progression using
    // visible ink, including accidentals and the smaller chord suffixes.
    const Scene *chords[]={from,to};int offsets[]={shift,nextShift};
    int left[2],width[2];
    for(int i=0;i<2;i++){
        const char *root=notes[(chords[i]->root+offsets[i])%12];
        left[i]=ink_bounds(BIG,root).left;
        width[i]=text_w(BIG,root)+1+ink_bounds(BOLD,chordName[chords[i]->shape]).right-left[i];
    }
    Bounds join=ink_bounds(SMALL,"to");
    int gap=13,span=join.right-join.left;
    int x=(44+RIGHT-width[0]-width[1]-span-2*gap)/2;
    chord_at(x-left[0],133,from,shift,MILK);
    x+=width[0]+gap;
    row_label(x,148,-1,SMALL,"to",PETAL);
    chord_at(x+span+gap-left[1],133,to,nextShift,ICE);
}
#ifdef PLAT_WEB
static const char *mapLabels[4];
static int mapValues[4];
#endif
static void strip(float dt,const char *a,const char *b,const char *c,const char *d,int x,int y,int z,int w){
    const char *names[]={a,b,c,d};int values[]={x,y,z,w};
    cv_rect(0,184,240,56,INK);
    for(int i=0;i<4;i++){
        int col=i==0?ICE:i==3?ROSE:PETAL,mid=33+i*58;
        #ifdef PLAT_WEB
        mapLabels[i]=names[i];mapValues[i]=values[i];
        #endif
        float v=fm_clampf(values[i]*.01f,0,1);
        desk.dial[i]=tape.still?v:follow(desk.dial[i],&desk.velocity[i],v,dt);
        row_label(mid,197,0,SMALL,names[i],col);
        row_label(mid,217,0,MID,decimal(values[i]),MILK);
        cv_rect(mid-23,231,46,2,SHADOW);cv_rect(mid-23,231,clamp((int)(desk.dial[i]*46),0,46),2,col);
    }
}
static const char *pitch_name(int pitch){
    static char name[5];const char *n=notes[pitch%12];
    int i=0;while(*n)name[i++]=*n++;
    name[i++]='0'+pitch/12-1;name[i]=0;return name;
}
static void graph(Scene *s,int j){
    static const char *const shortName[]={"KICK","SNAR","HAT","OPEN","RIM","SHAK","TOM1","TOM2","CRSH","RIDE","TAMB","WOOD","CLAP","SUB","BELL","AIR"};
    int first=clamp(desk.lane-2,0,11);
    if(j==DRUMS)for(int k=0;k<5;k++){
        int sel=first+k==desk.lane;
        row_label(EDGE,93+k*14,-1,SMALL,shortName[first+k],sel?ICE:PETAL);
    }
    else for(int i=0;i<4;i++)row_label(EDGE,93+17*i,-1,SMALL,((const char*[]){"C6","C5","C4","C3"})[i],PETAL);
    for(int i=0;i<16;i++){
        int x=47+i*11+(i>>2)*3;
        int step=i+16*desk.bar;
        int active=deck.playing&&step==deck.cursor[j];
        if(active)cv_rect(x-1,74,11,82,RGB(119,28,69));
        if(!(i&3))row_label(x+4,80,0,SMALL,decimal(i+1),MILK);
        if(i==desk.slot){cv_rect(x,155,9,2,ICE);cv_rect(x,86,9,1,ICE);}
        if(step>=s->length[j])continue;
        if(j==DRUMS){
            for(int k=0;k<5;k++){
                int v=hit(s,k+first,step),sel=k+first==desk.lane,y=88+k*14;
                cv_rect(x,y,9,10,v?ink_mix(INK,sel?ICE:ROSE,80+11*v):sel?RGB(46,84,86):SHADOW);
                if(active)cv_rect(x,y,9,2,MILK);
                if(v&&s->locks[step]&&(s->locks[step]&15)==k+first)cv_rect(x+3,y+3,3,4,INK);
            }
        }else{
            for(int k=0;k<4;k++)cv_rect(x,93+k*17,9,1,SHADOW);
            Event e=s->seq[j][step];
            if(e.note){
                int y=clamp(141-(e.note-48)*17/12,88,149);
                cv_rect(x,y,clamp(e.len*11-2,3,RIGHT-x),6,ICE);cv_rect(x,y,2,6,MILK);
            }
        }
    }
    center_at(CENTER,160,SMALL,desk.lock?"SELECT step   SEL back":j==DRUMS?"SELECT step   PRESET lane   SEL hit":"SELECT step   PRESET action",PETAL);
}
static void band_grid(Scene *s,int j){
    // Each row has its own moving cursor and loop end. Dim unused steps
    // rather than displaying ghost copies that cannot be edited in place.
    for(int r=0;r<TRACKS;r++){
        int y=66+r*15,muted=s->mute>>r&1;
        int col=muted?RGB(145,96,123):r==j?ICE:PETAL;
        row_label(EDGE,y+5,-1,SMALL,parts[r],col);
        if(muted)cv_rect(EDGE,y+5,33,1,col);
        if(r==j)cv_rect(4,y,3,11,ICE);
        for(int i=0;i<16;i++){
            int x=51+i*10+4*(i/4),k=i+16*desk.bar;
            if(r==j&&i==desk.slot){cv_rect(x-1,y-2,10,1,MILK);cv_rect(x-1,y+12,10,1,MILK);}
            if(k>=s->length[r]){cv_rect(x,y+5,8,1,SHADOW);continue;}
            int on=0;
            if(r!=DRUMS)on=s->seq[r][k].note;
            else if(r==j)on=hit(s,desk.lane,k);
            else for(int lane=0;lane<16;lane++)on|=hit(s,lane,k);
            cv_rect(x,y,8,11,on?col:r==j?RGB(36,83,86):SHADOW);
            if(deck.playing&&deck.cursor[r]==k)cv_rect(x,y+8,8,3,on?ROSE:MILK);
        }
    }
    row_label(CENTER,167,0,SMALL,"ALGO part  SELECT step  PRESET action",PETAL);
}
static void drum_pads(Scene *s){
    row_label(EDGE,38,-1,BOLD,kits[s->kit].name,MILK);
    row_label(RIGHT,38,1,SMALL,s->mute>>DRUMS&1?"SEL unmute":"White 1-16",ICE);
    for(int i=0;i<16;i++){
        int x=EDGE+56*(i%4),y=53+26*(i/4);
        int hot=deck.impact[i]&&deck.clock+1-deck.impact[i]<5200;
        cv_rect(x,y,52,23,hot?ICE:SHADOW);
        if(i==desk.lane)cv_rect(x,y+21,52,2,ROSE);
        row_label(x+26,y+11,0,SMALL,pads[i],hot?INK:MILK);
    }
    row_label(CENTER,167,0,SMALL,"SEQ grid   ENV x4 reverb   LFO film",PETAL);
}
static void take_status(Scene *s,int j){
    int count=deck.countIn;
    cv_rect(0,184,240,56,INK);
    row_label(EDGE,199,-1,BOLD,parts[j],ICE);
    if(count){
        row_label(CENTER,199,0,BOLD,"start in",PETAL);
        row_label(RIGHT,199,1,MID,decimal(count),MILK);
    }else{
        row_label(CENTER,199,0,SMALL,deck.rec?"writing":"take ready",ROSE);
        end_at(RIGHT,189,SMALL,"steps",PETAL);
        end_at(RIGHT-31,189,BOLD,decimal(s->length[j]),MILK);
        if(deck.rec)cv_rect(EDGE,210,clamp(deck.recorded*220/s->length[j],0,220),2,ROSE);
    }
    row_label(CENTER,225,0,SMALL,count?"Wait for REC   SEL cancel":deck.rec?"REC finish   SEL undo":"SEL undo   REC overdub",MILK);
}
static void disc(int x,int y,int r,int col){
    for(int k=-r;k<=r;k++){
        int w=0;while((w+1)*(w+1)+k*k<=r*r)w++;
        cv_rect(x-w,y+k,2*w+1,1,col);
    }
}
// Stroke a patch lead in three passes. The shaded edges follow both steep
// bends and horizontal runs. Draw the highlight last, across all joints.
static void cord(int x0,int y0,int x1,int y1,int col,int pass){
    int dx=x1-x0,dy=y1-y0;
    int upright=dy*dy>dx*dx;
    int shade=pass==0?ink_mix(INK,col,95):pass==1?col:MILK;
    int width=pass==0?2:pass==1?1:0;
    for(int k=-width;k<=width;k++){
        int x=upright?k:0,y=upright?0:k;
        cv_line(x0+x,y0+y,x1+x,y1+y,shade);
    }
    disc(x0,y0,width,shade);disc(x1,y1,width,shade);
}
static void knob(int x,int y,int r,float position){
    disc(x,y+1,r,SHADOW);disc(x,y,r,INK);disc(x,y,r-2,RGB(82,68,83));
    float a=position*4.8f-2.4f;
    cv_line(x,y,x+(int)((r-1)*fm_sinf(a)),y-(int)((r-1)*fm_cosf(a)),MILK);
}
static void enclosure(int x,int y,int type,int wet,int off,int on,float pulse){
    int id=type<BLOOM?type:BLOOM;
    static const int colours[]={RGB(251,127,162),RGB(255,154,80),ICE,RGB(194,161,250),RGB(255,225,129),RGB(255,103,158)};
    static const char *const marks[]={"REV","FZ","CH","TR","ECO","BLM"};
    int c=off?RGB(140,106,135):colours[id],dark=ink_mix(INK,c,125),shine=ink_mix(c,MILK,135);
    if(on){cv_rect(x-2,y-2,34,65,MILK);cv_rect(x-1,y-1,32,63,INK);}
    cv_rect(x+2,y,26,61,dark);cv_rect(x,y+2,30,57,dark);
    cv_rect(x+1,y+1,28,56,c);cv_rect(x+2,y+1,26,1,shine);cv_rect(x+1,y+3,1,51,shine);
    for(int k=0;k<2;k++){
        cv_rect(x-2+31*k,y+31,3,7,MILK);cv_rect(x-2+31*k,y+33,3,2,SHADOW);
        for(int b=0;b<2;b++)cv_rect(x+3+k*22,y+3+b*50,2,2,dark);
    }
    if(id==DRIVE||id==GATE){knob(x+15,y+10,7,wet*.01f);}
    else{
        cv_rect(x+3,y+5,24,12,dark);knob(x+9,y+10,5,wet*.01f);
        knob(x+21,y+10,5,(id==REVERSE?tape.reverse:id==DELAY?tape.regen:id==CHORUS?64:42)*.01f);
    }
    static const char *const verbs[]={"40","42","45","46","47","49","FOC","STR","ABY"};
    row_label(x+15,y+24,0,SMALL,id==BLOOM?verbs[type-BLOOM]:marks[id],INK);
    // Screen-printed, individual faceplates: backwards ramps, lightning,
    // double waves, shutter, tape reels, rising sun.
    if(id==REVERSE)for(int i=0;i<3;i++){
        int a=x+5+7*i;cv_line(a,y+35,a+5,y+31,INK);cv_line(a,y+35,a+5,y+39,INK);
    }else if(id==DRIVE){
        for(int i=-1;i<=1;i++){cv_line(x+19+i,y+30,x+11+i,y+35,INK);cv_line(x+11+i,y+35,x+18+i,y+35,INK);cv_line(x+18+i,y+35,x+10+i,y+40,INK);}
    }else if(id==CHORUS){
        for(int i=4;i<26;i++)for(int k=0;k<2;k++)cv_pset(x+i,y+33+k*4+(int)(2.4f*fm_sinf(.52f*i+pulse)),INK);
    }else if(id==GATE){
        for(int i=0;i<7;i++)cv_rect(x+5+i*3,y+31+(i&1)*3,2,7,INK);
    }else if(id==DELAY){
        cv_rect(x+4,y+30,22,10,INK);
        for(int i=0;i<2;i++){disc(x+10+10*i,y+35,3,shine);disc(x+10+10*i,y+35,1,INK);}
    }else for(int r=4;r<=10;r+=3)for(int k=0;k<28;k++){
        float a=k*.116f;cv_pset(x+15+(int)(r*fm_cosf(a)),y+40-(int)(r*fm_sinf(a)),INK);
    }
    if(id==REVERSE||id==DELAY){
        cv_rect(x+4,y+42,22,13,INK);for(int i=0;i<3;i++)cv_rect(x+6,y+44+i*4,18,2,SHADOW);
    }else{
        disc(x+15,y+48,6,dark);disc(x+15,y+47,5,INK);disc(x+15,y+47,4,MILK);disc(x+15,y+48,3,RGB(157,153,167));cv_rect(x+13,y+45,4,1,MILK);
    }
    disc(x+24,y+44,3,INK);disc(x+24,y+44,2,off?SHADOW:ICE);if(!off)cv_pset(x+24,y+43,MILK);
}
static inline const char *pedal_label(int type){
    return type<BLOOM?fxName[type]:type==BLOOM+SOFT_FOCUS?"Soft Focus":type==BLOOM+ABYSS?"Abyss":roomName[type-BLOOM];
}
static void pedalboard(float dt,int sc){
    Board *b=board_at(sc);int sel=b->path[desk.fx];
    cv_rect(0,24,240,158,INK);
    row_label(EDGE,34,-1,BOLD,tape.local>>sc&1?"local":"all",PETAL);
    row_label(CENTER,34,0,BOLD,((const char*[]){"series","1 + 5","2 + 4","3 + 3","4 + 2","5 + 1"})[b->split],ICE);
    int type=pedal_type(sc,sel);
    row_label(RIGHT,34,1,BOLD,desk.page==SPACE?roomName[type>=BLOOM?type-BLOOM:tape.room]:decimal(desk.fx+1),PETAL);
    const char *label=pedal_label(type);
    row_label(EDGE,53,-1,BOLD,label,MILK);
    row_label(RIGHT,53,1,SMALL,desk.page==SPACE?"FX back":desk.command?rackCmd[desk.command]:(b->bypass>>sel&1)||!b->wet[sel]?"BYPASS  /  SEL on":"ON  /  SEL bypass",ICE);
    int px[6],py[6];
    for(int i=0;i<6;i++){
        int id=b->path[i];float x=EDGE+38*i,y=id==sel?66:71;
        desk.cx[id]=tape.still?x:follow(desk.cx[id],&desk.vx[id],x,dt);
        desk.cy[id]=tape.still?y:follow(desk.cy[id],&desk.vy[id],y,dt);
        px[i]=(int)(desk.cx[id]+.5f);py[i]=(int)(desk.cy[id]+.5f);
    }
    // Patch leads spring between the actual slots. A split has no lead across its seam.
    float clock=tape.still?0:(plat_ms()%4000)*.001570796f;
    for(int pass=0;pass<3;pass++)for(int i=0;i<5;i++){
        int x0=px[i]+30,y0=py[i]+34,x1=px[i+1],y1=py[i+1]+34;
        int col=b->split&&i>=b->split?ICE:ROSE;
        if(i+1==b->split){cv_rect(x0+3,68,2,65,SHADOW);continue;}
        {
            int sx=x0,sy=y0;
            for(int k=1;k<=12;k++){
                float t=k/12.f;
                int xx=x0+(int)((x1-x0)*t),yy=y0+(int)((y1-y0)*t+4*t*(1-t)*(24+3*fm_sinf(clock*2+i)));
                cord(sx,sy,xx,yy,col,pass);sx=xx;sy=yy;
            }
        }
    }
    for(int pass=0;pass<=6;pass++){
        if(pass==desk.fx)continue;
        int i=pass==6?desk.fx:pass,id=b->path[i],x=px[i],y=py[i],on=id==sel;
        int off=(b->bypass>>id&1)||!b->wet[id];
        enclosure(x,y,pedal_type(sc,id),b->wet[id],off,on,clock);
        int centre=25+i*38;
        row_label(centre,143,0,SMALL,off?"off":decimal(b->wet[id]),on?MILK:PETAL);
        int line=b->split&&i>=b->split?ICE:ROSE;
        cv_rect(centre-15,153,30,2,line);
        cv_line(centre+11,151,centre+15,153,line);cv_line(centre+11,156,centre+15,154,line);
    }
    center_at(CENTER,160,SMALL,desk.page==RACK?"SELECT slot  PRESET type  ALGO + SEL":"FX board    PRESET room",PETAL);
    if(desk.page==RACK)strip(dt,"wet","move","rise","mix",b->wet[sel],desk.fx+1,tape.reverse,tape.mix);
    else strip(dt,"rate","chop","time","regen",tape.rate+1,tape.gate,tape.echo+1,tape.regen);
}
static void band_shortcuts(void){
    static const char *const keys[]={"LFO","SEQ","EDIT","SAVE"};
    static const char *const actions[]={"drums","band","cues","songs"};
    for(int i=0;i<4;i++){
        int x=33+58*i;
        cv_rect(x-18,105,36,14,ICE);
        cv_rect(x-19,106,38,12,ICE);
        row_label(x,112,0,SMALL,keys[i],INK);
        row_label(x,126,0,SMALL,actions[i],MILK);
    }
}
static const char *project_name(int id){
    static const char *const titles[]={"Tape A","Tape B","Tape C","Tape D","Factory A","Factory B","Factory C","Factory D",
        "Blank A","Blank B","Blank C","Blank D"};
    return id<DEMO_ID?titles[id]:demo_title(id-DEMO_ID);
}
static void song_page(float dt){
    int selected=desk.order,now=deck.pos,q=deck.cue,live=deck.queue;
    Order o=tape.order[selected];
    row_label(EDGE,37,-1,BOLD,project_name(desk.project),MILK);
    row_label(RIGHT,37,1,SMALL,desk.cueEdit?"EDIT browse":"EDIT change",ICE);
    cv_rect(0,51,240,26,INK);
    row_label(EDGE,64,-1,SMALL,tape.song?(deck.playing?"NOW":"READY"):"LOOP",PETAL);
    row_label(63,64,0,BOLD,tape.song?decimal(now+1):letter(deck.scene),MILK);
    row_label(87,64,-1,SMALL,"PICK",PETAL);row_label(129,64,0,BOLD,decimal(selected+1),ROSE);
    row_label(157,64,-1,SMALL,"NEXT",PETAL);
    row_label(RIGHT,64,1,BOLD,q>=0?decimal(q+1):live>=0?letter(live):"--",ICE);
    for(int i=0;i<8;i++){
        int x=EDGE+28*i,n=desk.cueEdit?i:8*(selected/8)+i;
        if(!desk.cueEdit&&n>=tape.count){cv_rect(x,81,24,36,SHADOW);continue;}
        int picked=desk.cueEdit?o.scene==i:n==selected;
        cv_rect(x,81,24,36,picked?ROSE:SHADOW);
        if(desk.cueEdit)row_label(x+12,99,0,MID,letter(i),picked?INK:MILK);
        else{
            row_label(x+12,90,0,SMALL,decimal(n+1),picked?INK:PETAL);
            row_label(x+12,106,0,BOLD,letter(tape.order[n].scene),picked?INK:MILK);
            if(n==now&&tape.song)cv_rect(x,119,24,2,MILK);
            if(n==q)cv_rect(x,122,24,2,ICE);
        }
    }
    if(desk.cueEdit){
        for(int i=0;i<TRACKS;i++)row_label(25+38*i,133,0,SMALL,((const char*[]){"lead","chd","gtr","bass","fog","kit"})[i],o.mute>>i&1?SHADOW:PETAL);
        row_label(CENTER,150,0,SMALL,"PRESET action   ALGO part",MILK);
        strip(dt,"scene","bars","shift","cues",o.scene+1,o.bars,o.shift,tape.count);
    }else{
        row_label(CENTER,141,0,SMALL,"SELECT cue   OCT page",MILK);
        strip(dt,"scene","bars","shift","cues",o.scene+1,o.bars,o.shift,tape.count);
        cv_rect(EDGE,204,46,26,INK);row_label(33,217,0,MID,letter(o.scene),ICE);
    }
    if(desk.cueEdit&&desk.command){row_label(EDGE,168,-1,BOLD,"SEL",PETAL);row_label(CENTER,168,0,BOLD,songCmd[desk.command],ICE);}
    else row_label(CENTER,168,0,BOLD,!deck.playing?"SEL ready   PLAY pick":q==selected?"SEL cancel queue":"SEL queue for next bar",ICE);
}
static void library_page(void){
    int demo=desk.action==DEMO_ACTION;
    row_label(EDGE,39,-1,SMALL,"OPEN",PETAL);row_label(49,39,-1,BOLD,project_name(desk.project),MILK);
    row_label(185,39,-1,SMALL,"BOOT",PETAL);row_label(RIGHT,39,1,BOLD,letter(desk.bootSlot),ICE);
    cv_rect(0,56,240,123,INK);
    row_label(EDGE,71,-1,SMALL,desk.switching?"NEXT BAR":"K1 ACTION",PETAL);
    row_label(RIGHT,71,1,BOLD,((const char*[]){"save","load","factory","blank","demo"})[desk.action],ICE);
    if(demo){
        row_label(EDGE,98,-1,MID,demo_title(desk.demo),MILK);row_label(RIGHT,98,1,BOLD,decimal(desk.demo+1),ROSE);
        row_label(EDGE,122,-1,SMALL,"32 songs   SELECT browse",PETAL);
        row_label(RIGHT,122,1,BOLD,decimal(demo_bpm(desk.demo)),ICE);
    }else for(int i=0;i<4;i++){
        int x=EDGE+i*56,sel=i==desk.file;
        cv_rect(x,85,52,44,sel?ROSE:SHADOW);
        row_label(x+26,99,0,BOLD,letter(i),sel?INK:MILK);
        row_label(x+26,118,0,SMALL,desk.action>1?((const char*[]){"110","78","146","94"})[i]:desk.occupied&PRESS(i)?"saved":"empty",sel?INK:PETAL);
    }
    const char *hint=desk.switching?"SEL cancel switch":desk.confirm?(!desk.action?"SEL confirm save":deck.playing?"SEL queue next bar":demo?"SEL load + play":"SEL confirm load"):"SEL choose   HOME exit";
    row_label(CENTER,147,0,BOLD,hint,ICE);
    row_label(CENTER,167,0,SMALL,desk.switching?"Keep playing until the downbeat":desk.action?"Replaces unsaved edits":"Replaces selected slot",PETAL);
    row_label(CENTER,199,0,BOLD,"K1 save / load / demo",MILK);
    row_label(CENTER,223,0,SMALL,"SELECT slot / demo   SEL twice",PETAL);
}
static void print_page(float dt){
    int j=deck.track,sc=deck.scene;Scene *s=tape.reel+sc;
    Order *o=tape.order+deck.pos;
    const char *name=j==DRUMS?kits[s->kit].name:bank[s->patch[j]].name;
    int panel=desk.page;
    if(panel!=RACK&&panel!=SPACE)develop(panel==FILM?240:panel==BAND?102:panel==GRID?63:74,panel==BAND?.93f:panel==FILM?1:.65f);
    if(panel==FILM){logotype(12,205,2,245);return;}
    header(panel);
    if(panel!=BAND&&panel!=RACK&&panel!=SPACE&&panel!=GRID&&panel!=PADS&&panel!=SONG&&panel!=ARCHIVE){
        int y=panel==GRID||panel==VOICE?41:49;
        row_label(EDGE,y,-1,MID,name,MILK);row_label(RIGHT,y,1,BOLD,parts[j],ICE);
    }
    switch(panel){
    case PADS:
        drum_pads(s);strip(dt,"kit","gain","steps","reverb",s->kit+1,tape.gain[DRUMS],s->length[DRUMS],tape.drumRoom);break;
    case ARPEGGIO:{
        static const char *const modes[]={"up","down","bounce","outside"};
        static const char *const rates[]={"1/4","1/8","1/8T","1/16","1/16T","1/32"};
        row_label(EDGE,90,-1,BOLD,deck.arpKeys?"playing keys":"Hold a chord",MILK);
        row_label(RIGHT,90,1,BOLD,deck.arpPitch<0?"keys ready":pitch_name(deck.arpPitch),ICE);
        for(int i=0;i<27;i++){
            int x=13+8*i,held=deck.arpKeys&PRESS(i),now=held&&i==deck.arpIndex;
            int h=now?31:held?22:9;
            cv_rect(x,137-h,6,h,now?ICE:held?ROSE:SHADOW);
        }
        center_at(CENTER,141,SMALL,tape.song?(deck.hold?"SEL  resume song":"SEL  hold song cue"):"Scene loop active",PETAL);
        center_at(CENTER,160,SMALL,"ARP  exit     REC  write notes",MILK);
        strip(dt,"mode","rate","gate %","octaves",deck.arpMode+1,deck.arpRate+1,deck.arpGate,deck.arpSpan);
        cv_rect(EDGE,205,105,24,INK);
        row_label(33,217,0,BOLD,modes[deck.arpMode],ICE);row_label(91,217,0,BOLD,rates[deck.arpRate],MILK);
        break;}
    case CRATES:{
        int id=selected_sound();
        for(int i=0;i<CATEGORIES;i++){
            int x=EDGE+75*(i%3),y=81+26*(i/3),active=desk.category==i;
            cv_rect(x,y,70,23,active?ROSE:SHADOW);
            row_label(x+35,y+11,0,BOLD,crates[i],active?INK:MILK);
        }
        row_label(EDGE,147,-1,BOLD,bank[id].name,ICE);
        row_label(RIGHT,147,1,SMALL,s->patch[j]==id?"SEL  done":"SEL  apply",PETAL);
        center_at(CENTER,160,SMALL,"SELECT type   PRESET sound",MILK);
        strip(dt,"type","sound","attack","tail",desk.category+1,desk.choice+1,tape.attack[j],tape.release[j]);break;}
    case SLEEVES:{
        const Family *fam=&families[desk.family];
        cv_text(10,82,MID,fam->name,MILK);
        int id=sleeve_id(desk.family,desk.variant);
        cv_text(10,112,BOLD,bank[id].name,ICE);
        end_at(RIGHT,112,SMALL,s->patch[j]!=id?"SEL to apply":extra_side(desk.family)<0?"4 voices":"8 voices",PETAL);
        cv_text(10,139,SMALL,"ENV again   instrument banks",PETAL);
        cv_text(10,158,SMALL,id>=EXTENDED?"SEL  +  board and global FX":"SEL  +  match this scene's pedals",MILK);
        strip(dt,"band","voice","tone","gain",desk.family+1,desk.variant+1,tape.tone[j],tape.gain[j]);break;}
    case BAND:{
        logotype(9,32,2,250);
        row_label(RIGHT,44,1,BOLD,name,MILK);
        row_label(RIGHT,62,1,SMALL,parts[j],ICE);
        cv_rect(0,102,240,82,INK);
        if(deck.rec)row_label(CENTER,118,0,BOLD,deck.countIn?"Wait for REC":"Play keys   REC finish",ICE);
        else band_shortcuts();
        cv_rect(EDGE,134,RIGHT-EDGE,1,ROSE);
        cv_rect(EDGE,162,RIGHT-EDGE,1,ROSE);
        row_label(EDGE,148,-1,BIG,letter(sc),ROSE);
        int q=deck.cue,live=deck.queue,next=q>=0?q:(deck.pos+1)%tape.count;
        int songNext=live<0&&(q>=0||(tape.song&&!deck.loopNext));
        int dest=live>=0?live:songNext?tape.order[next].scene:sc;
        chord_pair(s,tape.song?deck.sounding.shift:0,&tape.reel[dest],songNext?tape.order[next].shift:0);
        if(q>=0||live>=0){
            int x=cv_text(EDGE,164,SMALL,live>=0?"next bar   scene":"next bar   cue",ICE);
            cv_text(x+5,164,SMALL,live>=0?letter(live):decimal(q+1),MILK);
        }else if(desk.remember)cv_text(EDGE,164,SMALL,"Stop to remember slot",PETAL);
        else if(!tape.song)cv_text(EDGE,164,SMALL,"loop   EDIT + SEL song",PETAL);
        else{
            cv_text(EDGE,164,SMALL,"cue",PETAL);
            cv_text(48,164,SMALL,decimal(deck.pos+1),MILK);
            cv_text(88,164,SMALL,!o->bars||deck.hold?"hold":"bar",PETAL);
            if(o->bars&&!deck.hold){int c=cv_text(116,164,SMALL,decimal(deck.repeat+1),MILK);cv_text(c,164,SMALL," /",PETAL);cv_text(c+11,164,SMALL,decimal(o->bars),MILK);}
        }
        for(int i=0;i<6;i++){
            int h=clamp(2+(int)(deck.meter[i]*18),2,11);
            cv_rect(179+i*9,177-h,6,h,i==j?ICE:ROSE);
        }
        strip(dt,"haze","glide","bloom","burn",s->macro[0],s->macro[1],s->macro[2],s->macro[3]);break;}
    case SONG:song_page(dt);break;
    case LIVE:{
        int active=sc,mute=s->mute;
        for(int i=0;i<8;i++){
            int x=EDGE+i*28;cv_rect(x,81,24,32,active==i?ROSE:SHADOW);
            row_label(x+12,97,0,MID,letter(i),active==i?INK:MILK);
            if(i==deck.queue)cv_rect(x,114,24,2,ICE);
            if(i==desk.scenePick)cv_rect(x,78,24,2,MILK);
        }
        for(int i=0;i<6;i++){
            int col=mute>>i&1?SHADOW:i==j?ICE:PETAL;
            row_label(25+i*38,129,0,SMALL,((const char*[]){"lead","chd","gtr","bass","fog","kit"})[i],col);
            cv_rect(EDGE+i*38,140,30,2,col);
        }
        chord_at(10,148,s,tape.song?deck.sounding.shift:0,MILK);
        row_label(RIGHT,152,1,SMALL,"SELECT scene  PRESET action",PETAL);
        row_label(166,169,0,SMALL,"SEL",MILK);
        row_label(RIGHT,169,1,SMALL,!desk.command&&desk.scenePick==deck.queue?"cancel":desk.command==2&&deck.fill?"fill off":desk.command==5&&deck.latch?"unlatch":liveCmd[desk.command],ICE);
        strip(dt,"haze","glide","bloom","burn",s->macro[0],s->macro[1],s->macro[2],s->macro[3]);break;}
    case GRID:{
        int n=desk.bar*16+desk.slot,lock=s->locks[n],m=s->motion[n];
        int patternNo=desk.stagedBeat?desk.proposed:s->beat;
        int beat=patternNo<128?patternNo%32:patternNo>=192?64+patternNo-192:32+patternNo%32;
        row_label(EDGE,35,-1,BOLD,desk.lock?"Step lock":parts[j],MILK);
        row_label(RIGHT,35,1,BOLD,j==DRUMS?pads[desk.lane]:name,ICE);
        if(!desk.detail)cv_rect(0,45,240,18,INK);
        int end=cv_text(EDGE,46,SMALL,"OCT bar",PETAL);cv_text(end+4,46,SMALL,decimal(desk.bar+1),MILK);
        end=cv_text(76,46,SMALL,"step",PETAL);cv_text(end+5,46,SMALL,decimal(n+1),MILK);
        end=cv_text(139,46,SMALL,"SEL",PETAL);cv_text(end+5,46,SMALL,desk.lock?"back":gridCmd[desk.command],ICE);
        if(desk.detail)graph(s,j);else band_grid(s,j);
        if(desk.stagedBeat){
            cv_rect(6,84,228,93,ROSE);cv_rect(7,85,226,91,INK);
            center_at(CENTER,89,SMALL,"Replace drum pattern?",PETAL);
            center_at(CENTER,108,MID,beats[beat],MILK);
            center_at(CENTER,133,SMALL,((const char*[]){"core","dub","sticks","fill","cut","roll","industrial"})[patternNo/32],PETAL);
            center_at(CENTER,151,BOLD,"SEQ apply    SEL cancel",ICE);
        }
        if(desk.lock){
            if((lock&15)!=desk.lane)lock=0;
            strip(dt,"roll","odds",((const char*[]){"haze","glide","bloom","burn"})[m>>6],"lock",1+((lock>>4)&3),100-(lock>>6)*25,1+(m>>6),m&63);
        }else{
            int pitch=desk.pitch,gate=j==DRUMS?desk.vel:desk.len;
            if(n<s->length[j]){
                if(j==DRUMS){int v=hit(s,desk.lane,n);if(v)gate=v;}
                else if(s->seq[j][n].note){pitch=s->seq[j][n].note;gate=s->seq[j][n].len;}
            }
            strip(dt,j==DRUMS?"beat":"note",j==DRUMS?"hit":"gate","steps","swing",j==DRUMS?patternNo+1:pitch,gate,s->length[j],tape.swing);
            if(j!=DRUMS){cv_rect(10,205,46,24,INK);row_label(33,217,0,MID,pitch_name(pitch),MILK);}
        }
        break;}
    case RACK:case SPACE:
        pedalboard(dt,sc);break;
    case MIX:case VOICE:
        if(panel==MIX){
            for(int i=0;i<6;i++){
                int x=EDGE+i*38,height=clamp((int)(deck.meter[i]*55),0,60);cv_rect(x,85,30,60,SHADOW);
                cv_rect(x,145-height,30,height,i==j?ICE:ROSE);
                row_label(x+15,158,0,BOLD,s->mute>>i&1?"X":decimal(tape.gain[i]),i==j?ICE:MILK);
            }
            strip(dt,"gain","drum fx","usb","mix",tape.gain[j],tape.drumSend,tape.input,tape.mix);
        }else{
            if(j==DRUMS&&desk.layer==3){
                cv_text(EDGE,56,SMALL,"drum reverb",ICE);
                end_at(RIGHT,56,SMALL,"4 / 4",PETAL);
                center_at(CENTER,91,MID,drumSpaces[tape.drumSpace],MILK);
                for(int i=0;i<55;i++){
                    int height=(int)(34*fm_expf(-i*4.f/(22+tape.drumDecay))*(.74f+.22f*fm_sinf(i*2.7f)));
                    cv_rect(11+4*i,153-height,2,height,i*100<55*tape.drumTone?ICE:ROSE);
                }
                row_label(CENTER,168,0,SMALL,"All pads    /    ENV tune",PETAL);
                strip(dt,"type","decay","tone","mix",tape.drumSpace+1,tape.drumDecay,tape.drumTone,tape.drumRoom);
                break;
            }else if(j==DRUMS){
                const Pad *p=&tape.pad[desk.lane];
                cv_text(EDGE,56,SMALL,pads[desk.lane],MILK);
                center_at(CENTER,56,SMALL,((const char*[]){"tune","shell","channel"})[desk.layer],ICE);
                const char *model=modelName[pad_model(s->kit,desk.lane,p->model)];
                end_at(RIGHT,56,SMALL,model,PETAL);
                if(!p->model)end_at(RIGHT-text_w(SMALL,model)-4,56,SMALL,"auto",PETAL);
            }else{
                cv_text(EDGE,56,SMALL,desk.layer?"shape / scene":"envelope",ICE);
                end_at(RIGHT,56,SMALL,desk.layer?"2 / 2":"1 / 2",PETAL);
            }
            for(int k=0;k<6;k++)for(int x=9;x<231;x++){
                float phase=tape.still?0:plat_ms()*.006f;
                int y=95+13*k+(int)(fm_sinf(x*.0142f)*(4+deck.meter[j]*25)*fm_sinf(x*.043f+k+phase));
                cv_pset(x,y,k==2?ICE:ROSE);
            }
            if(j==DRUMS&&desk.layer){
                const Pad *p=&tape.pad[desk.lane];
                if(desk.layer==1)strip(dt,"model","wire","snap","grit",p->model,p->noise,p->snap,p->grit);
                else strip(dt,"level","tone","pan","send",p->level,p->colour,p->pan,p->send);
            }else if(j==DRUMS)strip(dt,"lane","tune","decay","gain",desk.lane+1,tape.drumTune[desk.lane],tape.decay[desk.lane],tape.gain[j]);
            else if(desk.layer){
                const Shape *p=&tape.shape[sc][j];
                strip(dt,"colour","air","drift","edge",p->colour+50,p->air+50,p->drift+50,p->edge+50);
            }
            else strip(dt,"attack","tail","tone","gain",tape.attack[j],tape.release[j],tape.tone[j],tape.gain[j]);
        }break;
    case SETUP:
        row_label(EDGE,89,-1,BOLD,((const char*[]){"loud print","silent print","short print","skip print"})[tape.boot],MILK);
        row_label(RIGHT,89,1,BOLD,((const char*[]){"afterglow","undertow","honeyburn","lilac"})[tape.theme],PETAL);
        row_label(EDGE,110,-1,SMALL,tape.still?"still":"motion",ICE);
        row_label(RIGHT,110,1,SMALL,tape.loop?"song loop":"play once",ICE);
        cv_rect(EDGE,122,220,1,SHADOW);
        {const char *const titles[]={"DSP %","peak %","drops","guard"};
        for(int i=0;i<4;i++)row_label(33+i*58,135,0,SMALL,titles[i],PETAL);
#ifdef PLAT_HOST
        for(int i=0;i<3;i++)row_label(33+i*58,157,0,BOLD,"--",MILK);
#else
        row_label(33,157,0,BOLD,decimal(plat_cpu_pct()),MILK);
        row_label(91,157,0,BOLD,decimal(deck.loadPeak),deck.loadPeak>=90?ROSE:MILK);
        row_label(149,157,0,BOLD,deck.missed>9999?"9999+":decimal(deck.missed),deck.missed?ROSE:MILK);
#endif
        row_label(207,157,0,BOLD,((const char*[]){"full","light","lean","dry"})[deck.guard],deck.guard?ROSE:ICE);}
        strip(dt,"boot","still","ink","loop",tape.boot+1,tape.still,tape.theme+1,tape.loop);break;
    case ARCHIVE:library_page();break;
    }
    if(deck.playing){
        float step=deck.step+fm_clampf((deck.clock-deck.stepStart)/(float)(deck.duration+1),0,1);
        cv_rect(EDGE,181,220,1,SHADOW);cv_rect(EDGE,180,(int)(step*13.75f),2,ROSE);cv_rect(EDGE+(int)(step*13.5625f),179,3,4,ICE);
    }
    if(deck.rec||deck.undo)take_status(s,j);
    if(desk.msg&&(int32_t)(desk.until-plat_ms())>0){cv_rect(0,24,240,50,INK);row_label(CENTER,49,0,BOLD,desk.msg,ICE);}
    if(deck.overload&&deck.clock+1-deck.overload<88200)row_label(80,12,0,SMALL,"DSP",ROSE);
    else if(deck.guard)row_label(80,12,0,SMALL,deck.guard==3?"DRY":"ECO",PETAL);
    else if(deck.limited&&deck.clock+1-deck.limited<11025)row_label(80,12,0,SMALL,"LIM",ROSE);
}
// Lights are a readout of the current page. No key is a panel command.
static void panel_lights(uint32_t impacts,uint32_t now){
    static const uint8_t mode[]={B_HOME,B_HOME,B_SEQ,B_EDIT,B_ENV,B_FX,B_FX,
        B_GLO,B_GLO,B_SAVE,B_LFO,B_ENV,B_ENV,B_ARP,B_LFO};
    int page=desk.page,j=deck.track;
    uint32_t bright=PRESS(mode[page]),guide=0,keys=desk.keys,steps=0;
    if(deck.playing)bright|=deck.rec?PRESS(B_PLAY):LED_PLAY_GREEN;
    else guide|=PRESS(B_PLAY); // The mid layer addresses the primary LED.
    if(deck.rec)bright|=PRESS(B_REC);
    if(desk.switching){
        guide|=PRESS(B_HOME);bright|=PRESS(B_SEL);
    }else if(deck.rec){
        guide|=PRESS(B_SEL);
    }else{
        if(page!=SETUP&&page!=SPACE&&((page!=BAND&&page!=ARPEGGIO)||tape.song))guide|=PRESS(B_SEL);
        if(page==BAND)guide|=PRESS(B_SEQ)|PRESS(B_LFO)|PRESS(B_EDIT)|PRESS(B_SAVE);
        if(page==PADS)guide|=PRESS(B_SEQ)|PRESS(B_ENV);
        if(page==ARCHIVE)guide|=PRESS(B_HOME);
        if(page==LIVE)guide|=PRESS(B_EDIT);
        if((page==BAND||page==PADS||page==GRID||page==ARPEGGIO)&&deck.cue<0&&deck.queue<0)guide|=PRESS(B_REC);
        if(page==GRID||page==RACK||page==SONG){
            int pos=page==GRID?desk.bar:page==RACK?board_at(deck.scene)->split:desk.order;
            int end=page==GRID?3:page==RACK?FXN-1:tape.count-1;
            if(pos>0)guide|=PRESS(B_OCTDN);
            if(pos<end)guide|=PRESS(B_OCTUP);
        }
        if(deck.undo||desk.stagedBeat||desk.lock||
           (desk.confirm&&(page!=GRID||(int32_t)(desk.until-now)>0))||
           (page==SONG&&!desk.command&&deck.cue==desk.order)||
           (page==LIVE&&!desk.command&&deck.queue==desk.scenePick))bright|=PRESS(B_SEL);
    }
    if(page==GRID&&!desk.stagedBeat){
        const Scene *s=&tape.reel[deck.scene];
        int base=desk.bar*16;
        for(int i=0;i<16&&base+i<s->length[j];i++){
            int n=base+i;
            if(j==DRUMS?hit(s,desk.lane,n):s->seq[j][n].note)steps|=PRESS(ivory[i]);
        }
        int cursor=deck.playing?deck.cursor[j]-base:desk.slot;
        if(cursor<0||cursor>=16)bright|=PRESS(cursor<0?B_OCTDN:B_OCTUP);
        else keys|=PRESS(ivory[cursor]);
    }else if(deck.arpOn){
        steps=desk.keys;
        keys=deck.arpPitch<0?0:steps&PRESS(deck.arpIndex);
    }else if(j==DRUMS){
        keys|=impacts;
        if(page==VOICE&&desk.layer<3)steps=PRESS(ivory[desk.lane]);
    }
    guide&=~bright;steps&=~keys;
    // The FM-1 scan adds a steady mid pulse to the low background glow.
    plat_lights(bright,keys,guide,steps,2);
    plat_lights_mid(guide,steps);
}
// Optical dissolve: capture a half-resolution plate only on a cut. Re-cutting
// mid-transition starts at the displayed exposure, not at either endpoint.
// Only the area below the fixed header participates in a page dissolve.
static uint16_t previous[80*72];
void app_frame(void){
    static int last=-1;
    static uint32_t cut;
    app_input_only();uint32_t t=plat_ms();float dt=(t-desk.frame)*.001f;desk.frame=t;
    desk.heat=0;uint32_t lit=0;
    for(int i=0;i<16;i++)if(deck.impact[i]){
        uint32_t age=deck.clock+1-deck.impact[i];
        if(age<4000)lit|=PRESS(ivory[i]);
        if(age<22050)desk.heat=fm_maxf(desk.heat,fm_expf(-(float)age/(i==1?3900:2300)));
    }
    int ms=deck.film*10/441;
    if(ms<FILM_MS){plat_lights(0,0,0,0,0);plat_lights_mid(0,0);}
    else panel_lights(lit,t);
    int current=ms<FILM_MS?-1:desk.page;
    if(current!=last){
        cut=t;last=current;
        for(int y=8;y<80;y++)for(int x=0;x<80;x++)previous[80*(y-8)+x]=swap16(cv_px[y*720+x*3]);
    }
    cv_begin(240,240,INK);
    if(ms<FILM_MS)opening(ms);else print_page(dt);
    if(!tape.still&&ms>=FILM_MS&&t-cut<210){
        for(int y=24;y<240;y++){
            int a=(int)(256*ease(((float)(t-cut)-y*.14f)/166));
            for(int x=0;x<240;x++){
                int k=y*240+x;
                cv_px[k]=swap16(ink_mix(previous[((y-24)/3)*80+x/3],swap16(cv_px[k]),a));
            }
        }
    }
    cv_blit(0,0);
}
