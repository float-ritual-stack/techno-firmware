/* SPDX-License-Identifier: MPL-2.0 */
/* Two sixteenths of stereo tape, immediately before the master. The
 * transport underneath never stops. Freeze the write head while held;
 * let go and cut back to where the band actually is. */
#define TAPE_LEN 10023u
static int16_t ribbon[TAPE_LEN][2] PLAT_POOL;
static volatile int trick;
static volatile int frenzy;
static struct {
    uint32_t head, age, cursor, valid, size;
    int mode;
    float mix, speed, sub, low[2], last[2];
} tape;

static void tape_splice(int wanted,float *left,float *right)
{
    float dry[2]={*left,*right};
    if (wanted && tape.valid>=1253 && tape.mode!=wanted) {
        tape.mode=wanted; tape.age=tape.cursor=0;
        tape.speed=1; tape.sub=0;
        tape.size=wanted==2?5011:wanted==3?1253:tape.valid;
        if (tape.size>tape.valid) tape.size=tape.valid;
    }
    if (!tape.mode) {
        for (int i=0;i<2;i++) ribbon[tape.head][i]=(int16_t)(wig_limit(dry[i]*0.5f)*32767);
        if (++tape.head==TAPE_LEN) tape.head=0;
        if (tape.valid<TAPE_LEN) tape.valid++;
        return;
    }
    tape.mix=fm_clampf(tape.mix+(wanted?0.008f:-0.006f),0,1);
    uint32_t n=tape.size, p=tape.cursor;
    int rev=tape.mode==4 || (tape.mode==8 && ((tape.age/5011)&1u));
    uint32_t read=(tape.head+TAPE_LEN-n+(rev?n-1-p:p))%TAPE_LEN;
    float edge=(float)(p<n-p?p:n-p);
    float cross=fm_minf(1,edge/48);
    for (int i=0;i<2;i++) {
        float x=ribbon[read][i]*(3.2f/32767);
        if (tape.mode==7) { /* walk out to the smoking patio */
            tape.low[i]+=0.016f*(dry[i]-tape.low[i]);
            x=tape.low[i]*1.4f;
        } else {
            x*=cross;
            if (tape.mode==5) x*=tape.speed;
            if (tape.mode==6) x*=((tape.age/2506+i)&1u)?0.3f:1.45f;
        }
        tape.last[i]+=0.65f*(x-tape.last[i]);
        dry[i]+=(tape.last[i]-dry[i])*tape.mix;
    }
    *left=dry[0]; *right=dry[1];
    if (tape.mode==5) tape.speed=fm_maxf(0,tape.speed-0.000039f);
    if (tape.mode==6) tape.speed=1.5f+0.65f*fm_sin_turns((float)(tape.age%10023u)/10023);
    tape.age++;
    tape.sub+=tape.speed;
    uint32_t advance=(uint32_t)tape.sub;
    tape.sub-=advance;
    tape.cursor+=advance;
    if (tape.cursor>=n) {
        tape.cursor-=n;
        if (tape.mode==8 && n>320) tape.size=n/2;
    }
    if (!wanted && tape.mix<=0) tape.mode=0;
}
