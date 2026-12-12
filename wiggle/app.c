/* SPDX-License-Identifier: MPL-2.0 */
#include "fastmath.h"
#include "crate.h"

static const uint8_t whites[]=PLAT_WHITE_KEYS, blacks[]=PLAT_BLACK_KEYS;
static const char *const titles[]={"LOCKED GROOVE","FILTHY CREATURE","SWAT"};
static const char *const labels[]={"JUICY","SCRUNCH","WIGGLE","ECHO"};
static const char *const stunts[]={"","AGAIN","STAMMER","MOSQUITO","REWIND","BRAKE","PINBALL","OUTSIDE","WOODCHIPPER"};
static int cart,lane,last_key,anatomy;
static const char *const organs[]={"FILTHY CREATURE","MOUTH","BELLY","KIT"};
static const char *const anatomy_labels[][4]={
    {"JAW","NOSE","TEETH","VOICE"},{"SUB","GLIDE","LENGTH","DUCK"},
    {"K TUNE","K TAIL","HATS","RING"}
};
static int bottled_beast[3][4],beast_saved,bottled_song;
static int touched=-1;
static uint32_t touch_until;
static const char *const pet_parts[]={"KICK","BASS","DRUMS","MALLET"};
static int pet_target(int k)
{
    if (!anatomy) return -1;
    if (anatomy<3) return 1;
    return k<2?0:k;
}
static struct { int id,par[4],off; } keep={.id=-1};
static uint32_t prev_keys,prev_btn,paint_at,note_until;
static const char *notice;
static int queued(void) { return cue!=accepted?(int)(cue&255u):record; }
static void queue_record(int id) { cue=((cue+512u)&~511u)|((uint32_t)id&255u); }
static void message(const char *s)
{
    notice=s; note_until=plat_ms()+760;
    if (ann_on()) ann_say(s,0,ANN_NOW);
}
void app_say(const char *a,const char *b) { (void)b; message(a); }
#include "editor.h"
static void get_input(void)
{
    uint32_t keys=plat_keys(),btn=plat_buttons(),down=keys&~prev_keys,tap=btn&~prev_btn,lights=0;
    int i,e,fx=0;
    prev_keys=keys; prev_btn=btn;
    if (swell_step>=80) swell_want=0;
    e=plat_enc(EN_ALGO);
    if (tap>>B_HOME&1u) e++;
    if (e) {
        cart=((cart+e)%3+3)%3; notice=0; cart_want=cart;
        anatomy=0; touched=-1; page=PLAY_SIDE; listen_only=0;
        if (ann_on()) ann_say(titles[cart],0,ANN_NOW);
    }
    if (tap>>B_PLAY&1u) run=!run;
    if (!cart) record_controls(tap,down,keys,plat_enc(EN_SELECT),plat_enc(EN_PRESET));
    else if (tap>>B_SEQ&1u) {
        if (cart==1) pet_dj=!pet_dj; else dj=!dj;
        message(automatic(cart)?"AUTO DJ":"GROOVE LOCKED");
    }
    if (tap>>B_SEL&1u) { swell_want=!swell_want; message(swell_want?"HERE IT COMES":"AS YOU WERE"); }
    if (tap>>B_LFO&1u) { ghost_want=!ghost_want; message(ghost_want?"MOVE THE KNOBS":"GHOST GONE"); }
    if (cart && (tap>>B_SAVE&1u)) {
        keep.id=record; keep.off=mute;
        beast_saved=cart==1; bottled_song=song_want;
        if (beast_saved) for (int j=0;j<3;j++) for (i=0;i<4;i++) bottled_beast[j][i]=beast[j][i];
        for (i=0;i<4;i++) keep.par[i]=live[i];
        message("BOTTLED IT");
    }
    if (cart && (tap>>B_REC&1u)) {
        if (keep.id>=0) {
            swell_want=ghost_want=0; mute=keep.off;
            for (i=0;i<4;i++) knobs[i]=keep.par[i];
            if (cart==1 && beast_saved) song_want=bottled_song;
            if (cart==1 && beast_saved) for (int j=0;j<3;j++) for (i=0;i<4;i++) beast[j][i]=bottled_beast[j][i];
            queue_record(keep.id); message("BACK ON BEAT");
        } else message("SAVE ONE FIRST");
    }
    if (cart && (e=plat_enc(EN_SELECT))) {
        if (cart==1) {
            anatomy=bound(anatomy+e,3); notice=0; touched=-1;
            if (ann_on()) ann_say(organs[anatomy],0,ANN_NOW);
        } else lane=(lane+e)&3;
    }
    if (cart==1) {
        int dir=(int)(tap>>B_OCTUP&1u)-(int)(tap>>B_OCTDN&1u);
        if (dir) {
            static const char *const parts[]={"KICK","BASS","DRUMS","MALLET"};
            lane=(lane+dir)&3; message(parts[lane]);
        }
        if (anatomy && (tap>>B_ENV&1u)) {
            for (i=0;i<4;i++) beast[anatomy-1][i]=50;
            message("BACK TO CENTRE");
        }
    }
    if (cart && (e=plat_enc(EN_PRESET))) {
        if (cart==1) {
            song_want=((song_want+e)%NSongs+NSongs)%NSongs;
            pet_dj=0; touched=-1; notice=0;
            queue_record(36);
            if (ann_on()) ann_say(songs[song_want].name,0,ANN_NOW);
        } else queue_record(queued()+e);
    }
    if (cart && (tap>>B_EDIT&1u)) queue_record(replace_part(queued(),lane,part(queued(),lane)+1));
    if (cart && (tap>>B_ARP&1u)) queue_record(queued()*109+89);
    if (tap>>B_GLO&1u) {
        static const uint8_t sides[][5]={{68,95,21,74,63},{183,57,4,30,99},{234,77,91,36,13},{81,43,9,92,19},{36,62,34,52,36}};
        static const char *const name[]={"GUMMY BEARS","WET BASEMENT","CAN OPENER","LOOSE SCREW","HOUSE POUR"};
        static int side;
        ghost_want=swell_want=mute=0;
        if (cart) queue_record(sides[side][0]);
        for (i=0;i<4;i++) knobs[i]=sides[side][1+i];
        message(name[side]); side=(side+1)%5;
    }
    for (i=0;i<4;i++) {
        e=plat_enc(EN_K1+i);
        if (e) {
            if (cart==1) {
                touched=i; touch_until=plat_ms()+1200u;
                if (pet_target(i)>=0) lane=pet_target(i);
            }
            if (anatomy) {
                int old=beast[anatomy-1][i];
                beast[anatomy-1][i]=bound(old+3*e,100);
                if (run && old!=beast[anatomy-1][i] && !(anatomy==2 && i==3))
                    ear_request=((ear_request+4u)&~3u)|(uint32_t)pet_target(i);
                continue;
            }
            if (page && !((page==SPACE || page==POCKET || page==THROW || page==NUDGE) && i==3)) { sculpt(i,e); continue; }
            if (swell_want || (ghost_want && ghost_phase==2)) {
                for (int j=0;j<4;j++) knobs[j]=live[j];
                swell_want=0;
                if (ghost_phase==2) ghost_want=0;
            }
            if (page) { sculpt(i,e); continue; }
            int v=knobs[i]+e*3;
            knobs[i]=v<0?0:v>100?100:v;
        }
    }
    if (cart) for (i=0;i<4;i++) {
        if (down>>blacks[i]&1u) mute^=1<<i;
        if (!(mute>>i&1)) lights|=1u<<blacks[i];
        keys&=~(1u<<blacks[i]);
    }
    for (i=4;i<11;i++) if (keys>>blacks[i]&1u) fx=i-3;
    if (btn>>B_FX&1u) fx=8;
    trick=fx;
    for (i=0;i<16;i++) {
        if (cart && (down>>whites[i]&1u)) {
            last_key=i;
            if (cart==1) poke=((poke+16u)&~15u)|(uint32_t)i;
            else smack=((smack+4u)&~3u)|(uint32_t)(i&3);
        }
        if ((!cart && ((editing?pattern[selected][i]:playing>>i)&1u)) ||
            (cart==2 && !caught && (i&3)==insect(position))) lights|=1u<<whites[i];
    }
    paw=cart==1 && (keys>>whites[last_key]&1u)?last_key:-1;
    plat_glow(1);
    plat_leds((1u<<B_HOME)|((uint32_t)run<<B_PLAY)|((uint32_t)(cart?automatic(cart):editing)<<B_SEQ)|
              ((uint32_t)(page==STEP)<<B_EDIT)|((uint32_t)(!cart && count)<<B_ENV)|
              ((uint32_t)ghost_want<<B_LFO)|((uint32_t)swell_want<<B_SEL)|((uint32_t)(fx!=0)<<B_FX),lights|keys);
}
void app_input_only(void) { get_input(); }
void app_ui_init(void) { paint_at=plat_ms()-50u; }
#define INK RGB(18,12,43)
#define PAPER RGB(255,239,201)
#define ACID RGB(217,255,59)
#define PINK RGB(255,65,136)
#define POOLBLUE RGB(41,81,218)
static const uint16_t dyes[]={PINK,RGB(244,145,44),RGB(76,225,230),RGB(178,124,255)};
static void dotnum(int x,int y,int n,uint16_t c)
{
    char digits[4]={(char)('0'+n/100%10),(char)('0'+n/10%10),(char)('0'+n%10),0};
    cv_text(x,y,&FONT_B,digits,c);
}
static void disc(int x,int y,int r,uint16_t c)
{
    int a,b=r;
    for (a=0;a<=r;a++) {
        while (a*a+b*b>r*r) b--;
        cv_rect(x-b,y+a,b*2+1,1,c);
        if (a) cv_rect(x-b,y-a,b*2+1,1,c);
    }
}
static void orbit(int x,int y,int r,uint16_t c)
{
    int a=r,b=0,d=1-r;
    while (a>=b) {
        cv_pset(x+a,y+b,c); cv_pset(x-a,y+b,c); cv_pset(x+a,y-b,c); cv_pset(x-a,y-b,c);
        cv_pset(x+b,y+a,c); cv_pset(x-b,y+a,c); cv_pset(x+b,y-a,c); cv_pset(x-b,y-a,c);
        b++; if (d<0) d+=2*b+1; else { a--; d+=2*(b-a)+1; }
    }
}
static int sway(int phase,int radius) { return (int)(radius*fm_sin_turns((float)(phase&255)/256)); }
#include "art.h"
/* Tear the printed image into ribbons as the tape head moves. */
static void rip(int mode,int t)
{
    static uint16_t line[240];
    for (int y=24;y<196;y++) {
        uint16_t *row=cv_px+y*240;
        int offset=sway(t*6+(y/(mode==8?4:12))*35,6+frenzy/3);
        if (mode==5) offset=frenzy/3;
        if (mode==7) offset=0;
        for (int x=0;x<240;x++) line[x]=row[x];
        for (int x=0;x<240;x++) {
            int src=(mode==4?239-x:x)+offset;
            if (src<0) src+=240;
            if (src>=240) src-=240;
            row[x]=mode==7 && (y&1)?INK:line[src];
        }
    }
}
void app_frame(void)
{
    uint32_t now=plat_ms(),pos;
    get_input();
    if (ann_on() && ann_where()) ann_say(cart==1?organs[anatomy]:cart?titles[cart]:pages[page],0,ANN_NOW);
    ann_tick(now);
    if (now-paint_at<40u) return;
    paint_at=now; pos=position;
    int st=(int)(pos&15u),t=run?(int)((now/12)&255u):0;
    uint16_t bg=cart==1?PAPER:INK,fg=cart==1?INK:PAPER;
    cv_begin(240,240,bg);
    if (touched>=0 && (int32_t)(now-touch_until)>=0) touched=-1;
    if (!cart && page && !editing) sculpture(pos,t);
    else if (!cart) sleeve(phase_of(selected,pos),t,selected);
    else if (cart==1) pet(t,run && !(st&3)?5:0);
    else bugs(t,insect(pos),caught);
    if (trick) rip(trick,t);
    cv_rect(0,0,240,23,cart==0?PINK:cart==1?POOLBLUE:ACID);
    const char *title=!run?"PAUSED":trick?stunts[trick]:listen_only?"SOLO":notice && (int32_t)(note_until-now)>0?notice:
        ghost_phase==1?"GHOST / REC":ghost_phase==2?"GHOST / LOOP":swell_step>0?swell_step<16?"RISING":"DISSOLVING":cart==1?(anatomy?organs[anatomy]:songs[song_want].name):cart?titles[cart]:pages[page];
    cv_text(6,2,&FONT_B,title,cart==1?PAPER:INK);
    if (cart==1) {
        if (song_want!=song) cv_text(142,4,&FONT_XS,"NEXT",ACID);
        else if (pet_dj) cv_text(142,4,&FONT_XS,"AUTO",ACID);
        else dotnum(145,3,songs[song].bpm,PAPER);
    }
    if (cart==2) { cv_text(130,4,&FONT_XS,"HITS",INK); dotnum(158,2,(int)(score%1000),INK); }
    if (!cart) for (int i=0;i<NPAGES;i++) cv_rect(154+7*i,8,5,7,i==page?INK:PAPER);
    else if (cart==1) for (int i=0;i<4;i++) cv_rect(184+13*i,8,10,7,i==anatomy?ACID:INK);
    else for (int i=0;i<3;i++) cv_rect(197+13*i,8,10,7,i==cart?INK:PAPER);
    if (cart) {
        for (int i=0;i<4;i++) {
            int x=3+59*i,off=mute>>i&1;
            cv_rect(x,187,56,17,off?INK:dyes[i]);
            cv_text(x+4,188,&FONT_XS,pet_parts[i],off?PAPER:INK);
            if (touched>=0 && pet_target(touched)==i) cv_rect(x,184,56,3,off?PINK:POOLBLUE);
            if (off) cv_rect(x+1,195,53,2,PINK);
            if ((st>>2)==i) cv_rect(x,202,56,2,fg);
        }
    } else for (int i=0;i<16;i++) cv_rect(4+15*i,199,9,4,i==st?PINK:fg);
    for (int i=0;i<4;i++) {
        int x=i*59+4;
        cv_text(x,206,&FONT_XS,anatomy?anatomy_labels[anatomy-1][i]:page?fields[page][i]:labels[i],fg);
        if (page) {
            int v=control_value(i);
            if (page==STEP && i<2) cv_text(x,221,&FONT_B,i?notes[v]:stamps[v],dyes[i]);
            else if (page==PATTERN && i==1) cv_text(x,221,&FONT_B,v?"ON":"OFF",dyes[i]);
            else if ((page>=MIX && page<=NUDGE) && i<3 && i>=count) cv_text(x,221,&FONT_B,"--",dyes[i]);
            else {
                int signed_num=page==SHAPE && !i;
                if (signed_num) v-=12;
                char num[5],*p=num+4; *--p=0;
                int mag=v<0?-v:v;
                do { *--p=(char)('0'+mag%10); mag/=10; } while (mag);
                if (v<0) *--p='-';
                cv_text(x,221,&FONT_B,p,dyes[i]);
            }
        } else {
            cv_rect(x,227,54,4,cart==1?RGB(222,193,166):RGB(68,49,96));
            int value=anatomy?beast[anatomy-1][i]:live[i];
            cv_rect(x,227,54*value/100,4,cart==1?POOLBLUE:dyes[i]);
            if (anatomy) cv_rect(x+26,224,2,10,INK);
        }
    }
    cv_blit(0,0);
}
#ifdef PLAT_HOST
int app_expect(const char *what,int *got)
{
    if (!strcmp(what,"cart")) *got=cart;
    else if (!strcmp(what,"record")) *got=record;
    else if (!strcmp(what,"score")) *got=(int)score;
    else if (!strcmp(what,"heat")) *got=heat>0;
    else if (!strcmp(what,"mute")) *got=mute;
    else if (!strcmp(what,"run")) *got=run;
    else if (!strcmp(what,"trick")) *got=trick;
    else if (!strcmp(what,"ghost")) *got=ghost_phase;
    else if (!strcmp(what,"swell")) *got=swell_want;
    else if (!strcmp(what,"stack")) *got=(int)playing;
    else if (!strcmp(what,"edit")) *got=editing;
    else if (!strcmp(what,"page")) *got=page;
    else if (!strcmp(what,"song")) *got=song;
    else if (!strcmp(what,"rate")) *got=step_rate;
    else if (!strcmp(what,"auto")) *got=automatic(cart);
    else if (!strcmp(what,"organ")) *got=anatomy;
    else if (!strcmp(what,"call")) *got=calling;
    else if (!strcmp(what,"answer")) *got=responding;
    else if (!strcmp(what,"jaw")) *got=beast[0][0];
    else if (!strcmp(what,"pitch")) *got=trims[selected][PITCH];
    else if (!strcmp(what,"span")) *got=trims[selected][SPAN];
    else if (!strcmp(what,"step")) *got=pattern[selected][cursor]&1u;
    else if (!strcmp(what,"stamp")) *got=SOUND(pattern[selected][cursor]);
    else return 0;
    return 1;
}
#endif
