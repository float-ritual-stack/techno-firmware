/* SPDX-License-Identifier: MPL-2.0 */
/* OFFCUTS: the lanes, the head, the editor (core.h says what they are). The sounds and the patterns are the kit's (parts/k_*.h) */
#include "core.h"

const char *const SK_KNOB[SK_NK] = { "CROWD", "MELT", "SINK", "FAR" };
const float SK_DEF[SK_NK] = { 0.5f, 0.5f, 0.5f, 0.5f };
const char *const OC_LANE_NAME[OC_LANES] = { "KICK", "LOW", "DUST", "VOICE", "METAL", "AIR" };

const k_prop OC_GLOBAL[G_N] = {
    { "CROWD", "%", -100, 100, 0, 0, "LEFT: ONLY THE KICK. RIGHT: ALL, BUSY" },
    { "MELT", "%", -100, 100, 0, 0, "LEFT: SHORT, TIGHT. RIGHT: LONG, LOOSE" },
    { "SINK", "%", -100, 100, 0, 0, "LEFT: THIN, NO BOTTOM. RIGHT: UNDER WATER" },
    { "FAR", "%", -100, 100, 0, 0, "LEFT: DRY, CLOSE. RIGHT: DOWN THE HALL" },
    { "CROWD", "%", 0, 100, 0, 0, "HOW FAR CROWD WANDERS BY ITSELF" },
    { "MELT", "%", 0, 100, 0, 0, "HOW FAR MELT WANDERS BY ITSELF" },
    { "SINK", "%", 0, 100, 0, 0, "HOW FAR SINK WANDERS BY ITSELF" },
    { "FAR", "%", 0, 100, 0, 0, "HOW FAR FAR WANDERS BY ITSELF" },
    { "HOW LONG", "BARS", 1, 64, 24, 0, "BARS TO GO OUT AND COME HOME" },
    { "SHAPE", "", 0, D_NMOVE - 1, 0, 0, "WAVE, RAMP, STEPS, WALK, KICK OR CUTS" },
    { "APART", "%", 0, 100, 60, 0, "0: ALL TOGETHER. MORE: EACH IN ITS OWN TIME" },
    { "BEND", "%", 0, 100, 15, 0, "HOW FAR THE HEAD LEANS OUT OF LINE. THE FLOOR IS ALWAYS READ STRAIGHT" },
    { "FILTER", "%", -100, 100, 12, 0, "LEFT: NO BOTTOM. RIGHT: BEHIND A DOOR" },
    { "TEMPO", "BPM", 70, 150, 122, 0, "" },
    { "KEY", "ST", -5, 7, 0, 0, "EVERYTHING BUT THE FLOOR, HIGHER OR LOWER" },
    { "SWING", "%", 50, 70, 54, 0, "HOW LATE EVERY SECOND 16TH IS" },
    { "DIRT", "", 10, 60, 13, 1, "ALL OF IT, PUSHED" },
    { "ECHO", "%", 0, 300, 45, 0, "HOW MUCH COMES BACK" },
    { "TIME", "16", 1, 8, 3, 0, "THE ECHO, IN 16THS" },
    { "AGAIN", "%", 0, 92, 55, 0, "HOW OFTEN IT COMES BACK" },
    { "TONE", "HZ", 300, 6000, 1700, 0, "EACH TIME ROUND IT LOSES WHAT IS OVER THIS" },
    { "ROOM", "%", 0, 300, 70, 0, "HOW MUCH OF THE WAREHOUSE YOU HEAR" },
    { "LONG", "MS", 300, 9000, 2600, 0, "HOW LONG THE WAREHOUSE RINGS" },
    { "DARK", "HZ", 300, 6000, 1700, 0, "WHAT ITS WALLS SWALLOW IS OVER THIS" },
    { "SHAPE", "", 0, H_NHEAD - 1, H_SLANT, 0, "THE LINE THAT READS THE LANES" },
    { "STUTTER", "%", 0, 100, 0, 0, "HOW OFTEN THE LAST BEAT OF A BAR STICKS" },
    { "REPEATS", "16", 1, 3, 2, 0, "WHAT IT STICKS ON, IN 16THS" },
    { "HOW OFTEN", "BARS", 1, 32, 4, 0, "BARS BETWEEN TWO OF THE EDITOR'S CUTS" },
    { "LEAST", "LANES", 0, 5, 1, 0, "HOW LITTLE IT GOES DOWN TO, OVER THE FLOOR" },
    { "MOST", "LANES", 0, 5, 4, 0, "HOW MUCH IT EVER BUILDS UP TO, OVER THE FLOOR" },
    { "NERVE", "%", 0, 100, 50, 0, "0: IT ONLY TAKES OUT AND PUTS BACK. MORE: NEW SOUNDS, NEW PATTERNS, TIES" },
    { "FADE", "BARS", 0, 16, 2, 0, "HOW LONG A CHANGE TAKES, HIT BY HIT" },
    { "HOW FULL", "", 0, 1, 0, 0, "LESS: FEW AT ONCE. AS BEFORE: THE OLD, FULLER WAY" },
    { "KNOCK", "%", -100, 100, 0, 0, "LEFT: SOFT, ROUND. RIGHT: A HARD KNOCK" },
    { "BODY", "%", -100, 100, 0, 0, "LEFT: A SMALL DRUM. RIGHT: A FAT GROWL" },
    { "DIRT", "%", -100, 100, 0, 0, "LEFT: DARK, CLEAN. RIGHT: DRIVEN, DUSTY" },
    { "TAIL", "%", -100, 100, 0, 0, "LEFT: SHORT, DRY. RIGHT: LONG, IT RUMBLES" },
    { "BEND", "%", -100, 100, 0, 0, "LEFT: SNAPS DOWN, THEN TRAILS. RIGHT: HANGS, THEN SAGS" },
    { "CLICK FOR", "MS", 5, 400, 30, 1, "HOW LONG THE CLICK LASTS: A TICK, OR A SPIT" },
    { "GLUE", "%", 0, 100, 0, 0, "THE CLICK GOES THROUGH THE DRIVE AND THE LID TOO" },
    { "SQUARE", "%", 0, 100, 0, 0, "ROUNDS THE SINE INTO A SQUARE: FATTER, LOUDER" },
    { "FOLD", "%", 0, 100, 0, 0, "BENDS THE TOPS OF THE WAVE BACK IN: HOLLOW, HONKY" },
    { "GROWL", "%", 0, 100, 0, 0, "THE WAVE SHAKES ITS OWN PITCH: A SNARL IN THE LOWS" },
    { "SKIN", "%", 0, 100, 0, 0, "A DRUM HEAD'S SECOND NOTE ON THE FRONT" },
    { "DARK", "HZ", 60, 12000, 12000, 0, "A LID AFTER THE DRIVE: LOWER IS DARKER" },
    { "SHUT", "%", 0, 100, 0, 0, "THE LID FALLS WITH THE PITCH: DIRT ON THE FRONT ONLY" },
    { "NOISE", "%", 0, 100, 0, 0, "DUST THAT HANGS ON THE KICK AND FADES WITH IT" },
    { "SHAPE", "%", -100, 100, 0, 0, "LEFT: DROPS, THEN RINGS ON. RIGHT: STAYS, THEN STOPS" },
    { "VARY", "%", 0, 100, 0, 0, "EVERY HIT A LITTLE DIFFERENT" },
    { "RUMBLE", "%", 0, 100, 0, 0, "THE KICK, DROWNED IN A LOW ROOM UNDER ITSELF" },
    { "TONE", "HZ", 50, 600, 105, 0, "HOW DARK THE RUMBLE IS" },
    { "GRIT", "", 5, 200, 30, 1, "HOW HARD THE RUMBLE IS DRIVEN" },
    { "BACK", "MS", 20, 600, 200, 0, "HOW LONG AFTER A KICK THE RUMBLE COMES BACK" },
};
const k_prop OC_LANE[L_V] = {
    { "SOUND", "", 0, 9, 0, 0, "WHICH CUT" },
    { "PATTERN", "", 0, 12, 0, 0, "WHEN IT IS STRUCK" },
    { "LEVEL", "%", 0, 200, 100, 0, "HOW LOUD" },
    { "ECHO", "%", 0, 200, 40, 0, "HOW MUCH OF IT GOES INTO THE ECHO" },
    { "ROOM", "%", 0, 200, 60, 0, "HOW MUCH OF IT GOES INTO THE WAREHOUSE" },
    { "TURN", "16", -8, 7, 0, 0, "THE SAME PATTERN, STARTED EARLIER OR LATER" },
    { "LOOP", "16", 1, OC_WHOLE, OC_WHOLE, 0, "SHORTER THAN THE BAR, IT SLIDES OVER THE FLOOR" },
    { "HITS", "%", -100, 100, 0, 0, "LEFT: FEWER, OR NONE. RIGHT: MORE, SOFT" },
    { "EVERY", "LAPS", 1, 16, 1, 0, "IT PLAYS ONE LAP IN SO MANY" },
    { "SPLIT", "%", 0, 100, 0, 0, "HOW OFTEN A HIT BREAKS INTO TWO OR THREE" },
    { "LOOSE", "%", 0, 100, 0, 0, "HOW FAR OFF THE GRID, EACH PLACE ITS OWN WAY" },
    { "ACCENT", "%", 0, 200, 100, 0, "HOW DIFFERENT THE LOUD AND THE SOFT ONES ARE" },
    { "TIE", "", 0, T_NTIE - 1, 0, 0, "WHOSE HITS IT LISTENS TO" },
    { "TO", "", 0, OC_LANES - 1, 0, 0, "THE LANE IT IS TIED TO" },
    { "OPENS", "%", 0, 200, 0, 0, "THAT LANE'S LOUDNESS OPENS THIS ONE'S FILTER" },
    { "PUSH", "%", 0, 100, 30, 0, "HOW FAR THE FLOOR PUSHES IT DOWN" },
    { "WHAT", "", 0, K_PROPS, 0, 0, "WHICH OF ITS DIALS MOVES BY ITSELF" },
    { "HOW FAR", "%", 0, 100, 0, 0, "HOW FAR IT STRAYS FROM WHERE YOU PUT IT" },
    { "HOW LONG", "BARS", 1, 96, 13, 0, "BARS TO GO OUT AND COME HOME" },
    { "SHAPE", "", 0, D_NSHAPE - 1, 0, 0, "HOW IT WANDERS" },
};

#include "kick.h"

/* ---------------------------------------------------------------- the reels --- */
#define OF(l, p) OC_ID(l, p)
const char *const OC_REEL[OC_REELS] = { "WEDNESDAY", "GARBAGE BAGS", "RUBBER ROOM", "HALF LIGHT", "RUN-OUT", "FOUR AM", "NIGHT SHIFT", "ONE PIPE", "LOW BLOW" };
static const struct { uint8_t tempo; int8_t key; uint8_t swing, cut[OC_LANES], phrase[OC_LANES], in; } REEL[OC_REELS] = {
    { 122, 0, 55, { 0, 1, 2, 4, 0, 3 }, { 0, 3, 4, 0, 0, 1 }, 0x0F },   /* one of each: SINE WALL, WOE, PLATTER, NOCTURNAL, SWEATBOX, UNDERPASS */
    { 116, 0, 57, { 1, 2, 2, 5, 2, 5 }, { 0, 10, 0, 3, 4, 0 }, 0x23 },
    { 126, 2, 52, { 4, 1, 0, 1, 4, 1 }, { 0, 2, 5, 0, 3, 0 }, 0x07 },
    { 98, 1, 58, { 3, 4, 6, 3, 3, 3 }, { 4, 4, 4, 2, 6, 1 }, 0x23 },
    { 118, 2, 55, { 2, 3, 3, 0, 5, 1 }, { 0, 10, 2, 0, 1, 0 }, 0x27 },
    { 84, 0, 60, { 5, 7, 7, 5, 2, 6 }, { 4, 9, 5, 3, 4, 1 }, 0x2B },
    { 124, 0, 53, { 1, 7, 7, 6, 3, 4 }, { 0, 9, 1, 5, 6, 5 }, 0x0F },
    { 128, 0, 51, { 0, 6, 0, 2, 0, 0 }, { 0, 8, 1, 1, 5, 4 }, 0x13 },
    { 122, -1, 53, { 3, 0, 4, 2, 4, 2 }, { 0, 0, 4, 1, 4, 0 }, 0x0F },
};
/* What each starts with since there is less: two or three, never two that sit in one place, and no two reels alike side by side. LOW BLOW
 * was made of little: it is as it was */
