/* SPDX-License-Identifier: MPL-2.0 */
/* SAME ROOM. One clock, four players and a fifth (white) overdub.
 * Score changes never reinitialise a voice, phase, send, or return. */
#define SR_STEP 5250u /* exactly 126 bpm at 44100 */
enum { SR_WEIGHT,SR_HEAT,SR_LIGHT,SR_SPACE, SR_KICK,SR_BASS,SR_WOOD,SR_KEYS,
       SR_BOW,SR_ROOT,SR_ODDS,SR_GENE, SR_HITS,SR_SIZE,SR_ROT,SR_LANE,
       SR_SRC,SR_DST,SR_DEPTH,SR_TIME, SR_SRC2,SR_DST2,SR_DEPTH2,SR_TIME2,
       SR_FORM,SR_TONAL,SR_MUT,SR_MOD, SR_N };
/* A zero for HITS/SIZE means follow the score; HITS=1 means zero hits. */
static volatile int sr_p[SR_N]={61,45,46,43, 82,67,48,68, 51,0,85,24, 0,0,0,2,
                                0,0,68,17, 1,2,64,3, 1,1,1,1};
static volatile int sr_pos[4],sr_len[4],sr_meter[4],sr_scene,sr_mute,sr_sub;
static volatile uint32_t sr_bits[4],sr_white,sr_clock;
static volatile int sr_hold,sr_drop,sr_part,sr_key,sr_cv[2],sr_travel,sr_pending=-1;
static volatile int sr_ring[4][3];
static volatile uint32_t sr_request,sr_audition,sr_cell[16];
static const char *const sr_names[]={"ARCH","SPOKES","RAIN","FREIGHT","RELAY","HOLLOW","DAWN"};
static const char *const sr_sections[]={"DOOR","TRACK","TURN","CLIMB","AIR","RETURN","GLOW","EXIT"};
typedef struct { uint8_t n,k,r; uint16_t mask; } SrRing;
typedef struct { SrRing lane[4]; uint8_t notes[8]; float bite,tail,spread; } SrScore;
/* An explicit mask where the groove needs a particular limp; otherwise
 * hits distributed over the length, independent of the bar line. */
static const SrScore sr_scores[]={
    {{{16,4,0,0},{16,0,0,0x4444},{16,0,0,0x4248},{16,0,0,0x4088}}, {0,0,3,2,0,4,3,0}, .34f,.74f,.25f},
    {{{16,4,0,0},{7,2,2,0},{11,4,1,0},{13,3,3,0}}, {0,3,0,1,0,4,2,1}, .62f,.35f,.48f},
    {{{16,4,0,0},{16,2,2,0},{13,3,2,0},{16,0,0,0x9249}}, {5,3,6,4,2,5,4,3}, .17f,.11f,.86f},
    {{{16,4,0,0},{16,0,0,0x6aaa},{16,0,0,0x44c4},{16,0,0,0x2040}}, {0,0,0,3,0,1,0,0}, .78f,.24f,.18f},
    {{{16,4,0,0},{16,0,0,0x0484},{16,0,0,0x0202},{16,1,3,0}}, {2,0,3,0,4,2,3,1}, .44f,.42f,.7f},
    {{{16,2,0,0},{16,1,6,0},{11,1,3,0},{16,1,10,0}}, {0,0,2,0,1,0,3,2}, .14f,1,.33f},
    {{{16,4,0,0},{16,0,0,0x0444},{9,2,2,0},{16,0,0,0x2108}}, {3,4,2,1,3,6,2,0}, .2f,.94f,.65f}
};
/* Eight phrases, 192 bars. The mixer is independent of performance trims.
 * Ramp durations in bars. Last four columns are bow, light, send, root. */
