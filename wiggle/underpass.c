/* Two studies for a possible cartridge. Host render only, 44.1 kHz.
 * No sample material. The same pulse below two different ways of holding
 * a chord: overlapping bows or a stationary cloud with a moving interior. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "fastmath.h"
static float osc(float *p,float hz)
{
    *p+=hz*(1.0f/44100);
    if (*p>=1) *p-=1;
    return fm_sin_turns(*p);
}
static float ease(float x)
{
    return x<0?0:x>1?1:x*x*(3-2*x);
}
static uint32_t seed=7919;
static float noise(void)
{
    seed=1664525u*seed+1013904223u;
    return (int)(seed>>8)*(1.0f/8388608)-1;
}
/* Four lossy paths, mixed orthogonally. Diffuse the chord, not the kick. */
static void room(float a,float b,float *l,float *r)
{
    static const int len[]={2371,3109,3923,4441};
    static int idx[4];
    static float buf[4][4441],pole[4],dc[4];
    float v[4];
    for (int i=0;i<4;i++) {
        pole[i]+=0.29f*(buf[i][idx[i]]-pole[i]);
        dc[i]+=0.006f*(pole[i]-dc[i]); v[i]=pole[i]-dc[i];
    }
    float sum=0.5f*(v[0]+v[1]+v[2]+v[3]);
    for (int i=0;i<4;i++) {
        buf[i][idx[i]]=0.89f*(v[i]-sum)+0.29f*(i&1?a:b)*(i<2?1:-1);
        if (++idx[i]==len[i]) idx[i]=0;
    }
    *l=v[0]+v[2]-v[3]; *r=v[1]+v[3]-v[2];
}
static void sample(int still,int n,int frames,float *left,float *right)
{
    /* D pedal. The two upper neighbours E and F never quite arrive together. */
    static const float notes[]={110,146.83f,174.61f,220,261.63f,329.63f,349.23f};
    static const float shape[4][7]={
        {0.72f,0.65f,0.27f,0.56f,0.18f,0.36f,0},
        {0.28f,0.52f,0.85f,0.38f,0.55f,0,0.22f},
        {0.55f,0.67f,0.12f,0.49f,0.26f,0.40f,0},
        {0.36f,0.42f,0.69f,0.25f,0.35f,0,0.08f}
    };
    static float bow[7][2],level[7],warp,breath,sway,lp[2],fuzz,brush;
    static float kp,kick,drop,bp,sub,dip,bed,tick,grain,dust;
    static int click;
    int beat=still?23625:22050,bar=4*beat,within=n%beat;
    int count=n/bar,step=(n%bar)*4/beat;
    float slow=osc(&warp,0.077f),open=osc(&breath,0.036f),wind=osc(&sway,0.173f);
    float rnd=noise();
    fuzz+=0.047f*(rnd-fuzz);
    float a=0,b=0;
    for (int i=0;i<7;i++) {
        int row=((n+(6-i)*beat/2)/(4*bar))&3;
        float target=still?shape[0][i]:shape[row][i];
        if (still && i==4) target=0.18f+0.12f*open;
        level[i]+=(target-level[i])*(target>level[i]?0.000022f:0.000012f);
        float pressure=0.76f+0.14f*(i&1?slow:-slow)+0.10f*(i%3?open:wind);
        float pitch=notes[i]*(1+0.00089f*wind+0.0015f*slow+0.0009f*fuzz);
        for (int j=0;j<2;j++) {
            float p=osc(&bow[i][j],pitch*(j?1.0019f:0.9983f));
            float ramp=bow[i][j]*2-1;
            float x=level[i]*pressure*(0.49f*p-0.42f*ramp+0.09f*p*ramp);
            a+=x*(j?0.35f:0.65f); b+=x*(j?0.65f:0.35f);
        }
    }
    float tone=0.074f+0.022f*open+0.018f*slow;
    lp[0]+=tone*(a-lp[0]); lp[1]+=tone*(b-lp[1]);
    float hall_l,hall_r;
    room(lp[0],lp[1],&hall_l,&hall_r);
    /* Behind the pulse, one small patch of grit on the late sixteenth. */
    int at=n%bar-step*beat/4;
    if (at==(step&1?beat/28+1:1)) {
        if ((0x4484>>step)&1) tick=1;
        if ((0x2288>>step)&1) grain=0.55f;
    }
    if (rnd>0.99952f) click=16;
    dust+=0.31f*((click>0?rnd:0)-dust);
    if (click>0) click--;
    brush+=0.35f*(rnd-brush);
    float fleck=(0.07f*tick+0.04f*grain)*(brush-fuzz)+dust*(0.021f+0.085f*grain);
    tick*=0.9984f; grain*=0.99971f;
    if (!within && count>=1 && (still || count%16!=12)) { kp=0; kick=drop=dip=1; }
    if (within==beat/2) sub=1;
    float pulse=osc(&kp,53+drop*68)*kick;
    kick*=0.99971f; drop*=0.9983f; dip*=0.99961f;
    bed+=0.0015f*(sub-bed); sub*=0.99986f;
    float low=osc(&bp,36.71f);
    float weight=0.32f*pulse+(0.041f+0.14f*bed)*(low+0.28f*fm_sin_turns(bp*2-(bp>=0.5f?1:0)));
    float pad=(still?0.15f:0.18f)*(1-0.20f*dip);
    float fade=ease(n/88200.0f)*ease((frames-n)/132300.0f);
    *left=fade*(weight+fleck+pad*(lp[0]+0.74f*hall_l));
    *right=fade*(weight+fleck*(0.92f+0.31f*wind)+pad*(lp[1]+0.74f*hall_r));
}
#include "afterimage.h"
int main(int argc,char **argv)
{
    int still=argc>1 && atoi(argv[1]);
    int second=argc>2 && atoi(argv[2]);
    int frames=second?(still?96*1764000/17:112*84000):(still?23625:22050)*4*40;
    for (int n=0;n<frames;n++) {
        float pair[2];
        if (second) study(still,n,frames,pair,pair+1);
        else sample(still,n,frames,pair,pair+1);
        if (fwrite(pair,sizeof(float),2,stdout)!=2) return 1;
    }
    return 0;
}