static const uint8_t LESS_IN[OC_REELS] = { 0x0B, 0x23, 0x07, 0x0B, 0x07, 0x0B, 0x13, 0x13, 0x0F };
#define OC_BLOW 8
static const struct { uint8_t reel; uint8_t id; int16_t v; } MORE[] = {
    { 0, OF(3, L_SEND), 80 }, { 0, OF(3, L_DAT), 2 }, { 0, OF(3, L_DEPTH), 45 }, { 0, OF(3, L_DBARS), 23 }, { 0, OF(4, L_ROOM), 110 }, { 0, OF(1, L_DAT), 2 }, { 0, OF(1, L_DEPTH), 22 }, { 0, OF(1, L_DBARS), 13 },
    { 0, OF(5, L_PUSH), 55 },
    { 1, G_ROOM, 120 }, { 1, G_RTIME, 4600 }, { 1, G_RTONE, 1100 }, { 1, G_FILT, 25 }, { 1, G_OFTEN, 5 }, { 1, G_MOST, 3 }, { 1, OF(4, L_EVERY), 2 }, { 1, OF(4, L_ROOM), 160 }, { 1, OF(5, L_PUSH), 60 }, { 1, OF(2, L_LOOSE), 25 },
    { 1, OF(3, L_SEND), 120 }, { 1, OF(5, L_DAT), 3 }, { 1, OF(5, L_DEPTH), 50 }, { 1, OF(5, L_DBARS), 34 },
    { 2, G_BEND, 8 }, { 2, G_ROOM, 45 }, { 2, G_MOST, 3 }, { 2, OF(1, L_DAT), 2 }, { 2, OF(1, L_DEPTH), 50 }, { 2, OF(1, L_DBARS), 16 }, { 2, OF(1, L_SEND), 25 }, { 2, OF(4, L_TIE), T_GAPS }, { 2, OF(4, L_TO), 1 }, { 2, OF(4, L_LEVEL), 60 },
    { 2, OF(2, L_SEND), 60 },
    { 3, G_ROOM, 130 }, { 3, G_RTIME, 5200 }, { 3, G_HEAD, H_SINE }, { 3, G_BEND, 30 }, { 3, G_OFTEN, 6 }, { 3, G_FADE, 4 }, { 3, OF(2, L_LOOSE), 35 }, { 3, OF(3, L_SEND), 110 }, { 3, OF(5, L_PUSH), 40 }, { 3, OF(3, L_TIE), T_GAPS },
    { 4, G_DIRT, 17 }, { 4, G_FILT, 20 }, { 4, G_STUT, 12 }, { 4, OF(3, L_SEND), 90 }, { 4, OF(3, L_EVERY), 2 }, { 4, OF(2, L_TIE), T_GAPS }, { 4, OF(4, L_LEVEL), 60 }, { 4, OF(4, L_HITS), -40 }, { 4, OF(1, L_DAT), 2 }, { 4, OF(1, L_DEPTH), 30 }, { 4, OF(1, L_DBARS), 27 },
    { 5, G_ROOM, 160 }, { 5, G_RTIME, 7000 }, { 5, G_RTONE, 1200 }, { 5, G_ECHO, 80 }, { 5, G_AGAIN, 66 }, { 5, G_FILT, 28 }, { 5, G_OFTEN, 4 }, { 5, G_MOST, 3 }, { 5, G_FADE, 4 }, { 5, G_BEND, 25 }, { 5, OF(3, L_SEND), 140 }, { 5, OF(3, L_EVERY), 2 },
    { 5, OF(4, L_EVERY), 2 }, { 5, OF(4, L_ROOM), 170 }, { 5, OF(2, L_HITS), -40 },
    { 6, G_HEAD, H_TEAR }, { 6, G_BEND, 20 }, { 6, OF(1, L_DAT), 3 }, { 6, OF(1, L_DEPTH), 40 }, { 6, OF(1, L_DBARS), 31 }, { 6, OF(1, L_PUSH), 60 }, { 6, OF(3, L_SEND), 70 }, { 6, OF(5, L_SEND), 70 }, { 6, OF(5, L_DAT), 3 }, { 6, OF(5, L_DEPTH), 35 }, { 6, OF(5, L_DBARS), 22 },
    { 6, OF(4, L_EVERY), 3 }, { 6, G_NERVE, 60 },
    { 7, G_ECHO, 20 }, { 7, G_ROOM, 80 }, { 7, G_LEAST, 1 }, { 7, G_MOST, 3 }, { 7, G_BEND, 0 }, { 7, G_HEAD, H_STRAIGHT }, { 7, OF(4, L_DAT), 2 }, { 7, OF(4, L_DEPTH), 60 }, { 7, OF(4, L_DBARS), 19 }, { 7, OF(4, L_SPLIT), 12 }, { 7, OF(3, L_EVERY), 2 },
    { 7, OF(5, L_LEVEL), 80 }, { 7, OF(5, L_DAT), 1 }, { 7, OF(5, L_DEPTH), 50 }, { 7, OF(5, L_DBARS), 29 },
    /* LOW BLOW, after a text lf1m brought about the record of that name (2026-12-23) as saying what they hear in it better than they could:
     * three or four things, and room. The kick lands on the sub's own note, E, so that the two cannot beat, and the sub stands in its gaps.
     * One glassy thing every other bar, high up, that is mostly its echo; what it is made of strays over 23 bars, its note never. The
     * editor finds no new sounds (NERVE 0): it takes out, and puts back */
    { 8, OF(0, L_V + KK_TOP), 196 }, { 8, OF(0, L_V + KK_REST), 412 }, { 8, OF(0, L_V + KK_DROP), 16 }, { 8, OF(0, L_V + KK_HOLD), 25 }, { 8, OF(0, L_V + KK_LENGTH), 430 }, { 8, OF(0, L_V + KK_CLICK), 30 }, { 8, OF(0, L_V + KK_DRIVE), 14 }, { 8, X_GLUE, 60 }, { 8, X_DARK, 3000 },
    { 8, OF(1, L_V + KB_LENGTH), 260 }, { 8, OF(1, L_V + KB_TONE), 110 }, { 8, OF(1, L_V + KB_DRIVE), 12 }, { 8, OF(1, L_V + KB_CORNER), 10 }, { 8, OF(1, L_V + KB_SOFT), 25 }, { 8, OF(1, L_PUSH), 95 }, { 8, OF(1, L_ROOM), 0 },
    { 8, OF(3, L_V + KP_TUNE), 60 }, { 8, OF(3, L_V + KP_LENGTH), 260 }, { 8, OF(3, L_V + KP_METAL), 70 }, { 8, OF(3, L_V + KP_RATIO), 271 }, { 8, OF(3, L_V + KP_SOFT), 40 }, { 8, OF(3, L_EVERY), 2 }, { 8, OF(3, L_SEND), 190 }, { 8, OF(3, L_ROOM), 110 }, { 8, OF(3, L_LEVEL), 120 }, { 8, OF(3, L_PUSH), 45 },
    { 8, OF(3, L_DAT), KP_METAL + 1 }, { 8, OF(3, L_DEPTH), 45 }, { 8, OF(3, L_DBARS), 23 },
    { 8, OF(2, L_LEVEL), 60 }, { 8, OF(2, L_SEND), 25 }, { 8, OF(4, L_V + KZ_THIN), 1000 }, { 8, OF(4, L_V + KZ_TONE), 2800 }, { 8, OF(4, L_EVERY), 2 }, { 8, OF(4, L_SEND), 150 }, { 8, OF(4, L_LEVEL), 50 }, { 8, OF(5, L_LEVEL), 50 },
    { 8, G_ECHO, 110 }, { 8, G_AGAIN, 78 }, { 8, G_ETONE, 2200 }, { 8, G_ROOM, 80 }, { 8, G_RTIME, 3400 }, { 8, G_BEND, 0 }, { 8, G_HEAD, H_STRAIGHT }, { 8, G_OFTEN, 8 }, { 8, G_LEAST, 1 }, { 8, G_MOST, 3 }, { 8, G_NERVE, 0 }, { 8, G_FADE, 4 },
};

static int bin(int lane, int p) { return p == L_CUT ? k_cut_count(lane) : k_phrase_count(lane); }
static const k_prop *prop_of(const oc_state *s, int id)
{
    int lane, p;
    if (id < G_N)
        return &OC_GLOBAL[id];
    lane = (id - G_N) / L_N;
    p = (id - G_N) % L_N;
    return p < L_V ? &OC_LANE[p] : &K_VOICE[K_CUT[k_cut_first(lane) + s->v[OC_ID(lane, L_CUT)]].voice].prop[p - L_V];
}
const k_prop *oc_prop(const sk_core *c, int id) { return prop_of(&c->st, id); }

static int range(const oc_state *s, int id, int hi)
{
    const k_prop *q = prop_of(s, id);
    if (id >= G_N && (id - G_N) % L_N == L_LOOP && !hi) {   /* no shorter than has a hit in it */
        int l = (id - G_N) / L_N, i = 0;
        const k_phrase *p = &K_PHRASE[k_phrase_first(l) + s->v[OC_ID(l, L_PHRASE)]];
        while (i < 15 && !(k_is_hit(p->grid[i]) || s->add[l] >> i & 1u))
            i++;
        return i + 1;
    }
    if (id >= G_N && (id - G_N) % L_N <= L_PHRASE)
        return hi ? bin((id - G_N) / L_N, (id - G_N) % L_N) - 1 : 0;
    return hi ? q->hi : q->lo;
}
int oc_range(const sk_core *c, int id, int hi) { return range(&c->st, id, hi); }

const char *oc_word(const sk_core *c, int id, int v)
{
    static const char *const TIE[T_NTIE] = { "FREE", "WITH", "IN THE GAPS OF", "AFTER" }, *const HEAD[H_NHEAD] = { "STRAIGHT", "SLANT", "SINE", "TEAR" };
    static const char *const SHAPE[D_NMOVE] = { "WAVE", "RAMP", "STEPS", "WALK", "KICK", "CUTS" };
    int lane = (id - G_N) / L_N, p = (id - G_N) % L_N;
    const k_prop *q;
    if (id == G_HEAD)
        return HEAD[v & 3];
    if (id == G_FULL)
        return v ? "AS BEFORE" : "LESS";
    if (id == G_MSHAPE)
        return SHAPE[v % D_NMOVE];
    if (id < G_N)
        return 0;
    q = oc_prop(c, id);
    switch (p) {
    case L_CUT: return K_CUT[k_cut_first(lane) + v].name;
    case L_PHRASE: return K_PHRASE[k_phrase_first(lane) + v].name;
    case L_TIE: return TIE[v & 3];
    case L_TO: return OC_LANE_NAME[v % OC_LANES];
    case L_DSHAPE: return SHAPE[v % D_NSHAPE];
    case L_DAT: return v ? K_VOICE[K_CUT[oc_cut_of(c, lane)].voice].prop[v - 1].label : "NOTHING";
    case L_LOOP: return v < OC_WHOLE ? 0 : "WHOLE";
    default: break;
    }
    if (q->say == K_VOICE[KV_STRINGS].prop[KS_CHORD].say)
        return KS_NAME[(v - 1) % KS_CHORDS];
    if (q->say == K_VOICE[KV_METAL].prop[KT_THING].say)
        return KT_THE[(v - 1) & 15].name;
    return 0;
}

int oc_low_rumbles(const sk_core *c) { return (c->st.in >> KL_LOW & 1u) && K_CUT[oc_cut_of(c, KL_LOW)].voice == KV_RUMBLE; }
static int is_long(int voice) { return voice == KV_RUMBLE || voice == KV_HUM || voice == KV_STRINGS || voice == KV_WALL; }
int oc_is_long(int cut) { return is_long(K_CUT[cut].voice); }
static int loop_of(const sk_core *c, int l) { int v = c->st.v[OC_ID(l, L_LOOP)]; return v < OC_WHOLE ? v : 0; }   /* 0: its own */
static int thinned(const sk_core *c, int l) { int v = c->st.v[OC_ID(l, L_HITS)]; return v < 0 ? -v : 0; }
int oc_fits(int cut, int phrase)         /* what is held wants a pattern that holds; what is struck wants one that strikes */
{
    const char *g = K_PHRASE[phrase].grid;
    int holds = 0, hits = 0, i;
    for (i = 0; g[i]; i++) {
        holds += g[i] == '-';
        hits += k_is_hit(g[i]);
    }
    if (K_CUT[cut].voice == KV_WALL)
        return 1;
    if (K_CUT[cut].lane == KL_AIR && K_CUT[cut].v[KS_SWELL] < 50 && K_CUT[cut].voice == KV_STRINGS)
        return hits > 3;                 /* the reach is a gate */
    if (is_long(K_CUT[cut].voice))
        return holds > 0 && hits < (K_CUT[cut].lane == KL_LOW ? 5 : 3);
    return !holds;
}

/* ------------------------------------------------------------------- state --- */
void oc_copy(oc_state *to, const oc_state *from)   /* (a volatile store: a plain one becomes memcpy, and the FM-1 has none) */
{
    uint32_t i;
    for (i = 0; i < OC_NV; i++)
        *(volatile int16_t *)&to->v[i] = from->v[i];
    for (i = 0; i < OC_LANES; i++) {
        *(volatile uint32_t *)&to->add[i] = from->add[i];
        *(volatile uint32_t *)&to->cut[i] = from->cut[i];
    }
    to->in = from->in;
    to->home = from->home;
    for (i = 0; i < KB_N; i++)
        *(volatile float *)&to->base[i] = from->base[i];
}

