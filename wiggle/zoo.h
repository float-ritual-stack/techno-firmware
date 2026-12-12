/* SPDX-License-Identifier: MPL-2.0 */
#ifndef WIGGLE_ZOO_H
#define WIGGLE_ZOO_H

/* Include after decks.h. Lane order: kick, bass, percussion, melody.
 * Dry additive output; the caller owns the game voices, echo and limiter. */
static const uint16_t zoo_patterns[2][4][4]={
    {{0x1189,0x1511,0x9141,0x2111}, {0x492d,0x6525,0xa949,0x4a95},
     {0x54d4,0x5652,0xd4d4,0x34b4}, {0x4420,0x8842,0x2408,0x9284}},
    {{0x1151,0x9149,0x1511,0x5145}, {0x4444,0x4c46,0x424a,0x64c4},
     {0x44d4,0xc656,0x56d4,0x74f4}, {0x4a24,0x94a2,0xa448,0x2984}}
};
static const uint8_t zoo_lines[2][4][8]={
    {{0,0,4,0,1,0,3,1},{0,1,0,4,0,3,1,0},{0,0,3,4,1,3,0,2},{0,4,0,1,3,0,2,1}},
    {{0,0,2,0,0,4,2,0},{0,3,0,4,0,2,3,0},{0,2,4,2,0,0,3,2},{0,4,2,0,3,2,0,4}}
};
static const float zoo_sub[5]={49.0f,58.27f,65.41f,69.30f,73.42f};
static const float zoo_keys[8]={196.0f,233.08f,261.63f,293.66f,349.23f,392.0f,466.16f,523.25f};
#define CREATURE_TRIMS 1
static volatile uint32_t ear_request;
static uint32_t ear_seen,ear_last;
static int ear_part=-1;
static volatile int beast[3][4]={{50,50,50,50},{50,50,50,50},{50,50,50,50}};
static struct zoo_state {
    int cart, bass_cut, hat_cut, mallet_cut, wait, pending, clap_age, talk;
    uint32_t seen_poke, seen_score;
    float kp,kick,drop,duck,bp,bass,hz,target,syllable,fa,fb;
    float air,band,hat,clap,cp,mp,op,mallet,knock,note,pan,hat_pan,fire;
    float next_note,next_pan,next_hat;
    float mouth[4],belly[4],kit[4],chew,rasp;
    float felt,breath,low_gain,hat_gain,clap_gain,stick,down,soft[2];
} zoo;

static void zoo_upper(int mask)
{
    if (mask&1) {
        zoo.hat=zoo.next_hat;
        zoo.hat_pan=-zoo.next_pan;
    }
    if (mask&2) {
        zoo.note=zoo.next_note;
        zoo.pan=zoo.next_pan;
        zoo.mp=zoo.op=0;
        zoo.mallet=zoo.knock=1;
        zoo.stick=0;
    }
}

