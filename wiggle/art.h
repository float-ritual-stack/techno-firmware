/* SPDX-License-Identifier: MPL-2.0 */
#ifndef WIGGLE_ART_H
#define WIGGLE_ART_H

/* An unfolding record: its events are the ribs, their width, height,
 * lean and position follow the cut. The mixer shows all three needles. */
static void sculpture(uint32_t pos,int t)
{
    uint16_t dim=RGB(53,38,86);
    if (page>=MIX && page<=NUDGE) {
        for (int i=0;i<3;i++) {
            int y=27+i*56;
            cv_rect(3,y,234,53,dim);
            if (i>=count) { cv_text(10,y+16,&FONT_B,"EMPTY / DIG",PAPER); continue; }
            int id=order[i],v=control_value(i);
            int amount=page==DIG?100:page==NUDGE?v*6:v;
            cv_text(9,y+1,&FONT_XS,crate[id].name,id==selected?ACID:PAPER);
            cv_rect(114,y+5,amount,5,dyes[i]);
            for (int j=0;j<16;j++) {
                int s=phase_of(id,pos+j+2u*trims[id][SPAN]-2u),x=7+14*j;
                uint32_t note=pattern[id][s];
                int h=3+VEL(note)*(20+amount)/40;
                if (note&1) cv_rect(x,y+47-h,5+TAIL(note),h,dyes[i]);
                else cv_rect(x,y+45,8,2,INK);
            }
            cv_rect(33,y+16,2,35,ACID);
            if (id==selected) cv_rect(3,y,3,53,ACID);
        }
        return;
    }
    const volatile uint8_t *v=trims[selected];
    cv_text(6,29,&FONT_B,crate[selected].name,PAPER);
    cv_text(163,29,&FONT_XS,count?"OCT / SIDE":"LIFTED",ACID);
    int span=v[SPAN];
    for (int j=0;j<16;j++) {
        int s=phase_of(selected,(uint32_t)j), x=6+14*j;
        uint32_t ev=pattern[selected][s];
        int ghost=!(ev&1u) && v[GHOST]>(s*37+selected*13)%100 && (pattern[selected][(s+13)&15]&1u);
        int beat=j==(int)(pos%span),y=161-(int)NOTE(ev)*5-v[PITCH];
        int h=ghost?12:(ev&1u)?14+(int)VEL(ev)*5+v[COLOR]/4:2;
        int w=1+v[LENGTH]/14;
        if (j>=span) { cv_rect(x,180,10,3,dim); continue; }
        if (j&1) x+=live[2]/22;
        if (beat) cv_rect(x-2,52,13,137,dim);
        for (int k=0;k<h;k+=3) {
            int a=t+8*k+j*14, lean=((int)v[PAN]-50)*k/500;
            int wave=sway(a,width/11);
            int dx=x+lean+wave;
            if (page==SPACE) for (int c=1;c<=1+regen/30;c++)
                cv_rect(dx+c*(3+v[ROUTE]/10),y-k-c*live[3]/16,w,2,dyes[3]);
            cv_rect(dx,y-k,w+2,3,beat?ACID:dyes[SOUND(ev)%4]);
        }
        cv_rect(x,180,10,4,beat?PAPER:(ev&1u)?dyes[j%4]:dim);
    }
}