static void own_props(oc_state *s, int lane)   /* a new cut comes as it was made */
{
    const k_cut *k = &K_CUT[k_cut_first(lane) + s->v[OC_ID(lane, L_CUT)]];
    int i;
    for (i = 0; i < K_PROPS; i++)
        *(volatile int16_t *)&s->v[OC_ID(lane, L_V + i)] = k->v[i];
    if (!lane)
        kick_new(s);
}

void oc_reel(oc_state *s, int reel, int full)
{
    uint32_t i, l;
    reel = reel < 0 || reel >= OC_REELS ? 0 : reel;
    for (i = 0; i < G_N; i++)
        *(volatile int16_t *)&s->v[i] = OC_GLOBAL[i].def;
    s->v[G_TEMPO] = REEL[reel].tempo;
    s->v[G_KEY] = REEL[reel].key;
    s->v[G_SWING] = REEL[reel].swing;
    for (l = 0; l < OC_LANES; l++) {
        for (i = 0; i < L_V; i++)
            *(volatile int16_t *)&s->v[OC_ID(l, i)] = OC_LANE[i].def;
        s->v[OC_ID(l, L_CUT)] = REEL[reel].cut[l];
        s->v[OC_ID(l, L_PHRASE)] = REEL[reel].phrase[l];
        if (l <= KL_LOW)
            s->v[OC_ID(l, L_SEND)] = 0;
        s->v[OC_ID(l, L_ROOM)] = (int16_t)(l == KL_FLOOR ? 10 : l == KL_LOW ? 15 : 60);
        if (l == KL_FLOOR)
            s->v[OC_ID(l, L_PUSH)] = 0;
        s->add[l] = s->cut[l] = 0;
        own_props(s, (int)l);
    }
    s->in = full ? REEL[reel].in : LESS_IN[reel];
    s->home = reel == OC_BLOW ? 1u << KL_LOW | 1u << KL_VOICE : 0u;
    for (i = 0; i < sizeof MORE / sizeof MORE[0]; i++)
        if (MORE[i].reel == reel)
            s->v[MORE[i].id] = MORE[i].v;
    s->v[G_FULL] = (int16_t)(full != 0);
    if (!full && s->v[G_MOST] > 3)
        s->v[G_MOST] = 3;
    if (reel == OC_BLOW)
        s->cut[KL_VOICE] = 0x15;         /* of FOUR IN A ROW the last one */
    kick_base(s);
}

static void remember(sk_core *c)
{
    oc_copy(&c->undo[c->undo_i % OC_UNDO], &c->st);
    c->undo_i++;
    c->undo_n += c->undo_n < OC_UNDO;
}

/* the deck that is not in hand takes the lane's cut; the old one keeps its hits until the handover is done */
static void lay(sk_core *c, int l)
{
    oc_lane *q = &c->lane[l];
    oc_deck *d = &q->deck[q->on ^= 1u];
    int i, k = oc_cut_of(c, l);
    q->wait_cut = 0;
    sk_zero(&d->s, sizeof d->s);
    d->cut = (uint8_t)k;
    d->phrase = (uint8_t)oc_phrase_of(c, l);
    d->g = k_gain(0.1f * (float)K_CUT[k].db);
    d->amp = 1.0f;
    for (i = 0; i < K_PROPS; i++)
        d->v[i] = (float)c->st.v[OC_ID(l, L_V + i)];
    if (!l) {
        sk_zero(&c->kick[q->on].k, sizeof c->kick[0].k);
        for (i = 0; i < X_N; i++)
            c->kick[q->on].x[i] = (float)c->st.v[X_FIRST + i];
        kick_vals(d->v, c->kick[q->on].x, &c->kick[q->on].v);
    }
    q->swaps++;
}

static void swap(sk_core *c, int l, float bars)
{
    oc_lane *q = &c->lane[l];
    q->wait_cut = 1;
    q->xf = bars > 0.0f ? 0.0f : 1.0f;
    q->xf_by = bars > 0.0f ? 1.0f / (16.0f * bars) : 1.0f;
}

static void enter(sk_core *c, int l, int in, float bars)
{
    oc_lane *q = &c->lane[l];
    if (in)
        c->st.in |= 1u << l;
    else
        c->st.in &= ~(1u << l);
    q->here_to = in ? 1.0f : 0.0f;
    q->here_by = bars > 0.0f ? 1.0f / (16.0f * bars) : 1.0f;
    q->since = 0;
}

static void settle(sk_core *c)           /* the clock and the space as the values have them */
{
    const int16_t *v = c->st.v;
    c->step_n = P_SR * 15.0f / (float)v[G_TEMPO];
    k_space_set(&c->sp, c->step_n * (float)v[G_ETIME], 0.0105f * (float)v[G_AGAIN], (float)v[G_ETONE], (float)v[G_RTIME], (float)v[G_RTONE]);
}

static void load(sk_core *c, const oc_state *s, float bars)
{
    int l, i;
    for (l = 0; l < OC_LANES; l++) {
        int was = c->st.v[OC_ID(l, L_CUT)] != s->v[OC_ID(l, L_CUT)], ph = c->st.v[OC_ID(l, L_PHRASE)] != s->v[OC_ID(l, L_PHRASE)];
        for (i = 0; i < L_N; i++)
            *(volatile int16_t *)&c->st.v[OC_ID(l, i)] = s->v[OC_ID(l, i)];
        c->st.add[l] = s->add[l];
        c->st.cut[l] = s->cut[l];
        if (was || ph)
            swap(c, l, bars);
        if ((s->in >> l & 1u) != (c->st.in >> l & 1u))
            enter(c, l, (int)(s->in >> l & 1u), bars);
        c->lane[l].hand = 0;
    }
    for (i = 0; i < G_N; i++)
        *(volatile int16_t *)&c->st.v[i] = s->v[i];
    for (i = 0; i < KB_N; i++)
        *(volatile float *)&c->st.base[i] = s->base[i];
    c->st.home = s->home;
    for (l = 0; l < OC_LANES; l++)
        c->smears |= K_CUT[oc_cut_of(c, l)].voice == KV_HISS;
    settle(c);
}

/* HOW FULL at LESS. A reel that is about certain lanes (LOW BLOW) was made with little in it, and goes on as it was */
static int less(const sk_core *c) { return !c->st.v[G_FULL] && !c->st.home; }

#define GR_FIRST 56u                     /* bars until the first groove, and from the end of one to the next at least */
#define GR_AGAIN 96u
static void groove_over(sk_core *c)
{
    if (!c->gr)
        return;
    c->gr = GR_NONE;
    c->gr_hand = 0;
    c->gr_went = 0;
    c->gr_to = (c->g16 >> 4) + GR_AGAIN + (uint32_t)(64.0f * k_hash(c->ed_n, 17u, c->seed));
    c->will.op = E_NONE;
}

void oc_load(sk_core *c, const oc_state *s)
{
    remember(c);
    c->smears = 0;
    load(c, s, 1.0f);
    c->will.op = E_NONE;
    c->anchor = KL_LOW;
    c->anchor_to = (c->g16 >> 4) + 48u;
    groove_over(c);
    c->gr_to = (c->g16 >> 4) + GR_FIRST;
    if (less(c))
        c->ed_bar = (c->g16 >> 4) + 4u * (uint32_t)c->st.v[G_OFTEN];
}

int oc_undo(sk_core *c)
{
    if (!c->undo_n)
        return 0;
    groove_over(c);
    c->undo_n--;
    c->undo_i--;
    load(c, &c->undo[c->undo_i % OC_UNDO], 0.0f);
    c->did.op = E_NONE;
    c->will.op = E_NONE;
    c->did_n++;
    c->ed_bar = (c->g16 >> 4) + (uint32_t)c->st.v[G_OFTEN];
    return 1;
}

static void fit_phrase(sk_core *c, int l)    /* a cut that cannot play this pattern gets the first it can */
{
    int i, f = k_phrase_first(l), n = k_phrase_count(l);
    if (oc_fits(oc_cut_of(c, l), oc_phrase_of(c, l)))
        return;
    for (i = 0; i < n; i++)
        if (oc_fits(oc_cut_of(c, l), f + i)) {
            c->st.v[OC_ID(l, L_PHRASE)] = (int16_t)i;
            c->st.add[l] = c->st.cut[l] = 0;
            return;
        }
}

static void still(oc_state *s, int l)     /* what is held is neither chopped short nor thinned nor tied: only what is struck is */
{
    int b = OC_ID(l, 0);
    if (!is_long(K_CUT[k_cut_first(l) + s->v[b + L_CUT]].voice))
        return;
    s->v[b + L_TURN] = s->v[b + L_HITS] = s->v[b + L_TIE] = 0;
    s->v[b + L_LOOP] = OC_WHOLE;
}

static void set(sk_core *c, int id, int v, float bars)
{
    int l = (id - G_N) / L_N, p = (id - G_N) % L_N;
    v = v < range(&c->st, id, 0) ? range(&c->st, id, 0) : v > range(&c->st, id, 1) ? range(&c->st, id, 1) : v;
    if (c->st.v[id] == v)
        return;
    c->st.v[id] = (int16_t)v;
    if ((id >= X_FIRST && id < G_N) || (id >= OCK(0) && id < OCK(K_PROPS)))
        kick_set(&c->st, id);
    if (id < G_N) {
        settle(c);
        return;
    }
    if (p == L_CUT) {
        own_props(&c->st, l);
        still(&c->st, l);
        fit_phrase(c, l);
        swap(c, l, bars);
    } else if (p == L_PHRASE) {
        c->st.add[l] = c->st.cut[l] = 0;
        swap(c, l, bars);
    }
}

static void hand_on(sk_core *c, int l)
{
    c->lane[l].hand = 16 * 16;
    if (c->will.op && (c->will.lane == l || (c->will.op == E_SWAP && c->will.arg == l)) && c->will.op != E_HEAD)
        c->will.op = E_NONE;             /* it had plans for it */
}

static void told(sk_core *c, int id);
static void crowd(sk_core *c, float bars);
static float density(const sk_core *c, int l, int loop, float trim);
void oc_set(sk_core *c, int id, int v)
{
    int was;
    if (id < 0 || id >= OC_NV)
        return;
    was = c->st.v[id];
    set(c, id, v, 0.0f);
    if (id >= G_N && (id - G_N) % L_N == L_CUT && K_CUT[oc_cut_of(c, (id - G_N) / L_N)].voice == KV_HISS)
        c->smears = 1;
    if (id == G_CROWD && v > 0 && oc_grooves(c))   /* more, says the hand: then it is over */
        groove_over(c);
    if (id >= G_N)
        hand_on(c, (id - G_N) / L_N);
    else if ((id >= G_OFTEN && id <= G_NERVE) || (id == G_FULL && was != c->st.v[id]))
        told(c, id);
    else if (id <= G_FAR) {              /* it stands where it is put for four bars, then drifts off again in four more */
        c->mhand[id] = 8 * 16;
        if (id == G_CROWD) {
            c->beat[0] = c->mac[0] = 0.01f * (float)c->st.v[id];
            crowd(c, 0.0f);
        }
    } else if (id < G_MOVE + 4)
        c->mhand[id - G_MOVE] = was ? 0 : 64;   /* it sets out from home, over four bars */
}

void oc_in(sk_core *c, int lane, int in)
{
    remember(c);
    enter(c, lane, in, 0.0f);
    hand_on(c, lane);
}

/* HITS, the lane's own: over 0 it fills, soft ones, anywhere. CROWD fills too, but each lane only the places that are its own, so that
 * they answer each other and none lands on another's. (lf1m, 2026-12-23, of CROWD all the way up: "beats clashing") */
static int filled(const sk_core *c, int l, int i, uint32_t col)
{
    static const uint16_t PLACE[OC_LANES] = { 0, 0x0484, 0x2222, 0x0848, 0xC000, 0 };   /* bit: a 16th of the bar */
    float v = (float)c->st.v[OC_ID(l, L_HITS)], g = l ? c->beat[0] : 0.0f, own_, all;
    if (c->st.cut[l] >> i & 1u || is_long(K_CUT[oc_cut_of(c, l)].voice))
        return 0;
    own_ = 0.01f * v + (g < 0.0f ? 0.8f * g : 0.0f);
    all = g + (v < 0.0f ? 0.01f * v : 0.0f);
    if (own_ > 0.0f && k_hash((uint32_t)i, (uint32_t)l, 55u) < 0.9f * own_ * c->lane[l].here)
        return 1;
    return all > 0.0f && (PLACE[l] >> (col & 15u) & 1u) && k_hash(col & 15u, (uint32_t)l, 56u) < all * c->lane[l].here;
}

/* TURN as steps forward, never negative: back by one in a loop of five is on by four, whole loops added until it is */
static int turn_of(const sk_core *c, int l, int loop)
{
    int t = c->st.v[OC_ID(l, L_TURN)];
    return t < 0 ? t + (15 + loop) / loop * loop : t;
}

