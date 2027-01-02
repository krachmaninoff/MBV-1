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
// on e.g. '1', 's' and 'm'. Use the generator's trimmed glyph boxes.
typedef struct {int16_t left,right,top,bottom;} Bounds;
static Bounds ink_bounds(const felucca_font_t *font,const char *s){
    int x=0,l=255,r=0,t=64,b=0;
    for(;*s;s++){
        unsigned gi=glyph(font,(unsigned char)*s);
        const uint8_t *box=font->data+font->off[gi];
        if(box[2]){
            int left=x-font->pad+box[0];
            if(left<l)l=left;
            if(left+font->bw[gi]>r)r=left+font->bw[gi];
            if(box[1]<t)t=box[1];
            if(box[1]+box[2]>b)b=box[1]+box[2];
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
// Measure only horizontal bearings for running text. Never vertically centre
// individual words: lower-case, accents and descenders must share a pen line.
static int row_pen(int y,const felucca_font_t *font){
    const uint8_t *cap=font->data+font->off['H'-font->first];
    return y-cap[1]-cap[2]/2;
}
static void row_label(int anchor,int centerY,int align,const felucca_font_t *font,const char *s,int color){
    Bounds m=ink_bounds(font,s);
    int inset=align<0?m.left:align>0?m.right:(m.left+m.right)/2;
    cv_text(anchor-inset,row_pen(centerY,font),font,s,color);
}
static void rail(int y,int h){
    cv_rect(0,y,240,h,RGB(34,11,30));cv_rect(EDGE,y,220,1,ROSE);
}
// Encoders have no LED and use quieter, unboxed type.
static const char *const panelKey[NB]={"FX","SEL","ENV","LFO","EDIT","GLO","HOME","SAVE","ARP","SEQ","PLAY","REC","OCT-","OCT+"};
// Measure the entire pair, including the keycap and the visible ink of the
// descriptor. Equal cells are centred about x=120, never a hand-tuned tab.
enum { PAIR_GAP=4, CAP_W=32, DIAL_TOP=154, DIAL_VALUE=179, RAIL=198, ROW=209, FOOT=228 };
static int cell(int i,int n){return EDGE+((2*i+1)*(RIGHT-EDGE)+n)/(2*n);}
static void pair_at(int mid,int y,const char *key,const char *job,int button){
    Bounds a=ink_bounds(SMALL,key),b=ink_bounds(SMALL,job);
    int w=button?CAP_W:a.right-a.left,width=w+PAIR_GAP+b.right-b.left;
    int x=mid-width/2;
    // A negative anchor pins the left edge of an aligned table column.
    if(mid<0)x=-mid;
    if(x<EDGE)x=EDGE;
    if(x+width>RIGHT)x=RIGHT-width;
    if(button){
        cv_rect(x,y-6,w,12,SHADOW);cv_rect(x+1,y-7,w-2,14,SHADOW);
    }
    int pen=row_pen(y,SMALL);
    cv_text(x+(w-a.right-a.left)/2,pen,SMALL,key,button?ICE:PETAL);
    cv_text(x+w+PAIR_GAP-b.left,pen,SMALL,job,MILK);
}
static void button_hint(int mid,int y,int button,const char *job){
    if(panel_available()&PRESS(button))pair_at(mid,y,panelKey[button],job,1);
}
static void hint(int mid,int y,const char *key,const char *job){pair_at(mid,y,key,job,0);}
// Centre the visible table, not a row of imaginary equal-width captions.
// The final column determines the right edge; changes to SEL never push the
// other keys around. Stacked shortcut rows share the wider right caption.
static int table_start(int n,const char *last){
    Bounds m=ink_bounds(SMALL,last);
    int step=n==3?73:110;
    return (240-(n-1)*step-CAP_W-PAIR_GAP-(m.right-m.left))/2;
}
static void pair_buttons(int y,int a,const char *sa,int b,const char *sb){
    int x=table_start(2,desk.page==PADS&&y==ROW?"steps":sb);
    button_hint(-x,y,a,sa);button_hint(-x-110,y,b,sb);
}
static void trio(int y,int a,const char *sa,int b,const char *sb,int c,const char *sc){
    if(!(panel_available()&PRESS(c))){pair_buttons(y,a,sa,b,sb);return;}
    int x=table_start(3,desk.page==BAND&&y==ROW?"steps":sc);
    button_hint(-x,y,a,sa);button_hint(-x-73,y,b,sb);button_hint(-x-146,y,c,sc);
}
static void encoders(int y,const char *a,const char *b,const char *c,const char *d){
    hint(cell(0,2),y,a,b);hint(cell(1,2),y,c,d);
}
static void header(int panel){
    int midiIn=deck.midiNote&&deck.clock+1-deck.midiNote<44100;
    const char *state=deck.countIn?"COUNT":deck.rec?"REC":deck.playing?deck.hold?"HOLD":tape.song?"PLAY":"LOOP":midiIn?"MIDI":deck.arpOn&&deck.arpKeys?"ARP":"STOP";
    cv_rect(0,0,240,TOP_H,INK);
    row_label(EDGE,TOP_H/2,-1,BOLD,panel==BAND?"home":panel==ARCHIVE?"files":pages[panel],PETAL);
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
static void film_palette(uint16_t *lut,float light,int base,int title){
    static const uint16_t stock[][5]={
        {INK,RGB(96,6,53),RGB(215,11,83),RGB(255,73,125),RGB(255,195,173)},
        {RGB(2,9,24),RGB(17,42,99),RGB(23,117,166),RGB(45,209,221),RGB(242,255,194)},
        {RGB(26,3,14),RGB(102,17,26),RGB(219,61,23),RGB(254,149,43),RGB(255,244,163)},
        {INK,RGB(47,32,71),RGB(102,70,171),RGB(200,143,237),RGB(250,237,252)}};
    static const uint16_t crimson[]={RGB(43,0,29),RGB(112,0,42),RGB(202,0,59),RGB(246,15,85),RGB(255,131,160)};
    const uint16_t *dye=title&&!tape.theme?crimson:stock[tape.theme];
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
    uint16_t lut[256];film_palette(lut,light+.036f*wind,INK,0);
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
        int shade=h==74?82:h==102?clamp((84-y)*2,0,90):0;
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
            if(shade&&(h!=102||x>112))col=ink_mix(col,INK,h==102?shade*clamp(x-112,0,64)/64:shade);
            cv_px[y*240+x]=swap16(col);
        }
    }
}
// Small, offset bursts on the four strikes, then the whole fan on the crash.
// Advance from the sample clock, so a slow display frame can't delay a cut.
static void title_rays(int elapsed,int shot){
    int burst=shot==CUTS+1,duration=burst?460:138;
    if(!shot||elapsed<0||elapsed>=duration)return;
    float t=elapsed/(float)duration,travel=1-(1-t)*(1-t)*(1-t);
    int light=(int)((burst?252:158)*(1-ease((t-.22f)/.78f)));
    for(int j=burst?0:shot-1;j<68;j+=burst?1:4){
        float angle=j*2.39996f,cs=fm_cosf(angle),sn=fm_sinf(angle);
        int steep=fm_fabsf(sn)>fm_fabsf(cs);
        float major=steep?sn:cs,minor=steep?cs:sn;
        float reach=burst?18+travel*(110+(j*73)%170):22+travel*(54+shot*16+(j*23)%40);
        float end=reach*fm_fabsf(major),start=end*(.10f+.86f*ease(t));
        if(start>=119)continue;
        int slope=(int)(256*minor/fm_fabsf(major)),color=j%3?MILK:ICE;
        for(int i=(int)start;i<119&&i<end;i++){
            int u=CENTER+(major<0?-i:i),v=CENTER*256+i*slope;
            int k=steep?u*240+(v>>8):(v>>8)*240+u;
            int a=light*clamp((int)(48*fm_minf(i-start,end-i)),0,256)>>8;
            int b=a*(v&255)>>8;
            cv_px[k]=swap16(ink_mix(swap16(cv_px[k]),color,a-b));
            k+=steep?1:240;
            cv_px[k]=swap16(ink_mix(swap16(cv_px[k]),color,b));
        }
    }
}
// Dissolve the negatives one scanline at a time. Interpolate vertically
// once per source row and horizontally in 16.16 to avoid one-pixel jumps.
static void title_film(uint32_t sample,int crash){
    int still=tape.still,ms=still?0:(int)(sample*10/441),shot=0,elapsed=0;
    if(!still){
        if(crash>=0){shot=CUTS+1;elapsed=crash;}
        else for(int i=0;i<CUTS;i++)if(sample>=cuts[i].sample){
            shot=i+1;elapsed=(int)((sample-cuts[i].sample)*10/441);
        }
    }
    // Alternate lenses on each attack. Cut immediately, then ease the camera
    // back, leaving space before the next 167 ms strike.
    static const unsigned lens[]={1,2,4,3,0};
    int final=still||shot>CUTS;
    float punch=shot?1-ease(elapsed/(final?225.f:139.f)):0;
    float phase=ms*.0028f,slow=fm_sinf(phase*.54f),sway=fm_sinf(phase*1.6f);
    float reveal=final?1.f:shot?.20f+.125f*shot-.20f*punch:.12f;
    float fade=still?1:ease(ms/190.f);
    float exposure=still?.9f:fade*((final?.94f:.71f)+.23f*punch+.037f*slow);
    uint16_t lut[256];film_palette(lut,exposure,ink_mix(0,INK,(int)(256*fade)),1);
    float shadeIn=final?1-ease(punch)*.64f:0;
    int scale=(int)((139+5*slow-(final?36:24)*punch)*256);
    int fringe=(int)(65536*(3.7f+1.5f*sway+6*punch));
    // Short, local tracking slips rather than a full-screen flash. Anchor
    // them to the moving emulsion, with quiet intervals between slips.
    int slip=ms%617,band=23+(ms/617*71)%191;
    float skew=still?0:(1-ease(slip/115.f))*(ms/617%2?-8.f:8.f);
    const uint8_t *negative=plates[lens[final?0:shot]];
    uint32_t grain=41u+((unsigned)ms/42)*3191u;
    for(int y=0;y<240;y++){
        float wave=fm_sinf(y*.041f+phase),billow=fm_sinf(y*.026f-phase*.79f);
        float ripple=fm_sinf(y*.107f-phase*2.7f);
        int blend=clamp((int)(256*reveal+reveal*(1-reveal)*98*billow),0,256);
        int sy=clamp(80*256+(((y-CENTER)*scale)>>8)+(int)(680+775*wave+541*slow+317*ripple),0,159*256-1);
        const uint8_t *petals=negative+(sy>>8)*160,*guitar=emulsion+(sy>>8)*160;
        int fy=sy&255;uint8_t row[160];
        if(blend==0||blend==256){
            const uint8_t *p=blend?guitar:petals;
            for(int i=0;i<160;i++)row[i]=p[i]+(((p[i+160]-p[i])*fy)>>8);
        }else for(int i=0;i<160;i++){
            int a=petals[i]+(((petals[i+160]-petals[i])*fy)>>8);
            int b=guitar[i]+(((guitar[i+160]-guitar[i])*fy)>>8);
            row[i]=a+(((b-a)*blend)>>8);
        }
        float shift=(4+2*slow)*wave-3*billow+1.3f*ripple+2*sway-3;
        shift+=punch*((shot&1?7:-7)+4*ripple);
        if(y>=band&&y<band+6)shift+=skew;
        int u=80*65536-CENTER*scale+(int)(65536*shift);
        // Bound both reads once per row, including their right neighbours.
        u=clamp(u,0,159*65536-1-239*scale-fringe);
        int shade=(int)(shadeIn*clamp(98-(y-126)*(y-126)/40,0,98));
        for(int x=0;x<240;x++,u+=scale){
            int i=u>>16,j=(u+fringe)>>16;
            int l=row[i]+(((row[i+1]-row[i])*(u&65535))>>16);
            int r=row[j]+(((row[j+1]-row[j])*((u+fringe)&65535))>>16);
            // Fine, continuously renewed film grain under a stable logo.
            grain=grain*1664525u+1013904223u;
            int noise=(int)(grain>>27)-16;
            int col=(lut[clamp(l+noise,0,255)]&0xf800)|(lut[clamp(r+noise,0,255)]&0x7ff);
            if(shade)col=ink_mix(col,INK,shade);
            cv_px[y*240+x]=swap16(col);
        }
    }
    title_rays(elapsed,shot);
}
// Override the platform's default title while it initializes the display.
// The opening animation supplies the only wordmark.
void app_splash(void){cv_begin(240,240,0);cv_blit(0,0);}
static void opening(uint32_t sample){
    int crash=sample<accent.sample?-1:(int)((sample-accent.sample)*10/441);
    title_film(sample,crash);
    int ink=crash<0?0:tape.still?256:(int)(256*ease((crash+24)/96.f));
    if(ink){
        // A brief overshoot on the accent, then pin the wordmark dead centre.
        int overshoot=tape.still?0:(int)(12*(1-ease(crash/175.f)));
        int w=194+2*overshoot,h=54+2*((overshoot+1)/4);
        int du=194*214/w,dv=54*214/h;
        for(int y=0;y<h;y++){
            int v=256+y*dv;
            const uint8_t *p=wordmark+166*(v>>8);
            for(int x=0,u=256;x<w;x++,u+=du){
                int i=u>>8,frac=u&255;
                int a=p[i]*256+(p[i+1]-p[i])*frac;
                int b=p[i+166]*256+(p[i+167]-p[i+166])*frac;
                int coverage=((a+(((b-a)*(v&255))>>8))*ink)>>16;
                int k=(CENTER-h/2+y)*240+CENTER-w/2+x;
                if(coverage)cv_px[k]=swap16(ink_mix(swap16(cv_px[k]),MILK,coverage));
            }
        }
        if(crash>155){
            Bounds v=ink_bounds(SMALL,"v" APP_VERSION);
            center_at(CENTER,CENTER+36-(v.top+v.bottom)/2,SMALL,"v" APP_VERSION,ink_mix(INK,ICE,(int)(256*ease((crash-155)/140.f))));
        }
    }
}
static const char *root_label(const Scene *s,int shift){
    // The large face stops at ASCII 95. Use enharmonic sharps, not a
    // missing lower-case flat glyph, for the three affected large roots.
    int n=(s->root+shift)%12;
    return n==3?"D#":n==8?"G#":n==10?"A#":notes[n];
}
static int chord_at(int x,int y,const Scene *s,int shift,int color){
    int a=cv_text(x,y,BIG,root_label(s,shift),color);
    return cv_text(a+1,y+4,BOLD,chordName[s->shape],color);
}
static void chord_pair(const Scene *from,int shift,const Scene *to,int nextShift){
    // Keep the scene letter separate. Centre the entire progression using
    // visible ink, including accidentals and the smaller chord suffixes.
    const Scene *chords[]={from,to};int offsets[]={shift,nextShift};
    int left[2],width[2];
    for(int i=0;i<2;i++){
        const char *root=root_label(chords[i],offsets[i]);
        left[i]=ink_bounds(BIG,root).left;
        width[i]=text_w(BIG,root)+1+ink_bounds(BOLD,chordName[chords[i]->shape]).right-left[i];
    }
    Bounds join=ink_bounds(SMALL,"to");
    int gap=13,span=join.right-join.left;
    int x=(44+RIGHT-width[0]-width[1]-span-2*gap)/2;
    chord_at(x-left[0],102,from,shift,MILK);
    x+=width[0]+gap;
    row_label(x,117,-1,SMALL,"to",PETAL);
    chord_at(x+span+gap-left[1],102,to,nextShift,ICE);
}
static const char *mapLabels[4];
#ifdef PLAT_WEB
static int mapValues[4];
#endif
static void dial_value(int i,const felucca_font_t *font,const char *label,int col){
    int mid=cell(i,4);
    cv_rect(mid-26,DIAL_VALUE-11,52,24,INK);
    row_label(mid,DIAL_VALUE,0,font,label,col);
}
static void strip(float dt,const char *a,const char *b,const char *c,const char *d,int x,int y,int z,int w){
    const char *names[]={a,b,c,d};int values[]={x,y,z,w};
    cv_rect(0,DIAL_TOP,240,RAIL-DIAL_TOP,INK);
    for(int i=0;i<4;i++){
        int col=i==0?ICE:i==3?ROSE:PETAL,mid=cell(i,4);
        mapLabels[i]=names[i];
        #ifdef PLAT_WEB
        mapValues[i]=values[i];
        #endif
        float v=fm_clampf(values[i]*.01f,0,1);
        desk.dial[i]=tape.still?v:follow(desk.dial[i],&desk.velocity[i],v,dt);
        if(!*names[i])continue;
        if(desk.page==RACK||desk.page==SPACE)hint(mid,DIAL_TOP+7,((const char*[]){"K1","K2","K3","K4"})[i],names[i]);
        else row_label(mid,DIAL_TOP+7,0,SMALL,names[i],col);
        row_label(mid,DIAL_VALUE,0,MID,decimal(values[i]),MILK);
        int bar=RAIL-5;
        cv_rect(mid-23,bar,46,2,SHADOW);cv_rect(mid-23,bar,clamp((int)(desk.dial[i]*46),0,46),2,col);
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
        row_label(EDGE,81+k*14,-1,SMALL,shortName[first+k],sel?ICE:PETAL);
    }
    else for(int i=0;i<4;i++)row_label(EDGE,81+17*i,-1,SMALL,((const char*[]){"C6","C5","C4","C3"})[i],PETAL);
    for(int i=0;i<16;i++){
        int x=47+i*11+(i>>2)*3;
        int step=i+16*desk.bar;
        int active=deck.playing&&step==deck.cursor[j];
        if(active)cv_rect(x-1,62,11,82,RGB(119,28,69));
        if(!(i&3))row_label(x+4,68,0,SMALL,decimal(i+1),MILK);
        if(i==desk.slot){cv_rect(x,143,9,2,ICE);cv_rect(x,74,9,1,ICE);}
        if(step>=s->length[j])continue;
        if(j==DRUMS){
            for(int k=0;k<5;k++){
                int v=hit(s,k+first,step),sel=k+first==desk.lane,y=76+k*14;
                cv_rect(x,y,9,10,v?ink_mix(INK,sel?ICE:ROSE,80+11*v):sel?RGB(46,84,86):SHADOW);
                if(active)cv_rect(x,y,9,2,MILK);
                if(v&&s->locks[step]&&(s->locks[step]&15)==k+first)cv_rect(x+3,y+3,3,4,INK);
            }
        }else{
            for(int k=0;k<4;k++)cv_rect(x,81+k*17,9,1,SHADOW);
            Event e=s->seq[j][step];
            if(e.note){
                int y=clamp(129-(e.note-48)*17/12,76,137);
                cv_rect(x,y,clamp(e.len*11-2,3,RIGHT-x),6,ICE);cv_rect(x,y,2,6,MILK);
            }
        }
    }
}
static void band_grid(Scene *s,int j){
    // Each row has its own moving cursor and loop end. Dim unused steps
    // rather than displaying ghost copies that cannot be edited in place.
    for(int r=0;r<TRACKS;r++){
        int y=62+r*14,muted=s->mute>>r&1;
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
}
static void drum_pads(Scene *s){
    row_label(EDGE,38,-1,BOLD,kits[s->kit].name,MILK);
    row_label(RIGHT,38,1,SMALL,pads[desk.lane],ICE);
    for(int i=0;i<16;i++){
        int x=EDGE+56*(i%4),y=50+24*(i/4);
        int hot=deck.impact[i]&&deck.clock+1-deck.impact[i]<5200;
        cv_rect(x,y,52,21,hot?ICE:SHADOW);
        if(i==desk.lane)cv_rect(x,y+19,52,2,ROSE);
        row_label(x+26,y+10,0,SMALL,pads[i],hot?INK:MILK);
    }
    if(!deck.rec&&!deck.undo){
        pair_buttons(ROW,B_SEL,mute_label(),B_ENV,"edit");
        pair_buttons(FOOT,B_LFO,"film",B_SEQ,"steps");
    }
}
static void take_status(Scene *s,int j){
    int count=deck.countIn;
    rail(RAIL,240-RAIL);
    row_label(EDGE,208,-1,BOLD,parts[j],ICE);
    if(count){
        row_label(CENTER,208,0,BOLD,"start in",PETAL);
        row_label(RIGHT,208,1,BOLD,decimal(count),MILK);
    }else{
        row_label(CENTER,208,0,SMALL,deck.rec?"writing":"take ready",ROSE);
        row_label(RIGHT,208,1,SMALL,"steps",PETAL);
        row_label(RIGHT-31,208,1,SMALL,decimal(s->length[j]),MILK);
        if(deck.rec)cv_rect(EDGE,216,clamp(deck.recorded*220/s->length[j],0,220),2,ROSE);
    }
    trio(FOOT,B_SEL,count?"cancel":"undo",B_PLAY,deck.playing?"stop":"play",B_REC,count?"cancel":deck.rec?"finish":"overdub");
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
    int c=off?RGB(140,106,135):type==BLOOM+PRISM?RGB(133,201,255):type==BLOOM+MIST?RGB(236,161,255):colours[id];
    int dark=ink_mix(INK,c,125),shine=ink_mix(c,MILK,135);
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
    static const char *const verbs[]={"40","42","45","46","47","49","FOC","STR","ABY","PRM","MST"};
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
    }else if(type==BLOOM+PRISM){
        cv_line(x+6,y+40,x+15,y+30,INK);cv_line(x+15,y+30,x+24,y+40,INK);
        cv_line(x+6,y+40,x+24,y+40,INK);cv_line(x+4,y+35,x+26,y+35,INK);
    }else if(type==BLOOM+MIST){
        for(int i=0;i<18;i++)disc(x+5+i*7%21,y+30+(i*i+3*i)%11,1,i%3?INK:MILK);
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
static const char *sel_job(void);
static const char *path_name(int split){
    return ((const char*[]){"series","1 + 5","2 + 4","3 + 3","4 + 2","5 + 1"})[split];
}
static int pad_sends(void){
    for(int k=0;k<16;k++)if(tape.pad[k].send>50)return 1;
    return 0;
}
static void timing_page(float dt,int sc){
    int id=board_at(sc)->path[desk.fx],type=pedal_type(sc,id);
    int own=type>=BLOOM&&types_at(sc)[id];
    row_label(EDGE,38,-1,SMALL,own?"SLOT":"DEFAULT ROOM",PETAL);
    if(own)row_label(46,38,-1,SMALL,decimal(desk.fx+1),ICE);
    row_label(RIGHT,38,1,BOLD,pedal_label(own?type:BLOOM+tape.room),MILK);
    encoders(ROW,"PRESET","room","SELECT","tempo");
    // Draw the two shared clocks, not another copy of the slot editor.
    cv_rect(EDGE,57,220,1,SHADOW);
    static const char *const pulse[]={"1/4","1/2","1","2","3","4","6","8"};
    static const char *const echo[]={"1/8","1/4","1/3","1/2","2/3","3/4","1","3/2"};
    for(int i=0;i<2;i++){
        int y=84+38*i,div=i?tape.echo:tape.rate;
        row_label(EDGE,y,-1,SMALL,i?"beats":"per beat",i?ROSE:ICE);
        row_label(83,y,1,SMALL,i?echo[div]:pulse[div],MILK);
        int period=i?(int[]){8,16,22,33,44,50,66,99}[div]:(int[]){264,132,66,33,22,16,11,8}[div];
        for(int x=0;x<132;x++){
            int h=i?14*(period-x%period)/period:((x%period)*100<period*tape.gate?13:3);
            if(i)h=h*100/(100+x/period*(100-tape.regen));
            cv_rect(98+x,y+7-h,1,h,i?ROSE:ICE);
        }
    }
    strip(dt,"rate","depth","echo","regen",tape.rate+1,tape.gate,tape.echo+1,tape.regen);
    pair_buttons(FOOT,B_FX,"pedals",B_GLO,"sends");
}
static void pedalboard(float dt,int sc){
    Board *b=board_at(sc);int sel=b->path[desk.fx];
    row_label(CENTER,37,0,BOLD,pedal_label(pedal_type(sc,sel)),MILK);
    if(tape.local>>sc&1)row_label(55,12,0,SMALL,letter(sc),ICE);
    hint(cell(2,3),37,"OCT",path_name(b->split));
    int inputs=0,last=0;
    for(int i=0;i<TRACKS;i++)if(*part_send(i)||(i==DRUMS&&pad_sends())){inputs++;last=i;}
    if(!tape.mix)row_label(36,37,0,SMALL,"mix off",ROSE);
    else if(inputs==1&&!tape.input)hint(36,37,parts[last],"only");
    else if(inputs)hint(36,37,decimal(inputs),tape.input?"+ USB":"parts");
    else row_label(36,37,0,SMALL,tape.input?"USB":"no sends",PETAL);
    int px[6],py[6];
    for(int i=0;i<6;i++){
        int id=b->path[i];float x=EDGE+38*i,y=id==sel?63:67;
        desk.cx[id]=tape.still?x:follow(desk.cx[id],&desk.vx[id],x,dt);
        desk.cy[id]=tape.still?y:follow(desk.cy[id],&desk.vy[id],y,dt);
        px[i]=(int)(desk.cx[id]+.5f);py[i]=(int)(desk.cy[id]+.5f);
    }
    // Patch leads spring between the actual slots. A split has no lead across its seam.
    float clock=tape.still?0:(plat_ms()%4000)*.001570796f;
    for(int pass=0;pass<3;pass++)for(int i=0;i<5;i++){
        int x0=px[i]+30,y0=py[i]+34,x1=px[i+1],y1=py[i+1]+34;
        int col=b->split&&i>=b->split?ICE:ROSE;
        if(i+1==b->split){cv_rect(x0+3,64,2,63,SHADOW);continue;}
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
        int line=b->split&&i>=b->split?ICE:ROSE;
        cv_rect(centre-15,132,30,2,SHADOW);
        if(!off)cv_rect(centre-15,132,(b->wet[id]*30+99)/100,2,line);
    }
    hint(cell(0,3),ROW,"SELECT","slot");hint(CENTER,ROW,"PRESET","type");hint(cell(2,3),ROW,"ALGO","more");
    const char *job=sel_job();
    if(desk.command==1)job="copy";
    if(desk.command==2)job=tape.local&PRESS(sc)?"shared":"local";
    if(desk.command==4)job=tape.savedSends?"restore":"focus";
    trio(FOOT,B_FX,"time",B_SEL,job,B_GLO,"sends");
    strip(dt,"wet","move","rise","mix",b->wet[sel],desk.fx+1,tape.reverse,tape.mix);
}
static void band_shortcuts(void){
    // Two rows in panel order, with the full 2 x 6 layout on hold HOME.
    trio(ROW,B_LFO,"drums",B_EDIT,"song",B_GLO,"mix");
    trio(FOOT,B_HOME,"live",B_SAVE,"files",B_SEQ,"steps");
}
static const char *project_name(int id){
    static const char *const titles[]={"Tape A","Tape B","Tape C","Tape D","Factory A","Factory B","Factory C","Factory D",
        "Blank A","Blank B","Blank C","Blank D"};
    return id<DEMO_ID?titles[id]:demo_title(id-DEMO_ID);
}
static const char *fill_state(void){
    return deck.fill==FILL_ARMED?"fill queued":deck.fill==FILL_ONCE?"filling":deck.fill?"fill repeat":"fill once";
}
static const char *sel_job(void){
    int a=desk.command;
    if(deck.rec||deck.undo)return deck.countIn?"cancel":"undo take";
    if(desk.switching)return "cancel load";
    if(desk.confirm&&(desk.page!=GRID||(int32_t)(desk.until-plat_ms())>0))return "confirm";
    switch(desk.page){
    case BAND:return tape.song?"next cue":"song hint";
    case MIX:case VOICE:case PADS:return mute_label();
    case GRID:{
        if(desk.stagedBeat)return "cancel";
        if(desk.lock)return "back";
        if(a)return a==4?mute_label():gridCmd[a];
        const Scene *s=&tape.reel[deck.scene];int n=desk.bar*16+desk.slot,j=deck.track;
        int exists=n<s->length[j]&&(j==DRUMS?hit(s,desk.lane,n):s->seq[j][n].note);
        return exists?"erase":j==DRUMS?"add hit":"add note";}
    case SONG:
        if(a==3)return (tape.order[desk.order].mute>>deck.track)&1?"unmute":"mute";
        if(a==5)return fill_label();
        if(a==6)return deck.hold?"resume":"hold";
        return a?songCmd[a]:deck.cue==desk.order?"cancel cue":deck.playing?"queue cue":"ready cue";
    case LIVE:
        if(a==1)return mute_label();
        if(a==2&&deck.fill==FILL_REPEAT)return "stop repeat";
        if(a==5&&deck.latch)return "unlatch";
        return !a&&desk.scenePick==deck.queue?"cancel":liveCmd[a];
    case RACK:{
        Board *b=board_at(deck.scene);int id=b->path[desk.fx];
        if(a==2)return tape.local&PRESS(deck.scene)?"use shared":"scene only";
        if(a==4)return send_action();
        return !a&&(!b->wet[id]||(b->bypass&PRESS(id)))?"turn on":rackCmd[a];}
    case ARCHIVE:return "choose";
    case SLEEVES:return "apply rig";
    case CRATES:return "use sound";
    case ARPEGGIO:return tape.song?(deck.hold?"resume":"hold cue"):"loop info";
    case FILM:return "home";
    default:return "";
    }
}
// Inline, temporary list: dial picks, SEL applies. No menu to back out of.
static void actions(void){
    int page=desk.page,n=page==RACK||page==GRID?5:7;
    const char *const *labels=page==RACK?rackCmd:page==GRID?gridCmd:page==LIVE?liveCmd:songCmd;
    // One centred column follows the encoder in order. Clear the old labels
    // behind it so there is only one visible action for SEL.
    int half=n*10+22,top=CENTER-half;
    cv_rect(0,24,240,216,INK);
    cv_rect(EDGE,top,220,half*2,ROSE);cv_rect(EDGE+1,top+1,218,half*2-2,INK);
    hint(cell(0,2),top+15,page==RACK?"ALGO":"PRESET","pick");button_hint(cell(1,2),top+15,B_SEL,"apply");
    cv_rect(22,top+29,196,1,SHADOW);
    for(int i=0;i<n;i++){
        int y=top+43+i*20;
        if(i==desk.command)cv_rect(22,y-9,196,19,ROSE);
        const char *label=i==desk.command?sel_job():page==RACK&&i==4?send_action():labels[i];
        row_label(CENTER,y,0,BOLD,label,i==desk.command?INK:MILK);
    }
}
static void mixer(float dt,Scene *s,int j,const char *name){
    enum { PART_X=13, LEVEL_X=56, SEND_X=123, GROUP_W=57, METER_W=32, STATE_X=209 };
    row_label(EDGE,34,-1,BOLD,parts[j],ICE);row_label(RIGHT,34,1,BOLD,name,MILK);
    row_label(PART_X,51,-1,SMALL,"PART",PETAL);
    row_label(LEVEL_X+GROUP_W/2,51,0,SMALL,"LEVEL",PETAL);
    row_label(SEND_X+GROUP_W/2,51,0,SMALL,"FX SEND",ICE);
    row_label(STATE_X,51,0,SMALL,"STATE",PETAL);
    for(int i=0;i<TRACKS;i++){
        int y=66+14*i,selected=i==j,level=tape.gain[i],send=*part_send(i);
        int mute=s->mute&PRESS(i),cue=tape.song&&(deck.sounding.mute&PRESS(i));
        int quiet=deck.solo?!selected:mute||cue;
        int col=selected?ICE:quiet?PETAL:MILK;
        if(selected)cv_rect(EDGE,y-6,220,14,RGB(28,57,67));
        row_label(PART_X,y,-1,SMALL,parts[i],col);
        cv_rect(LEVEL_X,y-3,METER_W,6,SHADOW);
        cv_rect(LEVEL_X,y-3,level*METER_W/100,6,quiet?RGB(114,59,86):ROSE);
        int meter=clamp((int)(deck.meter[i]*70),0,METER_W);
        if(meter&&!quiet)cv_rect(LEVEL_X,y+3,meter,2,MILK);
        row_label(LEVEL_X+GROUP_W,y,1,SMALL,decimal(level),col);
        cv_rect(SEND_X,y-3,METER_W,6,SHADOW);
        cv_rect(SEND_X,y-3,send*METER_W/100,6,quiet?RGB(51,105,114):ICE);
        row_label(SEND_X+GROUP_W,y,1,SMALL,send?decimal(send):i==DRUMS&&pad_sends()?"pads":"dry",send?col:PETAL);
        const char *state=deck.solo&&selected?"SOLO":mute?"MUTE":cue?"CUE":deck.solo?"-":level?"":"zero";
        if(*state)row_label(STATE_X,y,0,SMALL,state,quiet?PETAL:ICE);
    }
    int x=table_start(3,deck.solo?"unsolo":"setup");
    hint(-x,ROW,"ALGO","part");button_hint(-x-73,ROW,B_FX,"rack");button_hint(-x-146,ROW,B_GLO,"setup");
    button_hint(-x,FOOT,B_SEL,mute_label());button_hint(-x-73,FOOT,B_OCTDN,deck.fill?"stop":"fill");
    button_hint(-x-146,FOOT,B_OCTUP,deck.solo?"unsolo":"solo");
    strip(dt,"level","fx send","usb in","fx mix",tape.gain[j],*part_send(j),tape.input,tape.mix);
}
static void song_page(float dt){
    int selected=desk.order,now=deck.pos,q=deck.cue,live=deck.queue;
    Order o=tape.order[selected];
    row_label(EDGE,37,-1,BOLD,project_name(desk.project),MILK);
    row_label(RIGHT,37,1,SMALL,desk.cueEdit?"scene mutes":"cue strip",ICE);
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
        for(int i=0;i<TRACKS;i++){
            int x=25+38*i;
            row_label(x,130,0,SMALL,((const char*[]){"lead","chd","gtr","bass","fog","kit"})[i],i==deck.track?ICE:PETAL);
            if(o.mute>>i&1)cv_rect(x-14,130,28,2,ROSE);
        }
    }else{
        // Show each cue's actual length, including indefinite holds.
        for(int i=0;i<8;i++){
            int n=(selected&~7)+i;
            if(n<tape.count)row_label(22+i*28,132,0,SMALL,tape.order[n].bars?decimal(tape.order[n].bars):"hold",n==selected?ICE:PETAL);
        }
    }
    hint(cell(0,3),ROW,"SELECT","cue");hint(CENTER,ROW,"PRESET","more");
    if(desk.cueEdit||desk.command==3)hint(cell(2,3),ROW,"ALGO",parts[deck.track]);
    else hint(cell(2,3),ROW,"OCT","+/-8");
    pair_buttons(FOOT,B_SEL,sel_job(),B_EDIT,desk.cueEdit?"cues":"scenes");
    strip(dt,"scene","bars","shift","cues",o.scene+1,o.bars,o.shift,tape.count);
    dial_value(0,MID,letter(o.scene),ICE);
    if(!o.bars)dial_value(1,BOLD,"hold",MILK);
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
        row_label(EDGE,122,-1,SMALL,"32 songs",PETAL);
        row_label(RIGHT,122,1,BOLD,decimal(demo_bpm(desk.demo)),ICE);
    }else for(int i=0;i<4;i++){
        int x=EDGE+i*56,sel=i==desk.file;
        cv_rect(x,85,52,44,sel?ROSE:SHADOW);
        row_label(x+26,99,0,BOLD,letter(i),sel?INK:MILK);
        row_label(x+26,118,0,SMALL,desk.action>1?((const char*[]){"110","78","146","94"})[i]:desk.occupied&PRESS(i)?"saved":"empty",sel?INK:PETAL);
    }
    const char *prompt=desk.switching?"cancel switch":desk.confirm?(!desk.action?"confirm save":deck.playing?"queue next bar":demo?"load + play":"confirm load"):"choose";
    row_label(CENTER,149,0,SMALL,desk.switching?"Playing until the downbeat":desk.action?"Replaces unsaved edits":"Replaces selected slot",desk.confirm?ROSE:PETAL);
    if(!desk.switching){
        for(int i=0;i<5;i++){
            int x=30+i*45,sel=i==desk.action;
            if(sel)cv_rect(x-20,163,40,18,ROSE);
            row_label(x,172,0,SMALL,((const char*[]){"save","load","factory","blank","demo"})[i],sel?INK:MILK);
        }
        encoders(ROW,"K1","action","SELECT / K2",demo?"song":"slot");
    }
    pair_buttons(FOOT,B_SEL,prompt,B_HOME,desk.switching?"cancel":"exit");
}
static void print_page(float dt){
    int j=deck.track,sc=deck.scene;Scene *s=tape.reel+sc;
    Order *o=tape.order+deck.pos;
    const char *name=j==DRUMS?kits[s->kit].name:bank[s->patch[j]].name;
    int panel=desk.page;
    if(panel!=RACK&&panel!=SPACE&&panel!=MIX&&panel!=GRID&&panel!=LIVE){
        int tall=panel==BAND||panel==VOICE||panel==ARPEGGIO||panel==SLEEVES||panel==CRATES||panel==SETUP;
        develop(panel==FILM?240:tall?102:74,panel==BAND?.93f:panel==FILM?1:.65f);
    }
    if(panel==FILM){logotype(12,205,2,245);return;}
    header(panel);
    rail(RAIL,240-RAIL);
    if(panel==VOICE||panel==SLEEVES||panel==CRATES||panel==ARPEGGIO){
        int y=panel==VOICE?46:panel==ARPEGGIO?49:63;
        row_label(EDGE,y,-1,text_w(MID,name)>158?BOLD:MID,name,MILK);row_label(RIGHT,y,1,BOLD,parts[j],ICE);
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
        if(!deck.rec&&!deck.undo){
            encoders(ROW,"ALGO","part","PRESET","sound");
            if(tape.song)trio(FOOT,B_SEL,deck.hold?"resume":"hold",B_ARP,"exit",B_REC,"take");
            else pair_buttons(FOOT,B_ARP,"exit",B_REC,"take");
        }
        strip(dt,"mode","rate","gate %","octaves",deck.arpMode+1,deck.arpRate+1,deck.arpGate,deck.arpSpan);
        dial_value(0,BOLD,modes[deck.arpMode],ICE);dial_value(1,BOLD,rates[deck.arpRate],MILK);
        break;}
    case CRATES:{
        int id=selected_sound();
        for(int i=0;i<CATEGORIES;i++){
            int x=EDGE+75*(i%3),y=105+21*(i/3),active=desk.category==i;
            cv_rect(x,y,70,19,active?ROSE:SHADOW);
            row_label(x+35,y+9,0,BOLD,crates[i],active?INK:MILK);
        }
        encoders(ROW,"SELECT","type","PRESET","sound");
        pair_buttons(FOOT,B_SEL,s->patch[j]==id?"done":"apply",B_HOME,"exit");
        strip(dt,"type","sound","attack","tail",desk.category+1,desk.choice+1,tape.attack[j],tape.release[j]);break;}
    case SLEEVES:{
        const Family *fam=&families[desk.family];
        row_label(EDGE,115,-1,text_w(MID,fam->name)>220?BOLD:MID,fam->name,MILK);
        int id=sleeve_id(desk.family,desk.variant);
        row_label(EDGE,137,-1,BOLD,bank[id].name,ICE);
        row_label(RIGHT,137,1,SMALL,extra_side(desk.family)<0?"4 voices":"8 voices",PETAL);
        encoders(ROW,"SELECT","band","PRESET","voice");
        pair_buttons(FOOT,B_SEL,id>=EXTENDED?"board + FX":"board",B_ENV,"sounds");
        strip(dt,"band","voice","tone","gain",desk.family+1,desk.variant+1,tape.tone[j],tape.gain[j]);break;}
    case BAND:{
        logotype(9,32,2,250);
        row_label(RIGHT,40,1,BOLD,name,MILK);
        row_label(RIGHT,60,1,SMALL,parts[j],!deck.solo&&(s->mute>>j&1)?ROSE:ICE);
        cv_rect(EDGE,102,220,1,ROSE);cv_rect(EDGE,131,220,1,ROSE);
        row_label(EDGE,117,-1,BIG,letter(sc),ROSE);
        int q=deck.cue,live=deck.queue,next=q>=0?q:(deck.pos+1)%tape.count;
        int songNext=live<0&&(q>=0||(tape.song&&!deck.loopNext));
        int dest=live>=0?live:songNext?tape.order[next].scene:sc;
        chord_pair(s,tape.song?deck.sounding.shift:0,&tape.reel[dest],songNext?tape.order[next].shift:0);
        if(q>=0||live>=0){
            hint(65,140,live>=0?"next bar   scene":"next bar   cue",live>=0?letter(live):decimal(q+1));
        }else if(desk.remember)row_label(EDGE,140,-1,SMALL,"Stop to remember slot",PETAL);
        else if(deck.solo)row_label(EDGE,140,-1,SMALL,"GLO  OCT+   end solo",ICE);
        else if(deck.fill)row_label(EDGE,140,-1,SMALL,fill_state(),ICE);
        else if(!tape.song)row_label(EDGE,140,-1,SMALL,"loop    EDIT + SEL song",PETAL);
        else if(!deck.playing){
            hint(cell(0,3),140,"ALGO","part");hint(CENTER,140,"PRESET",j==DRUMS?"kit":"sound");
            row_label(cell(2,3),140,0,SMALL,"hold HOME ?",ICE);
        }
        else{
            hint(cell(0,3),140,"cue",decimal(deck.pos+1));
            if(o->bars&&!deck.hold){hint(105,140,"bar",decimal(deck.repeat+1));hint(140,140,"/",decimal(o->bars));}
            else row_label(CENTER,140,0,SMALL,"hold",PETAL);
        }
        if(deck.playing)for(int i=0;i<6;i++){
            int h=clamp(2+(int)(deck.meter[i]*18),2,11);
            cv_rect(168+i*9,145-h,6,h,i==j?ICE:ROSE);
        }
        if(!deck.rec&&!deck.undo)band_shortcuts();
        strip(dt,"haze","glide","bloom","burn",s->macro[0],s->macro[1],s->macro[2],s->macro[3]);break;}
    case SONG:song_page(dt);break;
    case LIVE:{
        int active=sc,mute=s->mute;
        cv_rect(0,24,240,39,INK);chord_at(EDGE,27,s,tape.song?deck.sounding.shift:0,MILK);
        row_label(RIGHT,36,1,BOLD,deck.queue>=0?"next bar":deck.latch?"latched":name,ICE);
        row_label(RIGHT,52,1,SMALL,deck.queue>=0?letter(deck.queue):parts[j],PETAL);
        cv_rect(0,63,240,117,INK);
        encoders(ROW,"SELECT","scene","PRESET","actions");
        for(int i=0;i<8;i++){
            int x=EDGE+i*28;cv_rect(x,81,24,32,active==i?ROSE:SHADOW);
            row_label(x+12,97,0,MID,letter(i),active==i?INK:MILK);
            if(i==deck.queue)cv_rect(x,114,24,2,ICE);
            if(i==desk.scenePick)cv_rect(x,78,24,2,MILK);
        }
        for(int i=0;i<6;i++){
            int col=i==j?ICE:PETAL;
            row_label(25+i*38,129,0,SMALL,((const char*[]){"lead","chd","gtr","bass","fog","kit"})[i],col);
            cv_rect(EDGE+i*38,140,30,2,col);
            if(mute>>i&1)cv_rect(EDGE+i*38,129,30,2,ROSE);
        }
        trio(FOOT,B_SEL,desk.command==2?(deck.fill==FILL_REPEAT?"stop":"repeat"):sel_job(),B_OCTDN,deck.fill?"stop":"fill",B_OCTUP,deck.solo?"unsolo":"solo");
        strip(dt,"haze","glide","bloom","burn",s->macro[0],s->macro[1],s->macro[2],s->macro[3]);break;}
    case GRID:{
        int n=desk.bar*16+desk.slot,lock=s->locks[n],m=s->motion[n];
        int patternNo=desk.stagedBeat?desk.proposed:s->beat;
        int beat=patternNo<128?patternNo%32:patternNo>=192?64+patternNo-192:32+patternNo%32;
        row_label(EDGE,34,-1,BOLD,parts[j],ICE);
        row_label(RIGHT,34,1,SMALL,desk.lock?"step locks":j==DRUMS?pads[desk.lane]:name,MILK);
        hint(cell(0,3),51,"OCT bar",decimal(desk.bar+1));
        hint(CENTER,51,"step",decimal(n+1));
        hint(cell(2,3),51,deck.playing?"play":"length",decimal(deck.playing?deck.cursor[j]+1:s->length[j]));
        if(desk.detail)graph(s,j);else band_grid(s,j);
        if(desk.lock&&j!=DRUMS)encoders(ROW,"SELECT","step","ALGO","part");
        else{
            hint(cell(0,3),ROW,"SELECT","step");hint(CENTER,ROW,"PRESET",desk.detail&&j==DRUMS?"lane":"more");hint(cell(2,3),ROW,"ALGO","part");
        }
        const char *job=sel_job();
        trio(FOOT,B_SEL,mb_equal(job,"add note")?"add":job,B_SEQ,desk.detail?"grid":"zoom",B_REC,"take");
        if(desk.stagedBeat){
            cv_rect(0,24,240,RAIL-24,INK);rail(RAIL,240-RAIL);
            row_label(CENTER,45,0,BOLD,"Replace drums + locks?",ROSE);
            row_label(CENTER,83,0,MID,beats[beat],MILK);
            row_label(CENTER,111,0,SMALL,((const char*[]){"core","dub","sticks","fill","cut","roll","industrial"})[patternNo/32],PETAL);
            pair_buttons(FOOT,B_SEL,"cancel",B_SEQ,"apply");
            strip(dt,"beat","","","",patternNo+1,0,0,0);
            hint(CENTER,ROW,"K1","browse beats");
            break;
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
            if(j!=DRUMS)dial_value(0,MID,pitch_name(pitch),MILK);
        }
        break;}
    case RACK:pedalboard(dt,sc);break;
    case SPACE:timing_page(dt,sc);break;
    case MIX:mixer(dt,s,j,name);break;
    case VOICE:{
            encoders(ROW,"SELECT","layer","PRESET",j==DRUMS?"kit":"sound");
            if(j==DRUMS&&desk.layer==3){
                cv_text(EDGE,56,SMALL,"drum reverb",ICE);
                end_at(RIGHT,56,SMALL,"4 / 4",PETAL);
                center_at(CENTER,78,MID,drumSpaces[tape.drumSpace],MILK);
                for(int i=0;i<55;i++){
                    int height=(int)(34*fm_expf(-i*4.f/(22+tape.drumDecay))*(.74f+.22f*fm_sinf(i*2.7f)));
                    cv_rect(11+4*i,141-height,2,height,i*100<55*tape.drumTone?ICE:ROSE);
                }
                pair_buttons(FOOT,B_SEL,mute_label(),B_ENV,"tune");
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
            float phase=tape.still?0:plat_ms()*.006f;
            for(int k=0;k<3;k++)for(int x=10;x<230;x++){
                int y=116+8*k+(int)(fm_sinf(x*.0142f)*fm_minf(12,4+deck.meter[j]*25)*fm_sinf(x*.043f+k+phase));
                cv_pset(x,y,k==2?ICE:ROSE);
            }
            trio(FOOT,B_SEL,mute_label(),B_OCTDN,j==DRUMS?"tune":"bands",B_OCTUP,j==DRUMS?"reverb":"sounds");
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
        row_label(EDGE,39,-1,BOLD,((const char*[]){"loud print","silent print","short print","skip print"})[tape.boot],MILK);
        row_label(RIGHT,39,1,BOLD,((const char*[]){"afterglow","undertow","honeyburn","lilac"})[tape.theme],MILK);
        row_label(EDGE,60,-1,SMALL,tape.still?"still":"motion",ICE);
        row_label(RIGHT,60,1,SMALL,tape.loop?"song loop":"play once",ICE);
        encoders(ROW,"ALGO","part","PRESET",j==DRUMS?"kit":"sound");
        pair_buttons(FOOT,B_GLO,"mixer",B_HOME,"exit");
        {const char *const titles[]={"DSP %","peak %","drops","guard"};
        for(int i=0;i<4;i++)row_label(cell(i,4),113,0,SMALL,titles[i],PETAL);
#ifdef PLAT_HOST
        for(int i=0;i<3;i++)row_label(cell(i,4),135,0,BOLD,"--",MILK);
#else
        row_label(cell(0,4),135,0,BOLD,decimal(plat_cpu_pct()),MILK);
        row_label(cell(1,4),135,0,BOLD,decimal(deck.loadPeak),deck.loadPeak>=90?ROSE:MILK);
        row_label(cell(2,4),135,0,BOLD,deck.missed>9999?"9999+":decimal(deck.missed),deck.missed?ROSE:MILK);
#endif
        row_label(cell(3,4),135,0,BOLD,((const char*[]){"full","light","lean","dry"})[deck.guard],deck.guard?ROSE:ICE);}
        strip(dt,"boot","still","ink","loop",tape.boot+1,tape.still,tape.theme+1,tape.loop);break;
    case ARCHIVE:library_page();break;
    }
    if(deck.playing){
        float step=deck.step+fm_clampf((deck.clock-deck.stepStart)/(float)(deck.duration+1),0,1);
        int y=panel==ARCHIVE?RAIL-5:DIAL_TOP-4;
        cv_rect(EDGE,y+1,220,1,SHADOW);cv_rect(EDGE,y,(int)(step*13.75f),2,ROSE);cv_rect(EDGE+(int)(step*13.5625f),y-1,3,4,ICE);
    }
    if(desk.showActions&&plat_ms()-desk.changed<1800)actions();
    if(deck.rec||deck.undo)take_status(s,j);
    if(desk.msg&&(int32_t)(desk.until-plat_ms())>0){cv_rect(0,24,240,50,INK);row_label(CENTER,49,0,BOLD,desk.msg,ICE);}
    if(deck.overload&&deck.clock+1-deck.overload<88200)row_label(80,12,0,SMALL,"DSP",ROSE);
    else if(deck.guard)row_label(80,12,0,SMALL,deck.guard==3?"DRY":"ECO",PETAL);
    else if(deck.solo||deck.fill)row_label(79,12,0,SMALL,deck.solo?"SOLO":"FILL",ROSE);
    else if(deck.limited&&deck.clock+1-deck.limited<11025)row_label(80,12,0,SMALL,"LIM",ROSE);
}
static const uint8_t page_button[]={B_HOME,B_HOME,B_SEQ,B_EDIT,B_ENV,B_FX,B_FX,
    B_GLO,B_GLO,B_SAVE,B_LFO,B_ENV,B_ENV,B_ARP,B_LFO};
// Reuse the strip labels, even on drum layers, locks and the beat preview.
// Film and Files are the only pages without a strip.
static const char *help_dial(int k){
    static const char *const macro[]={"haze","glide","bloom","burn"};
    if(desk.page==FILM)return macro[k];
    if(desk.page==ARCHIVE)return !k?"action":k==1?(desk.action==DEMO_ACTION?"demo":"slot"):"-";
    if(deck.rec&&desk.page==PADS&&k==2)return "-";
    const char *s=mapLabels[k];
    if(!s||!*s)return "-";
    if(desk.page==MIX&&k)return k==1?"send":k==2?"USB":"mix";
    if(desk.page==ARPEGGIO&&k==3)return "span";
    return s;
}
#include "hints.h"
static const char *help_tip(void){
    if(deck.countIn)return "Wait for the count";
    if(deck.rec)return "REC ends the take";
    if(deck.undo)return "Stop before saving";
    switch(desk.page){
    case BAND:return "ALGO picks the part";
    case LIVE:return "SELECT picks a scene";
    case MIX:return "K2 sends this part to FX";
    case GRID:return desk.stagedBeat?"SEQ replaces the beat":desk.lock?"K4 zero clears motion":deck.track==DRUMS?"K2 sets hit strength":"K1 edits pitch";
    case RACK:return "GLO for part sends";
    case SPACE:return "FX returns to pedals";
    case VOICE:return deck.track==DRUMS?"ENV cycles layers":"SELECT swaps layers";
    case SLEEVES:return "HOME for voice only";
    case CRATES:return "PRESET picks a sound";
    case SONG:return "K2 zero holds the cue";
    case ARPEGGIO:return "Hold notes to play";
    case PADS:return "K4 sets drum reverb";
    case ARCHIVE:return desk.confirm?"HOME cancels":"K1 picks the action";
    case SETUP:return "K2 reduces motion";
    default:return "SELECT changes ink";
    }
}
static void tip_text(int y,const char *s,int colour){
    row_label(163,y,0,SMALL,s,colour);
}
static void help_action(void){
    cv_rect(94,76,138,75,RGB(38,14,37));
    for(unsigned i=0;i<HELP_CARDS;i++)cv_rect(96+34*i,76,32,2,i==desk.tip?ICE:SHADOW);
    cv_rect(94,131,138,20,RGB(64,20,49));
    static const char *const pager[]={"TURN SELECT   1/4","TURN SELECT   2/4","TURN SELECT   3/4","TURN SELECT   4/4"};
    tip_text(140,pager[desk.tip],ICE);
    for(int i=-1;i<=1;i+=2){
        int x=163+i*54;
        cv_line(x,140,x-4*i,136,ICE);cv_line(x,140,x-4*i,144,ICE);
    }
    if(desk.tip){
        const char *title=tip_card(),*a=next_line(title);
        tip_text(87,title,ROSE);tip_text(103,a,MILK);tip_text(118,next_line(a),MILK);
        return;
    }
    int p=desk.page,j=deck.track;
    const char *job=sel_job(),*item=0;
    if(!deck.rec&&!deck.undo&&!desk.confirm){
        if(p==MIX||p==VOICE||p==PADS||(p==LIVE&&desk.command==1))item=parts[j];
        if(p==RACK&&!desk.command){int sc=deck.scene;item=pedal_label(pedal_type(sc,board_at(sc)->path[desk.fx]));}
        if(p==LIVE&&!desk.command)item=letter(desk.scenePick);
        if(p==ARCHIVE){job=((const char*[]){"save","load","factory","blank","demo"})[desk.action];
            item=desk.action==DEMO_ACTION?decimal(1+desk.demo):letter(desk.file);}
    }
    tip_text(87,*job?"SEL ACTION":"THIS PAGE",ROSE);
    if(!*job)job=p==SPACE?"FX timing":"System settings";
    if(item){
        Bounds a=ink_bounds(BOLD,job),b=ink_bounds(BOLD,item);
        int x=163-(a.right-a.left+4+b.right-b.left)/2;
        row_label(x,102,-1,BOLD,job,MILK);row_label(x+a.right-a.left+4,102,-1,BOLD,item,MILK);
    }else row_label(163,102,0,BOLD,job,MILK);
    tip_text(118,help_tip(),PETAL);
}
// Short physical labels for the device and the optional web faceplate.
static const char *control_job(int i){
    int p=desk.page,drums=deck.track==DRUMS;
    if(i<NB&&!(panel_available()&PRESS(i)))return "-";
    switch(i){
    case B_FX:return p==RACK?"time":"rack";
    case B_SEL:return "action";
    case B_ENV:return p==VOICE?(drums?"next":"bands"):p==SLEEVES?"sounds":"voice";
    case B_LFO:return p==PADS?"film":"pads";
    case B_EDIT:return p==SONG?(desk.cueEdit?"cues":"scenes"):"song";
    case B_GLO:return p==MIX?"setup":"mixer";
    case B_HOME:return deck.rec?"help":p==BAND?"live":"home";
    case B_SAVE:return p==ARCHIVE?"apply":"files";
    case B_ARP:return p==ARPEGGIO?"exit":"arp";
    case B_SEQ:return p==GRID?(desk.stagedBeat?"apply":desk.detail?"grid":"zoom"):"steps";
    case B_PLAY:return deck.playing?"stop":"play";
    case B_REC:return deck.countIn?"cancel":deck.rec?"finish":"record";
    case B_OCTDN:case B_OCTUP:
        if(p==MIX||p==LIVE)return i==B_OCTUP?(deck.solo?"unsolo":"solo"):(deck.fill?"stop":"fill");
        if(p==VOICE)return i==B_OCTUP?(drums?"reverb":"sounds"):(drums?"tune":"bands");
        return p==GRID?"bar":p==SONG?"8 cues":p==RACK?"split":"octave";
    case NB:return "volume";
    case NB+1:return desk.stagedBeat?"-":p==GRID?"step":p==SONG?"cue":p==LIVE?"scene":p==RACK?"slot":p==ARCHIVE?"browse":p==VOICE?"layer":p==CRATES?"type":p==SLEEVES?"family":p==FILM?"ink":"tempo";
    case NB+2:return desk.stagedBeat||(!drums&&desk.lock)?"-":p==GRID?(desk.detail&&drums?"lane":"action"):p==RACK?"type":p==SPACE?"room":p==SONG||p==LIVE?"action":p==ARCHIVE?"browse":p==SLEEVES?"voice":drums?"kit":"sound";
    case NB+3:return desk.stagedBeat||p==ARCHIVE||deck.rec?"-":p==RACK?"action":"part";
    default:return help_dial(i-NB-4);
    }
}
// Holding HOME shows the assignments that will be active on release.
static void control_map(void){
    uint32_t mask=panel_available();int p=desk.page;
    cv_rect(0,0,240,240,INK);
    row_label(8,12,-1,BOLD,p==BAND?"home":p==ARCHIVE?"files":pages[p],ROSE);
    row_label(232,12,1,SMALL,"HOLD HOME FOR HELP ON ANY PAGE",PETAL);
    cv_rect(8,23,224,1,ROSE);
    static const char *const names[]={"MASTER","SELECT","PRESET","ALGO","K1","K2","K3","K4"};
    for(int i=0;i<8;i++){
        int x=i<4?25+44*(i%2):111+35*(i-4),y=i==2||i==3?79:36;
        const char *job=control_job(NB+i);
        int colour=job[0]=='-'?SHADOW:ICE;
        disc(x,y,7,colour);disc(x,y,6,SHADOW);cv_line(x,y,x+3,y-5,colour);
        row_label(x,y+15,0,SMALL,names[i],colour);row_label(x,y+28,0,SMALL,job,MILK);
    }
    for(int i=0;i<2;i++){
        int x=25+44*i;
        const char *job=control_job(B_OCTDN+i);
        cv_rect(x-17,118,34,16,SHADOW);row_label(x,126,0,SMALL,panelKey[B_OCTDN+i],ICE);
        row_label(x,143,0,SMALL,job,MILK);
    }
    help_action();cv_rect(8,155,224,1,ROSE);
    for(int i=0;i<12;i++){
        int x=25+38*(i%6),y=171+38*(i/6);
        int available=mask&PRESS(i);
        int hot=available&&(i==B_SEL||i==page_button[p]);
        cv_rect(x-17,y-8,34,16,hot?(i==B_SEL?ROSE:ICE):SHADOW);
        row_label(x,y,0,SMALL,panelKey[i],hot?INK:available?MILK:PETAL);
        row_label(x,y+16,0,SMALL,control_job(i),available?MILK:SHADOW);
    }
}
// Lights are a readout of the current page. No key is a panel command.
static void panel_lights(uint32_t impacts,uint32_t now){
    int page=desk.page,j=deck.track;
    uint32_t guide=panel_available(),bright=guide&PRESS(page_button[page]),keys=desk.keys,steps=0;
    if(deck.playing)bright|=deck.rec?PRESS(B_PLAY):LED_PLAY_GREEN;
    if(deck.playing)guide&=~PRESS(B_PLAY); // green and red share one cap
    if(deck.rec)bright|=PRESS(B_REC);
    if(desk.switching)bright|=PRESS(B_SEL);
    else if(!deck.rec){
        if(page==LIVE||page==MIX){
            if(deck.solo)bright|=PRESS(B_OCTUP);
            if(deck.fill)bright|=PRESS(B_OCTDN);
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
    uint32_t filmSample=deck.film;
    int ms=filmSample*10/441;
    int current=ms<FILM_MS?-1:desk.page;
    if(current!=last){
        cut=t;last=current;
        for(int y=8;y<80;y++)for(int x=0;x<80;x++)previous[80*(y-8)+x]=swap16(cv_px[y*720+x*3]);
    }
    cv_begin(240,240,INK);
    if(ms<FILM_MS)opening(filmSample);else print_page(dt);
    if(!tape.still&&ms>=FILM_MS&&t-cut<210){
        for(int y=24;y<240;y++){
            int a=(int)(256*ease(((float)(t-cut)-y*.14f)/166));
            for(int x=0;x<240;x++){
                int k=y*240+x;
                cv_px[k]=swap16(ink_mix(previous[((y-24)/3)*80+x/3],swap16(cv_px[k]),a));
            }
        }
    }
    if(desk.help)control_map();
    if(ms<FILM_MS){plat_lights(0,0,0,0,0);plat_lights_mid(0,0);}
    else panel_lights(lit,t);
    cv_blit(0,0);
}