static const struct { int start,fade,scene; float amp[5],light,send; int root; } sr_form[]={
    {0, 4,0,{1,.76f,.27f,.38f,.46f},-.10f,.00f,0},
    {16,8,1,{1,.93f,.82f,.83f,.72f}, .05f,.04f,0},
    {48,4,2,{1,.68f,.57f,.94f,.86f}, .01f,.14f,0},
    {72,8,3,{1,1,.97f,.75f,.46f}, .19f,-.08f,0},
    {96,4,5,{0,.12f,.09f,.64f,1},-.19f,.32f,5},
    {112,4,4,{1,.88f,.76f,.91f,.65f},.10f,.08f,5},
    {144,8,6,{1,.84f,.53f,.78f,1}, .03f,.13f,0},
    {176,8,0,{.85f,.41f,.15f,.23f,.62f},-.16f,.16f,0}
};
static struct {
    uint32_t step,tick,rand,request,manual,travel,feedback,phase[2],last[4],marks;
    int ready,scene,from,part,root,interval,bank,rep,repeat,player,automatic,heldNote;
    int queue[8],meter[4];
    float mix[7],origin[7],fade,blend,cv[2],sample[2],shift,heat,light,space,width,air,swell;
} sq;
static unsigned sr_next(void) { sq.rand=sq.rand*1664525u+1013904223u; return sq.rand>>16; }
static float sr_clip(float a) { return a<0?0:a>1?1:a; }
static uint32_t sr_mask(int n,int hits,int rotation)
{
    uint32_t mask=0;
    for (int i=0;i<n;i++) if ((i*hits)%n<hits) mask|=1u<<((i+rotation)%n);
    return mask;
}
static void sr_move(int to)
{
    if (to==sq.scene) return;
    sq.from=sq.scene; sq.scene=to; sq.blend=0; sr_scene=to;
}
static void sr_section(int part)
{
    for (int i=0;i<7;i++) sq.origin[i]=sq.mix[i];
    sq.fade=0; sq.part=part; sr_part=part;
    if (sr_p[SR_FORM]) {
        /* Every other pass exchanges the two busiest machines. */
        int id=sr_form[part].scene;
        if (sq.bank&1) id=id==1?4:id==4?1:id;
        sr_move(id);
    }
}
static void sr_form_tick(void)
{
    if (sr_p[SR_FORM] && !sq.automatic) sr_section(sq.part);
    sq.automatic=sr_p[SR_FORM];
    if (!sr_hold && sq.automatic) {
        int bar=(int)(sq.travel>>4);
        if (!(sq.travel&15)) {
            for (int i=0;i<8;i++) if (bar==sr_form[i].start) sr_section(i);
        }
        int p=sq.part;
        sq.fade=sr_clip(sq.fade+1.0f/(16*sr_form[p].fade));
        float m=sq.fade*sq.fade*(3-2*sq.fade);
        for (int i=0;i<7;i++) {
            float end=i<5?sr_form[p].amp[i]:i==5?sr_form[p].light:sr_form[p].send;
            sq.mix[i]=sq.origin[i]+m*(end-sq.origin[i]);
        }
        /* Four bars of increasing send before a seam, then two bars of
         * release. Lift the room, not the faders on the desk. */
        int next=p==7?192:sr_form[p+1].start;
        sq.swell=sr_clip(sq.swell+(bar>=next-4?1.0f/64:-1.0f/32));
        sr_travel=bar;
        if (++sq.travel==192*16) { sq.travel=0; sq.bank^=1; }
    }
    /* A hand-picked score always gets the full band, even in the break. */
    if (!sq.automatic) {
        sq.swell*=.9f;
        for (int i=0;i<7;i++) {
            float v=i==4?.74f:i<5?1:0;
            sq.mix[i]+=0.09f*(v-sq.mix[i]);
        }
    }
    if (sq.request!=sr_request) {
        sq.request=sr_request; sr_move((int)(sq.request&7)); sr_pending=-1;
    }
    sq.blend=sr_clip(sq.blend+(sr_p[SR_FORM]?1.0f/48:1.0f/16));
    if (!sr_hold && sr_p[SR_TONAL] && sr_p[SR_FORM]) sq.root=sr_form[sq.part].root;
    int key=(sq.root+sr_p[SR_ROOT])%12;
    sr_key=key;
}
/* Two small patch cords: signed depth about 50. S&H samples the seeded
 * stream; a locked shift register stops, including its tap into pitch. */