void oc_step(sk_core *c, int l, int step)
{
    const k_phrase *p = &K_PHRASE[oc_phrase_of(c, l)];
    int len = k_length(p), loop = loop_of(c, l) ? loop_of(c, l) : len, i;
    k_how none = { 0, 0, 0.0f, 0, 0 };
    char w;
    i = (int)(((c->g16 & ~15u) + (uint32_t)step + (uint32_t)turn_of(c, l, loop)) % (uint32_t)loop);
    none.add = c->st.add[l];
    none.cut = c->st.cut[l];
    w = k_written(p, len, &none, i);
    if (k_is_hit(w)) {
        c->st.cut[l] |= 1u << i;
        c->st.add[l] &= ~(1u << i);
    } else if (filled(c, l, i, (uint32_t)step))          /* a soft one that HITS put there */
        c->st.cut[l] |= 1u << i;
    else {
        c->st.cut[l] &= ~(1u << i);
        if (!k_is_hit(k_written(p, len, &none, i)) || !(i < len && k_is_hit(p->grid[i])))
            c->st.add[l] |= 1u << i;
        oc_audition(c, l);
    }
    hand_on(c, l);
}

void oc_move(sk_core *c, uint32_t mv)
{
    uint32_t heads = MV_EIGHTH | MV_SIXTEENTH | MV_BACK;
    if ((mv & heads) != (c->mv & heads))
        c->mv_at = c->g16;
    c->mv = mv;
}

void oc_editor(sk_core *c, int on)
{
    c->ed_on = (uint8_t)on;
    c->ed_bar = (c->g16 >> 4) + (uint32_t)c->st.v[G_OFTEN];
    c->will.op = E_NONE;
}
void oc_edit_now(sk_core *c) { c->ed_now = 1; }

void oc_stop(sk_core *c, int stop)
{
    int l, i;
    c->stopped = (uint8_t)stop;
    if (stop)
        for (l = 0; l < OC_LANES; l++) {
            for (i = 0; i < OC_NDUE; i++)
                c->lane[l].due[i].on = 0;
            c->lane[l].last = 0.0f;
        }
    else {                               /* on a one */
        c->g16 = (c->g16 + 15u) & ~15u;
        c->fresh = 1;
        c->next = 0.0f;
    }
}

/* the bed: noise (a drowned kick is only heard as a longer kick), measured to lie as PLATTER's does: 8 dB under its kick round the kick's
 * own note, and reaching up from there, so that small speakers have some of it */
static const int16_t BED[K_PROPS] = { 0, 90, 60, 100, 90, 100, 34, 100 };
#define OC_BED 0.20f
static const uint8_t RUM[K_PROPS] = { 100, 105, 14, 30, 200, 82, 34, 100 };   /* THUMP's, all of it the drowned kick */
#define OC_RUM 0.45f                     /* measured: at its loudest 3 dB under where THUMP has it, since there is a mix over it here */

#ifndef OC_START_FULL
#define OC_START_FULL 0                  /* 1: it wakes up as it did before there was less (to compare the two) */
#endif
void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int l;
    sk_zero(c, sizeof *c);
    c->seed = seed;
    k_space_init(&c->sp, mem);
    k_lowroom_init(&c->low, mem + KR_SPACE_FLOATS);
    oc_reel(&c->st, 0, OC_START_FULL);
    for (l = 0; l < OC_LANES; l++) {
        c->lane[l].xf = 1.0f;
        c->lane[l].here = c->lane[l].here_to = c->st.in >> l & 1u ? 1.0f : 0.0f;
        c->lane[l].here_by = 1.0f;
        c->lane[l].since = 64;
        lay(c, l);
    }
    settle(c);
    c->glue = 1.0f;
    c->fresh = 1;
    c->pos = K_TICK;
    c->ed_on = 1;
    c->anchor = KL_LOW;
    c->anchor_to = 48u;
    c->ed_bar = (uint32_t)c->st.v[G_OFTEN] * (less(c) ? 4u : 1u);   /* (it stands as it starts for a while) */
    c->gr_to = GR_FIRST;
    for (l = 0; l < K_PROPS; l++)
        c->bed_v[l] = (float)BED[l];
    c->lid_hz = 12000.0f;
}

void sk_set(sk_core *c, int k, float v)
{
    if (k >= 0 && k < SK_NK)
        oc_set(c, k, OC_GLOBAL[k].lo + (int)(p_clamp(v, 0.0f, 1.0f) * (float)(OC_GLOBAL[k].hi - OC_GLOBAL[k].lo) + 0.5f));
}
int sk_step(const sk_core *c) { return c->stopped ? -1 : (int)((c->g16 - 1u) & 15u); }

/* ----------------------------------------------------------------- the head --- */
/* How far out of line the lanes may be, 1: as far as they are put. The more there is, and the shorter it is, the closer they stand.
 * (MELT to the right used to slide each lane up to a 16th and a half late, each by its own measure and never still: two records that
 * nobody holds. lf1m, 2026-12-23: "a little trainwrecky"; and when it had pulled them in line again: "gets into a groove") */
static float in_line(const sk_core *c)
{
    return (c->beat[1] < 0.0f ? 1.0f + c->beat[1] : 1.0f) * (c->beat[0] > 0.0f ? 1.0f - c->beat[0] : 1.0f);
}

/* how late lane l is read, in 16ths */
static float bent(const sk_core *c, int l, uint32_t n)
{
    float b = 0.04f * (float)c->st.v[G_BEND] * in_line(c), x = (float)l * (1.0f / (float)(OC_LANES - 1));
    if (!l)
        return 0.0f;
    switch (c->st.v[G_HEAD]) {
    case H_SLANT: return b * x;
    case H_SINE: return b * (0.5f - 0.5f * p_sin((uint32_t)l * 0x33333333u + (n >> 2) * 0x04000000u));
    case H_TEAR: return (float)(int)(k_hash(n >> 5, (uint32_t)l, 77u) * (b + 0.99f));
    default: return 0.0f;
    }
}

/* the 16th of its phrase lane l plays at 16th n, and what is left over of the lateness */
static uint32_t read_at(const sk_core *c, int l, uint32_t n, float *late)
{
    float d = bent(c, l, n);
    uint32_t di = (uint32_t)d, s = n & 15u;
    *late = d - (float)di;
    if (c->mv & (MV_EIGHTH | MV_SIXTEENTH | MV_BACK)) {   /* a hand's: everything, the floor too */
        *late = 0.0f;
        if (c->mv & MV_BACK)
            return (n & ~15u) + 15u - s;
        return c->mv_at + ((n - c->mv_at) & (c->mv & MV_SIXTEENTH ? 0u : 1u));
    }
    if (l && s >= 12u && k_hash(n >> 4, 3u, c->seed) < 0.01f * (float)c->st.v[G_STUT])
        n = (n & ~15u) + 12u + (s - 12u) % (uint32_t)c->st.v[G_REPT];
    return n > di ? n - di : 0u;
}

/* does a cut hiss: noise let through in slabs, or noise that takes its time to go. A click is not a hiss */
static int hisses(int cut)
{
    return K_CUT[cut].voice == KV_WALL || (K_CUT[cut].voice == KV_GRAIN && K_CUT[cut].v[KG_LENGTH] >= 55) ||
           (K_CUT[cut].voice == KV_HISS && K_CUT[cut].v[KY_LENGTH] >= 100);
}

/* DUST on every 16th is not there on every 16th: it breathes over eight bars, and in the last of them it holds its breath. HITS to the
 * right and it stays. (lf1m, 2026-12-23, of the hiss: "i like it, but mneeds to be a little less frequent") */
static float breath(const sk_core *c, int l)
{
    static const uint8_t OUT[8] = { 50, 38, 62, 38, 50, 25, 62, 100 };
    int v = c->st.v[OC_ID(l, L_HITS)];
    if (l != KL_DUST || v > 0 || c->st.add[l] || density(c, l, loop_of(c, l), 0.0f) < 11.0f)
        return 0.0f;
    return 0.01f * (float)OUT[((c->g16 ? c->g16 - 1u : 0u) >> 4) & 7u];
}

/* how much of lane l is trimmed away: its own HITS, everybody's, and how far out it is */
static float trimmed(const sk_core *c, int l)
{
    float v = (float)c->st.v[OC_ID(l, L_HITS)], g = l ? 100.0f * c->beat[0] : 0.0f;
    if ((v < 0.0f) != (g < 0.0f))              /* one thins, the other fills: what is left of it */
        v += g, g = 0.0f;
    return 1.0f - (1.0f - (v < 0.0f ? -0.01f * v : 0.0f)) * (1.0f - (g < 0.0f ? -0.01f * g : 0.0f)) * (1.0f - breath(c, l)) * c->lane[l].here;
}

static int own(const sk_core *c, int l, int phrase, float trim, uint32_t n, k_read_t *o)   /* what it plays at n, on its own */
{
    const int16_t *v = &c->st.v[OC_ID(l, 0)];
    k_how h;
    h.loop = loop_of(c, l);
    h.turn = turn_of(c, l, h.loop ? h.loop : k_length(&K_PHRASE[phrase]));
    h.trim = trim;
    h.add = c->st.add[l];
    h.cut = c->st.cut[l];
    k_read(&K_PHRASE[phrase], &h, n, o);
    if (o->lap % (uint32_t)v[L_EVERY])
        o->c = '.';
    else if (o->c == '.' && filled(c, l, o->at, n)) {
        const k_phrase *p = &K_PHRASE[phrase];
        o->c = 'o';
        o->hold = 1;
        o->note = p->note[(o->lap + o->at) % p->nn];
    }
    return o->c != '.';
}

/* and with what it is tied to */
static int plays(const sk_core *c, int l, int phrase, float trim, uint32_t n, uint32_t now, k_read_t *o)
{
    const int16_t *v = &c->st.v[OC_ID(l, 0)];
    int tie = v[L_TIE], to = v[L_TO], hit = own(c, l, phrase, trim, n, o);
    k_read_t t;
    float late;
    uint32_t back = tie == T_AFTER ? 3u : 0u;
    if (tie == T_FREE || to == l || c->lane[to].here <= 0.0f || !l || is_long(K_CUT[oc_cut_of(c, l)].voice))
        return hit;
    own(c, to, oc_phrase_of(c, to), trimmed(c, to), read_at(c, to, now > back ? now - back : 0u, &late), &t);
    if (tie == T_GAPS) {
        if (t.c != '.')
            o->c = '.';
    } else if (t.c == '.' || k_hash(now & 15u, (uint32_t)l, 21u) < trim)
        o->c = '.';
    else {
        const k_phrase *p = &K_PHRASE[phrase];
        o->c = t.c;
        o->hold = 1;
        o->note = p->note[(now / 3u) % p->nn];
    }
    return o->c != '.';
}

/* the tape as it lies there: what is written at a 16th of this bar, wherever the head is */
int oc_shows(const sk_core *c, int l, int step, k_read_t *o)
{
    uint32_t n = ((c->g16 ? c->g16 - 1u : 0u) & ~15u) + (uint32_t)step;
    if (plays(c, l, oc_phrase_of(c, l), trimmed(c, l), n, n, o))
        return 1;
    return plays(c, l, oc_phrase_of(c, l), 0.0f, n, n, o) ? 2 : 0;
}

/* ------------------------------------------------------------------- a hit --- */
static void later(oc_lane *q, float wait, float vel, float hz, float len, int deck, const k_read_t *o, uint32_t col)
{
    int i;
    for (i = 0; i < OC_NDUE && q->due[i].on; i++)
        ;
    if (i == OC_NDUE)
        return;
    q->due[i].on = 1;
    q->due[i].wait = (int32_t)wait;
    q->due[i].vel = vel;
    q->due[i].hz = hz;
    q->due[i].len = len;
    q->due[i].deck = (uint8_t)deck;
    q->due[i].col = (uint8_t)col;
    q->due[i].slide = o->c == '~';
    q->due[i].accent = o->c == 'X';
}

static float note_hz(const sk_core *c, int note) { return 43.6535f * k_semis((float)(note + c->st.v[G_KEY])); }

void oc_audition(sk_core *c, int l)
{
    k_read_t o;
    o.c = 'x';
    later(&c->lane[l], 0.0f, 1.0f, note_hz(c, K_PHRASE[oc_phrase_of(c, l)].note[0]), 2.0f * c->step_n, c->lane[l].on, &o, (c->g16 - 1u) & 15u);
}

