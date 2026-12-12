/* Host-only: sixty-four bars of the same generator as the interrupt. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>
#define PLAT_POOL
#include "engine.h"
int main(int argc,char **argv)
{
    int which=argc>1?atoi(argv[1]):0;
    up_side=which>=2?2:which;
    if (up_side==2) up_playing=2;
    u.tick=110250; u.bias=0.23f;
    int frames=which==3?44100*36:up_side==2?44100*120:64*1764000/(up_side?17:21);
    int32_t pcm[2];
    unsigned seen=0;
    for (int i=0;i<frames;i++) {
        if (which==3) {
            if (i==6*44100) cr_spin=1;
            if (i==9*44100) cr_spin=0;
            if (i==15*44100) cr_drop=1;
            if (i==19*44100) cr_drop=0;
            if (i==23*44100) { cr_param[LENGTH]=5; cr_push+=12; }
            if (i==28*44100) { cr_mutate++; cr_push+=5; }
        }
        u.out+=0.003f*(1-u.out);
        up_sample(pcm,4960000.0f*u.out);
        seen|=1u<<up_weather;
        assert(abs(pcm[0])<8388608 && abs(pcm[1])<8388608);
        if (fwrite(pcm,sizeof *pcm,2,stdout)!=2) return 1;
    }
    if (which>=2) {
        fprintf(stderr,"wheel: %u steps, %d changes, %d bpm\n",cr.step,cr_changed,cr_bpm);
        assert(cr_changed>0 && cr.step>200 && cr_energy<35);
    } else assert(seen==15 && up_step==1023 && up_hit[3]>0);
    return 0;
}
