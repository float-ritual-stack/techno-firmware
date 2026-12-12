/* SPDX-License-Identifier: MPL-2.0 */
/* Desktop only. Each cut must have notes AND rests, play on its own,
 * and fit the output with two other cuts at the extremes. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "fastmath.h"
#define PLAT_POOL
#include "crate.h"
enum { BAR=80182, BLOCK=256 };
static void reset(unsigned mask)
{
    memset(&audio,0,sizeof audio); memset(&deck,0,sizeof deck);
    memset(bounce,0,sizeof bounce); memset(repeats,0,sizeof repeats);
    memset(&tape,0,sizeof tape); memset(&zoo,0,sizeof zoo);
    memset(ribbon,0,sizeof ribbon);
    position=0; last_change=0; playing=mask;
    app_init(); deck_keys();
}
static double render(int frames,FILE *out)
{
    int32_t data[BLOCK*2];
    double power=0;
    int samples=frames*2;
    while (frames) {
        int n=frames>BLOCK?BLOCK:frames;
        app_render(data,n,4096);
        for (int i=0;i<2*n;i++) {
            assert(data[i]>-8388608 && data[i]<8388608);
            double x=data[i]/8388608.0;
            power+=x*x;
        }
        if (out) assert(fwrite(data,sizeof *data,2*n,out)==(size_t)2*n);
        frames-=n;
    }
    return 10*log10(power/samples);
}
int main(void)
{
    FILE *f=fopen("build/cuts.pcm","wb"); assert(f);
    for (int i=0;i<16;i++) {
        assert(strlen(crate[i].score)==16);
        reset(1u<<i);
        int hits=0;
        for (int k=0;k<16;k++) {
            uint32_t ev=pattern[i][k]; hits+=ev&1u;
            assert(SOUND(ev)<NSOUNDS && phase_of(i,k)==k);
        }
        assert(hits && hits<16);
        double db=render(BAR*2,f);
        printf("%2d %-14s %2d events %.1f dBFS\n",i+1,crate[i].name,hits,db);
        assert(db>-48 && db<-6);
    }
    fclose(f);
    f=fopen("build/stack.pcm","wb"); assert(f);
    reset(1);
    unsigned mask[]={1,3,2,6,7,1};
    for (int i=0;i<6;i++) { playing=mask[i]; render(2*BAR,f); }
    fclose(f);
    f=fopen("build/sculpt.pcm","wb"); assert(f);
    reset(1); render(BAR*2,f);
    for (int i=0;i<64;i++) {
        trims[0][LENGTH]=i<32?50-i:18+(i-32)*2;
        trims[0][COLOR]=i<32?64-i*2:(i-32)*3;
        if (i==32) trims[0][PITCH]=17;
        render(BAR/16,f);
    }
    flatten(0); render(BAR*2,f); fclose(f);
    for (int i=0;i<16;i++) {
        reset((1u<<i)|(1u<<((i+1)%16))|(1u<<((i+2)%16)));
        for (int j=0;j<16;j++) {
            trims[j][LENGTH]=trims[j][COLOR]=trims[j][GHOST]=trims[j][ROUTE]=100;
            trims[j][PITCH]=24; trims[j][SPAN]=j+1;
        }
        regen=knobs[0]=knobs[1]=knobs[3]=100;
        render(2*BAR,NULL);
    }
    return 0;
}