static void lane_step(sk_core *c, int l, uint32_t n, float off)
{
    oc_lane *q = &c->lane[l];
    const int16_t *v = &c->st.v[OC_ID(l, 0)];
    float late, vel, wait, x, by = q->here_by, ac = 0.01f * (float)v[L_ACCENT], rank = k_hash(n & 15u, (uint32_t)l, 60u + q->swaps);
    uint32_t at = read_at(c, l, n, &late);
    int deck = rank < q->xf ? q->on : q->on ^ 1, i, k = 1;
    k_read_t o;
    q->here = q->here < q->here_to ? (q->here + by > q->here_to ? q->here_to : q->here + by) : (q->here - by < q->here_to ? q->here_to : q->here - by);
    q->xf = p_clamp(q->xf + q->xf_by, 0.0f, 1.0f);
    q->hand -= q->hand > 0;
    q->since++;
    q->col = at & 15u;
    q->at = at;
    q->late = late;
    if (q->wait_cut)                     /* (its deck is not laid yet: a tick or two) */
        deck = q->on;
    if (q->here <= 0.0f)
        return;
    if (!plays(c, l, q->deck[deck].phrase, trimmed(c, l), at, n, &o))
        return;
    vel = o.c == 'X' ? 1.15f : o.c == 'o' ? 0.5f : 1.0f;
    vel = p_clamp(1.0f + (vel - 1.0f) * ac, 0.1f, 1.4f);
    if (n & 1u)
        late += 0.02f * (float)c->st.v[G_SWING] - 1.0f;
    late += 0.005f * (float)v[L_LOOSE] * in_line(c) * k_hash(at & 15u, (uint32_t)l, 13u);
    if (l && c->beat[1] > 0.0f)          /* MELT to the right: all of them behind the floor, together, by some 20 ms at most */
        late += 0.16f * c->beat[1];
    x = (float)v[L_SPLIT];
    if (x > 0.0f && k_hash(n, (uint32_t)l, 7u + c->seed) < 0.01f * x)
        k = 2 + (int)(1.99f * k_hash(n, (uint32_t)l, 8u));
    if (k == 1 && l && c->beat[0] > 0.5f && (n & 31u) >= 28u && k_hash(n >> 5, (uint32_t)l, 9u) < c->beat[0] - 0.4f)
        k = 2;                           /* CROWD: a roll, at the end of every second bar, where one belongs */
    wait = off + late * c->step_n;
    for (i = 0; i < k; i++)
        later(q, wait + (float)i * c->step_n / (float)k, vel * (1.0f - 0.22f * (float)i), note_hz(c, l ? o.note : 0), (float)o.hold * c->step_n + 300.0f, deck, &o, at & 15u);
}

/* --------------------------------------------------------------- the editor --- */
static float roll(sk_core *c, uint32_t k) { return k_hash(c->ed_n, k, c->seed * 31u + 7u); }

/* the lane that sits where l does: two hisses, or two things that ring, are one too many. 0: none */
static int beside(int l) { return l == KL_DUST ? KL_AIR : l == KL_AIR ? KL_DUST : l == KL_VOICE ? KL_METAL : l == KL_METAL ? KL_VOICE : 0; }

static int lanes_in(const sk_core *c)
{
    int l, n = 0;
    for (l = 1; l < OC_LANES; l++)
        n += (int)(c->st.in >> l & 1u);
    return n;
}

/* the lane, of those that are in (or out), that has been so the longest; a little luck in it. 0: none */
static int longest(sk_core *c, int in)
{
    int l, best = 0;
    float top = -1.0f;
    for (l = 1; l < OC_LANES; l++) {
        float w = (float)(c->lane[l].since > 4000 ? 4000 : c->lane[l].since) * (0.5f + roll(c, 40u + (uint32_t)l));
        if ((int)(c->st.in >> l & 1u) != in || c->lane[l].hand || (in && (uint32_t)l == c->anchor))
            continue;
        if (!in && less(c) && (c->st.in >> beside(l) & 1u) && beside(l) && (c->lane[beside(l)].hand || (uint32_t)beside(l) == c->anchor))
            continue;                    /* its place is taken, by one that stays */
        if (hisses(oc_cut_of(c, l)))     /* it goes sooner than the others, and is longer away */
            w *= in ? 1.4f : 0.7f;
        if (in && (c->st.home >> l & 1u))
            w *= 0.3f;
        if (w > top)
            top = w, best = l;
    }
    return best;
}

/* CROWD to the right: so many lanes over the floor at least, whatever the editor thinks */
static int crowded(const sk_core *c) { return c->mac[0] > 0.0f ? (int)(4.99f * c->mac[0]) : 0; }
static void crowd(sk_core *c, float bars)
{
    int l, n = lanes_in(c);
    if (oc_grooves(c))
        return;
    for (; n < crowded(c); n++) {
        if (!(l = longest(c, 0)))
            for (l = 1; c->st.in >> l & 1u; l++)
                ;
        enter(c, l, 1, bars);
    }
}

/* The cuts the editor picks from. SMEAR's hats came later: until a hand picks one they are not among them, so that the reels go on as
 * they always have. They are the last of their lane */
static int choice(const sk_core *c, int l)
{
    int n = k_cut_count(l), f = k_cut_first(l);
    while (!c->smears && n > 1 && K_CUT[f + n - 1].voice == KV_HISS)
        n--;
    return n;
}
static int another(sk_core *c, int l, int p)  /* another cut, or pattern that fits */
{
    int n = p == L_CUT ? choice(c, l) : bin(l, p), now = c->st.v[OC_ID(l, p)], i, k = now;
    for (i = 0; i < 24; i++) {
        k = (int)(roll(c, 60u + (uint32_t)i) * (float)n);
        if (p == L_CUT && hisses(k_cut_first(l) + k) && (hisses(oc_cut_of(c, l)) || roll(c, 110u + (uint32_t)i) < 0.3f))
            continue;                    /* a hiss is less often the one that comes, and never after another */
        if (k != now && (p == L_CUT || oc_fits(oc_cut_of(c, l), k_phrase_first(l) + k)))
            return k;
    }
    return now;
}

/* hits in 16 16ths of lane l as it is now, were its loop so long and so much of it trimmed. What is held counts as plenty */
static float density(const sk_core *c, int l, int loop, float trim)
{
    const k_phrase *p = &K_PHRASE[oc_phrase_of(c, l)];
    k_how h = { 0, 0, 0.0f, 0, 0 };
    int len = k_length(p), i, n = 0;
    if (is_long(K_CUT[oc_cut_of(c, l)].voice))
        return 16.0f;
    loop = loop ? loop : len;
    h.add = c->st.add[l];
    h.cut = c->st.cut[l];
    for (i = 0; i < loop; i++)
        n += k_is_hit(k_written(p, len, &h, i));
    return (float)(int)((float)n * (1.0f - trim) + 0.999f) * 16.0f / (float)(loop * c->st.v[OC_ID(l, L_EVERY)]);
}

#define OC_THIN 0.10f                    /* over the floor there is less than this: nobody would say anything plays */
static float over_floor(const sk_core *c, int but, int *least)   /* without lane but. Clicks alone, or a bass alone, are little */
{
    float all = 0.0f, low = 9.0f;
    int l;
    *least = 0;
    for (l = 1; l < OC_LANES; l++) {
        float x = c->lane[l].heard;
        if (!(c->st.in >> l & 1u) || l == but)
            continue;
        if (c->lane[l].since < 48)       /* it has only just come: the benefit of the doubt */
            x = OC_THIN;
        else
            x *= l == KL_LOW || l == KL_DUST ? 0.4f : 1.0f;
        all += x;
        if (x < low && !c->lane[l].hand)
            low = x, *least = l;
    }
    return all;
}

/* what plays is hardly there: more of the least of it, or another lane */
static int lift(sk_core *c, int n, int most)
{
    oc_edit *e = &c->will;
    int l, i, to, f;
    float d, best;
    if (over_floor(c, 0, &l) >= OC_THIN)
        return 0;
    if (n < most && (to = longest(c, 0)) != 0) {
        e->op = E_IN;
        e->lane = (uint8_t)to;
        return 1;
    }
    if (!l)
        return 0;
    e->lane = (uint8_t)l;
    if (thinned(c, l) > 0 || c->st.v[OC_ID(l, L_EVERY)] > 2) {
        e->op = E_BACK;
        return 1;
    }
    if (c->st.v[OC_ID(l, L_TIE)] != T_FREE) {
        e->op = E_UNTIE;
        return 1;
    }
    f = k_phrase_first(l);               /* a fuller pattern, if it has one */
    best = 0.0f;
    to = -1;
    for (i = 0; i < k_phrase_count(l); i++) {
        int j, hits = 0, len = k_length(&K_PHRASE[f + i]);
        if (i == c->st.v[OC_ID(l, L_PHRASE)] || !oc_fits(oc_cut_of(c, l), f + i))
            continue;
        for (j = 0; j < len; j++)
            hits += k_is_hit(K_PHRASE[f + i].grid[j]);
        d = (float)hits / (float)len * (0.5f + roll(c, 100u + (uint32_t)i));
        if (d > best)
            best = d, to = i;
    }
    if (to < 0)
        return 0;
    e->op = E_PHRASE;
    e->arg = (int16_t)to;
    return 1;
}

/* what the groove is made of: which of the LOW and the DUST lane's sounds and patterns, a bit each. A sub that leaves holes, and short
 * clicks, on neither every 16th nor hardly any */
static const uint16_t GR_FIT[2][2] = {
    { 1u << 0 | 1u << 5, 1u << 0 | 1u << 1 | 1u << 2 | 1u << 4 | 1u << 6 | 1u << 7 },     /* ONE LINE, SILT; not STRETCHED, not THREES, not held */
    { 1u << 0 | 1u << 3 | 1u << 4, 1u << 1 | 1u << 2 | 1u << 4 | 1u << 5 },               /* SHARP CLICK, RIM, DOT; FIVE, SEVEN OF 16, GHOSTS, ELEVEN */
};
static int gr_fits(const sk_core *c, int l, int p) { return (int)(GR_FIT[l - KL_LOW][p] >> c->st.v[OC_ID(l, p)] & 1u); }
static int gr_pick(sk_core *c, int l, int p)
{
    uint32_t m = GR_FIT[l - KL_LOW][p];
    int i, n = 0;
    for (i = 0; i < 16; i++)
        n += (int)(m >> i & 1u);
    n = (int)(roll(c, 120u + (uint32_t)p) * (float)n);
    for (i = 0; i < 15 && (!(m >> i & 1u) || n-- > 0); i++)
        ;
    return i;
}

/* the next step of the groove: down, a lane at a time; there, something small now and then; and up, a lane at a time */
static void groove_plan(sk_core *c)
{
    oc_edit *e = &c->will;
    float nerve = c->gr_hand ? 1.0f : (float)c->st.v[G_NERVE];
    int l, i, best = 0;
    if (c->gr == GR_DOWN) {
        for (l = KL_LOW; l <= KL_DUST; l++) {   /* first the two that stay, so that it never stands empty */
            e->lane = (uint8_t)l;
            if (!(c->st.in >> l & 1u)) {
                e->op = E_IN;
                return;
            }
            if (c->lane[l].hand && !c->gr_hand)
                continue;
            for (i = L_CUT; i <= L_PHRASE; i++)
                if (nerve > 0.0f && !gr_fits(c, l, i)) {
                    e->op = i == L_CUT ? E_SOUND : E_PHRASE;
                    e->arg = (int16_t)gr_pick(c, l, i);
                    return;
                }
            if (thinned(c, l) > 40 || c->st.v[OC_ID(l, L_EVERY)] > 2) {
                e->op = E_BACK;
                return;
            }
        }
        for (l = KL_VOICE; l < OC_LANES; l++)   /* then the rest, whoever is loudest last */
            if ((c->st.in >> l & 1u) && (c->gr_hand || !c->lane[l].hand) && (!best || c->lane[l].heard < c->lane[best].heard))
                best = l;
        if (best) {
            e->op = E_OUT;
            e->lane = (uint8_t)best;
            return;
        }
        c->gr = GR_STAY;
        c->gr_to = (c->g16 >> 4) + 32u + (uint32_t)(16.0f * roll(c, 15u));
    }
    if (c->gr == GR_STAY) {
        float x = roll(c, 3u);
        l = c->did.lane == KL_DUST ? KL_LOW : KL_DUST;
        if (!(c->st.in >> l & 1u) || c->lane[l].hand)
            return;
        e->lane = (uint8_t)l;
        if (thinned(c, l) > 0)
            e->op = E_BACK;
        else if (l == KL_LOW || x < 0.45f) {
            e->op = E_TRIM;
            e->arg = (int16_t)(20 + (int)(20.0f * roll(c, 4u)));
        } else {
            e->op = E_TURN;
            e->arg = (int16_t)((c->st.v[OC_ID(l, L_TURN)] + 2 + 2 * (int)(6.0f * roll(c, 5u))) & 15);
        }
        return;
    }
    for (l = KL_VOICE; l < OC_LANES; l++)       /* up: those that left, in another order */
        if ((c->gr_went >> l & 1u) && !(c->st.in >> l & 1u) && (!best || roll(c, 20u + (uint32_t)l) > roll(c, 20u + (uint32_t)best)))
            best = l;
    if (!best) {
        groove_over(c);
        return;
    }
    e->op = E_IN;
    e->lane = (uint8_t)best;
}

static void groove(sk_core *c, int gr)
{
    c->gr = (uint8_t)gr;
    if (gr == GR_DOWN)
        c->gr_went |= c->st.in & ~7u;      /* and those still out from the last one */
    c->will.op = E_NONE;
    c->ed_bar = (c->g16 >> 4) + 1u;
}
void oc_groove(sk_core *c, int on)
{
    if (on == oc_grooves(c))
        return;
    c->gr_hand = 1;
    groove(c, on ? GR_DOWN : GR_UP);
    if (!on && !c->gr_went)              /* it was down to this before it was asked: then two that were not there */
        c->gr_went = 1u << KL_VOICE | 1u << KL_AIR;
    c->ed_n++;
    c->will.arg = 0;
    groove_plan(c);
}

