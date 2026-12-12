/* SPDX-License-Identifier: MPL-2.0 */
/* Creature's songbook. Two bars of rhythm, four bars of pitches. Each
 * digit in the pitch score is one eighth, left to right. No dice. */
enum { NSongs=4 };
static volatile int song_want,song,pet_dj;
static const struct song_score {
    const char *name;
    int bpm;
    uint16_t hits[4][2],snare[2];
    char roots[4][9],tune[4][9];
    float bass_time,ring,hat,weight;
} songs[NSongs]={
    {"SUGAR RUSH",132,{{0}}, {0}, {""}, {""}, 1,1,1,1},
    /* A low G under falling bells. One backbeat, then a bar without it. */
    {"DUVET",84,{{0x0101,0x0401},{0x0441,0x1081},{0x4040,0x0404},{0x1004,0x0240}},
     {0x0100,0}, {"00030000","10000400","30010000","00000300"},
     {"05000030","00020000","03000010","00000000"},0.47f,0.22f,0.44f,0.80f},
    /* Kick leaves the one on the second pass. The bass answers the offbeats. */
    {"SOCK HOP",102,{{0x0481,0x0908},{0x4221,0x1244},{0x4444,0x4444},{0x0848,0x4020}},
     {0x1010,0x1010},{"00400003","02000400","10300001","04000300"},
     {"01020300","00400005","02030100","00000003"},1.18f,0.54f,0.74f,0.97f},
    /* Three against four. Same opening stab, a new ending each bar. */
    {"PUDDLE DUB",114,{{0x1111,0x1111},{0x2492,0x4492},{0x4404,0x4444},{0x0208,0x2048}},
     {0x1000,0x0010},{"00304000","00104003","30400100","00304000"},
     {"05003000","05040020","05001000","05030000"},0.70f,0.32f,0.58f,0.88f}
};
static int song_hit(int lane,int variant,int bar,int s)
{
    const struct song_score *p=&songs[song];
    int shift=(variant-part(36,lane))&3;
    return (p->hits[lane][bar&1]>>((s+16-2*shift)&15))&1;
}
static int song_degree(const char *line,int step) { return line[step/2]-'0'; }
static int automatic(int cart) { return cart==1?pet_dj:dj; }
