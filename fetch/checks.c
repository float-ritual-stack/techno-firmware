/* SPDX-License-Identifier: MPL-2.0
 * Contract owner: real core commands and audio. No mock scheduler. Regressions:
 * quantized captures; decoration moving the kick; lost locked loops; overrides
 * defeating mutes; block-size-dependent sequencing; non-finite/clipped output.
 * Host/wasm tests separately own panel transport, not these musical contracts. */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static Fetch a,b;
static float delays[4][F_DELAY],out[1024];
static int fails;
#define CHECK(ok,name) do {printf("%s %s\n",(ok)?"ok":"FAIL",name);if(!(ok))fails++;}while(0)
static void init(Fetch *f,int d) {fetch_init(f,delays[d],delays[d+1]);fetch_command(f,F_PLAY,0);}
static void run(Fetch *f,unsigned n) {while(n){unsigned k=n>512?512:n;fetch_render(f,out,k);n-=k;}}
static void taps(Fetch *f,unsigned late) {
    run(f,F_BAR-3000);fetch_command(f,F_TAP,95);
    run(f,17640);fetch_command(f,F_TAP,75);
    run(f,late-17640);fetch_command(f,F_TAP,120);
    run(f,F_BAR-late+1);
}
static void capture(void) {
    init(&a,0);taps(&a,57330);
    FetchPhrase *p=&a.bank[a.current];
    CHECK(p->n==3&&!p->capture&&p->t[0]==0&&p->t[1]==17640&&p->t[2]==57330,"capture starts on first tap and preserves sample offsets across transport bar");
    CHECK((p->answer[1]+F_BAR-p->answer[0])%F_BAR==17640 &&
          (p->answer[2]+F_BAR-p->answer[0])%F_BAR==57330,"answer carries exact spacing and late accent");
    init(&b,2);taps(&b,61740);
    FetchPhrase *q=&b.bank[b.current];
    CHECK((q->answer[2]+F_BAR-q->answer[0])%F_BAR==61740,"moving only late tap moves the reply by that amount relative to first syllable");
    int exact=1;for(unsigned i=0;i<20*F_BAR;i++){float x[2],y[2];fetch_render(&a,x,1);fetch_render(&b,y,1);if(a.stem[0]!=b.stem[0])exact=0;}
    CHECK(exact,"kick stem remains bit-identical when only the late tap moves");
}
static void lock_and_hands(void) {
    init(&a,0);taps(&a,57330);run(&a,3*F_BAR);fetch_command(&a,F_KEEP,0);
    unsigned before=a.hitCount[2];
    fetch_command(&a,F_TAP,100);run(&a,F_BAR+100);
    unsigned after=a.hitCount[2];run(&a,3*F_BAR);
    CHECK(a.hitCount[2]-after>=12&&after>before,"a kept three-hit groove survives recording another cut");
    init(&a,0);taps(&a,57330);
    fetch_command(&a,F_SOLO,0);fetch_command(&a,F_EDIT,0);
    fetch_set(&a,F_KICK,.73f);
    int audible=1;for(unsigned bar=0;bar<110;bar++) {double energy=0;for(unsigned j=0;j<F_BAR;j++){float x[2];fetch_render(&a,x,1);energy+=x[0]*x[0];}if(energy/F_BAR<.0001)audible=0;}
    CHECK(audible&&a.p[F_KICK]==.73f,"soloed kick survives every scheduled change and retains the edited baseline");
    fetch_command(&a,F_SOLO,0);fetch_command(&a,F_EDIT,-1);
    fetch_command(&a,F_MUTE,3);fetch_command(&a,F_EDIT,3);
    unsigned creature=a.hitCount[3],wood=a.hitCount[2];fetch_command(&a,F_TAP,100);run(&a,20*F_BAR);
    CHECK(a.hitCount[3]==creature&&a.hitCount[2]>wood&&a.stem[3]==0,"creature mute wins over audition and known replies; dry taps still sound");
    fetch_set(&a,F_DRIFT,0);run(&a,2*F_BAR);int age=a.bank[a.current].age;run(&a,8*F_BAR);
    CHECK(age==a.bank[a.current].age,"zero drift freezes progression while the clock runs");
    fetch_set(&a,F_DRIFT,.1f);run(&a,4*F_BAR);
    CHECK(age!=a.bank[a.current].age,"resuming drift proposes a change by the next four-bar phrase");
    fetch_set(&a,F_DRIFT,0);
    fetch_command(&a,F_EDIT,-1);fetch_command(&a,F_BONES,0);run(&a,3*F_BAR);
    CHECK(a.gain[2]<.001f&&a.gain[3]<.001f,"BONES reaches silence for upper voices");
    fetch_command(&a,F_BONES,0);fetch_command(&a,F_EDIT,2);run(&a,3*F_BAR);
    CHECK(a.gain[2]>.9f,"manual return remains available with drift frozen");
    init(&a,0);taps(&a,57330);fetch_set(&a,F_DRIFT,.5f);
    while(a.bank[a.current].age<32)run(&a,F_BAR);
    fetch_set(&a,F_DRIFT,.55f);run(&a,4*F_BAR);
    CHECK(a.mode==7,"a small upward drift nudge leaves a long bare-floor stage by the next phrase");
}
static void blocks(void) {
    init(&a,0);init(&b,2);float x[514],y[514];int exact=1;
    fetch_command(&a,F_TAP,110);fetch_command(&b,F_TAP,110);
    for(unsigned n=0;n<20000;n++) {
        fetch_render(&a,x,257);for(int i=0;i<257;i++)fetch_render(&b,y+2*i,1);
        if(memcmp(x,y,sizeof x))exact=0;
    }
    CHECK(exact,"same commands and seed produce identical audio at block sizes 1 and 257");
}
static void locked_sound(void) {
    init(&a,0);init(&b,2);taps(&a,57330);taps(&b,57330);
    for(unsigned n=0;n<16*F_BAR;n++) {
        float x[2],y[2];fetch_render(&a,x,1);fetch_render(&b,y,1);
        if(a.bank[a.current].age==6 && a.lastKind==1 && a.lastEvent[3]==2)break;
    }
    fetch_command(&a,F_KEEP,0);fetch_command(&b,F_KEEP,0);
    fetch_set(&a,F_FRICTION,0);int exact=1;
    for(unsigned n=0;n<12*F_BAR;n++) {
        float x[2],y[2];fetch_render(&a,x,1);fetch_render(&b,y,1);
        if(a.stem[3]!=b.stem[3])exact=0;
    }
    CHECK(exact&&a.hitCount[3]>15,"KEEP preserves the heard rubber syllable and room sound while the global material changes");
}
static void sweeps(void) {
    int finite=1,clipped=0,dead=0;float peak=0;
    for(int k=0;k<F_PARAMS;k++) {
        double energy[5]={0},difference[4]={0};
        for(int s=0;s<5;s++) {
            init(&a,0);taps(&a,57330);fetch_command(&a,F_EDIT,k<4?3:k<16?0:k<24?1:k<32?2:3);
            static const float points[]={0,.45f,.5f,.55f,1};
            fetch_set(&a,k,points[s]);run(&a,3*F_BAR);
            for(unsigned n=0;n<2*F_BAR;n++) {
                float x[2];fetch_render(&a,x,1);
                for(int c=0;c<2;c++) {if(!isfinite(x[c]))finite=0;if(fabsf(x[c])>=1)clipped++;if(fabsf(x[c])>peak)peak=fabsf(x[c]);}
                energy[s]+=x[0]*x[0];
                if(s)difference[s-1]+=fabs(x[0]-x[1]);
            }
        }
        if(k!=F_DRIFT && fabs(energy[0]-energy[4])<1e-5) {printf("dead %d %s\n",k,fetch_names[k]);dead++;}
    }
    CHECK(finite&&!clipped,"all forty controls at five positions remain finite with peak headroom");
    CHECK(!dead,"each sound control and main timbre/timing control changes measured audio energy");
    printf("sweep peak %.6f (%+.2f dBFS)\n",peak,20*log10(peak));
}
static void floor_continuity(void) {
    init(&a,0);fetch_command(&a,F_BONES,0);float last=0,maxJump=0;int mono=1;
    for(unsigned n=0;n<12*F_RATE;n++) {
        float x[2];fetch_render(&a,x,1);float d=fabsf(a.stem[1]-last);
        if(x[0]!=x[1])mono=0;
        if(d>maxJump)maxJump=d;
        last=a.stem[1];
    }
    printf("sub largest sample step %.6f\n",maxJump);
    CHECK(maxJump<.015f,"sub envelope retriggers and sidechain attacks have no abrupt amplitude step");
    CHECK(mono,"kick and sub remain exactly centred, including startup");
}
int main(int argc,char **argv) {setvbuf(stdout,0,_IOLBF,0);floor_continuity();if(argc>1&&!strcmp(argv[1],"floor"))return fails?1:0;capture();lock_and_hands();locked_sound();blocks();sweeps();return fails?1:0;}