/* The same 4 x 4 board is the record crate and the step editor. */
static void sleeve(int st,int t,int id)
{
    uint16_t dim=RGB(51,39,81);
    int changed=0;
    for (int i=0;i<16;i++) {
        int x=4+59*(i&3),y=51+36*(i/4);
        uint32_t ev=pattern[id][i];
        changed|=ev!=original(id,i);
        int on=editing?(int)(ev&1u):(int)(playing>>i&1u);
        int focus=i==(editing?cursor:id);
        uint16_t ink=dyes[editing?(int)SOUND(ev)%4:(i+i/4)%4];
        if (focus) cv_rect(x-2,y-2,59,36,PAPER);
        cv_rect(x,y,55,32,on?ink:dim);
        char num[3]={(char)('0'+(i+1)/10),(char)('0'+(i+1)%10),0};
        cv_text(x+3,y+1,&FONT_XS,num,on?INK:PAPER);
        if (editing) {
            if (on) {
                cv_text(x+3,y+15,&FONT_XS,stamps[SOUND(ev)],INK);
                cv_rect(x+23,y+5,3+3*VEL(ev),5,INK);
            }
            if (i==st) cv_rect(x,y+28,55,4,ACID);
        } else {
            int angle=i*37+(on?t*(1+i%3):0);
            int hit=on && (pattern[i][st]&1u);
            int r=hit?15:11+live[0]/40;
            disc(x+37,y+16,r,INK);
            for (int j=0;j<2+live[3]/32;j++) {
                int a=angle+j*(14+live[2]/4);
                int dx=sway(a,r-1),dy=sway(a+64,r-1);
                cv_line(x+37-dx,y+16-dy,x+37+dx,y+16+dy,hit?ACID:ink);
            }
            orbit(x+37,y+16,3+i%5+live[1]/30,ink);
            if (on) cv_rect(x+4,y+21,12,6,INK);
        }
    }
    dotnum(5,28,id+1,ACID);
    cv_text(36,28,&FONT_B,crate[id].name,PAPER);
    if (changed) cv_text(149,29,&FONT_XS,"CUT",PINK);
    cv_text(176,29,&FONT_XS,(playing>>id&1)?"SPINNING":"LIFTED",ACID);
}

/* The six horizontal body blocks slide against one another like a folded toy. */
static void art_pet_shell(int x,int y,int sx,int sy,int fold,uint16_t c)
{
    cv_rect(x-5*sx+fold,y-5*sy,10*sx,sy,c);
    cv_rect(x-7*sx+fold,y-4*sy,14*sx,2*sy,c);
    cv_rect(x-8*sx,y-2*sy,16*sx,3*sy,c);
    cv_rect(x-7*sx-fold,y+sy,14*sx,2*sy,c);
    cv_rect(x-6*sx-fold,y+3*sy,12*sx,sy,c);
    cv_rect(x-4*sx-fold,y+4*sy,8*sx,sy,c);
}

