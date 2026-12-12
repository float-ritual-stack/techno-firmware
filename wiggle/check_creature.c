/* Desktop comparison: same transport entry, quiet macros and K2 sweep
 * as the listening report, grouped by knob rather than browser events. */
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include "fastmath.h"
#define PLAT_POOL
#include "crate.h"
static FILE *out;
static void play(int frames,int measure)
{
    int32_t data[512]; double energy=0,edge=0,prev=0; int total=frames;
    while (frames) {
        int n=frames>256?256:frames;
        app_render(data,n,4096);
        if (out) assert(fwrite(data,sizeof *data,2*n,out)==(size_t)2*n);
        for (int i=0;i<2*n;i+=2) {
            double x=data[i]/8388608.0;
            assert(fabs(x)<1 && fabs(data[i+1]/8388608.0)<1);
            edge+=(x-prev)*(x-prev); energy+=x*x; prev=x;
        }
        frames-=n;
    }
    if (measure) {
        printf("Creature K2 %d: rms %.1f dBFS, difference/signal %.3f\n",knobs[1],10*log10(energy/total),sqrt(edge/energy));
        assert(energy>1);
    }
}
int main(void)
{
    app_init(); play(65577,0); cart_want=1; play(44100*2,0);
    knobs[0]=29; knobs[1]=4; knobs[2]=34; knobs[3]=0;
    out=fopen("build/chew.pcm","wb"); assert(out);
    play(80182,1);
    for (int i=1;i<=26;i++) { knobs[1]=4+3*i; play(3000,0); }
    play(160364,1); knobs[1]=100; play(160364,1);
    fclose(out);
#ifdef CREATURE_TRIMS
    out=fopen("build/monster.pcm","wb"); assert(out);
    knobs[0]=62; knobs[1]=34; knobs[2]=52; knobs[3]=36; dj=0; record=36;
    play(160364,0);
    for (int row=0;row<3;row++) {
        for (int k=0;k<4;k++) beast[row][k]=k%2?95:5;
        play(160364,0);
        for (int k=0;k<4;k++) beast[row][k]=50;
    }
    fclose(out);
    out=NULL; mute=15; play(80182,0);
    out=fopen("build/calls.pcm","wb"); assert(out);
    for (int i=0;i<4;i++) {
        paw=4*i; poke=((poke+16u)&~15u)|(unsigned)paw;
        play(40091,0); paw=-1; play(40091,0);
    }
    mute=0;
    int keys[]={0,5,7,10},ticks[]={2,1,3,10};
    for (int i=0;i<4;i++) {
        poke=((poke+16u)&~15u)|(unsigned)keys[i]; play(5011*ticks[i],0);
    }
    play(80182,0); fclose(out);
    out=NULL; play(80182,0);
    /* Four bars of each, starting on the same downbeat. */
    for (int i=0;i<NSongs;i++) {
        static const char *const files[]={"build/sugar.pcm","build/duvet.pcm","build/sock.pcm","build/puddle.pcm"};
        song_want=i;
        while ((audio.step&15u) || audio.clock<441000u) {
            uint32_t n=audio.clock>=441000u?1:(441000u-audio.clock+step_rate-1)/step_rate;
            play(n,0);
        }
        out=fopen(files[i],"wb"); assert(out);
        play(44100*60*16/songs[i].bpm,1);
        assert(song==i && step_rate*3==songs[i].bpm*2u);
        assert(echo_time<=ECHO_FRAMES);
        fclose(out); out=NULL;
    }
#endif
    return 0;
}