static void zoo_tick(int cart_id,uint32_t step)
{
    int fresh,s,bar,id,k,b,h,m,mask,hit=0,reply=0,degree;
    const uint16_t (*pat)[4];
    if (cart_id!=1 && cart_id!=2) { zoo.cart=0; return; }
    fresh=zoo.cart!=cart_id;
    if (fresh) {
        zoo=(struct zoo_state){0};
        zoo.cart=cart_id;
        zoo.chew=live[1]*0.01f;
        zoo.seen_score=score;
        zoo.seen_poke=audio.last_poke;
        zoo.clap_age=1000;
        zoo.talk=-1;
    }
    pat=zoo_patterns[cart_id-1];
    id=record; mask=mute; s=(int)(step&15u); bar=(int)((step>>4)&3u);
    k=part(id,0); b=part(id,1); h=part(id,2); m=part(id,3);

    if (cart_id==1) {
        if (zoo.seen_poke!=audio.last_poke || audio.fire>zoo.fire+0.12f) {
            zoo.seen_poke=audio.last_poke;
            zoo.talk=2; /* Leave room for the poke, then answer. */
        }
        if (zoo.talk>=0) {
            reply=zoo.talk==0 || zoo.talk==1;
            --zoo.talk;
        }
        zoo.fire=audio.fire;
    } else {
        uint32_t total=score;
        hit=total!=zoo.seen_score;
        zoo.seen_score=total;
    }

    int custom=cart_id==1 && song;
    const struct song_score *p=&songs[song];
    if (!(mask&1) && (custom?song_hit(0,k,bar,s):(pat[0][k]>>s&1))) {
        zoo.kp=0; zoo.drop=1; zoo.duck=1;
        zoo.kick=((s&3)?0.74f:1.0f)*(custom?p->weight:1);
    }
    if (!(mask&2) && ((custom?song_hit(1,b,bar,s):(pat[1][b]>>s&1)) || fresh || reply)) {
        degree=custom?song_degree(p->roots[bar],s):zoo_lines[cart_id-1][b][(s+2*bar)&7];
        if (reply) degree=(int)((zoo.seen_poke&7u)+(zoo.talk==0?3u:0u))%5;
        zoo.target=zoo_sub[degree];
        if (!zoo.hz) zoo.hz=zoo.target;
        zoo.bass=reply?1.0f:(s&1)?0.86f:0.98f;
        zoo.bass_cut=b;
        zoo.syllable=reply?1.0f:((s^bar)&4)?0.65f:0.1f;
    }
    /* Backbeat stays on the grid; ghost percussion and toys can shuffle. */
    if (!(mask&4) && (custom?(p->snare[bar&1]>>s&1):((s==4 || s==12) || (cart_id==2 && h==3 && s==15)))) {
        zoo.clap=(s==15)?0.32f:1.0f;
        zoo.clap_age=0;
        zoo.cp=0;
    }
    zoo.pending=0;
    zoo.next_pan=((s+bar)&2)?0.52f:-0.52f;
    if (!(mask&4) && (custom?song_hit(2,h,bar,s):(pat[2][h]>>s&1))) {
        zoo.hat_cut=h;
        zoo.next_hat=((s&3)==2?1.0f:0.58f)*(custom?p->hat:1);
        zoo.pending|=1;
    }
    if (!(mask&8) && ((custom?song_hit(3,m,bar,s):(pat[3][m]>>s&1)) || hit || (reply && zoo.talk<0))) {
        degree=custom?song_degree(p->tune[bar],s):(s*3+m+bar*2)&7;
        if (cart_id==2) degree=(degree+2*(int)(zoo.seen_score&3u))&7;
        if (hit) degree=5+(audio.bug&1);
        zoo.next_note=zoo_keys[degree]*(cart_id==2?2.0f:1.0f);
        zoo.mallet_cut=m;
        zoo.pending|=2;
    }
    zoo.wait=(s&1)?live[2]*(cart_id==2?10:9):0;
    if (!zoo.wait) { zoo_upper(zoo.pending); zoo.pending=0; }
}

/* One quiet reference hit under a turning finger, only in a gap. Never
 * lift a mute or write a note into the pattern. No repeats after release. */
static void try_sound(void)
{
    uint32_t request=ear_request;
    if (ear_seen==request) return;
    ear_seen=request;
    int part_id=request&3u;
    if (audio.cart!=1 || zoo.cart!=1 || (mute>>part_id&1) ||
        (ear_part==part_id && audio.step-ear_last<4u)) return;
    ear_part=part_id; ear_last=audio.step;
    switch (part_id) {
    case 0:
        if (zoo.kick<0.015f) { zoo.kp=0; zoo.kick=0.56f; zoo.drop=1; }
        break;
    case 1:
        if (zoo.bass<0.055f && zoo.target>0) { zoo.bass=0.65f; zoo.syllable=0.65f; }
        break;
    case 2:
        if (zoo.hat<0.01f) zoo.hat=0.74f;
        break;
    case 3:
        if (zoo.mallet<0.015f) {
            zoo.mp=zoo.op=0; zoo.knock=1; zoo.mallet=0.74f; zoo.stick=0;
            if (!zoo.note) zoo.note=zoo_keys[3];
        }
        break;
    }
}