static void pet(int t,int beat)
{
    static uint32_t fed;
    static int chew;
    int i,s,hot=heat, a=live[0], b=live[1], w=live[2], e=live[3];
    int sx=5+a/27+(beast[1][0]-50)/40, sy=4+a/24-b/40+(beast[1][2]-50)/45;
    if (sy<2) sy=2;
    int fold=sway(t*3+32,b/6), x=120+sway(t,5+w/5);
    x+=sway(t*2,(beast[1][1]-50)/5);
    int y=101+sway(t*2,3+w/12)-beat*(50+beast[1][3])/100-hot/17;
    int gaze=(last_key-7)/3, blink=((t+35)&127)<9;
    int h, mx=x-fold, my=y+sy;
    int voice=calling;
    if (fed!=poke) { fed=poke; chew=12; }
    else if (chew) chew--;
    h=8+hot/12+(chew>5?9:0)+sway(t*4,2+hot/32);
    cv_rect(0,24,240,172,RGB(255,211,149));
    for (i=0;i<8;i++) {
        int yy=33+i*17;
        cv_rect(0,yy,240,2,RGB(238,172,121));
        cv_rect(16+((i*37)&63),yy+4,14,2,PAPER);
        cv_rect(174+((i*13)&31),yy+7,9,2,PAPER);
    }
    static const char *const calls[]={"BOING","YAK","KLOK","OOH"};
    for (i=0;i<4;i++) {
        int left=3+59*i;
        cv_rect(left,27,56,17,i==voice?INK:PAPER);
        cv_text(left+4,28,&FONT_XS,calls[i],i==voice?ACID:INK);
        if (voice==i) cv_rect(left,44,56,3,responding?POOLBLUE:PINK);
    }
    if (responding) {
        cv_rect(6,51,60,21,INK);
        cv_text(10,54,&FONT_XS,"REPLY!",ACID);
    }
    cv_rect(0,157,240,39,PAPER);
    cv_rect(0,157,240,3,INK);
    cv_rect(x-48,151,96,5,RGB(151,87,102));
    for (i=1+e/26;i>0 && e>5;i--) {
        int tx=120+sway(t-i*11,5+w/5)-i*(2+e/27);
        art_pet_shell(tx,y+i*4,sx,sy,fold,i&1?RGB(249,124,159):RGB(178,124,255));
    }
    for (s=-1;s<=1;s+=2) {
        int arm=x+s*(8*sx+6), hand=arm+s*10;
        int ay=y+7+sway(t*3+s*37,9+w/12);
        int foot=x+s*(3*sx+4)-fold, fy=141+sway(t*4+s*40,6);
        if (fy>y+3*sy) cv_rect(foot-5,y+3*sy,10,fy-y-3*sy,INK);
        cv_rect(foot-9,fy,18,9,INK);
        cv_rect(foot-6,fy,9,4,PINK);
        cv_rect(arm-6,ay,12,16,INK);
        cv_rect(s<0?hand:x+6*sx,ay+8,s<0?x-6*sx-hand:hand-x-6*sx,8,INK);
        cv_rect(hand-6,ay-3,13,12,INK);
        cv_rect(hand-4,ay-3,9,6,ACID);
        cv_rect(hand-4,ay-6,3,4,INK);
        cv_rect(hand+2,ay-6,3,4,INK);
        cv_rect(x+s*4*sx+fold-6,y-5*sy-7,12,11,INK);
        cv_rect(x+s*4*sx+fold-3,y-5*sy-9,6,5,PINK);
    }
    art_pet_shell(x,y,sx,sy,fold,INK);
    cv_rect(x-7*sx+fold+4,y-4*sy+3,14*sx-8,2*sy-3,POOLBLUE);
    cv_rect(x-8*sx+4,y-2*sy+2,16*sx-8,3*sy-2,POOLBLUE);
    cv_rect(x-7*sx-fold+4,y+sy,14*sx-8,2*sy,POOLBLUE);
    cv_rect(x-6*sx-fold+4,y+3*sy,12*sx-8,sy,RGB(109,89,243));
    for (s=-1;s<=1;s+=2) {
        int ex=x+s*(2*sx+6)+fold/2, ey=y-2*sy+s*fold/5;
        cv_rect(ex-10,ey-8,20,20,INK);
        cv_rect(ex-8,ey,16,blink?3:12,ACID);
        if (!blink) {
            cv_rect(ex-3+gaze,ey+2,7,10,INK);
            cv_rect(ex-2+gaze,ey+2,3,3,PAPER);
        }
        cv_rect(x+s*(6*sx-4)-4,y+sy-3,8,4,PINK);
    }
    int lips=12+beast[0][3]/7;
    h+=beast[0][0]/7-5;
    if (h<6) h=6;
    cv_rect(mx-lips,my,2*lips,h,INK);
    cv_rect(mx-10,my+h-4,20,4,PINK);
    for (i=-1;i<=1;i++) cv_rect(mx-3+i*(lips-8),my,6,2+beast[0][2]/18+(i!=0)*2,PAPER);
    if (anatomy==1) {
        int nose=2+beast[0][1]/15;
        disc(mx,my-6,nose+1,INK); disc(mx,my-6,nose,PINK);
    }
    if (anatomy) for (i=0;i<4;i++) {
        int v=beast[anatomy-1][i];
        int px=30+59*i,py=180-v/8;
        cv_rect(px-2,py,4,191-py,INK);
        disc(px,py,5+(i==(int)(position&3u)?3:0),INK);
        disc(px,py,4,dyes[i]);
    }
    if (chew) {
        int bx=mx+(last_key<8?-1:1)*chew*5, by=my-chew*3;
        for (i=0;i<3;i++) cv_rect(bx+i*6,by+(i&1)*7,chew>5?5:3,5,i==1?ACID:PINK);
    }
    if (touched>=0) {
        static const char *const detail[][4]={
            {"BODY","VOWEL","BEND","DUB SEND"},
            {"JAW","NOSE","TEETH","VOICE"},
            {"SUB","SCOOP","TAIL","DUCK"},
            {"TUNE","TAIL","HATS","RING"}
        };
        int target=pet_target(touched);
        int blocked=target<0?(mute==15):(mute>>target&1);
        if (anatomy==2 && touched==3 && (mute&1)) { target=0; blocked=1; }
        int n=anatomy?beast[anatomy-1][touched]:live[touched];
        cv_rect(0,160,240,24,INK);
        cv_text(5,163,&FONT_B,target<0?"MIX":pet_parts[target],blocked?PINK:ACID);
        cv_text(76,163,&FONT_B,blocked?"MUTED":detail[anatomy][touched],PAPER);
        dotnum(202,164,n,ACID);
        return;
    }
    if (anatomy) return;
    cv_text(9,165,&FONT_B,responding?"MY TURN":chew?"CHOMP!":hot>60?"MORE!":"FEED ME",INK);
    for (i=0;i<phrase_size;i++) cv_rect(90+11*i,170,8,8,responding?POOLBLUE:PINK);
    cv_rect(146,169,85,17,INK);
    cv_rect(149,172,hot*79/100,11,PINK);
    for (i=1;i<5;i++) cv_rect(149+i*15,172,2,11,INK);
}

