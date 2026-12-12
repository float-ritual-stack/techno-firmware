/* SPDX-License-Identifier: MPL-2.0 */
/* Audio owns the transport, instruments, tape and gesture recorder. */
static const float pitches[8]={110,130.81f,146.83f,164.81f,196,220,261.63f,293.66f};
static int part(int id,int lane) { return (id>>(lane*2))&3; }
static int replace_part(int id,int lane,int v)
{
    int shift=lane*2;
    return (id & ~(3<<shift)) | ((v&3)<<shift);
}
static volatile uint32_t cue,poke,smack,position,accepted,score;
static volatile int run=1,dj=1,mute,knobs[4]={62,34,52,36};
static volatile int record=36,caught,heat,cart_want,ghost_want,ghost_phase;
static volatile int live[4]={62,34,52,36}, swell_want,swell_step;
static int ghost_values[4];
static void macros(void)
{
    static const int peak[4]={100,76,94,100};
    int n=swell_step;
    int amount=!swell_want?0:n<=16?n*4:80-n;
    for (int i=0;i<4;i++) {
        int base=ghost_phase==2?ghost_values[i]:knobs[i];
        live[i]=base+(peak[i]-base)*amount/64;
    }
}
static int insect(uint32_t step) { return (int)(((step>>2)*13u+(step>>4)*2u+1u)&3u); }
/* The zoo send is already bounded by deck_throw. Store Q15, leaving
 * the stereo tape and the device loader their own space in the pool. */
