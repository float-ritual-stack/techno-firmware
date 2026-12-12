/* SPDX-License-Identifier: MPL-2.0 */
/* Each pressing is a miniature score. Letters address that record's own
 * four stamps, lower case is a ghost hit. Nothing generates extra notes. */
enum { THUMP, SUB, HAT, RIM, DUB, ORGAN, WOOD, BELL, BRUSH, PALM, BUBBLE, STRING, NSOUNDS };
/* One aligned word per event: enabled, sound, scale degree, strength, tail.
 * The editor publishes a complete event with a single store. */
#define HIT(v,n,a,d) (1u | ((v)<<1) | ((n)<<5) | ((a)<<8) | ((d)<<11))
#define SOUND(x) (((x)>>1)&15u)
#define NOTE(x) (((x)>>5)&7u)
#define VEL(x) (((x)>>8)&7u)
#define TAIL(x) (((x)>>11)&7u)
static const struct pressing {
    const char *name,*score;
    uint16_t stamp[4];
} crate[16]={
    /* A pocket of air on 3, 6, 9 and 14 for the second pressing. */
    {"SIDE STREET","AB.." "A.bC" "A..B" "A..d",{HIT(THUMP,0,6,3),HIT(SUB,0,5,4),HIT(SUB,3,3,2),HIT(SUB,4,5,2)}},
    {"STEAM ROOM","...A" "..b." ".C.." "..D.",{HIT(DUB,0,6,5),HIT(BRUSH,3,4,2),HIT(DUB,5,4,2),HIT(HAT,2,4,3)}},
    {"LOOSE CHANGE","..A." "b.C." "..A." "D..b",{HIT(HAT,0,5,3),HIT(RIM,1,6,2),HIT(HAT,2,4,1),HIT(PALM,0,4,3)}},
    {"WET PAINT","A..b" "..C." "...A" ".D..",{HIT(BUBBLE,0,6,5),HIT(BUBBLE,5,6,1),HIT(WOOD,3,4,4),HIT(BUBBLE,1,5,2)}},
    {"FOLDING CHAIR","A..B" "..a." "..A." "C..d",{HIT(THUMP,1,6,2),HIT(RIM,3,5,2),HIT(PALM,1,6,3),HIT(BRUSH,0,5,2)}},
    {"NIGHT BUS","..A." "..B." "..C." ".d..",{HIT(SUB,0,6,5),HIT(SUB,5,4,2),HIT(SUB,2,5,4),HIT(SUB,3,6,2)}},
    {"KEY MONEY",".A.." "..b." "C..D" "....",{HIT(ORGAN,0,6,4),HIT(RIM,2,5,1),HIT(ORGAN,5,4,1),HIT(ORGAN,3,5,3)}},
    {"SALT WATER","A..." "...B" "..c." "..D.",{HIT(BELL,3,5,6),HIT(WOOD,1,4,4),HIT(BELL,5,4,2),HIT(WOOD,4,5,3)}},
    {"AFTER YOU","A..." "b..C" "A..." "B.d.",{HIT(THUMP,0,7,6),HIT(PALM,0,5,3),HIT(SUB,3,4,3),HIT(RIM,2,4,2)}},
    {"RUBBER SOLE",".A.B" ".c.." ".A.." "..D.",{HIT(SUB,0,6,2),HIT(BUBBLE,0,4,2),HIT(SUB,5,6,2),HIT(SUB,4,5,3)}},
    {"HAT CHECK","..Ab" ".C.A" "..Ab" ".c.D",{HIT(BRUSH,2,6,2),HIT(BRUSH,0,5,1),HIT(RIM,0,4,2),HIT(HAT,0,4,5)}},
    {"AFTER IMAGE","..A." "...." "...B" "....",{HIT(STRING,0,5,7),HIT(STRING,4,4,5),HIT(BELL,1,3,3),HIT(DUB,0,5,2)}},
    {"BENT SPOON","A..b" ".C.." "...D" "..b.",{HIT(WOOD,0,6,4),HIT(RIM,4,6,1),HIT(WOOD,3,5,3),HIT(WOOD,5,4,4)}},
    {"CLOSING TIME","...." "A..B" "..c." "D...",{HIT(PALM,0,6,4),HIT(ORGAN,0,5,2),HIT(HAT,2,5,2),HIT(PALM,2,4,2)}},
    {"POOL NOODLE","..A." ".B.." "..cD" "....",{HIT(BUBBLE,3,5,3),HIT(BUBBLE,5,4,1),HIT(BUBBLE,4,6,1),HIT(BUBBLE,0,6,4)}},
    {"LAST LIGHT","A..." "...." ".b.." "...C",{HIT(DUB,0,5,7),HIT(BELL,6,4,5),HIT(STRING,3,3,5),HIT(BRUSH,1,5,3)}}
};
static volatile uint32_t pattern[16][16];
static volatile uint32_t playing=1,listen_only,preview_note;
/* Per-record controls travel with the cut. Global bus controls stay put. */
enum { PITCH, COLOR, LENGTH, PAN, SHIFT, SPAN, GHOST, LEVEL, ROUTE, NTRIM };
static const uint8_t neutral[NTRIM]={12,64,50,50,0,16,0,80,54};
static volatile uint8_t trims[16][NTRIM];
static volatile int lid=100,regen=50,width=70;
static int phase_of(int id,uint32_t step)
{
    int span=trims[id][SPAN];
    return (int)((step+span-trims[id][SHIFT]%span)%span);
}
static void flatten(int id)
{
    for (int i=0;i<NTRIM;i++) trims[id][i]=neutral[i];
}
static uint32_t original(int id,int step)
{
    int mark=crate[id].score[step];
    if (mark=='.') return crate[id].stamp[0]&~1u;
    int ghost=mark>='a';
    uint32_t ev=crate[id].stamp[mark-(ghost?'a':'A')];
    return ghost?ev-((VEL(ev)/2)<<8):ev;
}
static void restore_side(int id)
{
    for (int i=0;i<16;i++) pattern[id][i]=original(id,i);
}
static float bounce[2][15034] PLAT_POOL;
typedef struct {
    uint32_t owner;
    int kind,id;
    float p[4],freq[4],env,level,decay,snap,lp,bp,pan;
    float base_fall,ratio,ratio_to,shade,gain,carry,last;
} needle;
static struct {
    needle head[6];
    uint32_t delay,wait,step,heard,preview;
    int pending;
    float duck,wet[2],dc[2],bite,tape_mid,tape_side,master[2];
} deck;