static void sr_mod_tick(void)
{
    float bus[5]={0};
    int move=!sr_hold && sr_p[SR_MOD];
    if (!sr_hold && sr_p[SR_MUT] && !(sq.step&15)) {
        unsigned bit=(sq.feedback>>7)&1u;
        if ((int)(sr_next()%100)<sr_p[SR_GENE]) bit^=1u;
        sq.feedback=((sq.feedback<<1)|bit)&255u;
        sq.shift=(float)(sq.feedback&7)/3.5f-1;
        sq.interval=(int)((sq.feedback>>3)&3)-1;
        sq.heldNote=(int)(sq.step/64)&7;
    }
    for (int i=0;i<2;i++) {
        int p=SR_SRC+4*i, t=sr_p[p+3];
        if (move) {
            sq.phase[i]+=268435456u/(unsigned)t;
            if (!(sq.step%(uint32_t)(4*t))) sq.sample[i]=(float)sr_next()/32768-1;
            int src=sr_p[p];
            float wave=fm_sin_turns((float)(sq.phase[i]>>8)/16777216);
            float v=src==0?wave:src==1?sq.sample[i]:src==2?sq.shift:
                    src==3?1-2*(float)(sq.step&15)/15:src==4?2*sq.mix[4]-1:
                    wave*(.5f+.5f*sq.cv[1-i]); /* A sees B one tick late */
            sq.cv[i]=v*((sr_p[p+2]-50)*.02f);
        }
        sr_cv[i]=(int)(50+49*sq.cv[i]);
        bus[sr_p[p+1]]+=sq.cv[i];
    }
    sq.light=sr_clip(.01f*sr_p[SR_LIGHT]+sq.mix[5]+.34f*bus[0]);
    sq.heat=sr_clip(.01f*sr_p[SR_HEAT]+.32f*bus[1]);
    sq.space=sr_clip(.01f*sr_p[SR_SPACE]+sq.mix[6]+.36f*bus[2]+sq.swell*.27f);
    sq.width=sr_clip(.54f+.36f*bus[3]); sq.air=sr_clip(.5f+.42f*bus[4]);
}
static void sr_fire(int lane,int pitch,float gain,int scene,int repeat);
static void sr_mark(int lane,int pitch,float gain,int scene,int gen)
{
    if (sr_mute>>lane&1 || (lane==0 && sr_drop)) return;
    sr_fire(lane,pitch,gain,scene,0);
    sq.meter[lane]=(int)(100*gain); sq.last[lane]++;
    /* RELAY: a bass strike can dislodge a washer, a washer can wake a
     * reed. One slot per step, two generations, no recursive calls. */
    if (scene==4 && gen<2 && lane && (int)(sr_next()%100)<35+55*sq.heat) {
        int delay=lane==2?3:2,slot=(sq.step+delay)&7;
        if (!sq.queue[slot]) sq.queue[slot]=(gen+1)*4+(lane==3?1:lane+1);
    }
}
static int sr_condition(int c,unsigned bar)
{
    return !c || (c==1 && !(bar&1)) || (c==2 && (bar&1)) ||
           (c==3 && (bar&3)==3) || (c==4 && (bar&7)==7) || (c==5 && sr_drop);
}
static void sr_player(uint32_t cell,int repeat)
{
    if (sr_mute&8) return;
    sr_fire(4,cell&15,repeat?.47f:.91f,sq.scene,repeat); sq.marks++;
    sq.meter[3]=90;
}
static void sr_tick(void)
{
    if (!sq.ready) {
        sq.ready=1; sq.rand=0x5eedu; sq.feedback=0x95u; sq.blend=1;
        sq.mix[0]=1; sq.mix[1]=.52f; sq.mix[4]=.22f;
    }
    unsigned bar=sq.step>>4, s=sq.step&15;
    sr_clock=sq.step;
    sr_form_tick(); sr_mod_tick();
    int chain=sq.queue[sq.step&7]; sq.queue[sq.step&7]=0;
    uint32_t player=sr_white&(1u<<s);
    sq.rep=sq.repeat=0;
    for (int j=0;j<4;j++) {
        /* Morph by choosing which score supplies a candidate, never by
         * starting a second band. Keep the new downbeat authoritative. */
        int id=(j && sr_next()>sq.blend*65535)?sq.from:sq.scene;
        const SrScore *score=sr_scores+id;
        SrRing r=score->lane[j];
        int n=r.n,h=r.k,rot=r.r; unsigned mask=r.mask;
        int size=sr_ring[j][1],hits=sr_ring[j][0];
        if (size) n=size;
        if (hits) { h=hits-1; mask=0; }
        rot+=sr_ring[j][2];
        if (!mask) mask=sr_mask(n,h>n?n:h,rot);
        else {
            mask&=(1u<<n)-1;
            rot%=n; mask=((mask<<rot)|(mask>>(n-rot)))&((1u<<n)-1);
        }
        int pos=(int)(sq.step%(unsigned)n);
        sr_len[j]=n; sr_bits[j]=mask; sr_pos[j]=pos;
        int hit=mask>>pos&1,gen=0;
        if (j && !hits && id==4 && (chain&3)==j && !hit) { hit=1; gen=chain>>2; }
        int extra=j>=2 && !hits && sq.heat>.55f && (s==15 || s==7) && (bar&3)==3;
        if (extra && !hit) hit=1;
        if (!hit || (player && j==3)) continue;
        int odds=j==1?94:j==2?69:74;
        if (s==3 || pos==0) odds+=16;
        if (s==15) odds-=18;
        if (j && (int)(sr_next()%100)>=(odds+54*(sq.heat-.45f))*sr_p[SR_ODDS]/85) continue;
        int p=score->notes[(pos+sq.heldNote+(j==3?2:0))&7];
        if (j==1) p=(s==14 || id==1 || id==4)?p%4:0;
        if (j==3 && (bar&3)==3 && s>=8) p+=sq.interval;
        float amp=gen?.55f:extra?.56f:j==0?1:pos==0?.97f:.72f+.19f*(float)(sr_next()&255)/255;
        sr_mark(j,p<0?0:p,amp,id,gen);
        if (j==2 && s==14 && (bar&7)==7 && sq.heat>.48f) { sq.rep=2; sq.repeat=-1; }
    }
    if (player) {
        uint32_t c=sr_cell[s];
        if (sr_condition((c>>13)&7,bar) && sr_next()%100<((c>>4)&127)) {
            sr_player(c,0); sq.player=(int)c; sq.rep=1+((c>>11)&3); sq.repeat=1;
        }
    }
}