static void bugs(int t,int target,int hit)
{
    static const uint16_t skyline[]={RGB(41,32,89),RGB(54,39,112),RGB(76,45,128)};
    int i,j,s, a=live[0], b=live[1], w=live[2], e=live[3];
    cv_rect(0,24,240,172,INK);
    for (i=0;i<3;i++) cv_rect(0,54+i*27,240,27,skyline[i]);
    for (i=0;i<12;i++) {
        int x=(i*47+t/4)%234;
        cv_rect(x,28+(i*29)%80,i&1?5:2,2,i&1?RGB(119,87,171):PAPER);
    }
    for (i=0;i<4;i++) {
        int top=166-(live[i]*75+50)/100, x=32+59*i;
        int active=i==target, yy;
        uint16_t c=active?ACID:dyes[i];
        char num[2]={(char)('1'+i),0};
        /* Build only the upper semicircle: even a short arch stops at the floor. */
        j=0;
        for (yy=26;yy>0;yy--) {
            while ((j+1)*(j+1)+yy*yy<=26*26) j++;
            cv_rect(x-j,top+26-yy,2*j+1,1,c);
        }
        cv_rect(x-26,top+26,53,194-top-26,c);
        cv_rect(x-18,top+25,36,19<194-top-25?19:194-top-25,INK);
        cv_text(x-4,top+10,&FONT_B,num,INK);
        for (j=0;j<4;j++) cv_rect(x-20+j*11,190,7,2,active?INK:PAPER);
        if (active) {
            cv_rect(x-2,top-11,5,8,ACID);
            cv_rect(x-5,top-8,11,3,ACID);
        }
    }
    cv_rect(0,194,240,2,PAPER);
    if (target>=0 && target<4) {
        int top=166-(live[target]*75+50)/100;
        int x=32+59*target+sway(t*3+target*55,w/23);
        int y=top-34+sway(t*3,3+w/26), r=8+a/24;
        int tilt=sway(t*7,b/13), flap=sway(t*13,5+b/18);
        if (x>214) x=214;
        if (hit) {
            for (j=0;j<8;j++) {
                int d=15+((t+j*2)&7);
                int xx=x+sway(j*32,d), yy=y+sway(j*32+64,d);
                cv_rect(xx-2,yy-2,5,5,j&1?PINK:ACID);
            }
            cv_rect(x-24,y-10,48,20,INK);
            cv_text(x-19,y-9,&FONT_B,"BONK",ACID);
        } else {
            for (j=1+e/34;j>0 && e>5;j--)
                disc(x+sway(t*4-j*21,6),y-j*(2+e/32),r-2,RGB(161,96,216));
            for (s=-1;s<=1;s+=2) {
                int wx=x+s*(r+5), wy=y-6+flap+s*tilt/2;
                disc(wx,wy,8,PAPER);
                cv_rect(wx-4,wy-1,8,2,RGB(178,124,255));
                cv_line(x+s*3,y+4,x+s*(r+5),y+9+s*tilt,PINK);
                cv_line(x+s*3,y-4,x+s*9,y-14+s*tilt,ACID);
                cv_rect(x+s*9-1,y-15+s*tilt,3,3,ACID);
            }
            disc(x,y,r+2,INK);
            disc(x,y,r,PINK);
            for (s=-1;s<=1;s+=2) {
                cv_rect(x+s*5-4,y-5+s*tilt/4,8,8,ACID);
                cv_rect(x+s*5-1,y-2+s*tilt/4,3,5,INK);
            }
            cv_rect(x-4,y+5,8,3,INK);
            cv_rect(x-3,y+5,3,2,PAPER);
        }
    }
}
#endif
