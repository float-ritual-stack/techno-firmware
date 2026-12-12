/* SPDX-License-Identifier: MPL-2.0 */
#include "engine.h"
static const uint8_t black[]=PLAT_BLACK_KEYS,white[]=PLAT_WHITE_KEYS;
static const char *const parts[]={"PULSE","BOWS","DUST","CUTS"};
static const char *const skies[]={"FOG","LIFT","GLASS","DUSK"};
static uint32_t buttons,keys,paint,lastMovement;
static int focus=-1;
static void sr_defaults(void);
void app_init(void) { u.tick=110250; u.bias=0.23f; sr_defaults(); }
void app_panic(void) { up_run=0; }
void app_render(int32_t *lr,uint32_t n,uint32_t master_q12)
{
    float master=(float)master_q12*(4960000.0f/4096);
    int play=up_run;
    for (uint32_t i=0;i<n;i++) {
        if (!play && u.out<0.0001f) { lr[2*i]=lr[2*i+1]=0; continue; }
        u.out+=0.003f*((float)play-u.out);
        up_sample(lr+2*i,master*u.out);
    }
}
void app_say(const char *a,const char *b) { if (ann_on()) ann_say(a,b,ANN_NOW); }
static int bounded(int val,int limit) { return val<0?0:val>limit?limit:val; }
#define NIGHT RGB(16,21,32)
#define LIGHT RGB(249,231,201)
static const uint16_t dye[]={RGB(251,126,69),RGB(239,192,107),RGB(121,179,187),RGB(205,145,148)};
static void number(int x,int y,int n,uint16_t c);
#include "wheel_ui.h"
#include "room_ui.h"
void app_input_only(void)
{
    uint32_t k=plat_keys(),b=plat_buttons(),tap=b&~buttons,down=k&~keys;
    keys=k; buttons=b;
    if (tap>>B_PLAY&1) up_run=!up_run;
    int preset=plat_enc(EN_PRESET),view=plat_enc(EN_ALGO),e=plat_enc(EN_SELECT);
    int change=(int)(tap>>B_HOME&1u);
    if (up_side!=3) { change+=preset+view; preset=view=0; }
    if (change) {
        up_side=sr_wrap(up_side+change,4);
        focus=-1; up_palm=-1; sr_drop=cr_drop=cr_spin=anchor_down=0;
    }
    if (up_side==3) { sr_input(k,b,down,tap,e,preset,view); return; }
    if (up_side==2) { cr_input(k,b,down,tap,e); return; }
    if (tap>>B_SEQ&1) up_hold=!up_hold;
    if (e) { up_seed=1+bounded(up_seed+e-1,98); focus=4; lastMovement=plat_ms(); }
    uint32_t light=0;
    for (int i=0;i<4;i++) {
        if (down>>black[i]&1) up_mute^=1<<i;
        if (!(up_mute>>i&1)) light|=1u<<black[i];
        int turn=plat_enc(EN_K1+i);
        if (turn) {
            up_knob[i]=bounded(up_knob[i]+2*turn,100); focus=i; lastMovement=plat_ms();
            if (ann_on()) ann_say(parts[i],0,ANN_NOW);
        }
    }
    int palm=-1;
    for (int i=4;i<11;i++) if (k>>black[i]&1) { palm=i-4; light|=1u<<black[i]; }
    up_palm=palm;
    for (int i=0;i<16;i++) {
        if (down>>white[i]&1) up_key=((up_key+16)&~15u)|(uint32_t)i;
        light|=k&(1u<<white[i]);
    }
    plat_glow(1); plat_leds(((uint32_t)up_run<<B_PLAY)|((uint32_t)up_hold<<B_SEQ)|(1u<<B_HOME),light);
}
void app_ui_init(void) { paint=plat_ms()-60; }
static void number(int x,int y,int n,uint16_t c)
{
    char text[4]={'0'+n/100%10,'0'+n/10%10,'0'+n%10,0};
    cv_text(x,y,&FONT_B,text,c);
}
void app_frame(void)
{
    app_input_only(); uint32_t now=plat_ms();
    if (ann_on() && ann_where()) ann_say(up_side==3?sr_pages[sr_page]:up_side==2?cr_page_name[cr_page]:up_side?"HALF LIGHT":"UNDERPASS",0,ANN_NOW);
    ann_tick(now); if (now-paint<60) return; paint=now;
    static uint32_t seen[4]; static int flash[4];
    if (now-lastMovement>1200) focus=-1;
    cv_begin(240,240,NIGHT);
    if (up_side==3) { sr_draw(now); cv_blit(0,0); return; }
    if (up_side==2) { cr_draw(now); cv_blit(0,0); return; }
    cv_text(8,5,&FONT_B,up_side?"HALF LIGHT":"UNDERPASS",LIGHT);
    cv_text(148,7,&FONT_XS,up_side==up_playing?"BPM":"NEXT",dye[2]);
    number(197,5,up_side?102:126,LIGHT);
    for (int i=0;i<4;i++) {
        if (seen[i]!=up_hit[i]) { seen[i]=up_hit[i]; flash[i]=9; }
        else if (flash[i]) flash[i]--;
    }
    /* A tunnel of lit ribs; the two walls breathe at different rates. */
    int horizon=82+up_tint/5-up_bloom/6,vanish=120+(int)(fm_sin_turns((float)(up_step%256)/256)*19);
    uint16_t dim=RGB(46,53,62);
    cv_rect(0,horizon,240,153-horizon,RGB(25,33,45));
    for (int i=0;i<13;i++) {
        int z=(i*8+(int)(up_step%8)),w=5+z*z/84,h=3+w*4/9;
        int x=vanish-w,y=horizon-h;
        uint16_t c=(up_mute&2 || z>up_knob[1]+24)?dim:dye[1];
        cv_rect(x,y,w*2,1,c);
        cv_rect(x,y,2,h*2,c); cv_rect(x+2*w,y,2,h*2,c);
        if (!(up_mute&4) && i*7<up_knob[2]) cv_rect(x+3,y+3,2+flash[2],2,dye[2]);
        if (!(up_mute&8) && flash[3] && i*7<up_knob[3]) cv_rect(x+w*2-5,y+5,3,flash[3],dye[3]);
    }
    int foot=up_mute&1?0:flash[0]*up_knob[0]/100;
    cv_rect(vanish-5-foot,horizon-6-foot,10+2*foot,12+2*foot,dye[0]);
    cv_rect(0,151,240,89,NIGHT);
    cv_text(8,153,&FONT_B,!up_run?"PAUSED":focus==4?"SEED":up_hold?"HELD":skies[up_weather],LIGHT);
    if (focus==4) number(61,153,up_seed,dye[1]);
    else if (up_bloom>3) cv_text(82,154,&FONT_XS,"BLOOM",dye[1]);
    else if (focus>=0) cv_text(82,154,&FONT_XS,up_mute>>focus&1?"MUTED":parts[focus],dye[focus]);
    cv_text(165,155,&FONT_XS,"CPU",dye[2]); number(197,153,plat_cpu_pct(),LIGHT);
    for (int i=0;i<16;i++) cv_rect(6+14*i,175,11,3,(int)(up_step>>4&15u)>=i?dye[1]:dim);
    for (int i=0;i<4;i++) {
        int x=7+58*i; uint16_t c=up_mute>>i&1?dim:dye[i];
        cv_text(x,184,&FONT_XS,parts[i],c);
        if (up_mute>>i&1) cv_text(x,202,&FONT_B,"OFF",LIGHT);
        else number(x,202,up_knob[i],c);
        cv_rect(x,226,49,4,dim); cv_rect(x,226,49*up_knob[i]/100,4,c);
    }
    cv_blit(0,0);
}
#ifdef PLAT_HOST
int app_expect(const char *s,int *v)
{
    if (!strcmp(s,"side")) *v=up_playing;
    else if (!strcmp(s,"scene")) *v=sr_scene;
    else if (!strcmp(s,"auto")) *v=sr_p[SR_FORM];
    else if (!strcmp(s,"marks")) *v=(int)sr_white;
    else if (!strcmp(s,"roommute")) *v=sr_mute;
    else if (!strcmp(s,"roomhold")) *v=sr_hold;
    else if (!strcmp(s,"repeat")) *v=1+sr_value(SR_N+2);
    else if (!strcmp(s,"mute")) *v=up_mute;
    else if (!strcmp(s,"weather")) *v=up_weather;
    else if (!strcmp(s,"seed")) *v=up_seed;
    else if (!strcmp(s,"cuts")) *v=up_knob[3];
    else if (!strcmp(s,"manual")) *v=u.manual>0;
    else if (!strcmp(s,"page")) *v=cr_page;
    else if (!strcmp(s,"pins")) *v=cr_param[LENGTH];
    else if (!strcmp(s,"anchor")) *v=cr_saved;
    else if (!strcmp(s,"same")) *v=!memcmp(cr.roll.pins,home_roll.pins,sizeof home_roll.pins);
    else if (!strcmp(s,"spin")) *v=cr_energy==100;
    else if (!strcmp(s,"drop")) *v=cr_dropped;
    else return 0;
    return 1;
}
#endif
