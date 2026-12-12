/* SPDX-License-Identifier: MPL-2.0 */
static const uint16_t sr_ink[]={RGB(255,131,98),RGB(66,227,202),RGB(254,197,92),RGB(203,155,255)};
#include "room_art.h"
static const char *const sr_pages[]={"ROOM","MIX","FIELD","RINGS","WIRE A","WIRE B","LOCKS","MARK"};
static const char *const sr_labels[]={"WEIGHT","HEAT","LIGHT","SPACE", "KICK","BASS","WOOD","REED",
    "BOWS","ROOT","ODDS","GENE", "HITS","STEPS","SHIFT","LANE", "FROM","TO","DEPTH","RATE",
    "FROM","TO","DEPTH","RATE", "FORM","KEY","GENE","CV", "PITCH","ODDS","ROLL","WHEN"};
static const int sr_max[]={100,100,100,100, 100,100,100,100, 100,11,100,100, 17,16,15,3,
                           5,4,100,32, 5,4,100,32, 1,1,1,1, 15,100,3,5};
static const char *const sr_roots[]={"C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B"};
static int sr_page,sr_view,sr_cursor,sr_stored;
static const char *sr_notice;
static uint32_t sr_since;
static struct { int p[SR_N],ring[4][3],scene,mute,hold; uint32_t cells[16],mask; } sr_home;
static int sr_wrap(int n,int span) { return (n%span+span)%span; }
static void sr_msg(const char *msg) { sr_since=plat_ms(); sr_notice=msg; }
static void sr_select(int scene)
{
    sr_pending=scene; sr_request=((sr_request+8)&~7u)|(unsigned)scene;
}
static void sr_snapshot(int save)
{
    if (!save && !sr_stored) { sr_msg("EMPTY"); return; }
    for (int i=0;i<SR_N;i++) {
        if (save) sr_home.p[i]=sr_p[i]; else sr_p[i]=sr_home.p[i];
    }
    for (int i=0;i<4;i++) for (int j=0;j<3;j++) {
        if (save) sr_home.ring[i][j]=sr_ring[i][j]; else sr_ring[i][j]=sr_home.ring[i][j];
    }
    for (int i=0;i<16;i++) {
        if (save) sr_home.cells[i]=sr_cell[i]; else sr_cell[i]=sr_home.cells[i];
    }
    if (save) {
        sr_home.mask=sr_white; sr_home.scene=sr_pending<0?sr_scene:sr_pending;
        sr_home.mute=sr_mute; sr_home.hold=sr_hold; sr_stored=1; sr_msg("SAVED");
    } else {
        sr_white=sr_home.mask; sr_select(sr_home.scene);
        sr_mute=sr_home.mute; sr_hold=sr_home.hold; sr_msg("BACK");
    }
}
static void sr_defaults(void)
{
    static const int pitch[]={0,3,4,5,7,5,3,1,0,2,4,6,5,3,2,1};
    for (int i=0;i<16;i++) sr_cell[i]=(100u<<4)|(unsigned)pitch[i];
}
static int sr_value(int p)
{
    if (p>=SR_N) {
        uint32_t a=sr_cell[sr_cursor];
        return p==SR_N?a&15:p==SR_N+1?(a>>4)&127:p==SR_N+2?(a>>11)&3:(a>>13)&7;
    }
    if (p>=SR_HITS && p<SR_LANE) return sr_ring[sr_p[SR_LANE]][p-SR_HITS];
    return sr_p[p];
}
static void sr_turn(int p,int delta)
{
    static const int bit[]={0,4,11,13},mask[]={15,127,3,7};
    int v=bounded(sr_value(p)+delta*(sr_max[p]==100?2:1),sr_max[p]);
    if ((p==SR_TIME || p==SR_TIME2) && v==0) v=1;
    if (p>=SR_N) {
        int k=p-SR_N;
        sr_cell[sr_cursor]=(sr_cell[sr_cursor]&~(unsigned)(mask[k]<<bit[k]))|((unsigned)v<<bit[k]);
        sr_white|=1u<<sr_cursor;
        if (!k) sr_audition=((sr_audition+16)&~15u)|(unsigned)v;
    } else if (p>=SR_HITS && p<SR_LANE) sr_ring[sr_p[SR_LANE]][p-SR_HITS]=v;
    else sr_p[p]=v;
    if (ann_on()) ann_say(sr_labels[p],0,ANN_NOW);
}
static void sr_input(uint32_t k,uint32_t b,uint32_t down,uint32_t tap,int e,int preset,int view)
{
    if (view) sr_view=sr_wrap(sr_view+view,3);
    if (preset) {
        int id=sr_pending>=0?sr_pending:sr_scene;
        sr_p[SR_FORM]=0; sr_select(sr_wrap(id+preset,7)); sr_msg("HAND");
    }
    if (e) sr_page=sr_wrap(sr_page+e,8);
    if (tap>>B_ENV&1) sr_page=sr_page==1?0:1;
    if (tap>>B_EDIT&1) sr_page=sr_page==7?0:7;
    if (tap>>B_LFO&1) sr_page=sr_page==4?5:4;
    if (tap>>B_GLO&1) sr_page=sr_page==6?0:6;
    if (tap>>B_SEQ&1) { sr_hold=!sr_hold; sr_msg(sr_hold?"HOLD":"MOVE"); }
    if (tap>>B_ARP&1) {
        sr_p[SR_FORM]=!sr_p[SR_FORM];
        if (sr_p[SR_FORM]) sr_hold=0;
        sr_msg(sr_p[SR_FORM]?"AUTO":"HAND");
    }
    if (tap>>B_SAVE&1) sr_snapshot(1);
    if (tap>>B_REC&1) sr_snapshot(0);
    sr_drop=(b>>B_FX)&1;
    if (tap&((1u<<B_OCTDN)|(1u<<B_OCTUP))) {
        sr_cursor=sr_wrap(sr_cursor+((tap>>B_OCTUP&1)?1:-1),16); sr_page=7;
    }
    uint32_t light=0;
    for (int j=0;j<4;j++) {
        if (down>>black[j]&1) { sr_mute^=1<<j; sr_msg(sr_labels[4+j]); }
        if (!(sr_mute>>j&1)) light|=1u<<black[j];
        int turn=plat_enc(EN_K1+j);
        if (turn) sr_turn(sr_page*4+j,turn);
    }
    for (int i=0;i<7;i++) {
        if (down>>black[4+i]&1) { sr_p[SR_FORM]=0; sr_select(i); sr_msg("HAND"); }
        if (i==sr_scene) light|=1u<<black[4+i];
    }
    for (int j=0;j<16;j++) {
        if (down>>white[j]&1) {
            sr_cursor=j; sr_white^=1u<<j;
            if (sr_white>>j&1) sr_audition=((sr_audition+16)&~15u)|(sr_cell[j]&15);
            sr_msg(sr_white>>j&1?"MARK":"ERASE");
        }
        if ((sr_white>>j&1) || (k>>white[j]&1)) light|=1u<<white[j];
    }
    plat_glow(1); plat_leds((1u<<B_HOME)|(1u<<B_GLO)|((uint32_t)up_run<<B_PLAY)|((uint32_t)sr_hold<<B_SEQ)|
        ((uint32_t)sr_drop<<B_FX)|((uint32_t)sr_p[SR_FORM]<<B_ARP)|((uint32_t)sr_stored<<B_SAVE),light);
}
static const char *sr_choice(int p,int v)
{
    static const char *const src[]={"LFO","HOLD","BITS","RAMP","BOW","LINK"};
    static const char *const dst[]={"LITE","HEAT","SEND","PAN","BOW"};
    static const char *const when[]={"ALL","1:2","2:2","4:4","8:8","FX"};
    if (p==SR_SRC || p==SR_SRC2) return src[v];
    if (p==SR_DST || p==SR_DST2) return dst[v];
    if (p==SR_LANE) return sr_labels[4+v];
    if (p==SR_ROOT) return sr_roots[v];
    if ((p==SR_HITS || p==SR_SIZE) && !v) return "AUTO";
    if (p==SR_FORM) return v?"AUTO":"HAND";
    if (p>SR_FORM && p<SR_N) return v?"FREE":"LOCK";
    if (p==SR_N+3) return when[v];
    return 0;
}
static void sr_draw(uint32_t now)
{
    uint16_t dim=RGB(64,78,94),paper=RGB(255,255,255);
    int bar=(int)(sr_clock>>4),xstep=(int)(sr_clock&15);
    cv_text(6,4,&FONT_B,sr_names[sr_scene],LIGHT);
    cv_text(103,7,&FONT_XS,up_playing!=3?"NEXT":!up_run?"PAUSE":sr_drop?"THROW":sr_hold?"HOLD":
            sr_p[SR_FORM]?sr_sections[sr_part]:"HAND",sr_ink[1]);
    cv_text(164,7,&FONT_XS,sr_roots[sr_key],sr_ink[2]);
    number(197,4,sr_p[SR_FORM]?sr_travel+1:bar%999+1,LIGHT);
    sr_art(sr_view);
    for (int j=0;j<16;j++) {
        int x=8+14*j;
        cv_rect(x,150,11,4,(sr_white>>j&1)?paper:j==xstep?sr_ink[0]:dim);
        if (j==xstep) cv_rect(x,147,11,2,sr_ink[0]);
        if (sr_page==7 && sr_cursor==j) cv_rect(x,155,11,2,sr_ink[1]);
    }
    cv_text(6,159,&FONT_B,sr_pages[sr_page],LIGHT);
    if (sr_page==7) {
        number(65,159,sr_cursor+1,paper);
        cv_text(107,162,&FONT_XS,(sr_white>>sr_cursor&1)?"ON":"OFF",sr_ink[1]);
    } else if (sr_notice && now-sr_since<1050) cv_text(86,162,&FONT_XS,sr_notice,sr_ink[2]);
    else if (sr_page==4 || sr_page==5) {
        cv_rect(87,166,54,3,dim); cv_rect(87+sr_cv[sr_page-4]/2,163,4,9,sr_ink[1]);
    } else {
        cv_text(89,162,&FONT_XS,"126 BPM",sr_ink[2]);
    }
    for (int j=0;j<4;j++) {
        int x=6+58*j,p=sr_page*4+j,v=sr_value(p),off=(sr_mute>>j)&1;
        uint16_t c=sr_ink[j]; const char *choice=sr_choice(p,v);
        cv_rect(156+19*j,161,16,14,off?dim:c);
        cv_text(160+19*j,162,&FONT_XS,off?"-":j==0?"K":j==1?"B":j==2?"W":"R",off?paper:NIGHT);
        cv_text(x,183,&FONT_XS,sr_labels[p],c);
        if (sr_page==1 && off) cv_text(x,201,&FONT_B,"OFF",paper);
        else if (choice) cv_text(x,201,&FONT_B,choice,paper);
        else number(x,201,v+(p==SR_HITS?-1:p==SR_N+2?1:0),LIGHT);
        cv_rect(x,225,50,4,dim); cv_rect(x,225,50*v/sr_max[p],4,c);
    }
}
