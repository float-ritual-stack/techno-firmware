/* SPDX-License-Identifier: MPL-2.0
 * FETCH: original synthesis and phrase exchange. fm1-base fastmath by Charles
 * Vestal. The fixed groove bank follows Wiggle's pressings; independent level
 * curves and a running clock follow Underpass / Same Room. No reference audio.
 * Audio-owned state, fixed storage, no allocation, locks, I/O or screen calls. */
#include "core.h"
#include "fastmath.h"
const char *const fetch_names[F_PARAMS]={
    "WEIGHT","POCKET","FRICTION","DRIFT",
    "TUNE","BODY","CLICK","LEVEL","DROP","FALL","DRIVE","BEND","ATTACK","TICK HZ","DAMP","TICK TAIL",
    "TUNE","TAIL","SWELL","LEVEL","LEAN","DRIVE","HUM","DUCK",
    "TUNE","TAIL","HOLLOW","LEVEL","KNOCK","DAMP","ACCENT","EDGE",
    "TUNE","TAIL","RUBBER","LEVEL","RATIO","FOG","DECAY","PURR"
};
const float fetch_defaults[F_PARAMS]={
    .55f,.58f,.48f,.65f,
    .44f,.38f,.34f,.78f,.50f,.28f,.22f,.65f,.14f,.38f,.65f,.25f,
    .36f,.42f,.48f,.74f,.60f,.20f,.22f,.80f,
    .46f,.25f,.30f,.65f,.40f,.60f,.65f,.20f,
    .35f,.40f,.65f,.58f,.40f,.52f,.65f,.22f
};
const char *const fetch_modes[8]={"LISTEN","YOUR MARKS","AN ANSWER","TEETH / AIR","OFFSTAGE","ECHO REMEMBERS","BONES","RUBBER / PURR"};
static float unit(float x) { return x<0?0:x>1?1:x; }
static float absf(float x) { return x<0?-x:x; }
static float soft(float x) { return x/(1+absf(x)); }
static float osc(float *p,float hz) { *p+=hz*(1.0f/F_RATE); if (*p>=1) *p-=1; return fm_sin_turns(*p); }
static float decay(float seconds) { return 1-1/(F_RATE*seconds); }
static uint32_t rng(Fetch *f) { f->noise=f->noise*1664525u+1013904223u; return f->noise; }
static uint32_t shifted(uint32_t t,int shift) { int x=(int)t+shift; if(x<0)x+=F_BAR; if(x>=(int)F_BAR)x-=F_BAR; return (uint32_t)x; }
static int allowed(const Fetch *f,int voice) { return !(f->mute&(1<<voice)) && (!f->solo || (f->solo&(1<<voice))); }
static const float *sound_par(const Fetch *f,int bank,int kind) {
    const FetchPhrase *p=&f->bank[bank];
    return p->valid && p->patch[kind]?p->locked[kind]:f->smooth;
}
void fetch_init(Fetch *f,float *left,float *right) {
    *f=(Fetch){0}; f->delay[0]=left; f->delay[1]=right;
    for(unsigned i=0;i<F_DELAY;i++) left[i]=right[i]=0;
    for(int i=0;i<F_PARAMS;i++) f->p[i]=f->smooth[i]=fetch_defaults[i];
    f->noise=0x46544348u; f->editing=-1; f->subAt=0xffffffffu;
    f->lastBank=-1; f->serial=0; f->subNote=f->subTarget=43.0f;
    f->gain[0]=f->gain[1]=f->bonesGain=1; f->automatic=1;
}
void fetch_set(Fetch *f,int parameter,float value) {
    if(parameter>=0 && parameter<F_PARAMS) {
        if(parameter==F_DRIFT && value>f->p[F_DRIFT])f->wake=1;
        float delta=unit(value)-f->p[parameter];
        f->p[parameter]=unit(value);
        /* Deep edits are explicit ownership. Macros leave locked cuts alone. */
        FetchPhrase *p=&f->bank[f->current];
        for(int k=0;k<2;k++) if(p->patch[k] && (!p->keep[k] || parameter>=F_WOOD))
            p->locked[k][parameter]=unit(p->locked[k][parameter]+delta);
    }
}
static void mark(Fetch *f,int voice,int event) {
    f->hitCount[voice]++; f->lastEvent[voice]=(uint32_t)event; f->lastTime[voice]=f->frame;
}
static void strike(Fetch *f,int voice,float accent,float material,int event,int bank,int manual) {
    if(!allowed(f,voice)) return;
    mark(f,voice,event);
    FetchHit *h=&f->hit[voice==2?0:3];
    for(int i=0;i<3;i++) if(f->hit[(voice==2?0:3)+i].env<h->env) h=&f->hit[(voice==2?0:3)+i];
    *h=(FetchHit){.env=1,.accent=accent,.material=material,.pinch=1,.voice=voice,.carry=h->last,.bank=bank,.manual=manual};
}
static float event_material(const Fetch *f,const FetchPhrase *q,int i) {
    if(q->keep[1])return q->lockedMaterial[i];
    const float *p=sound_par(f,(int)(q-f->bank),1);
    float purr=q->age>=64&&q->age<80?(q->age-64)/16.0f:0;
    float m=unit(p[F_FRICTION]+q->shade*(q->age>=12?1:0)-.5f*purr);
    if(q->age==4)m*=.5f;
    if(q->age==6&&i==q->n-1)m=unit(m+.38f);
    return m;
}
static void remember(Fetch *f,int bank,int kind) {
    FetchPhrase *q=&f->bank[bank];
    f->lastBank=bank;f->lastKind=kind;
    const float *p=sound_par(f,bank,kind);
    for(int i=0;i<F_PARAMS;i++)f->heardPatch[i]=p[i];
    if(kind) {
        for(int i=0;i<q->n;i++)f->heardMaterial[i]=event_material(f,q,i);
        f->heardPatch[F_CREATURE+5]*=q->keep[1]?1:f->echoGain;
    }
}
static int free_slot(Fetch *f) {
    for(int i=1;i<=F_BANK;i++) { int j=(f->current+i)%F_BANK; if(!f->bank[j].keep[0]&&!f->bank[j].keep[1])return j; }
    return -1;
}
static void begin(Fetch *f) {
    int slot=free_slot(f);
    if(slot<0) { f->dropped++; return; }
    f->current=slot;
    FetchPhrase *p=&f->bank[slot]; *p=(FetchPhrase){0};
    p->valid=p->capture=1; p->anchor=f->frame; p->id=++f->serial;
    p->shade=.12f; f->automatic=0;
}
static void answer(FetchPhrase *p) {
    /* Put the first syllable in the largest hole. Rotate the whole gesture:
     * all circular spacings, accents, and the unquantized late tap survive. */
    uint32_t gap=0,start=0;
    for(int i=0;i<p->n;i++) {
        uint32_t next=i+1<p->n?p->t[i+1]:F_BAR;
        if(next-p->t[i]>gap) { gap=next-p->t[i]; start=p->t[i]; }
    }
    uint32_t shift=(start+gap/2)%F_BAR;
    for(int i=0;i<p->n;i++) p->answer[i]=(p->t[i]+shift)%F_BAR;
}
static void propose(Fetch *f) {
    begin(f); FetchPhrase *p=&f->bank[f->current];
    if(!p->capture) return;
    p->n=3; p->t[0]=0;
    p->t[1]=F_BAR*(5u+rng(f)%3u)/32u;
    p->t[2]=F_BAR*(22u+rng(f)%5u)/32u+531u;
    p->accent[0]=.76f; p->accent[1]=.53f; p->accent[2]=1;
    p->capture=0; p->age=1; answer(p); f->automatic=1;
}
void fetch_command(Fetch *f,int command,int value) {
    FetchPhrase *p=&f->bank[f->current];
    switch(command) {
    case F_PLAY: f->playing=!f->playing; break;
    case F_TAP:
        if(!p->capture) { begin(f); p=&f->bank[f->current]; }
        strike(f,2,.8f,0,-1,f->current,1); /* monitoring is independent of every automatic fader */
        if(p->capture && p->n<F_MARKS) {
            int n=p->n++; p->t[n]=p->phase; p->accent[n]=value>0?unit(value/127.0f):.8f;
            remember(f,f->current,0);
        }
        break;
    case F_KEEP: {
        int bank=f->lastBank>=0?f->lastBank:f->current,kind=f->lastKind;
        p=&f->bank[bank];
        if(p->valid) {
            p->keep[kind]=p->patch[kind]=1; p->rest=0;
            for(int i=0;i<F_PARAMS;i++)p->locked[kind][i]=f->heardPatch[i];
            for(int i=0;i<p->n;i++)p->lockedMaterial[i]=f->heardMaterial[i];
        }
        break;
    }
    case F_RELEASE:
        if(f->lastBank>=0) {f->current=f->lastBank;p=&f->bank[f->current];}
        if(p->keep[1]) {p->locked[1][F_FRICTION]=p->lockedMaterial[0];p->shade=0;}
        p->keep[0]=p->keep[1]=0; break;
    case F_THROW:
        if(f->lastBank>=0) {f->current=f->lastBank;p=&f->bank[f->current];}
        p->keep[0]=p->keep[1]=0; p->rest=8; p->shade=unit(p->shade+.17f);
        /* Only material changes away. Timing and the player's patch survive. */
        break;
    case F_BONES: f->bones=!f->bones; break;
    case F_MUTE: if(value>=0&&value<4) f->mute^=1<<value; break;
    case F_SOLO: if(value>=0&&value<4) f->solo=f->solo==(1<<value)?0:1<<value; break;
    case F_EDIT: f->editing=value; break;
    case F_RECALL:
        for(int i=1;i<=F_BANK;i++) {
            int j=(f->current+i)%F_BANK;
            if(f->bank[j].valid&&!f->bank[j].capture) {
                f->current=j; f->bank[j].rest=0; f->bank[j].age=12; break;
            }
        }
        break;
    default: break;
    }
}
float fetch_kick_pitch(const float *p,float seconds) {
    float sweep=fm_expf(-seconds/(.004f+.032f*p[F_KICK+5]));
    return 40+32*p[F_KICK]+(25+175*p[F_KICK+4])*sweep*(1-p[F_KICK+7]+p[F_KICK+7]*sweep);
}
static void controls(Fetch *f) {
    for(int i=0;i<F_PARAMS;i++) f->smooth[i]=fm_flush(f->smooth[i]+.036f*(f->p[i]-f->smooth[i]));
    /* A long mute must reach real zero, not retain denormals in the FPU. */
    f->ke=fm_flush(f->ke);f->ks=fm_flush(f->ks);f->ka=fm_flush(f->ka);f->kclick=fm_flush(f->kclick);
    f->se=fm_flush(f->se);f->sa=fm_flush(f->sa);f->duck=fm_flush(f->duck);f->duckEnv=fm_flush(f->duckEnv);
    for(int i=0;i<6;i++)f->hit[i].carry=fm_flush(f->hit[i].carry);
    for(int c=0;c<2;c++) {f->echoLP[c]=fm_flush(f->echoLP[c]);f->echoHP[c]=fm_flush(f->echoHP[c]);}
    float *p=f->smooth,w=p[F_WEIGHT];
    f->kdec=decay((.028f+.14f*p[F_KICK+1])*(1-.30f*w));
    f->ksdec=decay(.004f+.032f*p[F_KICK+5]);
    f->kadec=decay(.00025f+.004f*p[F_KICK+8]);
    f->kcdec=decay(.0004f+.0028f*p[F_KICK+11]);
    float tail=.10f+.37f*p[F_SUB+1]+.28f*w;
    f->sdec=decay(tail);
    /* Swell always decays faster than body: no envelope inversion at corners. */
    f->sadec=decay(.012f+(.35f*tail-.012f)*p[F_SUB+2]);
    FetchPhrase *q=&f->bank[f->current];
    int age=q->age;
    f->mode=!q->valid?0:q->capture||age<4?1:age==4?2:age<7?3:age<12?4:age<32?5:age<48?6:age<80?7:6;
    f->nextIn=!q->valid?8-(int)f->bar:age<4?4-age:age<7?7-age:age<12?12-age:age<32?32-age:age<48?48-age:age<80?80-age:96-age;
    if(q->valid)f->nextIn=(int)((f->nextIn-q->progress)/(.25f+.75f*p[F_DRIFT])+.99f);
    if(q->rest)f->nextIn=(int)((q->rest-q->progress)/(.25f+.75f*p[F_DRIFT])+.99f);
    if(f->wake)f->nextIn=4-(int)(f->bar%4);
    f->woodGain=q->valid&&!q->capture&&age<4?1:0;
    f->creatureGain=(age==4||age==6|| (age>=12&&age<32) || (age>=48&&age<80))?1:0;
    if(age>=16&&age<32) f->creatureGain=.20f+.70f*(age-16)/16.0f; /* slow arrival */
    f->subBorrow=age>=12&&age<16?1:0;
    if(f->subBorrow) f->creatureGain=0;
    f->echoGain=age>=16&&age<32?(.2f+.8f*(age-16)/16.0f):.20f;
    f->wall=age>=48&&age<64?(age-48)/16.0f:0;
    f->purr=age>=64&&age<80?(age-64)/16.0f:0;
    f->material=event_material(f,q,0);
    if(q->keep[0]) f->woodGain=1;
    if(q->keep[1]) { f->creatureGain=1; f->material=q->locked[1][F_FRICTION]; }
    if(q->rest) f->woodGain=f->creatureGain=f->subBorrow=0;
    f->target[0]=f->target[1]=1;
    f->target[2]=f->woodGain; f->target[3]=f->creatureGain;
    for(int j=0;j<F_BANK;j++)for(int k=0;k<2;k++)if(f->bank[j].keep[k])f->target[k+2]=1;
    for(int v=0;v<4;v++) {
        if(f->editing==v || (f->solo&(1<<v))) f->target[v]=1;
        if(f->bones&&v>=2) f->target[v]=0;
        if(!allowed(f,v)) f->target[v]=0;
        /* Mutes own silence; arrangement crossfades take a bar to settle. */
        float speed=!allowed(f,v)?.45f:(v<2?.04f:.0018f);
        f->gain[v]=fm_flush(f->gain[v]+speed*(f->target[v]-f->gain[v]));
    }
}
static void clock_phrase(Fetch *f,FetchPhrase *q) {
    if(++q->phase<F_BAR)return;
    q->phase=0; q->cycles++;
    if(q->capture) { q->capture=0; q->age=1; answer(q); return; }
    if(f->p[F_DRIFT]<=0)return;
    q->progress+=.25f+.75f*f->p[F_DRIFT];
    if(q->progress>=1) {
        q->progress-=1;
        if(q->rest) { if(!--q->rest)q->age=12; }
        else q->age++;
        if(!q->keep[1]&&(q->age==32 || q->age==80))q->shade=unit(q->shade+.13f);
        if(q->age>=96) { q->age=12; q->shade=unit(q->shade-.2f); }
    }
}
static void events(Fetch *f) {
    if(f->pos==0 || f->pos==F_BAR/4 || f->pos==F_BAR/2 || f->pos==F_BAR*3/4) {
        if(allowed(f,0)) { f->ke=f->ks=f->ka=f->kclick=1; f->kp=0; f->duckEnv=1; mark(f,0,0); }
        int beat=(int)(f->pos*4/F_BAR);
        int lean=(int)((f->smooth[F_POCKET]-.5f)*4000+(f->smooth[F_SUB+4]-.5f)*1600);
        f->subAt=(f->pos+3100u+(beat&1?1300u:0)+(uint32_t)lean)%F_BAR;
    }
    if(f->wake&&!f->pos&&!(f->bar%4)&&f->p[F_DRIFT]>0) {
        FetchPhrase *p=&f->bank[f->current];
        if(!p->valid)propose(f);
        else if(!p->capture) {
            int age=p->age;
            p->age=age<4?4:age<7?7:age<12?12:age<32?32:age<48?48:age<80?80:12;
            p->progress=0;
        }
        f->wake=0;
    }
    if(f->pos==f->subAt && allowed(f,1)) {
        /* Add equal height to both exponentials: their difference is continuous. */
        f->sa+=1-f->se;f->se=1;f->subAccent=.83f;
        f->subTarget=32+30*f->smooth[F_SUB]; mark(f,1,0);
    }
    if(!f->bank[f->current].valid && f->pos==F_BEAT/2 && f->editing>=2)
        strike(f,f->editing,.8f,f->smooth[F_FRICTION],0,f->current,0);
    for(int bank=0;bank<F_BANK;bank++) {
    FetchPhrase *q=&f->bank[bank];
    int active=bank==f->current;
    if(!q->valid || (!active&&!q->keep[0]&&!q->keep[1]))continue;
    for(int i=0;i<q->n;i++) {
        if(!q->capture && !q->rest && q->phase==q->t[i] &&
           (q->keep[0] || (active&&(f->woodGain>0 || f->editing==2 || (f->solo&4))))) {
            strike(f,2,q->accent[i],0,i,bank,0);
            if(allowed(f,2)&&f->gain[2]>.05f)remember(f,bank,0);
        }
        const float *cp=sound_par(f,bank,1);
        int lean=(int)((cp[F_POCKET]-.5f)*3000);
        uint32_t when=shifted(q->answer[i],lean);
        if(!q->capture && q->phase==when) {
            if(active&&f->subBorrow&&allowed(f,1)) {
                f->sa+=1-f->se;f->se=1;f->subAccent=q->accent[i];f->subTarget=(32+30*f->smooth[F_SUB])*(i==q->n-1?1.12246f:1);
                mark(f,1,i+1);
            }
            if(!q->rest&&(q->keep[1] || (active&&(f->creatureGain>0 || f->editing==3 || (f->solo&8))))) {
                float material=event_material(f,q,i);
                strike(f,3,q->accent[i],material,i,bank,0);
                if(allowed(f,3)&&f->gain[3]>.05f)remember(f,bank,1);
            }
        }
        /* The damaged edge repeats only after its own accent. */
        if(active&&!q->rest&&f->wall>.25f&&!q->keep[1] && q->phase==shifted(when,(int)(F_BEAT/4)))
            strike(f,3,q->accent[i]*.5f,f->material,i,bank,0);
    }
    }
}
static float hit_sample(Fetch *f,FetchHit *h) {
    if(h->env<.00001f) { h->env=h->last=0; return 0; }
    int wood=h->voice==2;
    const float *p=h->manual?f->smooth:sound_par(f,h->bank,wood?0:1);
    int o=wood?F_WOOD:F_CREATURE;
    float x,m=h->material;
    h->attack+=.065f*(1-h->attack);
    if(wood) {
        float hz=240+570*p[o],a=osc(&h->phase,hz),b=osc(&h->other,hz*(1.42f+.66f*p[o+2]));
        x=a*(.72f-.20f*p[o+4])+b*(.18f+.36f*p[o+4]);
        x+=p[o+7]*.14f*(a*a-.5f)*h->pinch;
        h->env*=decay(.009f+.044f*p[o+1]); h->pinch*=.985f;
        x*=.75f+(h->accent-.5f)*p[o+6];
        h->lp+=(.09f+.45f*p[o+5])*(x-h->lp); x=h->lp;
    } else {
        float hz=(300+300*p[o])*(1-m)+(75+210*p[o])*m,rub=m*(.25f+.75f*p[o+2]);
        float fm=osc(&h->other,hz*(.7f+1.6f*p[o+4])*(1+1.8f*h->pinch*rub));
        float base=osc(&h->phase,hz*(1+1.6f*h->pinch*rub));
        x=fm_sin_turns(h->phase+fm*(.04f+1.05f*rub)*h->env);
        x=(x+.35f*rub*base*fm)/(1+.35f*rub);
        x*=1-.25f*rub+.25f*rub*fm;
        h->lp+=(.035f+.15f*rub)*(x-h->lp);
        x=h->lp*(1-.55f*p[o+7])+.55f*p[o+7]*base;
        h->env*=decay(.012f+.045f*p[o+1]+m*(.06f+.14f*p[o+1])); h->pinch*=.9994f;
        x*=h->accent;
    }
    h->carry*=.95f;
    h->last=x*h->env*h->attack*(.15f+.55f*p[o+3])+h->carry;
    return h->last;
}
void fetch_render(Fetch *f,float *stereo,uint32_t frames) {
    for(uint32_t n=0;n<frames;n++) {
        if(!f->playing) { stereo[2*n]=stereo[2*n+1]=0;for(int v=0;v<4;v++)f->stem[v]=0;continue; }
        if(!(f->frame&31u))controls(f);
        if(!f->bank[f->current].valid && f->bar>=8 && !f->pos && f->p[F_DRIFT]>0) {propose(f);controls(f);}
        events(f);
        float *p=f->smooth,w=p[F_WEIGHT];
        f->kfreq=40+32*p[F_KICK]+(25+175*p[F_KICK+4])*f->ks*(1-p[F_KICK+7]+p[F_KICK+7]*f->ks);
        float body=osc(&f->kp,f->kfreq);
        float click=(float)(int32_t)rng(f)*(1.0f/2147483648.0f);
        click*=f->kclick*p[F_KICK+2]*(.04f+.13f*(1-w));
        click+=fm_sin_turns(f->kp*(10+45*p[F_KICK+9]))*f->kclick*p[F_KICK+2]*.08f;
        float kick=body*f->ke*(1-f->ka);
        kick=(kick+soft(kick*(1+3*p[F_KICK+6]))*p[F_KICK+6])/(1+p[F_KICK+6]);
        f->dc[0]+=(.1f+.8f*p[F_KICK+10])*(kick+click-f->dc[0]);
        kick=f->dc[0]*(.45f+.35f*p[F_KICK+3])*(1-.20f*w)*f->gain[0];
        f->ke*=f->kdec; f->ks*=f->ksdec; f->ka*=f->kadec; f->kclick*=f->kcdec;
        if(f->ke<1e-10f)f->ke=0;
        f->subNote+=.0006f*(f->subTarget-f->subNote);
        float sub=osc(&f->sp,f->subNote),harm=2*sub*sub-1;
        sub+=harm*p[F_SUB+6]*.25f;
        sub=(sub+soft(sub*(1+3*p[F_SUB+5]))*p[F_SUB+5])/(1+p[F_SUB+5]);
        f->subLevel+=.002f*(f->subAccent-f->subLevel);
        sub*=(f->se-f->sa)*f->subLevel*(.32f+.55f*p[F_SUB+3])*(.75f+.35f*w);
        sub*=(1-.92f*f->duck*p[F_SUB+7])*f->gain[1];
        f->se*=f->sdec;f->sa*=f->sadec;
        f->duck+=.035f*(f->duckEnv-f->duck);f->duckEnv*=.9993f;
        if(f->se<1e-10f)f->se=0;
        float wood=0,creature=0,send=0;
        for(int i=0;i<6;i++) {
            float a=hit_sample(f,&f->hit[i]);
            if(i<3)wood+=a*(f->hit[i].manual?1:f->gain[2]);
            else {
                int bank=f->hit[i].bank;
                const float *hp=sound_par(f,bank,1);
                float fog=hp[F_CREATURE+5]*(f->bank[bank].patch[1]?1:f->echoGain);
                creature+=a*(1-.75f*fog);send+=a*fog*.62f;
            }
        }
        /* The live knock bypasses automatic retirement, never mute or solo. */
        wood*=allowed(f,2)?1:0;
        creature*=f->gain[3]*(1-.55f*f->duck);
        send*=f->gain[3]*(1-.55f*f->duck);
        const float *cp=sound_par(f,f->current,1);
        for(int bank=0;bank<F_BANK;bank++)if(f->bank[bank].keep[1]) {cp=sound_par(f,bank,1);break;}
        float fog=cp[F_CREATURE+5];
        float wet[2];
        for(int c=0;c<2;c++) {
            unsigned len=c?F_BEAT/2:F_BEAT*3/4;
            unsigned at=(f->delayPos+F_DELAY-len)&(F_DELAY-1);
            f->echoLP[c]+=.12f*(f->delay[c][at]-f->echoLP[c]);
            f->echoHP[c]+=.004f*(f->echoLP[c]-f->echoHP[c]);
            wet[c]=f->echoLP[c]-f->echoHP[c];
        }
        float feedback=.35f+.47f*cp[F_CREATURE+6];
        f->output+=.0016f*(1-f->output);
        f->bonesGain+=.00015f*((f->bones?0:1)-f->bonesGain);
        for(int c=0;c<2;c++) {
            f->delay[c][f->delayPos]=fm_flush(soft(send+wet[1-c]*feedback));
            /* Never put the floor through the fog, and mute its owner including tails. */
            f->wet[c]=allowed(f,3)?wet[c]*(.45f+.55f*fog)*f->bonesGain:0;
            float mix=kick+sub+wood*.42f+creature+f->wet[c];
            float limited=mix/(1+.38f*absf(mix));
            float a=absf(limited);
            if(a>.82f)limited=(limited<0?-1:1)*(.82f+.14f*(a-.82f)/(.14f+a-.82f));
            stereo[2*n+c]=limited*.84f*f->output;
        }
        f->stem[0]=kick; f->stem[1]=sub; f->stem[2]=wood*.42f; f->stem[3]=creature+f->wet[0];
        f->delayPos=(f->delayPos+1)&(F_DELAY-1);
        for(int i=0;i<F_BANK;i++)if(f->bank[i].valid)clock_phrase(f,&f->bank[i]);
        f->frame++; if(++f->pos==F_BAR) { f->pos=0; f->bar++; }
    }
}
void fetch_view(const Fetch *f,FetchView *v) {
    const FetchPhrase *p=&f->bank[f->current];
    *v=(FetchView){.bar=f->bar,.pos=f->pos,.phase=p->phase,.n=p->n,.capture=p->capture,.age=p->age,
        .kept=p->keep[0]|(p->keep[1]<<1),.bank=p->id,.bones=f->bones,.mute=f->mute,.solo=f->solo,
        .playing=f->playing,.mode=f->mode,.nextIn=f->nextIn,.editing=f->editing,.dropped=f->dropped,
        .kickHz=f->kfreq,.kickEnv=f->ke};
    v->nextMode=!p->valid?1:p->rest?5:p->age<4?2:p->age<7?4:p->age<12?5:p->age<32?6:p->age<48?7:p->age<80?6:5;
    for(int j=0;j<F_BANK;j++)v->kept|=f->bank[j].keep[0]|(f->bank[j].keep[1]<<1);
    for(int i=0;i<4;i++){v->hits[i]=f->hitCount[i];v->level[i]=f->gain[i];}
    const float *cp=sound_par(f,f->current,1);
    for(int i=0;i<p->n;i++){v->t[i]=p->t[i];v->answer[i]=shifted(p->answer[i],(int)((cp[F_POCKET]-.5f)*3000));v->accent[i]=p->accent[i];}
}