static void plan_any(sk_core *c)
{
    int l, i, n = lanes_in(c), least = c->st.v[G_LEAST], most = c->st.v[G_MOST], want;
    float nerve = 0.01f * (float)c->st.v[G_NERVE], x, t, w[E_NKIND], sum = 0.0f;
    int held, bare;
    uint32_t bar = c->g16 >> 4;
    oc_edit *e = &c->will;
    most = most < least ? least : most;
    /* how much it wants in: a tide of some 40 bars, and a longer one under it, so that no two are alike */
    c->tide = 0.5f + 0.35f * p_sin(bar * 107374182u + (less(c) ? 0xC8000000u : 0x20000000u)) + 0.15f * p_sin(bar * 39045157u);
    want = least + (int)(c->tide * (float)(most - least) + 0.5f);
    want = want < crowded(c) ? crowded(c) : want;
    c->ed_n++;
    e->op = E_NONE;
    e->arg = 0;
    if (c->gr) {
        groove_plan(c);
        if (c->gr || !c->ed_on)
            return;
    }
    if (bar >= c->anchor_to) {           /* another lane is the one to hold on to */
        for (i = 0; i < 6; i++) {
            l = 1 + (int)(roll(c, 20u + (uint32_t)i) * 4.99f);
            if ((c->st.in >> l & 1u) && l != KL_DUST && (uint32_t)l != c->anchor) {
                c->anchor = (uint32_t)l;
                break;
            }
        }
        if (i == 6)
            c->anchor = 0;               /* none, then: rather that than the same one all night */
        c->anchor_to = bar + 32u + (uint32_t)(16.0f * roll(c, 27u));
    }
    if (less(c) && !(c->st.in >> KL_LOW & 1u) && !c->lane[KL_LOW].hand && c->lane[KL_LOW].since >= 16 * 16) {
        e->op = E_IN;                    /* no wandering about for long with nothing underneath */
        e->lane = KL_LOW;
        return;
    }
    bare = less(c) && c->tide < 0.35f && (c->st.in >> KL_LOW & 1u);   /* low water: the kick and the LOW may stand alone for a while */
    if (nerve > 0.0f && !bare && lift(c, n, most))
        return;
    for (l = KL_LOW; l < OC_LANES; l++)  /* what the reel is about is never long away */
        if ((c->st.home >> l & 1u) && !(c->st.in >> l & 1u) && !c->lane[l].hand) {
            for (held = 0, i = KL_LOW; i < OC_LANES; i++)   /* no more than MOST: a guest makes room, or it waits */
                if (n >= most && (c->st.in >> i & 1u) && !(c->st.home >> i & 1u) && !c->lane[i].hand && (!held || c->lane[i].since > c->lane[held].since))
                    held = i;
            if (n >= most && !held)
                break;
            e->op = held ? E_SWAP : E_IN;
            e->lane = (uint8_t)(held ? held : l);
            e->arg = (int16_t)(held ? l : 0);
            return;
        }
    /* a hiss that has been here for 20 bars has been heard: a click or a pad in its place, or it goes */
    for (l = KL_DUST; l < OC_LANES; l += KL_AIR - KL_DUST) {
        if (!(c->st.in >> l & 1u) || c->lane[l].hand || c->lane[l].since < 20 * 16 || !hisses(oc_cut_of(c, l)))
            continue;
        e->lane = (uint8_t)l;
        if (n > least && n > crowded(c) && (nerve <= 0.0f || (over_floor(c, l, &i) >= OC_THIN && roll(c, 14u) < 0.6f)))
            e->op = E_OUT;
        else if (nerve > 0.0f && (i = another(c, l, L_CUT)) != c->st.v[OC_ID(l, L_CUT)])
            e->op = E_SOUND, e->arg = (int16_t)i;
        if (e->op != E_NONE)
            return;
    }
    if (n < want && (l = longest(c, 0)) != 0) {
        e->op = E_IN;
        e->lane = (uint8_t)l;
        return;
    }
    if (n > want && (l = longest(c, 1)) != 0 && (nerve <= 0.0f || (bare && l != KL_LOW) || over_floor(c, l, &i) >= OC_THIN)) {
        e->op = E_OUT;
        e->lane = (uint8_t)l;
        return;
    }
    /* enough is in. One for another, on the same one, is a splice: it changes and there is no more of it than there was */
    if (n > 1 && c->did.op != E_SWAP && roll(c, 13u) < 0.6f * nerve && (l = longest(c, 1)) != 0 && (i = longest(c, 0)) != 0) {
        e->op = E_SWAP;
        e->lane = (uint8_t)l;
        e->arg = (int16_t)i;
        return;
    }
    /* or something about one of them. Never the lane it has just been at */
    for (i = 0; i < 12; i++) {
        l = 1 + (int)(roll(c, 80u + (uint32_t)i) * 4.99f);
        if ((c->st.in >> l & 1u) && !c->lane[l].hand && l != c->did.lane && (uint32_t)l != c->anchor)
            break;
    }
    if (i == 12) {
        if (!(l = longest(c, 1)))
            return;
    }
    for (i = 0; i < E_NKIND; i++)
        w[i] = 0.0f;
    i = OC_ID(l, 0);
    held = is_long(K_CUT[oc_cut_of(c, l)].voice);
    w[E_TRIM] = thinned(c, l) < 60 && !held && density(c, l, loop_of(c, l), 0.01f * (float)thinned(c, l)) > 3.5f ? 1.2f : 0.0f;
    w[E_BACK] = thinned(c, l) > 0 || c->st.v[i + L_EVERY] > 2 ? 1.2f : 0.0f;
    w[E_SOUND] = 1.4f * nerve;
    w[E_PHRASE] = 1.5f * nerve;
    w[E_TURN] = held ? 0.0f : 0.8f * nerve;
    w[E_TIE] = c->st.v[i + L_TIE] == T_FREE && !held ? 1.1f * nerve : 0.0f;
    w[E_UNTIE] = c->st.v[i + L_TIE] != T_FREE ? 1.3f : 0.0f;
    w[E_SHORT] = !loop_of(c, l) && !held ? 0.8f * nerve : 0.0f;
    w[E_LONG] = loop_of(c, l) ? 1.2f : 0.0f;
    w[E_HEAD] = nerve > 0.3f ? 0.35f * nerve : 0.0f;
    if (less(c)) {                       /* what changes is mostly who plays. Everything a little trimmed is everything a little dull */
        w[E_TRIM] *= 0.4f;
        w[E_SHORT] *= 0.4f;
        w[E_TIE] *= 0.5f;
        w[E_SOUND] *= 0.6f;
        w[E_PHRASE] *= 0.7f;
    }
    w[c->did.op] *= 0.25f;
    for (i = 0; i < E_NKIND; i++)
        sum += w[i];
    x = roll(c, 3u) * sum;
    t = 0.0f;
    for (i = 0; i < E_NKIND; i++) {
        t += w[i];
        if (w[i] > 0.0f && x < t)
            break;
    }
    if (i == E_NKIND)
        return;
    e->op = (uint8_t)i;
    e->lane = (uint8_t)l;
    switch (i) {
    case E_TRIM: e->arg = (int16_t)(30 + (int)(45.0f * roll(c, 4u))); break;
    case E_SOUND: e->arg = (int16_t)another(c, l, L_CUT); break;
    case E_PHRASE: e->arg = (int16_t)another(c, l, L_PHRASE); break;
    case E_TURN: e->arg = (int16_t)((c->st.v[OC_ID(l, L_TURN)] + 1 + (int)(14.0f * roll(c, 5u))) & 15); break;
    case E_SHORT: {
        static const uint8_t LOOP[6] = { 3, 5, 6, 7, 11, 12 };
        for (i = 0; i < 6; i++) {        /* one that has something in it */
            e->arg = LOOP[((int)(5.99f * roll(c, 6u)) + i) % 6];
            if (density(c, l, e->arg, 0.01f * (float)thinned(c, l)) > 1.0f)
                break;
        }
        if (i == 6)
            e->op = E_NONE;
        break;
    }
    case E_TIE: {
        int to = (int)(roll(c, 7u) * 5.99f);
        for (i = 0; i < 6 && (to == l || !(c->st.in >> to & 1u) || c->st.v[OC_ID(to, L_TIE)] != T_FREE); i++)
            to = (to + 1) % OC_LANES;
        /* over the floor the gaps are what is worth having; a tie to one that is out is none */
        e->arg = (int16_t)(to * 4 + (to == 0 ? T_GAPS : 1 + (int)(2.99f * roll(c, 8u))));
        if (i == 6)
            e->op = E_NONE;
        break;
    }
    case E_HEAD: e->arg = (int16_t)((c->st.v[G_HEAD] + 1 + (int)(2.99f * roll(c, 9u))) & 3); break;
    default: break;
    }
}

/* and where there is to be less, what comes takes the place of what sits there; at the top, that of the one that has been in longest */
static void plan(sk_core *c)
{
    oc_edit *e = &c->will;
    int to, but, l;
    plan_any(c);
    if (!less(c) || (e->op != E_IN && e->op != E_SWAP))
        return;
    to = e->op == E_IN ? e->lane : e->arg;
    but = beside(to);
    if (but && (c->st.in >> but & 1u)) {
        if (c->lane[but].hand) {         /* a hand wants that one there */
            e->op = E_NONE;
            return;
        }
        l = but;
    } else if (e->op == E_IN && !c->gr && lanes_in(c) >= c->st.v[G_MOST]) {
        if (!(l = longest(c, 1)) && to != KL_LOW)
            e->op = E_NONE;
        if (!l)
            return;
    } else
        return;
    e->op = E_SWAP;
    e->lane = (uint8_t)l;
    e->arg = (int16_t)to;
}

/* nobody hears a lane change while it is out: it may come back another */
static void bring(sk_core *c, int l, float bars)
{
    float nerve = 0.01f * (float)c->st.v[G_NERVE];
    int b = OC_ID(l, 0), i;
    if (c->gr == GR_DOWN && l <= KL_DUST) {
        for (i = L_CUT; i <= L_PHRASE; i++)
            if ((c->gr_hand || nerve > 0.0f) && !gr_fits(c, l, i))
                set(c, b + i, gr_pick(c, l, i), 0.0f);
        set(c, b + L_HITS, 0, 0.0f);
        enter(c, l, 1, bars);
        return;
    }
    if (less(c)) {                       /* it has been away: it comes back whole, and mostly as itself */
        nerve *= 0.6f;
        set(c, b + L_HITS, 0, 0.0f);
        set(c, b + L_LOOP, OC_WHOLE, 0.0f);
    }
    if (roll(c, 11u) < 0.75f * nerve)
        set(c, b + L_CUT, another(c, l, L_CUT), 0.0f);
    if (roll(c, 12u) < 0.75f * nerve)
        set(c, b + L_PHRASE, another(c, l, L_PHRASE), 0.0f);
    if (thinned(c, l) > 50 || density(c, l, loop_of(c, l), 0.01f * (float)thinned(c, l)) < 2.0f)
        set(c, b + L_HITS, 0, 0.0f);
    if (density(c, l, loop_of(c, l), 0.0f) < 1.0f)
        set(c, b + L_LOOP, OC_WHOLE, 0.0f);
    enter(c, l, 1, bars);
}

static void edit(sk_core *c)
{
    static const uint8_t GAP[8] = { 2, 4, 4, 4, 4, 6, 2, 8 };   /* quarters of HOW OFTEN: a hand is not a clock */
    oc_edit e = { 0, 0, 0 };
    float bars = (float)c->st.v[G_FADE];
    int l, b;
    e.op = c->will.op;
    e.lane = c->will.lane;
    e.arg = c->will.arg;
    if (e.op != E_NONE) {
        remember(c);
        l = e.lane;
        b = OC_ID(l, 0);
        switch (e.op) {
        case E_OUT: enter(c, l, 0, bars); if (c->gr == GR_DOWN) c->gr_went |= 1u << l; break;   /* (a hand may have added it since) */
        case E_IN: bring(c, l, bars); c->gr_went &= ~(1u << l); break;   /* (only now: a plan may yet be dropped) */
        case E_SWAP: enter(c, l, 0, 1.0f); bring(c, e.arg, 1.0f); break;   /* (the seam is short) */
        case E_TRIM: set(c, b + L_HITS, -e.arg, bars); break;
        case E_BACK: set(c, b + L_HITS, 0, bars); if (c->st.v[b + L_EVERY] > 2) set(c, b + L_EVERY, 1, bars); break;
        case E_SOUND: set(c, b + L_CUT, e.arg, bars + 1.0f); break;
        case E_PHRASE: set(c, b + L_PHRASE, e.arg, bars); break;
        case E_TIE: set(c, b + L_TO, e.arg >> 2, bars); set(c, b + L_TIE, e.arg & 3, bars); break;
        case E_UNTIE: set(c, b + L_TIE, T_FREE, bars); break;
        case E_TURN: set(c, b + L_TURN, e.arg > 7 ? e.arg - 16 : e.arg, bars); break;
        case E_SHORT: set(c, b + L_LOOP, e.arg, bars); break;
        case E_LONG: set(c, b + L_LOOP, OC_WHOLE, bars); break;
        case E_HEAD: set(c, G_HEAD, e.arg, bars); break;
        default: break;
        }
        c->did.op = e.op;
        c->did.lane = e.lane;
        c->did.arg = e.arg;
        c->did_n++;
        c->cuts = 1.0f;
    }
    c->ed_bar = (c->g16 >> 4) + ((uint32_t)c->st.v[G_OFTEN] * GAP[(int)(7.99f * roll(c, 14u))] + 3u) / 4u;
    if ((e.op == E_IN || e.op == E_SWAP) && lanes_in(c) >= 3)   /* now that it is together: twice as long, to be in it */
        c->ed_bar += (uint32_t)c->st.v[G_OFTEN];
    if (less(c) && (e.op == E_IN || e.op == E_OUT || e.op == E_SWAP))   /* somebody came or went: time to notice */
        c->ed_bar += (uint32_t)c->st.v[G_OFTEN];
    plan(c);
    if (c->gr)
        c->ed_bar = (c->g16 >> 4) + (c->gr == GR_DOWN ? 2u : c->gr == GR_UP ? 4u : 7u + (uint32_t)(5.0f * roll(c, 16u)));
}

