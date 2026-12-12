/* SPDX-License-Identifier: MPL-2.0 */
/* Creature's hand-played voice. A tap speaks immediately. Hold for the
 * rest of a lick; leave a beat of air to let him sing your rhythm back. */
static volatile int paw=-1,calling=-1,responding,phrase_size;
static struct {
    uint32_t when[4],last,due;
    int keys[4],n,next,age,key,kind;
    float p,q,hz,target,env,attack,snap,tail,old,out;
} throat;
static void syllable(int key,int offset,int reply)
{
    static const float tails[]={0.99974f,0.99984f,0.99965f,0.99988f};
    int kind=key/4,degree=(key%4)+offset;
    /* Answer in a neighbouring voice, down the scale on the last hit. */
    if (reply) kind=(kind+1)%4;
    int n=(degree+8)%8;
    float target=zoo_keys[n]*(kind==0?0.5f:kind==2?2.0f:1.0f);
    throat.kind=kind;
    throat.target=target;
    if (throat.env<0.015f || kind!=1) throat.hz=target;
    throat.old=throat.out; throat.attack=0;
    throat.env=reply?0.49f:1.0f; throat.snap=1;
    throat.tail=tails[kind];
    throat.p=throat.q=0;
    calling=kind; responding=reply;
}
static void feed(int key)
{
    uint32_t t=audio.step;
    if (throat.next || t-throat.last>4) throat.n=0;
    if (throat.n==4) {
        for (int i=0;i<3;i++) {
            throat.keys[i]=throat.keys[i+1]; throat.when[i]=throat.when[i+1];
        }
        throat.n--;
    }
    throat.when[throat.n]=t; throat.keys[throat.n++]=key;
    throat.key=key; throat.last=t; throat.age=0; throat.next=0;
    phrase_size=throat.n;
    syllable(key,0,0);
}
static void sing_tick(uint32_t t)
{
    if (!throat.n) return;
    if (paw==throat.key && !throat.next) {
        /* Each family leaves different holes. No reattack at the first
         * clock edge after a press: it may be only one sample away. */
        static const int8_t licks[4][8]={
            {-1,-1,3,-1,-1,1,-1,0},{-1,-1,-1,2,-1,-1,4,3},
            {-1,-1,1,4,-1,3,1,-1},{-1,-1,-1,-1,4,-1,2,-1}
        };
        int offset=licks[throat.key/4][throat.age];
        throat.age=(throat.age+1)&7;
        if (offset>=0) syllable(throat.key,offset,0);
        throat.last=t; return;
    }
    if (!throat.next ? t-throat.last<4 : t!=throat.due) return;
    int i=throat.next++;
    syllable(throat.keys[i],i+1==throat.n?0:2,1);
    if (throat.next==throat.n) { throat.n=throat.next=0; }
    else {
        uint32_t gap=throat.when[i+1]-throat.when[i];
        throat.due=t+(gap?gap:1);
    }
}
static float sing(float juice,float bend)
{
    if (throat.env<0.0001f) { throat.out=0; return 0; }
    float x=throat.snap,body=throat.env;
    throat.hz+=(throat.target-throat.hz)*0.00083f;
    float hz=throat.hz,a,b,y;
    switch (throat.kind) {
    case 0: /* rubber lip: pitch falls while a hollow octave opens */
        a=wig_osc(&throat.p,hz*(1+x*x*(0.6f+bend)));
        b=wig_osc(&throat.q,2*hz);
        y=0.90f*a+0.38f*b*(1-x); break;
    case 1: /* talking reed, swept by the mouth controls */
        a=wig_osc(&throat.p,hz);
        b=wig_osc(&throat.q,hz*(1.5f+0.5f*x+0.4f*zoo.mouth[0]));
        y=0.66f*a+0.48f*fm_sinf(FM_TWO_PI*throat.p+b*(0.28f+x*(1.2f+juice))); break;
    case 2: /* two hollow knocks, a fifth apart */
        a=wig_osc(&throat.p,hz*(1+0.2f*x));
        b=wig_osc(&throat.q,hz*1.5f);
        y=0.58f*a+0.26f*b*x; break;
    default: /* little opening chord, soft attack */
        a=wig_osc(&throat.p,hz);
        b=wig_osc(&throat.q,hz*1.498f);
        y=(1-0.8f*x)*(0.58f*a+0.43f*b+0.3f*fm_sinf(FM_TWO_PI*throat.p*2.0f)); break;
    }
    throat.snap*=0.99931f; throat.env*=throat.tail;
    throat.attack+=0.007f*(1-throat.attack);
    throat.out=throat.old*(1-throat.attack)+throat.attack*body*y;
    return throat.out;
}