/* The zoo uses the original fold; the decks get a separate soft tape bus. */
static float deck_scrunch(float x,float drive,float grid)
{
    x=wig_limit(x*drive)*4.0f;
    if (x>1.0f) x=2.0f-x;
    else if (x<-1.0f) x=-2.0f-x;
    if (x>1.0f) x=2.0f-x;
    else if (x<-1.0f) x=-2.0f-x;
    return (float)(int)(x*grid+(x<0.0f?-0.5f:0.5f))/grid;
}
static float deck_throw(float x)
{
    if (x>0.85f) return 0.85f+0.15f*wig_limit(x-0.85f);
    if (x<-0.85f) return -0.85f+0.15f*wig_limit(x+0.85f);
    return x;
}
static void tune(needle *h)
{
    int id=h->id;
    h->ratio_to=fm_exp2f(((int)trims[id][PITCH]-12)/12.0f);
    h->decay=1-h->base_fall*fm_exp2f((50-(int)trims[id][LENGTH])*0.047f);
}
static void strike(int id,uint32_t ev)
{
    static const float tails[]={0.49f,0.64f,0.8f,1,1.26f,1.6f,2,2.7f};
    static const float fall[]={0.00034f,0.00038f,0.00079f,0.0016f,0.00035f,0.00052f,
                               0.00069f,0.00024f,0.0013f,0.00095f,0.00052f,0.00014f};
    static const float chord[2][4]={{196,261.63f,329.63f,493.88f},{164.81f,246.94f,261.63f,392}};
    uint32_t owner=1u<<id,n=NOTE(ev),v=SOUND(ev);
    needle *h=deck.head;
    /* Re-strike this sound, otherwise steal the quietest tail. */
    for (int j=0;j<6;j++) {
        needle *q=&deck.head[j];
        if (q->owner==owner && q->kind==(int)v) { h=q; break; }
        if (q->level+q->env<h->level+h->env) h=q;
    }
    *h=(needle){.carry=h->last,.owner=owner,.kind=(int)v,.id=id,.env=(VEL(ev)+1)*0.125f,.snap=1,
                .base_fall=fall[v]/tails[TAIL(ev)],.pan=((int)((id*5+n)%9)-4)*0.064f};
    tune(h); h->ratio=h->ratio_to;
    float hz=pitches[n];
    h->freq[0]=hz;
    switch (v) {
    case THUMP: h->freq[0]=49+6*hz/110; deck.duck=1; break;
    case SUB: h->freq[0]=0.5f*hz; break;
    case DUB: case ORGAN:
        for (int i=0;i<4;i++) h->freq[i]=chord[n>=5][i]*(n>=5?hz/220:hz/110)*(v==ORGAN?1.5f:1);
        break;
    case STRING: h->freq[1]=hz*2.002f; h->freq[2]=hz*3.003f; break;
    case RIM: case WOOD: case BELL:
        h->freq[0]=hz*(v==RIM?3.33f:v==BELL?2:1.5f);
        h->freq[1]=h->freq[0]*(v==BELL?3.94f:1.72f); break;
    default: break;
    }
}
static void deck_keys(void)
{
    uint32_t mask=listen_only?listen_only:playing;
    deck.heard=mask;
    for (int i=0;i<6;i++) if (deck.head[i].owner) tune(&deck.head[i]);
    uint32_t cmd=preview_note;
    if (cmd!=deck.preview) {
        deck.preview=cmd;
        int id=(cmd>>4)&15;
        if (mask>>id&1) strike(id,pattern[id][cmd&15]);
    }
}
static void deck_step(uint32_t t)
{
    for (int id=0;id<16;id++) if (deck.heard>>id&1) {
        int s=phase_of(id,t);
        uint32_t ev=pattern[id][s];
        if (ev&1u) strike(id,ev);
        else if (trims[id][GHOST]>((s*37+id*13)%100)) {
            uint32_t answer=pattern[id][(s+13)&15];
            if (answer&1u) strike(id,(answer&~(7u<<8))|((VEL(answer)/2)<<8));
        }
    }
}
static void deck_tick(uint32_t t)
{
    deck.step=t; deck.pending=1;
    deck.wait=(t&1u)?(uint32_t)(live[2]*live[2]*16/100):0;
}
static float sound(needle *h,float noise,float juice,float bite)
{
    h->ratio+=0.003f*(h->ratio_to-h->ratio);
    float hz=h->freq[0]*h->ratio,x=h->snap,a,b,f,out=0;
    h->level+=0.038f*(h->env-h->level);
    h->env*=h->decay; h->snap*=h->kind==THUMP?0.9962f:0.99939f;
    switch (h->kind) {
    case THUMP:
        out=1.20f*wig_osc(h->p,hz+x*(125+52*juice))+0.12f*noise*x*x; break;
    case SUB:
        a=wig_osc(h->p,hz);
        f=0.013f+x*(0.01f+juice*juice*0.23f);
        h->lp+=f*h->bp;
        h->bp+=f*(1-2*h->p[0]-h->lp-(0.82f-0.55f*juice)*h->bp);
        out=(0.80f*a+(0.27f+juice)*wig_limit(h->lp+juice*h->bp))*(1-0.72f*deck.duck);
        out+=bite*bite*(wig_limit(2.4f*out)-0.88f*out); break;
    case HAT: case BRUSH: case PALM:
        h->lp+=(0.20f+hz*0.00072f)*(noise-h->lp);
        a=noise-h->lp; h->bp+=0.32f*(a-h->bp);
        out=h->kind==HAT?0.57f*(a-h->bp):h->kind==BRUSH?0.43f*a:
            (0.53f*a+0.13f*noise)*((x>0.87f || (x<0.77f && x>0.67f) || x<0.57f)?1:0.18f);
        break;
    case WOOD: case RIM: case BELL:
        a=wig_osc(h->p,hz); b=wig_osc(h->p+1,h->freq[1]*h->ratio);
        out=(h->kind==BELL?0.44f:0.56f)*(a+x*(0.60f*b+0.16f*noise)); break;
    case DUB: case ORGAN:
        for (int i=0;i<4;i++) {
            a=wig_osc(h->p+i,h->freq[i]*h->ratio);
            out+=h->kind==DUB?(0.52f*a+(1-2*h->p[i])*0.66f)*(i==3?0.24f:0.39f):
                0.28f*a+0.13f*x*a*(3-4*a*a);
        }
        f=0.05f+x*(0.14f+0.27f*juice+0.12f*bite);
        h->lp+=f*h->bp; h->bp+=f*(out-h->lp-0.81f*h->bp);
        out=h->lp+0.32f*h->bp; break;
    case BUBBLE:
        a=wig_osc(h->p,hz*(1+x*x*juice));
        out=0.62f*fm_sinf(FM_TWO_PI*h->p[0]+a*x*(1+4*juice)); break;
    case STRING:
        out=(1-x)*0.34f*(wig_osc(h->p,hz)+wig_osc(h->p+1,h->freq[1]*h->ratio)+0.71f*wig_osc(h->p+2,h->freq[2]*h->ratio)); break;
    }
    float colour=trims[h->id][COLOR]*0.01f;
    if (h->kind==HAT || h->kind==BRUSH || h->kind==PALM) {
        out*=1.8f;
        colour+=0.68f*(1-colour);
    }
    h->shade+=(0.004f+0.93f*colour*colour*colour)*(out-h->shade);
    h->gain+=0.014f*(trims[h->id][LEVEL]*0.0125f-h->gain);
    h->carry*=0.95f;
    h->last=h->shade*h->level*h->gain+h->carry;
    return h->last;
}
static void deck_sample(float noise,float body,float bite,float wiggle,float space,float *l,float *r)
{
    if (deck.pending) {
        if (deck.wait) deck.wait--;
        else { deck.pending=0; deck_step(deck.step); }
    }
    deck.bite+=0.0015f*(bite-deck.bite);
    bite=deck.bite;
    float low=0,low_side=0,mid=0,side=0,send=0;
    for (int i=0;i<6;i++) {
        needle *h=deck.head+i;
        if (h->level+h->env<0.00008f) continue;
        if (!(deck.heard&h->owner)) h->env*=0.987f;
        float x=sound(h,noise,body,bite);
        float pan=((int)trims[h->id][PAN]-50)*0.016f;
        if (h->kind<=SUB) {
            low+=x; low_side+=x*pan;
            send+=x*0.004f*trims[h->id][ROUTE];
        } else {
            mid+=x; side+=x*(pan+h->pan*(0.7f+wiggle));
            send+=x*(h->kind==DUB?1.55f:h->kind==HAT || h->kind==BRUSH?0.16f:0.75f)*trims[h->id][ROUTE]*(1.0f/54);
        }
    }
    deck.duck*=0.9996f;
    /* Dotted eighths. Low sounds feed less tape than stabs. */
    uint32_t j=deck.delay;
    for (int i=0;i<2;i++) {
        deck.wet[i]+=0.265f*(bounce[i][j]-deck.wet[i]);
        deck.dc[i]+=0.022f*(deck.wet[i]-deck.dc[i]);
    }
    float left=deck.wet[0]-deck.dc[0],right=deck.wet[1]-deck.dc[1];
    float fb=0.10f+0.70f*regen*0.01f+0.15f*space;
    bounce[0][j]=deck_throw(space*send+fb*right);
    bounce[1][j]=deck_throw(fb*left);
    if (++deck.delay==15034) deck.delay=0;
    float drive=1+2*bite*bite,mix=0.60f*bite*bite,tone=0.68f-0.31f*bite;
    deck.tape_mid+=tone*(mid-deck.tape_mid);
    deck.tape_side+=tone*(side-deck.tape_side);
    mid+=mix*(wig_limit(deck.tape_mid*drive)-mid);
    side+=mix*(wig_limit(deck.tape_side*(1+0.65f*bite))-side);
    float spread=low_side+side+(left-right)*0.007f*width;
    float center=low+mid+0.5f*(left+right);
    float cutoff=0.005f+0.0000995f*lid*lid;
    deck.master[0]+=cutoff*(center+spread-deck.master[0]);
    deck.master[1]+=cutoff*(center-spread-deck.master[1]);
    *l=deck.master[0]; *r=deck.master[1];
}
