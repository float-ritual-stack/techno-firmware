/* SPDX-License-Identifier: MPL-2.0 */
/* 44100 Hz pulse and grit; 11025 Hz bowed strings, fragments and room.
 * One clock in integer units, one random stream for the score, another
 * for surface noise. UI never mutates a playing voice. */
#include "fastmath.h"
static volatile int up_knob[4]={74,66,42,46},up_run=1,up_side,up_hold,up_mute,up_seed=1;
static volatile uint32_t up_key,up_step,up_hit[4];
static volatile int up_weather,up_playing,up_tint,up_palm=-1,up_bloom;
static float up_room[4][1152] PLAT_POOL,up_echo[5000] PLAT_POOL;
static struct {
    uint32_t tick,step,rand,noise,seed,key,lfo[3],frame,manual;
    int side,weather,rest,late,idx[4],cursor,wait,note;
    float kp,kick,drop,pedal[2],brush,grain,dust[2],hp[2],skin[2];
    float shape,wind,flutter,bias,g[4],rise[4],out,level[6],p[6][2];
    float lp[2],dc[2],wall[4],rumble[4],bow[2],slope[2];
    float cut,attack,phase[3],freq[3],filter,fog,shade,bloom,colour;
} u;
static uint32_t up_next(void)
{
    u.rand=u.rand*1664525u+1013904223u;
    return u.rand>>16;
}
static float up_osc(float *ph,float inc)
{
    *ph+=inc;
    if (*ph>=1) *ph-=1;
    return fm_sin_turns(*ph);
}
static float up_wave(int i,uint32_t rate)
{
    u.lfo[i]+=rate;
    return fm_sin_turns((float)(u.lfo[i]>>8)*(1.0f/16777216));
}
static void up_strike(int k,float gain)
{
    static const float scale[2][8]={{138.59f,155.56f,174.61f,207.65f,233.08f,261.63f,311.13f,392},
                                    {130.81f,146.83f,155.56f,196,233.08f,261.63f,293.66f,392}};
    float f=scale[u.side][k&7]*(k>=8?2:1)*(1.0f/11025);
    u.freq[0]=f; u.freq[1]=f*1.4983f; u.freq[2]=f*2.002f;
    u.attack=0; u.cut=gain; up_hit[3]++;
}
#include "crank.h"
#include "room_sound.h"
static void up_advance(void)
{
    uint32_t t=u.step++,s=t&15,bar=t>>4;
    up_step=t;
    if (!(s&3)) {
        int requested=up_side;
        if (requested<2) u.side=requested;
        up_playing=u.side;
        if (!s) {
            if (u.seed!=(uint32_t)up_seed) { u.seed=up_seed; u.rand=u.seed*2654435761u; }
            if (!(bar&15) && bar && !up_hold) u.weather=(u.weather+1)&3;
            up_weather=u.weather;
            u.rest=!up_hold && (bar&7)==7 && (up_next()&3)==0;
        }
        if (!(u.rest && s==12)) {
            if (!u.side) u.kp=0;
            u.kick=u.drop=1; up_hit[0]++;
        }
    }
    if (u.manual) u.manual--;
    /* Sparse five-step opportunities. Probability selects phrases, not
     * sixteenths of endless melody. The manual voice takes precedence. */
    if (u.wait) u.wait--;
    else if (!u.manual && !(u.step%5) && (up_next()%100)<(uint32_t)(up_knob[3]*(0.17f+0.35f*u.bias))) {
        static const int motif[]={3,6,5,1,3,7,5};
        u.note=motif[(bar+u.seed)%7];
        up_strike(u.note,0.84f); u.wait=5+(int)(up_next()%11);
    }
    u.late=(s&1)?614:0;

}
static void up_control(void)
{
    static const float weather[]={0.23f,0.69f,0.92f,0.12f};
    if (!up_hold) {
        u.wind=up_wave(0,127930u); u.flutter=up_wave(1,1068770u);
        u.shape=up_wave(2,37710u);
        u.bias+=0.00016f*(weather[u.weather]-u.bias);
    }
    int palm=up_palm;
    if (palm>=0) u.colour+=0.012f*(palm/6.0f-u.colour);
    u.bloom+=(palm>=0?0.006f:0.00052f)*((palm>=0?1:0)-u.bloom);
    up_bloom=(int)(u.bloom*100);
    up_tint=(int)(u.bias*100);
    for (int i=0;i<4;i++) {
        float target=(up_mute>>i&1)?0:up_knob[i]*0.01f;
        u.rise[i]=(target-u.g[i])*0.00115f;
    }
    uint32_t request=up_key;
    if (u.key!=request) { u.key=request; up_strike((int)(request&15),1); u.manual=15; }
}
static void up_strings(void)
{
    static const float voices[2][6]={{138.59f,207.65f,261.63f,311.13f,392,415.30f},
                                     {130.81f,196,233.08f,293.66f,311.13f,392}};
    static const int len[]={593,773,983,1109};
    float width=u.side?0.44f:0.72f;
    float arch=0.5f+0.38f*u.shape+0.12f*u.wind;
    arch+=u.bloom*(u.colour-arch);
    float mass=u.side?0.56f+0.20f*u.bias:0.14f+0.78f*u.bias;
    float target[]={0.41f,0.48f,0.19f+0.45f*mass,0.50f*mass,0.45f*(1-arch),0.50f*arch};
    float pair[2]={0,0};
    float wow=(1+0.002f*u.wind+0.0006f*u.flutter)*(1.0f/11025);
    for (int i=0;i<6;i++) {
        u.level[i]+=0.00006f*(target[i]-u.level[i]);
        float hz=voices[u.side][i]*wow;
        for (int j=0;j<2;j++) {
            float a=up_osc(&u.p[i][j],hz*(j?1.0021f:0.9979f));
            float ramp=2*u.p[i][j]-1;
            pair[j]+=u.level[i]*(0.46f*a-0.58f*ramp+0.14f*(2*a*a-1));
        }
    }
    float tone=0.17f+0.41f*u.g[1]+0.19f*u.bias;
    tone+=u.bloom*(0.07f+0.82f*u.colour-tone);
    float sum=0;
    for (int i=0;i<2;i++) {
        u.lp[i]+=tone*(pair[i]-u.lp[i]);
        u.dc[i]+=0.091f*(u.lp[i]-u.dc[i]); pair[i]=u.lp[i]-0.40f*u.dc[i];
    }
    float v[4];
    for (int i=0;i<4;i++) {
        u.wall[i]+=0.56f*(up_room[i][u.idx[i]]-u.wall[i]);
        u.rumble[i]+=0.027f*(u.wall[i]-u.rumble[i]);
        v[i]=u.wall[i]-u.rumble[i]; sum+=0.5f*v[i];
    }
    for (int i=0;i<4;i++) {
        up_room[i][u.idx[i]]=0.88f*(v[i]-sum)+0.26f*pair[i&1]*(i<2?1:-1);
        if (++u.idx[i]==len[i]) u.idx[i]=0;
    }
    float key=0;
    if (u.cut>0.0001f) {
        float mod=up_osc(&u.phase[2],u.freq[2]);
        key=up_osc(&u.phase[0],u.freq[0]*(1+0.85f*u.bias*u.cut*mod))
            +up_osc(&u.phase[1],u.freq[1])+mod;
        u.attack+=0.023f*(1-u.attack); u.cut*=0.99912f;
    }
    u.filter+=(0.16f+0.52f*u.cut)*(key*u.attack*u.cut*0.095f-u.filter);
    u.fog+=0.37f*(up_echo[u.cursor]-u.fog);
    u.shade+=0.035f*(u.fog-u.shade);
    up_echo[u.cursor]=u.filter+(0.47f+0.23f*u.bias)*(u.fog-u.shade);
    if (++u.cursor>=(u.side?4864:3938)) u.cursor=0;
    pair[0]+=0.83f*(v[0]+v[2]-v[3]); pair[1]+=0.83f*(v[1]+v[3]-v[2]);
    float centre=0.5f*(pair[0]+pair[1]),spread=0.5f*width*(pair[0]-pair[1]);
    float hz=(u.side?97.999f:103.826f)*wow;
    centre+=0.19f*(up_osc(&u.pedal[0],hz)+up_osc(&u.pedal[1],hz*1.003f));
    float amp=u.g[1]*(0.17f+0.15f*mass)*(1-0.2f*u.g[0]*u.kick)*(1+0.34f*u.bloom);
    for (int i=0;i<2;i++) {
        float y=amp*(centre+(i?-spread:spread))+u.g[3]*(u.filter+(i?0.92f:0.57f)*u.fog);
        u.slope[i]=0.25f*(y-u.bow[i]);
    }
}
static void up_sample(int32_t *lr,float master)
{
    /* Only one graph runs at once. Cross the seam on a beat and use a
     * short gain ramp on both sides, not a simultaneous CPU spike. */
    static float seam=1;
    int target=up_side;
    int graph=up_playing<2?0:up_playing;
    if ((target<2?0:target)!=graph) {
        int edge=graph==3?(!sq.tick && !(sq.step&3u)):
                 graph==2?(!(cr.step&3u) && cr.phase<cr.rate):
                          (u.tick>=110250u && !(u.step&3));
        if (edge || seam<1) {
            seam-=0.006f;
            if (seam<=0) {
                seam=0; graph=target<2?0:target;
                if (graph) up_playing=graph;
                else { up_playing=u.side; u.step=(u.step+3u)&~3u; u.tick=110250u; }
            }
        }
    } else if (seam<1) seam=fm_minf(1,seam+0.006f);
    master*=seam;
    if (graph==3) { sr_sample(lr,master); return; }
    if (graph==2) { cr_sample(lr,master); return; }
    if (u.tick>=110250u) { u.tick-=110250u; up_advance(); }
    if (!(u.frame&31)) up_control();
    if (u.late>=0 && !u.late--) {
        int s=up_step&15;
        if ((0x4444>>s)&1) { u.grain=0.75f; up_hit[2]++; }
        if ((0x8208>>s)&1) u.grain=0.32f;
        if (!(s&3)) u.brush=0.29f;
    }
    u.tick+=u.side?17:21;
    for (int i=0;i<4;i++) u.g[i]+=u.rise[i];
    if (!(u.frame++&3)) up_strings();
    float base=up_osc(&u.kp,((u.side?65.406f:69.296f)+(u.side?55:82)*u.drop*u.drop+(u.side?0:8)*u.kick)*(1.0f/44100));
    float thud=base*(0.90f+0.12f*base*base)+0.11f*(2*base*base-1)*u.kick;
    float amp=u.side?0.24f+0.45f*u.kick:0.85f*u.kick*(1-u.drop*u.drop);
    u.kick*=u.side?0.99961f:0.999778f-0.000027f*u.wind; u.drop*=0.9976f;
    float bottom=u.g[0]*amp*thud;
    u.grain*=0.99937f; u.brush*=0.9983f;
    for (int i=0;i<2;i++) {
        u.noise=u.noise*1664525u+1013904223u;
        float r=(u.noise>>16)*(1.0f/32768)-1;
        if (r>0.996f-0.042f*u.grain) u.dust[i]=((int)(u.noise&65535)-32768)*(1.0f/32768);
        u.dust[i]*=0.87f;
        float x=(u.grain*0.55f+u.brush)*r+u.dust[i]*(0.12f+u.grain);
        u.skin[i]+=(u.side?0.58f:0.37f)*(x-u.skin[i]);
        u.hp[i]+=0.145f*(u.skin[i]-u.hp[i]);
        u.bow[i]+=u.slope[i];
        float y=bottom+u.bow[i]+u.g[2]*0.69f*(u.skin[i]-u.hp[i]);
        lr[i]=(int32_t)(master*y/(1+0.61f*fm_fabsf(y)));
    }
}