static void zoo_sample(int cart_id,float noise,float juice,float grit,float bend,float space,float *l,float *r)
{
    static const float zoo_bass_tail[4]={0.99983f,0.99969f,0.99989f,0.99975f};
    static const float zoo_hat_tail[4]={0.9988f,0.9976f,0.9994f,0.9984f};
    static const float zoo_toy_tail[4]={0.99949f,0.99968f,0.99925f,0.99958f};
    float dry=0,top=0,toy=0,wide=0,high,mid,a,c,d,old,vel;
    int off,swat;
    if (cart_id!=1 && cart_id!=2) { zoo.cart=0; return; }
    /* On HOME between ticks, pick up the current grid slot immediately. */
    if (zoo.cart!=cart_id) zoo_tick(cart_id,position);
    swat=cart_id==2;
    off=mute;
    float *mouth=zoo.mouth,*belly=zoo.belly,*kit=zoo.kit;
    if (!swat) {
        /* Smoothed bipolar anatomy. Centre is the original voice. The
         * upper half of SCRUNCH bends only the voiced part of the bass. */
        for (int i=0;i<4;i++) {
            mouth[i]+=0.0016f*((beast[0][i]-50)*0.02f-mouth[i]);
            belly[i]+=0.0016f*((beast[1][i]-50)*0.02f-belly[i]);
            kit[i]+=0.0016f*((beast[2][i]-50)*0.02f-kit[i]);
        }
        zoo.chew+=0.0016f*(grit-zoo.chew);
        grit=fm_minf(0.5f,zoo.chew);
    }
    if (zoo.pending && --zoo.wait<=0) {
        zoo_upper(zoo.pending);
        zoo.pending=0;
    }
    high=noise-zoo.air;
    zoo.air+=0.46f*high;
    zoo.band+=0.09f*(high-zoo.band);
    mid=zoo.band;
    if (!swat) {
        /* Brush instead of raw high-passed noise. Let the membranes and
         * the sidechain arrive over a few ms, including on retriggers. */
        zoo.felt+=0.53f*(high-zoo.felt);
        high=zoo.felt;
        zoo.breath+=0.21f*(mid-zoo.breath);
        mid=zoo.breath;
        zoo.low_gain+=0.009f*(zoo.bass-zoo.low_gain);
        zoo.down+=0.018f*(zoo.duck-zoo.down);
        zoo.hat_gain+=0.016f*(zoo.hat-zoo.hat_gain);
        zoo.clap_gain+=0.012f*(zoo.clap-zoo.clap_gain);
        zoo.stick+=0.008f*(1-zoo.stick);
    }

    if (zoo.kick>0.0001f) {
        a=wig_osc(&zoo.kp,(swat?52.0f:47.0f+kit[0]*12)+zoo.drop*(swat?132.0f:185.0f));
        if (!(off&1)) dry+=zoo.kick*(a*(0.78f+0.30f*juice)+high*zoo.drop*(swat?0.16f:0.045f)*grit);
        zoo.kick*=swat?0.99948f:0.99959f+0.00029f*kit[1];
        zoo.drop*=0.9962f;
    }
    zoo.duck=zoo.duck>0.0001f?zoo.duck*0.99901f:0.0f;
    if (zoo.bass>0.0001f) {
        old=zoo.bp;
        float glide=1.0f-0.95f*belly[1];
        zoo.hz+=(zoo.target-zoo.hz)*(swat?0.012f:(0.0014f+0.012f*(1-bend))*glide*glide);
        a=wig_osc(&zoo.bp,zoo.hz*(1+0.38f*belly[1]*zoo.bass*zoo.bass));
        if (swat) {
            /* Round sub with a short, phase-locked octave knock. */
            c=fm_sin_turns(zoo.bp+zoo.bp-(zoo.bp>=0.5f?1.0f:0.0f));
            d=a*0.76f+c*zoo.bass*(0.11f+0.32f*grit);
        } else {
            /* Pitch-synchronous formants: restart two carriers each sub
             * cycle, window to zero at the seam, keep the sub unfiltered. */
            if (zoo.bp<old) zoo.fa=zoo.fb=0;
            vel=zoo.syllable;
            float bite=fm_maxf(0,2*zoo.chew-1);
            float jaw=190.0f+vel*350.0f+bend*405.0f*zoo.bass;
            float nose=720.0f+vel*410.0f+(1-bend)*350.0f*zoo.bass;
            c=wig_osc(&zoo.fa,jaw*(1+0.55f*mouth[0]+0.28f*bite*zoo.bass));
            d=wig_osc(&zoo.fb,nose*(1+0.46f*mouth[1]-0.18f*bite));
            old=zoo.bp*(1-zoo.bp);
            float voice=c*(0.17f+juice*0.41f)+d*(0.045f+grit*0.21f)*(1+mouth[2]*0.85f);
            /* A short, rounded growl in the vowel window. No folding,
             * amplitude staircase or gain change on the dry fundamental. */
            zoo.rasp+=0.23f*(wig_limit(voice*3.0f)-zoo.rasp);
            voice+=bite*(0.8f*zoo.rasp-0.54f*voice+0.12f*c*d);
            d=a*(0.70f+0.42f*belly[0])+old*4.0f*voice*(1+0.65f*mouth[3])*(0.48f+0.52f*zoo.bass);
        }
        float duck=0.64f+(belly[3]<0?0.62f:0.24f)*belly[3];
        if (!(off&2)) dry+=(swat?zoo.bass:zoo.low_gain)*d*(0.89f-duck*(swat?zoo.duck:zoo.down));
        float tail=zoo_bass_tail[zoo.bass_cut];
        zoo.bass*=1-(1-tail)*(swat?1:songs[song].bass_time)*(1-(belly[2]<0?2.0f:0.78f)*belly[2]);
    }
    if (zoo.hat>0.0001f) {
        if (!(off&4)) top=(swat?zoo.hat:zoo.hat_gain)*((0.076f+0.10f*grit)*high+(0.10f+0.13f*grit)*mid);
        top*=1+kit[2];
        zoo.hat*=zoo_hat_tail[zoo.hat_cut];
    }
    if (zoo.clap>0.0001f) {
        int age=zoo.clap_age;
        /* Three hand slaps into one diffuse tail; creature gets a short
         * pitched snare instead of the SWAT crowd clap. */
        a=wig_osc(&zoo.cp,(swat?176.0f:146.0f)+51.0f*zoo.clap);
        if (swat) {
            vel=(age<105 || (age>=260 && age<385) || (age>=535 && age<705))?1.0f:0.19f;
            if (age<705) ++zoo.clap_age;
            c=vel*(high*0.33f+mid*(0.92f+grit*0.6f))+a*0.09f*zoo.clap;
            if (age>=705) zoo.clap*=0.99913f;
        } else {
            c=mid*0.53f+high*(0.066f+0.09f*grit)+a*0.19f*zoo.clap;
            zoo.clap*=0.99885f;
        }
        if (!(off&4)) dry+=(swat?zoo.clap:zoo.clap_gain)*c;
    }
    if (zoo.mallet>0.0001f) {
        a=wig_osc(&zoo.mp,zoo.note*(swat?1:1+0.29f*(bend-0.52f)*zoo.mallet));
        c=wig_osc(&zoo.op,zoo.note*(swat?3.98f+0.18f*bend:1.5f+0.48f*bend));
        if (swat) d=a*0.34f+zoo.knock*(0.24f*c+high*(0.035f+0.16f*grit));
        else d=zoo.stick*(a*0.20f+zoo.knock*c*(0.045f+0.13f*grit));
        if (!(off&8)) toy=d*zoo.mallet*(0.68f+0.60f*juice);
        float tail=zoo_toy_tail[zoo.mallet_cut];
        zoo.mallet*=1-(1-tail)*(swat?1:songs[song].ring)*(1-(kit[3]<0?2.0f:0.84f)*kit[3]);
        zoo.knock*=swat?0.99795f:0.9990f;
    }
    if (!swat) {
        toy*=1+0.36f*(bend-0.52f);
        dry*=0.69f+0.5f*juice;
    }
    wide=space*(top*zoo.hat_pan+toy*zoo.pan);
    dry+=top+toy;
    *l+=dry-wide;
    *r+=dry+wide;
}
#endif