/* a hand on the editor's own dials is not kept waiting: too many lanes, or too few, and it is put right now */
static void told(sk_core *c, int id)
{
    int16_t *v = c->st.v;
    int l, n = lanes_in(c);
    c->will.op = E_NONE;                 /* (a new plan) */
    c->ed_bar = (c->g16 >> 4) + (uint32_t)v[G_OFTEN];
    if (id == G_MOST && v[G_LEAST] > v[G_MOST])
        v[G_LEAST] = v[G_MOST];
    if (id == G_LEAST && v[G_MOST] < v[G_LEAST])
        v[G_MOST] = v[G_LEAST];
    if (id == G_FULL && v[id])
        v[G_MOST] = v[G_MOST] == 3 ? 4 : v[G_MOST];
    else if (id == G_FULL && !c->st.home) {
        v[G_MOST] = v[G_MOST] > 3 ? 3 : v[G_MOST];
        for (l = KL_AIR; l > KL_LOW; l--)   /* of two in one place the later one goes, now, so that the dial is heard */
            if ((c->st.in >> l & 1u) && (c->st.in >> beside(l) & 1u))
                enter(c, l, 0, 0.0f);
        n = lanes_in(c);
    }
    for (; n > v[G_MOST]; n--) {
        if (!(l = longest(c, 1)))
            for (l = OC_LANES - 1; !(c->st.in >> l & 1u); l--)
                ;
        enter(c, l, 0, 0.0f);
    }
    for (; n < v[G_LEAST]; n++) {
        if (!(l = longest(c, 0)))
            for (l = 1; c->st.in >> l & 1u; l++)
                ;
        enter(c, l, 1, 0.0f);
    }
}

static void on_step(sk_core *c, float off)
{
    uint32_t n = c->g16;
    int l;
    if (!(n & 15u) && (n >> 4) >= c->gr_to && !c->gr_hand) {   /* time for it, if a hand is not busy with more; or it has been long enough */
        if (c->gr == GR_STAY)
            groove(c, GR_UP);
        else if (!c->gr && c->ed_on && lanes_in(c) > 2 && c->st.v[G_MOST] > 1 && c->st.v[G_LEAST] < 3 && c->st.v[G_CROWD] <= 0)
            groove(c, GR_DOWN);
    }
    if (!(n & 15u) && (c->ed_on || c->gr)) {
        if (c->will.op == E_NONE) {      /* a new plan: it is said for two bars before it is done */
            plan(c);
            if (c->ed_bar < (n >> 4) + 2u)
                c->ed_bar = (n >> 4) + 2u;
        }
        if ((n >> 4) >= c->ed_bar)
            edit(c);
    }
    if (c->ed_now && !(n & 3u)) {        /* a hand cannot wait: on the next beat */
        c->ed_now = 0;
        if (c->will.op == E_NONE)
            plan(c);
        edit(c);
    }
    if (!(n & 15u))
        crowd(c, 1.0f);
    for (l = 0; l < 4; l++)
        c->mhand[l] -= c->mhand[l] > 0;
    for (l = 0; l < 2; l++)              /* what CROWD and MELT do to the time: a hand's at once, a wander's only on a one */
        if (!(n & 15u) || !c->st.v[G_MOVE + l] || c->mhand[l] > 64 || (!l && c->st.v[G_MSHAPE] == D_KICK))
            c->beat[l] = !l && oc_grooves(c) && c->st.v[G_MOVE] ? 0.0f : c->mac[l];
    for (l = 0; l < OC_LANES; l++)
        lane_step(c, l, n, off);
    c->g16++;
}

/* ------------------------------------------------------------------ a tick --- */
static float wander(uint32_t shape, float at, uint32_t lane)   /* -1..1; at: laps */
{
    uint32_t lap = (uint32_t)at;
    float x = at - (float)lap, a, b;
    switch (shape) {
    case D_RAMP: return x < 0.9f ? x * (2.0f / 0.9f) - 1.0f : 1.0f - (x - 0.9f) * 20.0f;
    case D_STEPS: return 2.0f * k_hash((uint32_t)(at * 4.0f), lane, 91u) - 1.0f;
    case D_WALK:
        lap = (uint32_t)(at * 4.0f);
        x = at * 4.0f - (float)lap;
        a = 2.0f * k_hash(lap, lane, 92u) - 1.0f;
        b = 2.0f * k_hash(lap + 1u, lane, 92u) - 1.0f;
        return a + (b - a) * x * x * (3.0f - 2.0f * x);
    default: return p_sin((uint32_t)(x * 4294967040.0f));
    }
}

/* a wave that takes its time: from home to one side, home, the other side, and at each it stays a while */
static float poised(float at)
{
    float x = 4.0f * (at - (float)(uint32_t)at), f;
    uint32_t q = (uint32_t)x;
    f = p_clamp((x - (float)q - 0.55f) * (1.0f / 0.45f), 0.0f, 1.0f);
    f = f * f * (3.0f - 2.0f * f);
    return q == 0u ? f : q == 1u ? 1.0f - f : q == 2u ? -f : f - 1.0f;
}

/* where the big four stand now. A hand's turn is heard at once, a wander is as slow as it is */
static void macros(sk_core *c, float at)
{
    static const float OWN[4] = { 0.0f, 0.38f, 0.83f, 1.46f };   /* how much longer than the first each one's way is, all APART */
    const int16_t *g = c->st.v;
    float apart = 0.01f * (float)g[G_APART], x, w;
    int i;
    c->cuts = p_tidy(c->cuts * (1.0f - 3.0f * (float)K_TICK / (16.0f * c->step_n * (float)g[G_MBARS])));
    for (i = 0; i < 4; i++) {
        x = 0.01f * (float)g[i];
        if (g[G_MOVE + i]) {
            w = c->mhand[i] > 64 ? 0.0f : 1.0f - (float)c->mhand[i] * (1.0f / 64.0f);
            w *= 0.01f * (float)g[G_MOVE + i];
            switch (g[G_MSHAPE]) {
            case D_KICK: x += w * c->duck; break;
            case D_CUTS: x += w * c->cuts; break;
            default: {
                float lap = at / ((float)g[G_MBARS] * (1.0f + apart * OWN[i])) + 0.27f * apart * (float)i;
                x += w * (g[G_MSHAPE] == D_SINE ? poised(lap) : wander((uint32_t)g[G_MSHAPE], lap, 40u + (apart > 0.0f ? (uint32_t)i : 0u)));
                break;
            }
            }
        }
        x = p_clamp(x, -1.0f, 1.0f) - c->mac[i];
        c->mac[i] = k_abs(x) < 0.0005f ? c->mac[i] + x : c->mac[i] + 0.06f * x;
    }
}

/* the props of a lane's deck in hand, as they are now: where they were put, and how far one strays */
static void props(sk_core *c, int l, float at)
{
    oc_lane *q = &c->lane[l];
    oc_deck *d = &q->deck[q->on];
    const int16_t *v = &c->st.v[OC_ID(l, 0)];
    const k_voice *k = &K_VOICE[K_CUT[d->cut].voice];
    static const uint8_t LONG[KV_N] = { 4, KB_LENGTH, KR_LENGTH, KM_LENGTH, KU_LENGTH, KG_LENGTH, KP_LENGTH, KD_LENGTH, KT_RING, KZ_LENGTH, 7, KW_LENGTH, KS_LENGTH, KY_LENGTH };   /* which prop is how long it lasts */
    int i, w = v[L_DAT] - 1;
    if (q->wait_cut)
        return;
    q->drift = w >= 0 ? wander((uint32_t)v[L_DSHAPE], at / (float)v[L_DBARS] + 0.13f * (float)l, (uint32_t)l) : 0.0f;
    for (i = 0; i < K_PROPS; i++) {
        float x = (float)v[L_V + i], lo = (float)k->prop[i].lo, hi = (float)k->prop[i].hi;
        if (i == w && v[L_DEPTH]) {
            float by = 0.01f * (float)v[L_DEPTH] * q->drift;
            x = k->prop[i].unit[0] == 'H' || k->prop[i].unit[0] == 'M' ? x * p_exp2(2.5f * by) : x + 0.5f * by * (hi - lo);
            x = p_clamp(x, lo, hi);
        }
        if (c->mac[1] != 0.0f && i == LONG[K_CUT[d->cut].voice])   /* MELT: a quarter as long, or four times */
            x = p_clamp(x * p_exp2((l ? 2.0f : 1.1f) * c->mac[1]), lo, hi);
        d->v[i] += (x - d->v[i]) * (k->prop[i].unit[0] == 'S' || !k->prop[i].unit[0] ? 1.0f : 0.25f);
    }
    if (!l) {
        for (i = 0; i < X_N; i++)
            c->kick[q->on].x[i] += ((float)c->st.v[X_FIRST + i] - c->kick[q->on].x[i]) * 0.25f;
        kick_vals(d->v, c->kick[q->on].x, &c->kick[q->on].v);
    }
}

/* A click is on a note of the key, and no two next to each other are the same one: higher, lower, shorter, longer, in a figure of two
 * bars that is another after eight. (lf1m, 2026-12-23: "the clickity clacks could use like a little more variation"; the hiss "could
 * use tuned in some") */
static void clack(const sk_core *c, oc_deck *d, const k_env *e, const k_hit *h)
{
    static const int8_t STEP[8] = { 0, 0, 7, -5, 3, 12, -12, 0 };
    float v[K_PROPS], x, hz;
    uint32_t bar = (c->g16 ? c->g16 - 1u : 0u) >> 4, at = h->col + ((bar & 1u) << 4), fig = bar >> 3;
    int i;
    for (i = 0; i < K_PROPS; i++)
        v[i] = d->v[i];
    for (hz = note_hz(c, 0); hz * 1.4142f < v[KG_TONE]; hz *= 2.0f)   /* the key's own note next to where TONE is */
        ;
    v[KG_TONE] = p_clamp(hz * k_semis((float)STEP[(int)(7.99f * k_hash(at, fig, 31u))]), 200.0f, 12000.0f);
    x = k_hash(at, fig, 32u);
    v[KG_LENGTH] *= 0.55f + 1.3f * x * x;
    K_VOICE[KV_GRAIN].strike(&d->s, v, e, h);
}

static int deck_run(sk_core *c, int l, int k, k_env *e)   /* 0: it added nothing */
{
    oc_lane *q = &c->lane[l];
    oc_deck *d = &q->deck[k];
    const k_voice *vo = &K_VOICE[K_CUT[d->cut].voice];
    uint32_t pos = 0, i, to;
    k_hit h;
    int heard = 0;
    for (i = 0; i < K_TICK; i++)
        c->tl[i] = c->tr[i] = c->sr[i] = 0.0f;
    for (;;) {
        int first = -1, j;
        for (j = 0; j < OC_NDUE; j++)
            if (q->due[j].on && q->due[j].deck == k && q->due[j].wait < (int32_t)K_TICK && (first < 0 || q->due[j].wait < q->due[first].wait))
                first = j;
        to = first < 0 ? K_TICK : q->due[first].wait < (int32_t)pos ? pos : (uint32_t)q->due[first].wait;
        if (to > pos) {
            if (l) {                     /* (the voice listens at the same samples) */
                e->floor = c->fb + pos;
                e->wet = c->wet + pos;
            }
            heard |= vo->run == kv_hiss_run ? kv_hiss_in(&d->s, c->tl + pos, c->tr + pos, c->sr + pos, to - pos) :
                     l ? vo->run(&d->s, d->v, e, c->tl + pos, c->tr + pos, to - pos) : kx_run(&c->kick[k].k, &c->kick[k].v, c->tl + pos, to - pos, 0u);
        }
        pos = to;
        if (first < 0)
            break;
        h.vel = q->due[first].vel;
        h.hz = q->due[first].hz;
        h.len = q->due[first].len;
        h.col = q->due[first].col;
        h.slide = q->due[first].slide;
        h.accent = q->due[first].accent;
        h.n = q->n++;
        q->due[first].on = 0;
        if (!d->amp || q->wait_cut)
            continue;
        if (l == KL_DUST && K_CUT[d->cut].voice == KV_GRAIN)
            clack(c, d, e, &h);
        else if (!l)
            kx_strike(&c->kick[k].k, &c->kick[k].v, h.vel);
        else
            vo->strike(&d->s, d->v, e, &h);
        if (!l)
            c->duck = 1.0f;
    }
    if (!l)                              /* (it stands in the middle) */
        for (i = 0; i < K_TICK; i++)
            c->tr[i] = c->tl[i];
    return heard;
}

