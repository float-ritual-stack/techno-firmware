/* SPDX-License-Identifier: MPL-2.0 */
/* Desktop only. Compare one complete revolution of every sleeve with
 * identical starting phases and noise, changing just one lane at a time. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "fastmath.h"
#define PLAT_POOL
#include "crate.h"

enum { BAR=80182, BLOCK=256 };
static int32_t bars[256][BAR];
static void reset(int id)
{
    memset(&audio,0,sizeof audio); memset(&deck,0,sizeof deck);
    memset(bounce,0,sizeof bounce); memset(repeats,0,sizeof repeats);
    memset(&tape,0,sizeof tape); memset(&zoo,0,sizeof zoo);
    memset(ribbon,0,sizeof ribbon);
    cart_want=ghost_want=swell_want=trick=ghost_phase=swell_step=0;
    record=id; dj=0; position=0; last_change=0;
    app_init();
}
static void render(int frames,int32_t *mono,FILE *out)
{
    int32_t data[BLOCK*2];
    while (frames) {
        int n=frames>BLOCK?BLOCK:frames;
        app_render(data,n,4096);
        for (int i=0;i<2*n;i++) {
            assert(data[i]>-8388608 && data[i]<8388608);
            if (mono && !(i&1)) *mono++=data[i];
        }
        if (out) assert(fwrite(data,sizeof *data,2*n,out)==(size_t)2*n);
        frames-=n;
    }
}
int main(void)
{
    double floor_db=0,ceil_db=-100,peak=0;
    for (int id=0;id<256;id++) {
        reset(id); render(BAR,bars[id],NULL);
        double power=0;
        for (int n=0;n<BAR;n++) {
            double x=bars[id][n]/8388608.0;
            power+=x*x;
            if (fabs(x)>peak) peak=fabs(x);
        }
        double db=10*log10(power/BAR);
        if (db<floor_db) floor_db=db;
        if (db>ceil_db) ceil_db=db;
        assert(db>-30 && db<0);
    }
    printf("256 records, first bar L: RMS %.1f to %.1f dBFS, peak %.1f dBFS\n",floor_db,ceil_db,20*log10(peak));
    for (int lane=0;lane<4;lane++) {
        double min=10;
        for (int id=0;id<256;id++) for (int v=part(id,lane)+1;v<4;v++) {
            int other=replace_part(id,lane,v);
            double diff=0;
            for (int n=0;n<BAR;n++) {
                double d=(bars[id][n]-bars[other][n])/8388608.0;
                diff+=d*d;
            }
if (part(id,lane)<v && id==replace_part(0,lane,part(id,lane))) printf("pair %d %d %d %f\n",lane,part(id,lane),v,10*log10(diff/BAR));
            if (diff/BAR<min) min=diff/BAR;
        }
        printf("lane %d: quietest single swap difference %.1f dBFS RMS\n",lane,10*log10(min));
    }
    for (int k=0;k<4;k++) {
        int old=knobs[k];
        static int32_t a[BAR],b[BAR];
        knobs[k]=0; reset(36); render(BAR,a,NULL);
        knobs[k]=100; reset(36); render(BAR,b,NULL);
        assert(memcmp(a,b,sizeof a)); knobs[k]=old;
    }
    /* Four contrasting records, four bars each, one uninterrupted clock. */
    FILE *out=fopen("build/sides.pcm","wb"); assert(out);
    reset(0);
    for (int side=0;side<4;side++) {
        record=85*side;
        render(BAR*4,NULL,out);
    }
    assert(!fclose(out));
    out=fopen("build/tour.pcm","wb"); assert(out);
    reset(36);
    for (int bar=0;bar<24;bar++) {
        cart_want=bar/8;
        if (bar==2) swell_want=1;
        if (bar==7) swell_want=0;
        for (int step=0;step<16;step++) {
            int tick=bar*16+step;
            trick=bar==4 && step>=12?4:bar==7 && step>=10?8:
                  bar==15 && step>=9?5:bar==22 && step>=12?6:0;
            if (bar>=9 && bar<=13 && (step==3 || step==10 || step==11))
                poke=(uint32_t)(16*tick+(tick*7)%16);
            if (bar>=18 && bar<23 && step==5)
                smack=(uint32_t)(4*tick+insect(position));
            render((tick+1)*BAR/16-tick*BAR/16,NULL,out);
        }
    }
    assert(score==5);
    return fclose(out)!=0;
}
