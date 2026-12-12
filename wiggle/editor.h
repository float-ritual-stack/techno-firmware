/* SPDX-License-Identifier: MPL-2.0 */
/* SELECT always walks surfaces. PRESETS always digs. No key is required. */
enum { PLAY_SIDE,SHAPE,POCKET,SPACE,MIX,DIG,TONE,DECAY,THROW,NUDGE,PATTERN,STEP,NPAGES };
static int page,selected,cursor,order[3],count=1;
#define editing (page>=PATTERN)
static const char *const pages[]={"LOCKED GROOVE","SHAPE","POCKET","SPACE","MIX","DIG","COLOUR","LENGTH","DUB SEND","SHIFT","PATTERN","STEP"};
static const char *const fields[][4]={
    {"JUICY","SCRUNCH","WIGGLE","ECHO"},{"TUNE","COLOR","LENGTH","PAN"},
    {"SHIFT","STEPS","GHOST","SWING"},{"SEND","RETURN","WIDTH","ECHO"},
    {"A VOL","B VOL","C VOL","FILTER"},{"SIDE A","SIDE B","SIDE C","FILTER"},
    {"SIDE A","SIDE B","SIDE C","FILTER"},{"SIDE A","SIDE B","SIDE C","FILTER"},
    {"SIDE A","SIDE B","SIDE C","ECHO"},{"SIDE A","SIDE B","SIDE C","SWING"},
    {"STEP","GATE","SHIFT","LEVEL"},{"STAMP","NOTE","LEVEL","TAIL"}
};
static const char *const stamps[]={"KICK","SUB","HAT","RIM","DUB","ORGAN","WOOD","BELL","BRUSH","CLAP","BLOB","STRING"};
static const char *const notes[]={"A","C","D","E","G","A+","C+","D+"};
static struct {
    int count,order[3],selected,macro[4],valid,filter,regen,width;
    uint16_t grid[16][16];
    uint8_t trim[16][NTRIM];
} bottle;
static int bound(int n,int max) { return n<0?0:n>max?max:n; }
static void publish_stack(void)
{
    uint32_t mask=0;
    for (int i=0;i<count;i++) mask|=1u<<order[i];
    playing=mask;
}
static void toggle_side(int id)
{
    int i=0;
    while (i<count && order[i]!=id) i++;
    if (i<count) {
        for (;i+1<count;i++) order[i]=order[i+1];
        count--;
        selected=count?order[count-1]:id;
    } else {
        if (count==3) { order[0]=order[1]; order[1]=order[2]; count--; }
        order[count++]=selected=id;
    }
    publish_stack();
}
static int slot_of(int id)
{
    for (int i=0;i<count;i++) if (order[i]==id) return i;
    return count;
}
static void dig(int slot,int delta)
{
    if (slot>=count) slot=count;
    int old=slot<count?order[slot]:-1;
    if (slot<count && old==0 && delta<0 && page==DIG) { toggle_side(old); return; }
    int id=(old+delta)&15;
    while (slot_of(id)<count && id!=old) id=(id+(delta>0?1:15))&15;
    if (slot<count) { order[slot]=selected=id; publish_stack(); }
    else toggle_side(id);
}
static void save_stack(void)
{
    bottle.count=count; bottle.selected=selected;
    bottle.filter=lid; bottle.regen=regen; bottle.width=width;
    for (int i=0;i<count;i++) bottle.order[i]=order[i];
    for (int i=0;i<4;i++) bottle.macro[i]=live[i];
    for (int i=0;i<16;i++) {
        for (int j=0;j<16;j++) bottle.grid[i][j]=(uint16_t)pattern[i][j];
        for (int j=0;j<NTRIM;j++) bottle.trim[i][j]=trims[i][j];
    }
    bottle.valid=1; message("BOTTLED IN RAM");
}
static void recall_stack(void)
{
    if (!bottle.valid) { message("SAVE ONE FIRST"); return; }
    ghost_want=swell_want=0;
    for (int i=0;i<16;i++) {
        for (int j=0;j<16;j++) pattern[i][j]=bottle.grid[i][j];
        for (int j=0;j<NTRIM;j++) trims[i][j]=bottle.trim[i][j];
    }
    for (int i=0;i<4;i++) knobs[i]=bottle.macro[i];
    lid=bottle.filter; regen=bottle.regen; width=bottle.width;
    count=bottle.count; selected=bottle.selected;
    for (int i=0;i<count;i++) order[i]=bottle.order[i];
    publish_stack(); message("BACK IN THE ROOM");
}
static void edit_hit(int k,int e)
{
    static const int shift[]={1,5,8,11};
    uint32_t ev=pattern[selected][cursor];
    int n=k?8:NSOUNDS,bit=shift[k],v=(int)((ev>>bit)&(k?7u:15u))+e;
    if (k<2) v=(v%n+n)%n;
    else v=bound(v,7);
    ev=(ev&~((k?7u:15u)<<bit))|((uint32_t)v<<bit)|1u;
    pattern[selected][cursor]=ev;
    preview_note=((preview_note+256u)&~255u)|(uint32_t)(selected*16+cursor);
}
static const int row_trim[]={LEVEL,LEVEL,COLOR,LENGTH,ROUTE,SHIFT};
static int control_value(int k)
{
    uint32_t ev=pattern[selected][cursor];
    const volatile uint8_t *v=trims[selected];
    switch (page) {
    case SHAPE: return v[k];
    case POCKET: return k==3?live[2]:v[SHIFT+k];
    case SPACE: return !k?v[ROUTE]:k==1?regen:k==2?width:live[3];
    case MIX: case DIG: case TONE: case DECAY: case THROW: case NUDGE:
        if (k==3) return page==THROW?live[3]:page==NUDGE?live[2]:lid;
        return k>=count?0:page==DIG?order[k]+1:trims[order[k]][row_trim[page-MIX]];
    case PATTERN: return !k?cursor+1:k==1?(int)(ev&1u):k==2?v[SHIFT]:(int)VEL(ev)+1;
    case STEP: return (int)(!k?SOUND(ev):k==1?NOTE(ev):k==2?VEL(ev)+1:TAIL(ev)+1);
    default: return live[k];
    }
}
static void sculpt(int k,int e)
{
    int v=control_value(k);
    volatile uint8_t *p=trims[selected];
    if (page==STEP) edit_hit(k,e);
    else if (page==PATTERN) {
        if (!k) cursor=(cursor+e)&15;
        if (k==1) pattern[selected][cursor]=(pattern[selected][cursor]&~1u)|(e>0);
        if (k==2) p[SHIFT]=(v+e)&15;
        if (k==3) edit_hit(2,e);
    } else if (page==SHAPE) p[k]=!k?bound(v+e,24):bound(v+3*e,100);
    else if (page>=MIX && page<=NUDGE) {
        if (k==3) {
            if (page==THROW || page==NUDGE) knobs[page==THROW?3:2]=bound(v+3*e,100);
            else lid=bound(v+3*e,100);
        } else if (page==DIG) dig(k,e);
        else if (k<count) {
            selected=order[k];
            trims[selected][row_trim[page-MIX]]=page==NUDGE?(v+e)&15:bound(v+3*e,100);
        }
        else message("DIG TO ADD");
    } else if (page==POCKET) {
        if (!k) p[SHIFT]=(v+e)&15;
        if (k==1) p[SPAN]=1+bound(v-1+e,15);
        if (k==2) p[GHOST]=bound(v+4*e,100);
        if (k==3) knobs[2]=bound(v+3*e,100);
    } else if (page==SPACE) {
        v=bound(v+3*e,100);
        if (!k) p[ROUTE]=v;
        if (k==1) regen=v;
        if (k==2) width=v;
        if (k==3) knobs[3]=v;
    }
}
static void record_controls(uint32_t tap,uint32_t down,uint32_t keys,int sel,int pre)
{
    if (sel) { page=bound(page+sel,NPAGES-1); notice=0; }
    if (tap>>B_EDIT&1u) page=page==STEP?PLAY_SIDE:STEP;
    if (tap>>B_SEQ&1u) page=page==PATTERN?PLAY_SIDE:PATTERN;
    if (pre) dig(slot_of(selected),pre);
    if (tap>>B_ENV&1u) {
        int id=selected; toggle_side(id); selected=id;
    }
    if (tap>>B_SAVE&1u) save_stack();
    if (tap>>B_REC&1u) recall_stack();
    if (tap>>B_ARP&1u) {
        if (editing) { restore_side(selected); message("ORIGINAL BACK"); }
        else if (page) { flatten(selected); message("FLAT AGAIN"); }
        else dig(slot_of(selected),3);
    }
    int dir=(int)(tap>>B_OCTUP&1u)-(int)(tap>>B_OCTDN&1u);
    if (dir && editing) cursor=(cursor+dir)&15;
    else if (dir && count) selected=order[(slot_of(selected)+count+dir)%count];
    if (down>>blacks[1]&1u) { count=1; order[0]=selected; publish_stack(); }
    if (down>>blacks[2]&1u) trims[selected][SHIFT]=(trims[selected][SHIFT]+15)&15;
    if (down>>blacks[3]&1u) trims[selected][SHIFT]=(trims[selected][SHIFT]+1)&15;
    for (int i=0;i<16;i++) if (down>>whites[i]&1u) {
        if (editing) { cursor=i; pattern[selected][i]^=1u; }
        else toggle_side(i);
    }
    listen_only=(keys>>blacks[0]&1u)?1u<<selected:0;
}
