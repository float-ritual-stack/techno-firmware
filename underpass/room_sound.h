/* SPDX-License-Identifier: MPL-2.0 */
#include "room_score.h"
/* 44.1k drum and bass. Half-rate voices and shared, clocked stereo room.
 * No delay pointer or oscillator is restarted on a change of score. */
static float sr_delay[2][7875] PLAT_POOL, sr_wall[4][1213] PLAT_POOL;
typedef struct {
    float f,ph,m,env,atk,decay,index,pan,ratio,fifth,fp,third,tp,attack,gain;
} SrPipe;
static struct {
    float kick,kp,sweep,bph,base,target,bamp,btail,bair,wood,wp,whz,brush,grain,low,tap;
    float amp[5],up[5],halo[4][2],f[4],bow[2],left[2],inc[2],mix[2],room[4],echo[2],dc[2];
    float weight,light,space,drop,detune,hp[2],edge,tail,skin,user,slide,travel;
    int cursor,idx[4],pipe;
    uint32_t noise,frame;
    SrPipe voice[3];
} sd;
static float sr_pitch(int degree)
{
    static const float key[]={1,1.05946f,1.12246f,1.18921f,1.25992f,1.33484f,1.41421f,1.49831f,1.5874f,1.68179f,1.7818f,1.88775f};
    static const float scale[]={1,1.18921f,1.33484f,1.49831f,1.7818f};
    return 130.813f*key[sr_key]*scale[degree%5]*(float)(1<<(degree/5));
}
static void sr_fire(int lane,int pitch,float gain,int scene,int repeat)
{
    const SrScore *score=sr_scores+scene;
    if (!lane) { sd.kick=sd.sweep=1; sd.kp=0; return; }
    if (lane==1) {
        sd.target=sr_pitch(pitch)*.5f;
        if (sd.target>99) sd.target*=.5f;
        if (!sd.base) sd.base=sd.target;
        sd.bamp=gain;
        sd.slide=scene==3?.00081f:.004f;
        if (scene!=3 || !((sq.step>>1)&1)) sd.bair=0;
        sd.edge=score->bite;
        sd.btail=scene==3?.999846f:.99978f+score->tail*.00015f;
    } else if (lane==2) {
        sd.whz=(174+pitch*48+score->bite*274)/22050;
        sd.wood=gain; sd.brush=(.24f+.81f*sq.heat)*gain; sd.tap=0;
        sd.tail=scene==2 || scene==6?.99915f:.99796f;
        sd.skin=scene==3?.62f:scene==1?.25f:.39f;
    } else {
        int user=lane==4;
        SrPipe *v=sd.voice+(user?2:(sd.pipe^=1));
        float freq=sr_pitch(pitch);
        while (freq>1180) freq*=.5f;
        v->f=freq/22050; v->atk=0; v->env=gain;
        v->decay=repeat?.99842f:user?.99951f:.99908f+.00083f*score->tail;
        v->index=user?.105f:.038f+.182f*score->bite;
        v->ratio=user?1.996f:scene==1?2.013f:scene==4?2.504f:scene==2?3.003f:1.002f;
        v->pan=user?0:(sd.pipe?1:-1)*score->spread*sq.width;
        v->fifth=!user && (scene==0 || scene==6)?.61f:.12f;
        v->third=!user && scene==0?1.18921f:!user && scene==6?1.78f:0;
        v->attack=(!user && (scene==6 || scene==5))?.0022f:.018f;
        v->gain=user?.31f:scene==2?.61f:scene==1?.49f:scene==4?.44f:.36f;
    }
}
static void sr_control(void)
{
    /* The target is a product: automation can never undo a manual zero. */
    for (int i=0;i<5;i++) {
        float target=sq.mix[i]*.01f*sr_p[SR_KICK+i];
        if (i<4 && (sr_mute>>i&1)) target=0;
        if (i==4) target*=.45f+1.1f*sq.air;
        sd.up[i]=(target-sd.amp[i])*.0016f;
        if (i<4) {
            sr_meter[i]=(int)(sq.meter[i]*sd.amp[i]);
            if (!(sd.frame&255u) && sq.meter[i]) sq.meter[i]-=sq.meter[i]>3?3:1;
        }
    }
    sd.user+=.075f*(((sr_mute&8)?0:sr_p[SR_KEYS]*.01f)-sd.user);
    sd.weight+=.065f*(sr_p[SR_WEIGHT]*.01f-sd.weight);
    sd.light+=.044f*(sq.light-sd.light); sd.space+=.046f*(sq.space-sd.space);
    sd.drop+=.024f*((sr_drop?1:0)-sd.drop);
    sr_sub=(int)(sq.tick*256u/SR_STEP);
    if (sq.manual!=sr_audition) { sq.manual=sr_audition; sr_player(sq.manual,0); }
}
/* Parabolic sine with a second-order correction for the slow string bank. */
static float sr_bow(float *p,float hz)
{
    *p+=hz; if (*p>=1) *p-=1;
    float x=2*(*p)-1, y=4*x*(1-fm_fabsf(x));
    return y*(.775f+.225f*fm_fabsf(y));
}
static void sr_room(void)
{
    static const int length[]={673,853,1103,1213};
    float lr[2]={0,0},light=sd.light,send=sd.space;
    for (int i=0;i<3;i++) {
        SrPipe *v=sd.voice+i;
        if (v->env<.0002f) continue;
        float a=up_osc(&v->m,v->f*v->ratio);
        float b=up_osc(&v->ph,v->f);
        float reed=fm_sin_turns(v->ph+v->index*(.35f+light*1.6f)*a*v->env);
        /* Subtract the DC introduced by same-frequency PM below. */
        float pipe=.31f*b+.69f*reed+v->fifth*sr_bow(&v->fp,v->f*1.4983f);
        if (v->third) pipe+=.51f*sr_bow(&v->tp,v->f*v->third);
        pipe+=light*.27f*reed*(3-4*reed*reed);
        v->atk+=v->attack*(1-v->atk); v->env*=v->decay;
        pipe*=v->env*v->atk*(i==2?sd.user:sd.amp[3])*v->gain;
        lr[0]+=pipe*(1-v->pan); lr[1]+=pipe*(1+v->pan);
    }
    sd.noise=sd.noise*1664525u+1013904223u;
    float noise=(float)(sd.noise>>16)/32768-1;
    sd.low+=.19f*(noise-sd.low); sd.grain+=(.24f+.48f*light)*(noise-sd.grain);
    sd.tap+=.059f*(1-sd.tap);
    float stick=up_osc(&sd.wp,sd.whz*(1+.35f*sd.wood));
    float skin=stick+sd.skin*stick*(3-4*stick*stick);
    float wood=(skin*sd.wood*.34f+sd.brush*(sd.grain-sd.low)*.73f)*sd.tap*sd.amp[2];
    sd.wood*=sd.tail; sd.brush*=.99885f;
    float air[2]={0,0};
    if (!(sd.frame&127)) {
        /* The two middle notes move by contrary motion over the pedal. */
        static const int chord[4][4]={{0,3,4,6},{0,2,4,5},{0,3,5,7},{0,1,3,6}};
        int voicing=(sr_travel/8)&3;
        sd.detune=.0018f+.00086f*fm_sin_turns((float)((sq.step%464)*SR_STEP+sq.tick)/(464*SR_STEP));
        for (int i=0;i<4;i++) sd.f[i]=sr_pitch(chord[voicing][i])/22050;
    }
    for (int i=0;i<4;i++) for (int j=0;j<2;j++) {
        float *p=&sd.halo[i][j];
        float x=sr_bow(p,sd.f[i]*(j?1+sd.detune:1-sd.detune));
        air[j]+=(x+(.17f+.47f*light)*(2*(*p)-1))*(i<2?.83f:.38f+light*.37f);
    }
    float sum=0;
    for (int i=0;i<4;i++) {
        sd.room[i]+=.32f*(sr_wall[i][sd.idx[i]]-sd.room[i]); sum+=.5f*sd.room[i];
    }
    for (int j=0;j<2;j++) {
        sd.bow[j]+=(.14f+light*.21f)*(air[j]-sd.bow[j]);
        float pad=sd.bow[j]*sd.amp[4]*.121f;
        sd.echo[j]+=(.14f+light*.23f)*(sr_delay[j][sd.cursor]-sd.echo[j]);
        sd.dc[j]+=.013f*(sd.echo[j]-sd.dc[j]);
        float wet=sd.echo[j]-sd.dc[j];
        float dry=lr[j]+wood*(j?.83f:1);
        float input=(dry*(send+.58f*sd.drop)+(.21f+.52f*send)*wet);
        sr_delay[1-j][sd.cursor]=input/(1+.24f*fm_fabsf(input));
        float diff=sd.room[j]+sd.room[j+2];
        for (int k=j;k<4;k+=2) {
            sr_wall[k][sd.idx[k]]=(sd.room[k]-sum)*(.74f+.19f*send)+
                (k<2?1:-1)*(.46f*pad+send*(dry+.45f*wet));
            if (++sd.idx[k]>=length[k]) sd.idx[k]=0;
        }
        float v=dry+wet*.79f+pad+.45f*diff;
        sd.mix[j]+=(.11f+.64f*light)*(v-sd.mix[j]);
        sd.hp[j]+=.0028f*(sd.mix[j]-sd.hp[j]);
        sd.inc[j]=.5f*(sd.mix[j]-sd.hp[j]-sd.left[j]);
    }
    if (++sd.cursor>=7875) sd.cursor=0;
}
static void sr_sample(int32_t *lr,float master)
{
    if (!sq.tick) sr_tick();
    if (!(sd.frame&31)) sr_control();
    if (sq.rep>1 && sq.tick && (sq.tick*sq.rep)%SR_STEP<(unsigned)sq.rep) {
        if (sq.repeat<0) sr_mark(2,1,.42f,sq.scene,2); else sr_player((unsigned)sq.player,1);
    }
    for (int i=0;i<5;i++) sd.amp[i]+=sd.up[i];
    if (!(sd.frame&1)) sr_room();
    float w=sd.weight;
    /* Keep the Crank kick's pitched knock and the hole behind its head. */
    float k=up_osc(&sd.kp,(68+6*sd.kick+(61+61*w)*sd.sweep*sd.sweep)/44100);
    float knock=(1-2*k*k)*.28f+k*(3-4*k*k)*.153f;
    float kick=(k+sd.kick*knock)*sd.kick*(1-sd.sweep*sd.sweep)*sd.amp[0]*(.89f+.39f*w)*(1-sd.drop);
    float pocket=sd.kick*(1-sd.sweep)*sd.amp[0]*(1-sd.drop);
    sd.kick*=.99977f+.000092f*w; sd.sweep*=.995f;
    sd.base+=sd.slide*(sd.target-sd.base);
    float sub=up_osc(&sd.bph,sd.base/44100);
    sd.bair+=.006f*(1-sd.bair);
    float roll=sub+(.12f+.45f*sd.edge)*sd.light*sub*(3-4*sub*sub);
    roll+=sd.edge*.32f*(2*sub*sub-1)*sd.bamp;
    float bass=roll*sd.bamp*sd.bair*sd.amp[1]*(.33f+.45f*w);
    sd.bamp*=sd.btail;
    for (int j=0;j<2;j++) {
        sd.left[j]+=sd.inc[j];
        float v=kick+bass*(1-.98f*pocket)+sd.left[j]*(1-.6f*pocket);
        lr[j]=(int32_t)(master*v/(1+.65f*fm_fabsf(v)));
    }
    sd.frame++;
    if (++sq.tick==SR_STEP) { sq.tick=0; sq.step++; }
}
