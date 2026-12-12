/* SPDX-License-Identifier: MPL-2.0 */
static const char *const cr_page_name[]={"CRANK","VOICE","WHEEL","ARC"};
static const char *const cr_label[]={"CRANK","GRIND","GRAV","WASH","PUNCH","DRONE","FM","REED",
    "LENGTH","DRIFT","SCALE","CHANGE","DROP","FLOOR","CEIL","COAST"};
static const char *const cr_hint[]={"WIND","WOBBLE","WEIGHT","SPACE","SWEEP","RATIO","RATIO","LEVEL",
    "PINS","SPEED","NOTES","BARS","AUTO","MIN","MAX","INERTIA"};
static int cr_page,anchor_down,anchored;
static uint32_t anchor_at,cr_until;
static const char *cr_message;
static void cr_notice(const char *msg)
{
    cr_message=msg; cr_until=plat_ms()+850; app_say(msg,0);
}
static void cr_input(uint32_t k,uint32_t b,uint32_t down,uint32_t tap,int sel)
{
    uint32_t now=plat_ms();
    int shift=b>>B_SEL&1;
    if (sel) cr_page=bounded(cr_page+sel,3);
    if (shift) {
        if (tap>>B_EDIT&1) cr_page=1;
        if (tap>>B_LFO&1) cr_page=2;
        if (tap>>B_GLO&1) cr_page=3;
        if (tap>>B_ENV&1) cr_page=0;
    }
    if (down || tap) cr_push+=4;
    if (tap>>B_SEQ&1) cr_lock=!cr_lock;
    cr_drop=(k>>23&1) || (b>>B_FX&1);
    cr_spin=(k>>24&1) || (b>>B_ARP&1);
    if ((down>>25&1) || (!shift && (tap>>B_EDIT&1))) { cr_mutate++; cr_notice("ONE PIN"); }
    if (!shift && (tap>>B_LFO&1)) { cr_roll++; cr_notice("NEW ROLL"); }
    int pressed=(k>>26&1) || (b>>B_SAVE&1);
    if (pressed && !anchor_down) { anchor_at=now; anchored=0; }
    if (pressed && !anchored && now-anchor_at>=1000u) {
        cr_save++; anchored=1; cr_notice("ANCHORED");
    }
    if ((!pressed && anchor_down && !anchored) || (tap>>B_REC&1)) {
        cr_load++; cr_notice(cr_saved?"HOME ROLL":"HOLD 1 SEC");
    }
    anchor_down=pressed;
    for (int i=0;i<12;i++) if (down>>i&1) cr_root=i;
    for (int i=12;i<20;i++) if (down>>i&1) cr_touch=((cr_touch+8u)&~7u)|(uint32_t)(i-12);
    for (int i=20;i<23;i++) if (down>>i&1) cr_push+=(uint32_t)(5*(i-19));
    for (int i=0;i<4;i++) {
        int e=plat_enc(EN_K1+i);
        if (!e) continue;
        int j=cr_page*4+i;
        int v=bounded(cr_param[j]+e*(cr_max[j]==100?2:1),cr_max[j]);
        if (j==LENGTH && v<5) v=5;
        if (j==FLOOR_C && v>cr_param[CEIL_C]) v=cr_param[CEIL_C];
        if (j==CEIL_C && v<cr_param[FLOOR_C]) v=cr_param[FLOOR_C];
        cr_param[j]=v; cr_push+=(uint32_t)(e<0?-e:e);
        focus=i; lastMovement=now; cr_message=0;
        if (ann_on()) ann_say(cr_label[j],0,ANN_NOW);
    }
    uint32_t led=(1u<<B_HOME)|((uint32_t)up_run<<B_PLAY)|((uint32_t)cr_lock<<B_SEQ)|
        ((uint32_t)cr_drop<<B_FX)|((uint32_t)cr_spin<<B_ARP)|((uint32_t)cr_saved<<B_SAVE);
    plat_glow(1); plat_leds(led,k|(1u<<cr_root)|(1u<<(12+cr_head))|((uint32_t)cr_saved<<26));
}
static const char *cr_choice(int j,int v)
{
    static const char *const ratio[]={"-1 OCT","-2 OCT","FIFTH"};
    static const char *const metal[]={"1.00","1.41","2.76","3.50"};
    static const char *const scale[]={"DOR","PHRY","H MIN","CHROM"};
    static const char *const mutation[]={"OFF","16","8"};
    if (j==RATIO) return ratio[v];
    if (j==GRIT) return metal[v];
    if (j==SCALE) return scale[v];
    if (j==MUTATE) return mutation[v];
    if (j==AUTODROP) return v?"ON":"OFF";
    return 0;
}
static void cr_draw(uint32_t now)
{
    int n=cr_param[LENGTH],head=cr_head;
    uint16_t dim=RGB(69,63,61);
    cv_text(8,5,&FONT_B,cr_page_name[cr_page],LIGHT);
    cv_text(140,7,&FONT_XS,up_playing==2?"BPM":"NEXT",dye[2]);
    number(197,5,cr_bpm,LIGHT);
    for (int i=0;i<64;i++) {
        float phase=(float)i/64+cr_angle/256.0f;
        int rad=i%8?46:49;
        int x=86+(int)(rad*fm_sin_turns(phase));
        int y=93-(int)(rad*fm_sin_turns(phase+0.25f));
        cv_rect(x-1,y-1,3,3,i%8?dim:dye[1]);
    }
    for (int i=0;i<n;i++) {
        float phase=(float)i/n;
        int x=86+(int)(60*fm_sin_turns(phase)),y=93-(int)(60*fm_sin_turns(phase+0.25f));
        uint32_t pin=cr_pins[i];
        int r=4+(pin>>12)/26;
        cv_line(86,93,x,y,i==head?dye[0]:dim);
        cv_rect(x-r,y-r,2*r,2*r,i==head?LIGHT:(pin>>4&255)<100?dim:(pin&8)?dye[3]:dye[2]);
        cv_rect(x-3,y-3,1+(pin&7),5,NIGHT);
    }
    int r=6+cr_beat/10;
    cv_rect(86-r,93-r,2*r,2*r,cr_dropped?dim:dye[0]);
    cv_rect(82,89,8,8,NIGHT);
    cv_rect(170,38,10,106,dim); cv_rect(171,141-cr_energy,8,cr_energy,dye[1]);
    cv_text(186,40,&FONT_XS,"WIND",LIGHT); number(186,56,cr_energy,dye[1]);
    cv_text(186,86,&FONT_XS,"ROOT",LIGHT); number(186,102,cr_root+1,dye[2]);
    cv_text(186,129,&FONT_XS,cr_saved?"HOME":"RAM",cr_saved?dye[0]:dim);
    const char *state=!up_run?"PAUSED":anchor_down&&!anchored?"HOLD TO ANCHOR":cr_message && (int32_t)(cr_until-now)>0?cr_message:
        cr_spin?"SPIN":cr_dropped?"DROP":cr_lock?"LOCKED":cr_energy>28?"COAST":"TURNING";
    cv_text(7,161,&FONT_B,state,dye[1]);
    cv_text(170,163,&FONT_XS,"CPU",dye[2]); number(200,161,plat_cpu_pct(),LIGHT);
    for (int i=0;i<4;i++) {
        int x=7+58*i,j=4*cr_page+i,v=cr_param[j];
        cv_text(x,184,&FONT_XS,cr_label[j],dye[i]);
        const char *choice=cr_choice(j,v);
        if (choice) cv_text(x,202,&FONT_B,choice,LIGHT); else number(x,202,v,LIGHT);
        if (cr_max[j]==100) {
            cv_rect(x,226,48,4,dim); cv_rect(x,226,v*48/100,4,dye[i]);
        } else cv_text(x,220,&FONT_XS,cr_hint[j],dye[i]);
    }
}