static void make(sk_core *c)
{
    static const float NORM[OC_LANES] = { 1.3f, 1.6f, 6.0f, 4.0f, 4.0f, 5.0f };
    const int16_t *g = c->st.v;
    uint32_t i;
    int l, k, need = 0, own_room;
    float at, x, a, w, lid, face, loud;
    k_env e;
    e.bar = 0;
    if (!c->stopped) {
        if (c->fresh) {
            c->fresh = 0;
            c->next = 0.0f;
        }
        while (c->next < (float)K_TICK) {
            on_step(c, c->next);
            c->next += c->step_n;
        }
        c->next -= (float)K_TICK;
    }
    at = ((float)c->g16 - c->next / c->step_n) * (1.0f / 16.0f);
    macros(c, at);
    c->lfo = p_sin((uint32_t)((at * (1.0f / 13.0f) - (float)(int)(at * (1.0f / 13.0f))) * 4294967040.0f));
    for (i = 0; i < K_TICK; i++)
        c->lb[i] = c->rb[i] = c->ein[i] = c->rin[i] = c->fb[i] = 0.0f;
    e.floor = e.wet = 0;
    for (l = 0; l < OC_LANES; l++) {
        oc_lane *q = &c->lane[l];
        const int16_t *v = &c->st.v[OC_ID(l, 0)];
        float gain, se = 0.006f * (float)v[L_SEND], ro = 0.004f * (float)v[L_ROOM], top = 0.0f, push = 0.01f * (float)v[L_PUSH], less, g0;
        if (q->wait_cut) {               /* the deck it is to go on is run out first, in 3 ms */
            oc_deck *d = &q->deck[q->on ^ 1u];
            d->amp = d->amp > 0.26f ? d->amp - 0.25f : 0.0f;
            if (d->amp <= 0.0f)
                lay(c, l);
        }
        props(c, l, at);
        e.open = 1.0f + 0.03f * (float)v[L_OPENS] * (v[L_TO] == l ? 0.0f : c->lane[v[L_TO]].lev);
        e.bright = c->lfo;
        less = l && c->mac[0] < 0.0f ? 1.0f + 0.4f * c->mac[0] : 1.0f;
        if (c->mac[3] > 0.0f)            /* what is far off is not loud */
            less *= 1.0f - (l ? 0.55f : 0.30f) * c->mac[3];
        else if (l && !g[G_FULL] && !c->st.home)   /* with few of them there is little room to take away: what is close comes forward */
            less *= 1.0f - 0.8f * c->mac[3];
        x = q->here;
        gain = 0.01f * (float)v[L_LEVEL] * less * p_sqrt(x);
        if ((c->mv & MV_ONLY) && l && l != c->solo)
            gain = 0.0f;
        if (!l && g[X_DIRT] > 0)         /* what is driven is louder: up to 3.6 dB back */
            gain *= k_gain(-0.036f * (float)g[X_DIRT]);
        for (k = 0; k < 2; k++) {
            oc_deck *d = &q->deck[k];
            if (d->g <= 0.0f)
                continue;
            need |= l == KL_LOW && K_CUT[d->cut].voice == KV_RUMBLE;
            if (!deck_run(c, l, k, &e))
                continue;                /* (most decks, most of the time) */
            own_room = K_CUT[d->cut].voice == KV_HISS;   /* it says itself how much of it goes to the room */
            /* its level: a straight line over the tick */
            g0 = d->g * d->amp * q->gain * (1.0f - push * c->duck);
            w = d->g * d->amp * (q->gain + (gain - q->gain) * ((float)K_TICK / 256.0f)) * (1.0f - push * c->duck * 0.9949f);
            w = (w - g0) * (1.0f / (float)K_TICK);
            for (i = 0; i < K_TICK; i++) {
                float y = g0 + w * (float)i, m;
                float yl = c->tl[i] * y, yr = c->tr[i] * y;
                m = 0.5f * (yl + yr);
                x = k_abs(m);
                top = x > top ? x : top;
                c->ein[i] += se * m;
                c->rin[i] += ro * (own_room ? y * c->sr[i] : m);
                if (l) {
                    c->lb[i] += yl;
                    c->rb[i] += yr;
                } else
                    c->fb[i] += m;
            }
        }
        q->gain += (gain - q->gain) * ((float)K_TICK / 256.0f);
        for (i = 0; i < OC_NDUE; i++)
            if (q->due[i].on)
                q->due[i].wait -= (int32_t)K_TICK;
        top = p_clamp(top * NORM[l], 0.0f, 1.3f);
        q->lev = top > q->lev ? top : p_tidy(q->lev * 0.985f);
        q->heard = p_tidy(q->heard + (q->lev - q->heard) * 0.00018f);   /* 4 s */
        for (i = 0; i < 16u; i++)
            q->glow[i] = p_tidy(q->glow[i] * 0.988f);
        if (q->lev > q->glow[q->col & 15u])
            q->glow[q->col & 15u] = q->lev;
        if (!l) {                        /* the floor is made: the low room can have it before the low lane wants it */
            if (c->wet_on > 0.0f)
                k_lowroom_run(&c->low, c->fb, c->wet);
            else
                for (i = 0; i < K_TICK; i++)
                    c->wet[i] = 0.0f;
        }
    }
    /* the rumble: one, whether the groove wants it or the kick's own RUMBLE. The groove's is a bar's fade in eight, out in eight. None
     * under a LOW that is a rumble itself */
    k = !oc_low_rumbles(c);
    c->rum += 0.02f * ((k ? 0.01f * (float)g[X_RUMBLE] : 0.0f) - c->rum);
    c->rum = p_tidy(c->rum);
    x = k && oc_grooves(c) ? 1.0f : 0.0f;
    a = (float)K_TICK / (128.0f * c->step_n);
    c->bed = x > c->bed ? (c->bed + a > x ? x : c->bed + a) : (c->bed - a < x ? x : c->bed - a);
    if (c->bed > 0.0f || c->rum > 1e-4f) {
        float bed = OC_BED * c->bed, own_ = OC_RUM * c->rum, to;
        for (i = 0; i < K_PROPS; i++) {  /* THUMP's as soon as the dial is up, the bed's as long as it is not */
            to = c->rum > 1e-4f ? i == KU_TONE ? (float)g[X_RTONE] : i == KU_GRIT ? (float)g[X_RGRIT] : i == KU_BACK ? (float)g[X_RBACK] : (float)RUM[i] : (float)BED[i];
            c->bed_v[i] += (to - c->bed_v[i]) * (c->bed > 0.0f ? 0.02f : 1.0f);
        }
        bed = own_ > bed ? own_ : bed;
        for (i = 0; i < K_TICK; i++)
            c->tl[i] = c->tr[i] = 0.0f;
        c->bed_s.a = 1.0f;
        c->bed_s.left = c->stopped ? 0.0f : 1e6f;
        if (c->duck >= 1.0f)
            c->bed_s.down = 1.0f;
        e.floor = c->fb;
        e.wet = c->wet;
        e.open = 1.0f;
        kv_rumble_run(&c->bed_s, c->bed_v, &e, c->tl, c->tr, K_TICK);
        for (i = 0; i < K_TICK; i++) {
            c->lb[i] += bed * c->tl[i];
            c->rb[i] += bed * c->tr[i];
        }
    }
    c->wet_on = need || g[X_RUMBLE] || c->rum > 1e-4f ? 1.0f : 0.0f;
    c->duck = p_tidy(c->duck * 0.9949f); /* 140 ms */

    /* the space, the lid, the floor back in, the glue */
    w = c->mac[3];
    if (w > 0.0f)                        /* FAR: the floor goes down the hall as well */
        for (i = 0; i < K_TICK; i++)
            c->rin[i] += 0.35f * w * c->fb[i];
    w = w < 0.0f ? 1.0f + w : 1.0f + 3.0f * w;
    c->eout += (0.011f * (float)g[G_ECHO] * w - c->eout) * 0.02f;
    c->rout += (0.0045f * (float)g[G_ROOM] * w - c->rout) * 0.02f;
    k_space_run(&c->sp, c->ein, c->rin, c->lb, c->rb, c->eout, c->rout, K_TICK);
    c->under += ((c->mv & MV_UNDER ? 1.0f : 0.0f) - c->under) * 0.012f;
    x = c->mac[2] - c->floor_by;         /* SINK, and the floor in its measure: it loses its boom, or its edge */
    c->floor_by = k_abs(x) < 0.0005f ? c->mac[2] : c->floor_by + 0.1f * x;
    if (c->floor_by != 0.0f) {
        x = c->floor_by;
        p_svf_set(&c->floor_k, x < 0.0f ? 15.0f * p_exp2(-2.6f * x) : 9000.0f * p_exp2(-6.2f * x), 0.75f);
        for (i = 0; i < K_TICK; i++) {
            p_svf_out o = p_svf_run(&c->floor_f, &c->floor_k, c->fb[i]);
            float m = k_abs(x) < 0.08f ? 12.5f * k_abs(x) : 1.0f;
            c->fb[i] += m * ((x < 0.0f ? o.hp : o.lp) - c->fb[i]);
        }
    }
    x = 0.01f * (float)g[G_FILT] + c->mac[2];
    x = x < 0.0f ? (x < -1.0f ? 1.0f : -x) : 0.0f;
    c->thin_by += (x - c->thin_by) * 0.03f;
    if (c->thin_by > 0.002f) {           /* FILTER to the left: 20 Hz up to 2 kHz */
        p_svf_set(&c->thin_k, 20.0f * p_exp2(6.6f * c->thin_by), 0.8f);
        for (i = 0; i < K_TICK; i++) {
            c->lb[i] = p_svf_run(&c->thin[0], &c->thin_k, c->lb[i]).hp;
            c->rb[i] = p_svf_run(&c->thin[1], &c->thin_k, c->rb[i]).hp;
        }
    } else
        c->thin_by = x > 0.0f ? c->thin_by : 0.0f;
    lid = p_clamp(0.01f * (float)g[G_FILT] + c->mac[2] * (c->mac[2] > 0.0f ? 1.6f - 0.6f * c->mac[2] : 1.0f), 0.0f, 1.0f);
    face = c->mac[3] < 0.0f ? 1.0f - 1.2f * c->mac[3] : 1.0f;
    loud = face > 1.0f ? 1.45f / p_sqrt(face) : 1.45f;   /* (in your face, not twice as loud) */
    lid = lid + (0.92f - lid) * (lid < 0.92f ? c->under : 0.0f);
    x = 15000.0f * p_exp2(-6.4f * lid);
    c->lid_hz += (x - c->lid_hz) * 0.03f;
    p_svf_set(&c->lid_k, c->lid_hz, 0.75f);
    for (i = 0; i < K_TICK; i++) {
        float fl = c->fb[i] * (1.0f - 0.25f * c->under), yl, yr;
        yl = p_svf_run(&c->lid[0], &c->lid_k, c->lb[i]).lp + fl;
        yr = p_svf_run(&c->lid[1], &c->lid_k, c->rb[i]).lp + fl;
        x = k_abs(yl) > k_abs(yr) ? k_abs(yl) : k_abs(yr);
        c->env += (x - c->env) * (x > c->env ? 0.004f : 0.00012f);
        w = c->env > 0.45f ? p_sqrt(0.45f / c->env) : 1.0f;
        c->glue += (w - c->glue) * 0.002f;
        x = 0.1f * (float)g[G_DIRT] * face;
        yl = loud * p_dc_run(&c->dc[0], k_driven(x, yl * c->glue));
        yr = loud * p_dc_run(&c->dc[1], k_driven(x, yr * c->glue));
        a = k_abs(yl);
        if (a > 0.7f)
            yl = (yl < 0.0f ? -1.0f : 1.0f) * (0.7f + 0.27f * p_soft((a - 0.7f) * (1.0f / 0.27f)));
        a = k_abs(yr);
        if (a > 0.7f)
            yr = (yr < 0.0f ? -1.0f : 1.0f) * (0.7f + 0.27f * p_soft((a - 0.7f) * (1.0f / 0.27f)));
        c->ml[i] = yl;
        c->mr[i] = yr;
    }
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (c->pos >= K_TICK) {
            make(c);
            c->pos = 0;
        }
        lr[2u * i] = c->ml[c->pos];
        lr[2u * i + 1u] = c->mr[c->pos];
        c->pos++;
    }
}