#include "songbook.h"
/* Longest dotted eighth at 84 BPM. Keep writing through changes of tempo. */
#define ECHO_FRAMES 23625u
static int16_t repeats[ECHO_FRAMES] PLAT_POOL;
static uint32_t step_rate=88,echo_time=15034;
static void song_clock(int cart)
{
    int bpm=cart==1?songs[song].bpm:132;
    step_rate=(uint32_t)(bpm*2/3);
    echo_time=(uint32_t)((1984500+bpm/2)/bpm);
}
static struct {
    uint32_t clock,step,rng,last_poke,last_smack,delay;
    float vp,v,vhz,fire,wet,fade;
    int fill,bug,cart,writing,frame;
    uint8_t gestures[32][4];
} audio;
static float wig_osc(float *p,float hz)
{
    *p+=hz*(1.0f/44100);
    if (*p>=1) *p-=1;
    return fm_sin_turns(*p);
}
static float wig_limit(float x) { return x/(1+(x<0?-x:x)); }
#include "decks.h"
#include "zoo.h"
#include "calls.h"
#include "tape.h"
static uint32_t last_change;
static void take_record(uint32_t req)
{
    record=(int)(req&255u); accepted=req; last_change=audio.step;
}
static void wig_tick(void)
{
    uint32_t t=audio.step++, s=t&15u;
    if (!(s&3u)) {
        if (audio.cart==1 && song!=song_want) {
            song=song_want; song_clock(1);
        }
        uint32_t req=cue;
        if (accepted!=req) take_record(req);
        else if (audio.cart && automatic(audio.cart) && t && !(t&63u) && t-last_change>=64) {
            int lane=1+(int)((t/64u-1u)%3u);
            record=replace_part(record,lane,part(record,lane)+1);
        }
        caught=0;
    }
    position=t;
    if (ghost_want) {
        if (!ghost_phase) { audio.writing=1; audio.frame=0; }
        for (int i=0;i<4;i++) {
            if (audio.writing) audio.gestures[audio.frame][i]=(uint8_t)knobs[i];
            ghost_values[i]=audio.gestures[audio.frame][i];
        }
        ghost_phase=audio.writing?1:2;
        if (++audio.frame==32) { audio.frame=0; audio.writing=0; }
    } else ghost_phase=0;
    if (swell_want && swell_step<80) swell_step++;
    macros();
    if (audio.cart) zoo_tick(audio.cart,t);
    else deck_tick(t);
    if (audio.cart==1) sing_tick(t);
    if (audio.fill) {
        static const uint8_t riff[4][4]={{0,1,3,5},{5,3,1,0},{2,2,2,6},{7,0,6,1}};
        audio.vhz=pitches[riff[audio.bug][4-audio.fill]]*3;
        audio.v=0.86f; audio.fill--;
    }
}
static void wig_gestures(void)
{
    uint32_t key=poke,hit=smack,req=cue;
    if ((req&256u) && req!=accepted) take_record(req);
    if (!cart_want) deck_keys();
    if (key!=audio.last_poke) {
        audio.last_poke=key;
        audio.fire=fm_minf(1,audio.fire+0.33f);
        if (cart_want==1) feed(key&15u);
    }
    if (hit!=audio.last_smack) {
        audio.last_smack=hit;
        if (!caught && (int)(hit&3u)==insect(position)) {
            caught=1; score++; audio.fill=4; audio.bug=(int)(hit&3u);
            audio.v=1; audio.vhz=784;
        }
    }
}
void app_render(int32_t *lr,uint32_t n,uint32_t master_q12)
{
    int want=cart_want,fx=trick;
    float gain=(float)master_q12*(8300000.0f/4096);
    if (!run) {
        for (uint32_t i=0;i<n*2;i++) lr[i]=0;
        audio.last_poke=poke; audio.last_smack=smack;
        return;
    }
    if (!ghost_want) ghost_phase=0;
    if (!swell_want) swell_step=0;
    macros();
    wig_gestures();
    try_sound();
    for (uint32_t i=0;i<n;i++) {
        /* Swap the band through a tiny dip, without running two DSP graphs
         * concurrently. Delay memory carries across the two zoo carts. */
        if (audio.cart!=want) {
            audio.fade-=0.006f;
            if (audio.fade<=0) {
                if (audio.cart==1) {
                    throat.n=throat.next=0; throat.env=throat.out=0;
                    calling=-1; responding=phrase_size=0;
                }
                audio.fade=0; audio.cart=want;
                if (want==1) song=song_want;
                song_clock(want);
                if (!want) {
                    deck.pending=0;
                    for (int j=0;j<6;j++) deck.head[j]=(needle){0};
                    deck.duck=0;
                    deck_step(position);
                    zoo.cart=0;
                }
            }
        } else if (audio.fade<1) audio.fade=fm_minf(1,audio.fade+0.006f);
        if (audio.clock>=441000u) { audio.clock-=441000u; wig_tick(); }
        audio.clock+=step_rate;
        audio.rng=audio.rng*1664525u+1013904223u;
        float noise=(float)(audio.rng>>16)*(1.0f/32768)-1;
        float juice=live[0]*0.01f, grit=live[1]*0.01f, bend=live[2]*0.01f, space=live[3]*0.01f;
        float left=0,right=0,v=0;
        if (audio.cart==1) v=sing(juice,bend);
        else if (audio.v>0.00005f) {
            float mod=wig_osc(&audio.vp,audio.vhz*(1+bend*audio.v*audio.v));
            v=audio.v*fm_sinf(6.283185f*audio.vp+mod*(1+audio.fire*8+3*grit));
            audio.v*=0.99982f;
        }
        if (audio.fire>0.00001f) audio.fire*=0.999988f;
        if (audio.cart) {
            zoo_sample(audio.cart,noise,juice,grit,bend,space,&left,&right);
            uint32_t read=audio.delay+ECHO_FRAMES-echo_time;
            if (read>=ECHO_FRAMES) read-=ECHO_FRAMES;
            float echo=(float)repeats[read]*(1.0f/32767);
            audio.wet+=0.18f*(echo-audio.wet);
            float send=audio.cart==1?0.235f:0.19f;
            repeats[audio.delay]=(int16_t)(32767*deck_throw(space*(send*(left+right)+0.58f*v)+audio.wet*(0.21f+space*0.67f)));
            if (audio.cart==1) {
                /* Keep the bass round without pushing the whole band into
                 * the output curve. Use the dark return, not the raw tap. */
                left=left*0.96f+space*audio.wet*0.43f;
                right=right*0.96f+space*audio.wet*0.69f;
            } else {
                left=left*1.35f+space*echo*0.6f;
                right=right*1.35f+space*echo;
            }
            if (audio.cart==2 && grit>0.5f) {
                float crush=(grit-0.5f)*1.45f;
                left+=crush*(deck_scrunch(left,3,9)-left);
                right+=crush*(deck_scrunch(right,3,9)-right);
            }
            bounce[0][deck.delay]=bounce[1][deck.delay]=0;
            if (++deck.delay==15034) deck.delay=0;
        } else {
            deck_sample(noise,juice,grit,bend,space,&left,&right);
            repeats[audio.delay]=0; audio.wet=0;
        }
        if (++audio.delay==ECHO_FRAMES) audio.delay=0;
        if (audio.cart==1) {
            zoo.soft[0]+=0.59f*(left+0.40f*v-zoo.soft[0]);
            zoo.soft[1]+=0.59f*(right+0.40f*v-zoo.soft[1]);
            left=zoo.soft[0]*audio.fade; right=zoo.soft[1]*audio.fade;
        } else {
            left=(left+0.56f*v)*audio.fade;
            right=(right+0.56f*v)*audio.fade;
        }
        tape_splice(fx,&left,&right);
        lr[2*i]=(int32_t)(gain*wig_limit(left));
        lr[2*i+1]=(int32_t)(gain*wig_limit(right));
    }
    if (audio.cart==1 && throat.env<0.08f) { calling=-1; responding=0; }
    heat=(int)(audio.fire*100);
    frenzy=fx?(int)fm_minf(100,(float)tape.age*0.005f):heat;
}
void app_init(void)
{
    audio.clock=441000u;
    for (int i=0;i<16;i++) { flatten(i); restore_side(i); }
}
void app_panic(void) { run=0; }
