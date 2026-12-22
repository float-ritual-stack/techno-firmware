/* SPDX-License-Identifier: MPL-2.0 */
#include "core.h"
static Fetch engine;
static float delayL[F_DELAY] PLAT_POOL,delayR[F_DELAY] PLAT_POOL;
/* UI publishes aligned wants / queue entries; only the audio owner mutates DSP. */
static volatile int wants[F_PARAMS];
static int sent[F_PARAMS];
static volatile struct { int kind,value; } commands[32];
static volatile unsigned writeHead,readHead,viewSeq,panicRequested;
static volatile FetchView published;
static FetchView view;
static uint32_t buttons,keys,paint;
static int page,voice;
static const char *const voices[]={"KICK","SUB","WOOD","CREATURE"};
static const uint8_t white[]=PLAT_WHITE_KEYS,black[]=PLAT_BLACK_KEYS;
static void queue(int kind,int value) {
    unsigned n=(writeHead+1)&31u;
    if(n==readHead)return;
    commands[writeHead].kind=kind; commands[writeHead].value=value; writeHead=n;
}
void app_init(void) {
    fetch_init(&engine,delayL,delayR);
    for(int i=0;i<F_PARAMS;i++)wants[i]=sent[i]=(int)(fetch_defaults[i]*100+.5f);
}
void app_panic(void) { panicRequested=1; }
void app_render(int32_t *lr,uint32_t n,uint32_t master_q12) {
    if(panicRequested) {engine.playing=0;panicRequested=0;}
    for(int i=0;i<F_PARAMS;i++)if(sent[i]!=wants[i]) {sent[i]=wants[i];fetch_set(&engine,i,sent[i]*.01f);}
    while(readHead!=writeHead) {
        int k=commands[readHead].kind,v=commands[readHead].value;
        readHead=(readHead+1)&31u; fetch_command(&engine,k,v);
    }
    float buf[128];
    float master=(float)master_q12*(8388607.0f/4096.0f);
    for(uint32_t pos=0;pos<n;) {
        unsigned count=n-pos>64?64:n-pos;
        fetch_render(&engine,buf,count);
        for(unsigned j=0;j<count*2;j++)lr[pos*2+j]=(int32_t)(buf[j]*master);
        pos+=count;
    }
    FetchView v; fetch_view(&engine,&v);
    viewSeq++; published=v; viewSeq++;
}
void app_say(const char *a,const char *b) { if(ann_on())ann_say(a,b,ANN_NOW); }
static void read_view(void) {
    unsigned before,after;
    do {before=viewSeq;view=published;after=viewSeq;}while(before!=after || (before&1));
}
static int param(int knob) {
    static const int offset[]={F_KICK,F_SUB,F_WOOD,F_CREATURE};
    return page?offset[voice]+(page-1)*4+knob:knob;
}
void app_input_only(void) {
    uint32_t b=plat_buttons(),k=plat_keys(),tap=b&~buttons,down=k&~keys;
    buttons=b; keys=k;
    if(tap&(1u<<B_PLAY))queue(F_PLAY,0);
    if(tap&(1u<<B_SAVE))queue(F_KEEP,0);
    if(tap&(1u<<B_REC))queue(F_RELEASE,0);
    if(tap&(1u<<B_SEQ))queue(F_THROW,0);
    if(tap&(1u<<B_FX))queue(F_BONES,0);
    if(tap&(1u<<B_ARP))queue(F_RECALL,0);
    if(tap&(1u<<B_ENV))queue(F_SOLO,voice);
    if(tap&(1u<<B_LFO))queue(F_MUTE,voice);
    if(tap&(1u<<B_HOME)) {page=0;queue(F_EDIT,-1);}
    if(tap&(1u<<B_EDIT)) {page=page%(voice==0?3:2)+1;queue(F_EDIT,voice);}
    int select=plat_enc(EN_SELECT)+plat_enc(EN_ALGO);
    if(select) {voice=(voice+select%4+4)%4;if(voice&&page>2)page=1;if(page)queue(F_EDIT,voice);app_say(voices[voice],0);}
    if(plat_enc(EN_PRESET))queue(F_RECALL,0);
    for(int i=0;i<4;i++) {
        int turn=plat_enc(EN_K1+i),p=param(i);
        if(turn) {wants[p]=clamp(wants[p]+turn,0,100);app_say(fetch_names[p],0);}
        if(down&(1u<<black[i]))queue(F_MUTE,i);
    }
    for(int i=0;i<16;i++)if(down&(1u<<white[i]))queue(F_TAP,104);
    read_view();
    uint32_t leds=(view.playing?1u<<B_PLAY:0)|(view.kept?1u<<B_SAVE:0)|(view.bones?1u<<B_FX:0)|
        (page?1u<<B_EDIT:0)|(view.solo?1u<<B_ENV:0)|((view.mute&(1<<voice))?1u<<B_LFO:0);
    uint32_t kl=k;
    for(int i=0;i<4;i++)if(!(view.mute&(1<<i)))kl|=1u<<black[i];
    plat_glow(1);plat_leds(leds,kl);
}
void app_ui_init(void) {paint=plat_ms()-50;}
#define F_BG RGB(12,17,19)
#define F_INK RGB(222,232,218)
#define F_DIM RGB(48,64,65)
#define F_LIME RGB(217,243,120)
#define F_RUST RGB(234,117,87)
static void number(int x,int y,int n,uint16_t c) {
    char s[6]; int a=0;
    if(n<0){s[a++]='-';n=-n;}
    if(n>99)s[a++]=(char)('0'+n/100%10);
    if(n>9)s[a++]=(char)('0'+n/10%10);
    s[a++]=(char)('0'+n%10);s[a]=0;cv_text(x,y,&FONT_XS,s,c);
}
void app_frame(void) {
    app_input_only();uint32_t now=plat_ms();ann_tick(now);
    if(now-paint<40)return;
    paint=now;
    cv_begin(240,240,F_BG);
    cv_text(10,4,&FONT_M,"FETCH",F_INK);
    cv_text(139,5,&FONT_XS,"122 BPM",F_LIME);
    cv_text(139,20,&FONT_T,FETCH_TAG,F_DIM);
    cv_text(10,34,&FONT_XS,view.playing?(view.capture?"LISTENING TO YOU":fetch_modes[view.mode]):"PLAY. THEN TAP THE DARK.",F_LIME);
    int bump=(int)(view.kickEnv*7);
    if(page&&voice==0) {
        float p[F_PARAMS];for(int i=0;i<F_PARAMS;i++)p[i]=wants[i]*.01f;
        cv_text(10,57,&FONT_XS,"PITCH / 0 - 180 MS",F_DIM);
        int prev=0;
        for(int x=0;x<216;x++) {
            int y=138-(int)(fetch_kick_pitch(p,x*(.18f/216))*.20f);
            if(y<77)y=77;
            if(y>135)y=135;
            if(x)cv_line(10+x-1,prev,10+x,y,F_LIME);
            prev=y;
        }
        number(176,57,(int)view.kickHz,F_INK);cv_text(205,57,&FONT_XS,"HZ",F_DIM);
    } else {
        for(int lane=0;lane<3;lane++)cv_line(12,72+lane*28,227,72+lane*28,F_DIM);
        for(int i=0;i<4;i++) {
            int x=13+54*i;
            cv_rect(x,66-bump,3,7+bump,F_LIME);
        }
        for(int i=0;i<view.n;i++) {
            int x=13+(int)(view.t[i]*212/F_BAR),a=4+(int)(view.accent[i]*7);
            cv_rect(x,100-a,3,a,F_INK);
            int r=13+(int)(view.answer[i]*212/F_BAR);
            cv_line(r-2,128,r,128-a,F_RUST);cv_line(r,128-a,r+4,128,F_RUST);
        }
        int cursor=13+(int)(view.phase*212/F_BAR);
        cv_rect(cursor,82,1,51,view.capture?F_INK:F_DIM);
        cv_text(12,138,&FONT_XS,view.kept?"THAT ONE. KEPT.":view.bones?"JUST THE FLOOR":wants[F_DRIFT]==0?"FROZEN":fetch_modes[view.nextMode],view.kept?F_LIME:F_DIM);
    }
    cv_text(10,155,&FONT_XS,page?voices[voice]:"HANDS",F_INK);
    if(page) {number(95,155,page,F_LIME);cv_text(106,155,&FONT_XS,voice?"/2":"/3",F_DIM);}
    else cv_text(70,155,&FONT_XS,voices[voice],F_DIM);
    if(view.mute&(1<<voice))cv_text(157,155,&FONT_XS,"MUTED",F_RUST);
    else if(view.solo)cv_text(157,155,&FONT_XS,"SOLO",F_LIME);
    for(int i=0;i<4;i++) {
        int x=10+i*57,p=param(i);
        cv_text(x,174,&FONT_XS,fetch_names[p],F_DIM);number(x,190,wants[p],F_INK);
        cv_rect(x,207,47,2,F_DIM);cv_rect(x,207,wants[p]*47/100,2,F_LIME);
    }
    cv_text(10,220,&FONT_XS,wants[F_DRIFT]==0?"FROZEN":view.capture?"ONE BAR":view.nextIn>0?"NEXT IN":"LISTEN",F_DIM);
    if(wants[F_DRIFT]&&view.nextIn>0) {number(77,220,view.nextIn,F_LIME);cv_text(97,220,&FONT_XS,"BARS",F_DIM);}
    cv_text(143,220,&FONT_XS,"CUT",F_DIM);number(169,220,view.bank,F_INK);
    number(202,220,plat_cpu_pct(),F_DIM);
    cv_blit(0,0);
}
#ifdef PLAT_HOST
int app_expect(const char *what,int *got) {
    if(!strcmp(what,"page"))*got=page;
    else if(!strcmp(what,"voice"))*got=voice;
    else if(!strcmp(what,"playing"))*got=view.playing;
    else if(!strcmp(what,"marks"))*got=view.n;
    else if(!strcmp(what,"capture"))*got=view.capture;
    else if(!strcmp(what,"mute"))*got=view.mute;
    else if(!strcmp(what,"solo"))*got=view.solo;
    else if(!strcmp(what,"kept"))*got=view.kept;
    else if(!strcmp(what,"bones"))*got=view.bones;
    else return 0;
    return 1;
}
#endif
