/* Host rig. RAW stereo s32le, 44100 Hz. One process = one cold start. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#define PLAT_POOL
#include "engine.h"
static void scene(int id)
{
    sr_p[SR_FORM]=0; sr_request=((sr_request+8)&~7u)|(unsigned)id;
}
static void check_score(void)
{
    int32_t out[2];
    /* Three hits on the last sixteenth of every other bar. Change
     * score every bar. Neither echo head nor player's loop can slip. */
    sr_white=1u<<15; sr_cell[15]=3+(100<<4)+(2<<11)+(2<<13);
    sr_mute=2;
    unsigned kicks=0;
    for (int b=0;b<8;b++) {
        scene(b%7);
        for (int i=0;i<84000;i++) {
            sr_sample(out,4960000);
            if (i%(b==5?42000:21000)==0) kicks++; /* Hollow in half time */
            assert(sq.last[0]==kicks);
        }
        assert(sq.marks==(unsigned)((b+1)/2*3));
        assert(!sq.last[1] && sd.cursor==(b+1)*42000%7875);
    }
    sr_hold=1; unsigned travel=sq.travel,bits=sq.feedback,ph=sq.phase[0];
    int root=sr_key;
    for (int i=0;i<168000;i++) sr_sample(out,4960000);
    assert(sq.travel==travel && sq.feedback==bits && sq.phase[0]==ph && sr_key==root);
    sr_hold=0; sr_p[SR_FORM]=1; sr_p[SR_MUT]=sr_p[SR_TONAL]=0;
    for (int i=0;i<168000;i++) sr_sample(out,4960000);
    assert(sq.travel!=travel && sq.feedback==bits && sq.phase[0]!=ph);
    fprintf(stderr,"room: drum clock, marks, conditional triplets, delay phase, mutes and locks ok\n");
}
int main(int argc,char **argv)
{
    const char *test=argc>1?argv[1]:"journey";
    int bars=argc>2?atoi(argv[2]):192;
    int tour=!strcmp(test,"tour"),stress=!strcmp(test,"stress"),play=!strcmp(test,"marks");
    int32_t pcm[1050*2]; unsigned seen=0,peak=0; uint32_t hash=2166136261u;
    up_playing=up_side=3;
    for (int n=1;n<=16;n++) for (int h=0;h<=n;h++) for (int r=0;r<n;r++) {
        unsigned m=sr_mask(n,h,r); assert(!(m>>n) && __builtin_popcount(m)==h);
    }
    if (!strcmp(test,"check")) { check_score(); return 0; }
    for (int b=0;b<bars;b++) {
        if (tour && !(b%6)) scene((b/6)%7);
        if (stress) {
            scene(b%7); sr_drop=b%11==10;
            for (int j=0;j<SR_ROOT;j++) sr_p[j]=100;
            sr_p[SR_HITS]=17; sr_p[SR_SIZE]=1+b%16; sr_p[SR_LANE]=b%4;
            sr_p[SR_ROOT]=b%12; sr_p[SR_TIME]=1+b%32; sr_p[SR_TIME2]=32-b%32;
            sr_p[SR_SRC]=b%6; sr_p[SR_DST]=b%5; sr_p[SR_ODDS]=100;
            sr_p[SR_SRC2]=(b/4)%6; sr_p[SR_DST2]=(b/3)%5;
            sr_p[SR_DEPTH]=100; sr_p[SR_DEPTH2]=0;
            sr_white=65535; for(int i=0;i<16;i++) sr_cell[i]=i+(100<<4)+(3<<11);
        }
        if (play) {
            if (!(b%8)) scene((int[]){0,1,2,4,5,6}[b/8%6]);
            if (b==2) {
                sr_cell[3]=3+(100<<4); sr_cell[9]=5+(100<<4);
                sr_cell[14]=2+(100<<4)+(2<<11)+(2<<13); sr_white=0x4208;
            }
            sr_drop=b==14 || b==15;
            if (b==24) sr_p[SR_LIGHT]=68;
            if (b==32) sr_p[SR_SPACE]=76;
        }
        int32_t hi=0;
        for (int block=0;block<80;block++) {
            for (int i=0;i<1050;i++) {
                up_sample(pcm+2*i,4960000);
                for (int j=2*i;j<2*i+2;j++) {
                    assert(pcm[j]>-8388608 && pcm[j]<8388608);
                    if (abs(pcm[j])>hi) hi=abs(pcm[j]);
                    hash=(hash^(uint32_t)pcm[j])*16777619u;
                }
            }
            if (fwrite(pcm,sizeof pcm,1,stdout)!=1) return 1;
        }
        if (hi>(int32_t)peak) peak=hi;
        assert(!sq.tick && sq.step==(unsigned)(b+1)*16);
        seen|=1u<<sr_scene;
        if (!(b%8) || tour) fprintf(stderr,"%3d %s %s key %+d peak %d\n",b,sr_sections[sr_part],sr_names[sr_scene],sr_key,hi);
        if (play && b>=2) assert(sr_white==0x4208);
    }
    if ((!strcmp(test,"journey") && bars>=192) || (tour && bars>=42)) assert(seen==127);
    fprintf(stderr,"%s: %d bars, mask %x, peak %u, hash %08x\n",test,bars,seen,peak,hash);
    return 0;
}
