/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT's app. The mode is always on top, in its own colour, with the state it is in; modes.h has the machine.
 *   HOME, FROM HOME      the next mode (or hold SEL and turn SELECT).  SEL: how loud; again and again: where it has been, the keys
 *   PRESET, ALGO         the scene, and the take in it. On a page about one sound they are that page's: the kind, and the preset in it.
 *                        Hold SEL there and they are the scene's again
 *   SELECT               NOODLE: which sound.  The others: the next page
 *   HOME                 the mode's own screen; from there: the next mode
 *                        HOLD it: just the picture. In COFFEE TABLE SELECT changes it there for lf1m's own (shapes.h), scene by scene. Every knob and key still plays; HOME again, or a button with a page of its own, ends it
 *   EDIT ENV LFO SEQ     one sound's voice, envelope, LFO, pattern: NOODLE.  FX room and lid.  GLO time
 *   BLACK 1-6            a sound off and on; in NOODLE: that sound in hand.  7 all back.  8 off, 9 solo (the one in hand)
 *                        HOLD one, in any mode: SOLO, and again: all back. In NOODLE a tap on the one in hand does it too, and then
 *                        the solo goes along with whichever sound is taken in hand
 *   WHITE KEYS           what the mode says: lights() and white()
 *   REC                  NOODLE, PERFORMANCE: what your hands do to dials and held keys goes round (hands.h); again: it only plays. HOLD it: the last bars
 *                        you played, caught as a loop.  OCT- takes back.  OCT+ puts back, or the take as it came
 *   SEQ                  PERFORMANCE: the loop, open: a line for each thing you moved. SELECT picks one, the knobs and keys are about it. A dial that goes
 *                        round, just turned: SEQ opens its line, in any mode. NOODLE: the pattern, and SEQ again the loop
 *                        GENERATIVE, COFFEE TABLE: STAY, nothing changes by itself.  HOLD it: AGAIN, the last 8 bars go round.  OCT- BACK, to how
 *                        it was before this, further each time.  OCT+ the other way; gone back nowhere: the take as it came (stays.h)
 *   ARP throws.  SAVE keeps what you hear
 * Two contexts, as in sketches/common/sk_app.c: app_frame writes orders, app_render does them at its block's start.
 * The words, the dials' drawing and the order ring are sketches/quarters/app.c's. */
#include "app.h"
#include "fastmath.h"
#include "k_look.h"

#define SET_MAGIC 0x354E4554u            /* "TEN5" */

static sk_core core;                     /* the audio interrupt's; the main loop only reads it */
static float sk_mem[SK_MEM_FLOATS] PLAT_POOL;
static float sk_buf[2u * APP_BLOCK];
#define ORDERS 128u
static volatile struct { uint8_t what; int16_t a, b; } order[ORDERS];
static volatile uint32_t order_in, order_out;
static volatile int32_t shown_step = -1;
static volatile uint32_t out_sound, out_clips, out_bad, hush;
static float gain_now;
static uint32_t asked_at;
static uint8_t asked;                    /* the audio side has not answered yet: draw once more when it has */

/* the store: a take in as few bytes as it needs */
#define KEEPS 8
#define DRAWN 760
typedef struct {
    uint32_t add, off;
    int16_t v[K_PROPS], attack, hold, fade;
    uint8_t cut, phrase, floor, rate, depth, shape, to, level, turn, loop, trim, near, late, stuck;
} small_sound;
typedef struct { small_sound s[KL_N]; int16_t bpm; int8_t key, swing, room, echo, lid, ring, name, waits, big[4]; } small_take;
static struct {
    uint32_t magic;
    small_take hand, kept[KEEPS];
    int8_t p[P_REACT];
    uint8_t mode, keeps, next, owns, owns_env, owns_lfo, looks[2];   /* looks: a bit a scene, lf1m's own picture there (shapes.h) */
    struct { int16_t v[K_PROPS]; uint8_t cut, spare; } own[TN_OWN];
    tn_env env[TN_OWN];
    struct { uint8_t rate, depth, shape, spare; } lfo[TN_OWN];
    int8_t more[4];                      /* REACT, WANDER, LINGER, TWO MINDS: put at the end, so that what was kept before them is still read */
    int8_t jobs, spare[3];               /* and later still: JOBS, */
    int8_t sends[1 + KEEPS][KL_N][2];    /* and each sound's ECHO and ROOM: the take in hand's, then those of what was kept */
#ifdef TN_ROOMY
    uint8_t drawn[DRAWN];                /* and what is drawn on their steps, a bit after a bit: lines_in (the FM-1 has no room for them) */
#endif
} set;
#ifdef TN_ROOMY
#define SET_3 ((int)__builtin_offsetof(__typeof__(set), drawn))
#else
#define SET_3 ((int)sizeof set)
#endif
#define SET_2 ((int)__builtin_offsetof(__typeof__(set), jobs))   /* how long it was before those, and before that */
#define SET_1 ((int)__builtin_offsetof(__typeof__(set), more))
typedef char set_fits[sizeof set <= PLAT_STORE_MAX ? 1 : -1];
static tn_take kept[KEEPS];              /* and as the core reads them */

/* ------------------------------------------------------------------- pages --- */
enum { D_FIELD = 100, D_ROLE = 200 };    /* the picked sound's fields; its tone, push and length, whichever props they are */
enum { S_HOME, S_EDIT, S_ENV, S_LFO, S_SEQ, S_SEL, S_FX, S_GLO, NSECT };
static const char *const SECT[NSECT] = { "HOME", "EDIT", "ENV", "LFO", "SEQ", "SEL", "FX", "GLO" };
static const uint8_t SECT_BTN[NSECT] = { B_HOME, B_EDIT, B_ENV, B_LFO, B_SEQ, B_SEL, B_FX, B_GLO };
typedef struct { uint8_t sect; const char *name; int16_t k[4]; } page_t;   /* -1: no dial */
enum { PG_GEN, PG_TAB, PG_NOO, PG_PER, PG_VOICE, PG_VOICE2, PG_ENV, PG_LFO, PG_SEQ, PG_SEL, PG_SEL2, PG_MIX, PG_HAB, PG_HAB2, PG_FX, PG_GLO, PG_WAS, PG_KEYS, PG_LOOP, PG_FX2, NPAGE };
static const page_t PAGE[NPAGE] = {
    { S_HOME, "GENERATIVE", { P_LEAN, P_OFTEN, P_FULL, P_ROAM } },
    { S_HOME, "COFFEE TABLE", { P_BIG, P_BIG2, P_BIG3, P_BIG4 } },
    { S_HOME, "NOODLE", { D_ROLE + TO_TONE, D_ROLE + TO_PUSH, D_ROLE + TO_LENGTH, D_FIELD + F_LEVEL } },
    { S_HOME, "PERFORMANCE", { P_BIG, P_BIG2, P_BIG3, P_BIG4 } },
    { S_EDIT, "ITS VOICE", { D_FIELD, D_FIELD + 1, D_FIELD + 2, D_FIELD + 3 } },
    { S_EDIT, "ITS VOICE", { D_FIELD + 4, D_FIELD + 5, D_FIELD + 6, D_FIELD + 7 } },
    { S_ENV, "ITS ENVELOPE", { D_FIELD + F_ATTACK, D_FIELD + F_HOLD, D_FIELD + F_FADE, D_FIELD + F_FLOOR } },
    { S_LFO, "ITS LFO", { D_FIELD + F_RATE, D_FIELD + F_DEPTH, D_FIELD + F_SHAPE, D_FIELD + F_TO } },
    { S_SEQ, "ITS PATTERN", { D_FIELD + F_TURN, D_FIELD + F_LOOP, D_FIELD + F_TRIM, D_FIELD + F_LEVEL } },
    { S_SEL, "HOW LOUD", { P_LEVEL, P_LEVEL + 1, P_LEVEL + 2, P_LEVEL + 3 } },
    { S_SEL, "HOW LOUD", { P_LEVEL + 4, P_LEVEL + 5, -1, -1 } },
    { S_SEL, "THE MIXER", { P_SPACE, P_WEIGHT, P_DEPTH, P_JOBS } },
    { S_SEL, "HABITS", { P_WANDER, P_LINGER, P_REACT, D_FIELD + F_HABIT } },
    { S_SEL, "HABITS", { P_MINDS, P_LINGER, -1, -1 } },
    { S_FX, "ROOM AND LID", { P_ROOM, P_ECHO, P_LID, P_RING } },
    { S_GLO, "TIME", { P_TEMPO, P_KEY, P_SWING, -1 } },
    { S_HOME, "WHERE IT HAS BEEN", { -1, -1, -1, -1 } },
    { S_HOME, "THE KEYS", { -1, -1, -1, -1 } },
    { S_SEQ, "THE LOOP", { -1, -1, -1, -1 } },   /* (its knobs are its own: loop_turn) */
    { S_FX, "ITS ECHO AND ROOM", { D_FIELD + F_ECHO, D_FIELD + F_ROOM, -1, -1 } },   /* FX again: the picked sound's share of both */
};
static const char *const LANE[KL_N] = { "KICK", "LOW", "DUST", "VOICE", "METAL", "AIR" };
static const char *const LABEL[P_ALL] = { 0, 0, 0, 0, "LEAN", "OFTEN", "HOW MANY", "FROM", "SPACE", "WEIGHT", "DEPTH", 0, "WANDER", "LINGER", "TWO MINDS", "TEMPO", "KEY", "SWING", "ROOM", "ECHO", "LID", "RING",
                                          "KICK", "LOW", "DUST", "VOICE", "METAL", "AIR", "JOBS" };
static const char *const FLABEL[F_N - K_PROPS] = { "ATTACK", "HOLD", "DECAY", "SUSTAIN", "RATE", "DEPTH", "SHAPE", "MOVES", "LEVEL", "START", "LOOP", "THIN", "NEAR", "LATE", "NAME", "STUCK", "HABIT", "ECHO", "ROOM" };
static const char *const FSAY[F_N - K_PROPS] = {
    "HOW SLOWLY EACH HIT COMES IN", "HOW LONG IT STAYS FULL", "HOW LONG IT TAKES TO FALL TO SUSTAIN", "HOW LOUD IT STAYS AFTER DECAY.  100: NO DECAY",
    "HOW LONG ONE ROUND IS, ON THE CLOCK", "HOW FAR IT MOVES.  0: NOT AT ALL", "THE WAY IT MOVES", "WHAT IT MOVES: ANY OF ITS OWN DIALS",
    "HOW LOUD THIS SOUND IS", "WHERE IN ITS PATTERN IT STARTS", "GO ROUND AFTER THIS MANY 16THS", "LEAVES THE WEAK HITS OUT",
    "HOW CLOSE IT STANDS.  0: FAR DOWN THE LINE", "HOW FAR BEHIND THE CLOCK ITS HITS COME", "ITS VOWELS ARE ITS HITS", "GOES ROUND ON FEWER AND FEWER LETTERS", 0,
    "ITS OWN SHARE OF THE ECHO.  0: AS IT WAS MADE", "ITS OWN SHARE OF THE ROOM.  0: AS IT WAS MADE" };   /* (a habit says its own: TN_HABIT) */
static const char *const ROLE_LABEL[3] = { "TONE", "PUSH", "LENGTH" };
static const char *const SHAPE[SH_N] = { "SINE", "FALLS", "RISES", "STEPS", "WANDERS", "SQUARE", "FLOODS" };
static const char *const RATE[TN_RATES] = { "1/16", "1/8", "3/16", "1 BEAT", "3/8", "HALF", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "26 BARS", "34 BARS", "40 BARS", "56 BARS" };
static const char *const FROM[4] = { "THIS SCENE", "OTHER SCENES", "YOUR LOOPS", "ITS OWN LOOPS" };   /* (core.h: TN_HERE ..; SEL and a key turn each on and off) */
static const char *const SPEEDS[4] = { "1/4", "1/2", "1X", "2X" };
static const char *const NUM[8] = { "1", "2", "3", "4", "5", "6", "7", "8" };
static const char *const HELD_BY[HG_N] = { "KICK KEYS", "STUTTER", "LID DOWN", "WASH", "BONES", "THROW" };
static const tn_big *big(int i) { return &TN_BIG[core.hand.name / TN_TAKES][i]; }   /* a big dial, as the scene that plays has it */

#define X0 8
#define Y_NOTE 17
#define Y_PIC 34
#define H_PIC 114
#define Y_LINE (Y_PIC + H_PIC)
#define Y_DIAL 180
#define GROUND RGB(16, 15, 19)
#define PALE RGB(248, 242, 228)
#define SAND RGB(188, 180, 172)
#define RIM RGB(74, 68, 78)
#define FAINT RGB(32, 29, 36)
#define RED RGB(255, 74, 58)
#define WARN RGB(255, 168, 96)
static const uint8_t HUE[M_N][3] = { { 196, 214, 112 }, { 255, 176, 84 }, { 204, 178, 255 }, { 255, 118, 96 } };   /* moss, amber, lilac, coral */

static struct {
    int32_t page, turned, mode, state, held_by;
    uint32_t turned_at, note_at, drawn_at, spun_at, btn, keys, save_at;
    int save_page;                       /* the page SAVE was let go on, and the last order given before that */
    uint32_t save_order;
    uint8_t redraw, edge, saving, used, stay, beats;   /* used: SEL was held for something, so its letting go is not a tap */
    uint8_t bare;                        /* just the picture; the page it lies over is still ui.page, and the knobs are that one's */
    uint32_t named_at;                   /* when SELECT changed the picture: its name is on it a while */
    uint32_t rec_at;                     /* the same, REC's, where it is STAY and AGAIN */
    uint32_t home_at;                    /* when HOME went down; 0: up, or done */
    uint32_t black_at[6];                /* when each of the sounds' keys went down; 0: up, or done */
    uint32_t out_at;                     /* when a key put a sound out for now (GENERATIVE), 0: long ago; and which: again, and it is off */
    uint8_t out;
    uint8_t black_was[6];                /* what it was then: 1 in hand already, 2 alone already */
    int8_t held[16];                     /* what each white key has down in PERFORMANCE */
    char note[56];
    struct { int id, who, set, at, a, b; float lo, hi; } way[4];   /* the dials on this page: where each is now and how far it has been moved, 0..135 */
    uint32_t way_at, ways_at;
    int ways;
    int row;                             /* on THE LOOP: which of its lines SELECT is on, a layer + 1; 0: the loop itself */
    uint8_t said, full;                  /* what the looper answered last, and has been told */
} ui;
#ifndef TN_ROOMY
static hd_set loops_before PLAT_POOL;    /* one step back for the loops */
#endif

static int other_picture(void);
static int32_t since(uint32_t t) { return (int32_t)(plat_ms() - t); }
static int within(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

/* ------------------------------------------------------------------- audio --- */
static void ask(int what, int a, int b)  /* from the main loop */
{
    uint32_t i = order_in;
    if (i - order_out >= ORDERS)
        return;
    order[i % ORDERS].what = (uint8_t)what;
    order[i % ORDERS].a = (int16_t)a;
    order[i % ORDERS].b = (int16_t)b;
    order_in = i + 1u;
    asked_at = plat_ms();
    asked = 1;
}

static void pack(small_take *t, int8_t sends[KL_N][2], const tn_take *f)
{
    int i, l;
    for (l = 0; l < KL_N; l++) {
        small_sound *o = &t->s[l];
        const tn_sound *s = &f->s[l];
        sends[l][0] = (int8_t)s->echo; sends[l][1] = (int8_t)s->room;
        for (i = 0; i < K_PROPS; i++)
            o->v[i] = s->v[i];
        o->add = s->add; o->off = s->off;
        o->attack = s->env.attack; o->hold = s->env.hold; o->fade = s->env.fade; o->floor = (uint8_t)s->env.floor;
        o->cut = (uint8_t)s->cut; o->phrase = (uint8_t)s->phrase;
        o->rate = (uint8_t)s->lfo.rate; o->depth = (uint8_t)s->lfo.depth; o->shape = (uint8_t)s->lfo.shape; o->to = (uint8_t)s->lfo.to;
        o->level = (uint8_t)s->level; o->turn = (uint8_t)s->turn; o->loop = (uint8_t)s->loop; o->trim = (uint8_t)(s->trim < 0 ? 100 + (3 - s->trim) / 4 : s->trim);   /* (101 on: under 0, in fours) */
        o->near = (uint8_t)s->near; o->late = (uint8_t)s->late; o->stuck = (uint8_t)(s->stuck | s->habit << 4);   /* (no habit in what was kept before there were any) */
    }
    t->bpm = f->bpm; t->key = (int8_t)f->key; t->swing = (int8_t)f->swing; t->room = (int8_t)f->room; t->echo = (int8_t)f->echo;
    t->lid = (int8_t)f->lid; t->ring = (int8_t)f->ring; t->name = (int8_t)f->name; t->waits = (int8_t)f->waits;
    for (i = 0; i < 4; i++)
        t->big[i] = (int8_t)f->big[i];
}

static void unpack(tn_take *f, const small_take *t, int8_t sends[KL_N][2])
{
    int i, l;
    for (l = 0; l < KL_N; l++) {
        const small_sound *o = &t->s[l];
        tn_sound *s = &f->s[l];
        s->echo = (int16_t)within(sends[l][0], -100, 100); s->room = (int16_t)within(sends[l][1], -100, 100);
        for (i = 0; i < K_PROPS; i++)
            s->v[i] = o->v[i];
        s->add = o->add; s->off = o->off;
        s->env.attack = o->attack; s->env.hold = o->hold; s->env.fade = o->fade; s->env.floor = o->floor;
        s->cut = (int16_t)within(o->cut, 0, K_CUTS - 1); s->phrase = (int16_t)within(o->phrase, 0, K_PHRASES - 1);
        s->lfo.rate = (int16_t)within(o->rate, 0, TN_RATES - 1); s->lfo.depth = o->depth;
        s->lfo.shape = (int16_t)within(o->shape, 0, SH_N - 1); s->lfo.to = (int16_t)within(o->to, 0, TO_N + K_PROPS - 1);
        s->level = o->level; s->turn = o->turn; s->loop = o->loop; s->trim = (int16_t)(o->trim > 100 ? 4 * (100 - o->trim) : o->trim);
        s->near = (int16_t)within(o->near, 0, 100); s->late = (int16_t)within(o->late, 0, 100); s->stuck = (int16_t)within(o->stuck & 15, 0, 6);
        s->habit = (int16_t)within(o->stuck >> 4, 0, TN_HABITS - 1);
    }
    f->bpm = (int16_t)within(t->bpm, 70, 150); f->key = t->key; f->swing = t->swing; f->room = t->room; f->echo = t->echo;
    f->lid = t->lid; f->ring = t->ring; f->name = (int16_t)within(t->name, 0, TN_SCENES * TN_TAKES - 1); f->waits = t->waits & 62;
    for (i = 0; i < 4; i++)
        f->big[i] = (int16_t)within(t->big[i], 0, 100);
}

#ifdef TN_ROOMY
/* What a hand has drawn, of the sounds that have any: which one (its take * KL_N + its place, + 1; 0: no more), the two rows' own lengths, how many steps
 * follow, 6 bits each; and a step in 14: how hard, how high + 24, slid into. The take in hand's always fit (6 * 59 bytes); then the kept ones', the last
 * that was kept first, for as long as there is room: a bar drawn on takes 31 bytes, so two sounds in every one of them do */
static uint32_t drawn_at;
static void bits_in(uint32_t v, int n) { for (; n--; drawn_at++, v >>= 1) set.drawn[drawn_at >> 3] = (uint8_t)(set.drawn[drawn_at >> 3] | (v & 1u) << (drawn_at & 7u)); }
static uint32_t bits_out(int n) { uint32_t v = 0; int i; for (i = 0; i < n && drawn_at < 8u * DRAWN; i++, drawn_at++) v |= (uint32_t)(set.drawn[drawn_at >> 3] >> (drawn_at & 7u) & 1u) << i; return v; }
static void lines_of(int at, const tn_take *f)
{
    int l, i, n;
    for (l = 0; l < KL_N; l++) {
        const k_line *d = &f->s[l].line;
        for (n = 32; n && !d->pitch[n - 1] && !d->hit[n - 1] && !(d->slide >> (n - 1) & 1u); n--) { }
        if (!n && !d->pitch_n && !d->hit_n) continue;
        if (drawn_at + 24u + 14u * (uint32_t)n > 8u * DRAWN) continue;
        bits_in((uint32_t)(at * KL_N + l + 1), 6); bits_in(d->pitch_n, 6); bits_in(d->hit_n, 6); bits_in((uint32_t)n, 6);
        for (i = 0; i < n; i++) { bits_in((uint32_t)d->hit[i], 7); bits_in((uint32_t)(d->pitch[i] + 24), 6); bits_in(d->slide >> i & 1u, 1); }
    }
}
static void lines_in(void)
{
    int i;
    sk_zero(set.drawn, sizeof set.drawn);
    drawn_at = 0;
    lines_of(0, &core.hand);
    for (i = 0; i < set.keeps; i++) {    /* (set.next is the one kept longest ago, once all are full) */
        const int k = ((set.keeps < KEEPS ? set.keeps : set.next) - 1 - i + 2 * KEEPS) % KEEPS;
        lines_of(1 + k, &kept[k]);
    }
}
static void lines_out(void)
{
    uint32_t at;
    int k, j;
    for (k = 0; k < KEEPS; k++) for (j = 0; j < KL_N; j++) sk_zero(&kept[k].s[j].line, sizeof(k_line));
    for (j = 0; j < KL_N; j++) sk_zero(&core.hand.s[j].line, sizeof(k_line));   /* (a take that has rows of its own was kept without them) */
    drawn_at = 0;
    while ((at = bits_out(6)) && at <= (1u + KEEPS) * KL_N) {
        const int t = (int)(at - 1u) / KL_N, l = (int)(at - 1u) % KL_N;
        k_line d = { { 0 }, { 0 }, 0, 0, 0, { 0, 0 } };
        int i, n;
        d.pitch_n = (uint8_t)bits_out(6); d.hit_n = (uint8_t)bits_out(6); n = within((int)bits_out(6), 0, 32);
        for (i = 0; i < n; i++) { d.hit[i] = (int8_t)bits_out(7); d.pitch[i] = (int8_t)((int)bits_out(6) - 24); d.slide |= bits_out(1) << i; }
        tn_line_held(&d);
        if (!t) core.hand.s[l].line = d;
        else if (t <= set.keeps) kept[t - 1].s[l].line = d;
    }
}
#else
#define lines_in() ((void)0)
#define lines_out() ((void)0)
#endif

static void owns_in(void)                /* a person's presets, from the store's form to the core's */
{
    int i, k;
    for (i = 0; i < TN_OWN; i++) {
        core.own[i].cut = (int16_t)within(set.own[i].cut, 0, K_CUTS - 1);
        for (k = 0; k < K_PROPS; k++)
            core.own[i].v[k] = set.own[i].v[k];
        core.own_env[i].attack = set.env[i].attack; core.own_env[i].hold = set.env[i].hold;
        core.own_env[i].fade = set.env[i].fade; core.own_env[i].floor = set.env[i].floor;
        core.own_lfo[i].rate = (int16_t)within(set.lfo[i].rate, 0, TN_RATES - 1); core.own_lfo[i].depth = set.lfo[i].depth;
        core.own_lfo[i].shape = (int16_t)within(set.lfo[i].shape, 0, SH_N - 1);
    }
    core.owns = (uint8_t)within(set.owns, 0, TN_OWN); core.owns_env = (uint8_t)within(set.owns_env, 0, TN_OWN); core.owns_lfo = (uint8_t)within(set.owns_lfo, 0, TN_OWN);
}

void app_init(void)
{
    const int size = plat_store_size(OBJ_SETTINGS), old = size == SET_1, older = old || size == SET_2;
    int i, ok = (older || size == SET_3 || size == (int)sizeof set) && plat_store_load(OBJ_SETTINGS, &set, (uint32_t)size) == size && set.magic == SET_MAGIC;
    sk_init(&core, 1u, sk_mem);
#ifndef TN_ROOMY
    core.hands.undo = &loops_before;
#endif
    if (!ok) {
        sk_zero(&set, sizeof set);
        return;
    }
    owns_in();
    set.keeps = (uint8_t)within(set.keeps, 0, KEEPS);
    for (i = 0; i < set.keeps; i++) {
        unpack(&kept[i], &set.kept[i], set.sends[1 + i]);
        core.kept[kept[i].name] = &kept[i];
    }
    for (i = 0; i < P_TEMPO; i++)
        core.p[i] = (int16_t)within(i == P_ROAM ? tn_from_kept(set.p[i]) : i < P_REACT ? set.p[i] : old ? SK_PAR[i].def : set.more[i - P_REACT], SK_PAR[i].lo, SK_PAR[i].hi);
    for (i = 0; i < 4; i++)
        core.dial[i] = (float)core.p[i];
    core.p[P_JOBS] = (int16_t)(older ? SK_PAR[P_JOBS].def : within(set.jobs, 0, 100));
    unpack(&core.hand, &set.hand, set.sends[0]);
    lines_out();
    tn_do(&core, O_CALM, 0, 0);         /* who plays and who waits, as it was kept */
    core.b.bpm = (float)core.hand.bpm;
    core.snap = 63u;
    core.state = (uint8_t)tn_next(core.state, EV_GEN + within(set.mode, 0, M_N - 1));   /* (there from the start) */
}

static int save(void)
{
    int i;
    set.magic = SET_MAGIC;
    pack(&set.hand, set.sends[0], &core.hand);
    lines_in();
    set.jobs = (int8_t)core.p[P_JOBS];
    for (i = 0; i < P_TEMPO; i++)
        *(i < P_REACT ? &set.p[i] : &set.more[i - P_REACT]) = (int8_t)(core.p[i] | (i == P_ROAM ? TN_FROM_KEPT : 0));
    set.mode = tn_mode(&core);
    return plat_store_save(OBJ_SETTINGS, &set, sizeof set) >= 0;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, done = 0;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;   /* MASTER: full scale is 2^23 */
    while (order_out != order_in) {
        i = order_out % ORDERS;
        tn_do(&core, order[i].what, order[i].a, order[i].b);
        order_out++;
    }
    while (done < n) {
        uint32_t m = n - done > APP_BLOCK ? APP_BLOCK : n - done;
        sk_render(&core, sk_buf, m);
        for (i = 0; i < 2u * m; i++) {
            float x = sk_buf[i];
            if (!(i & 1u))
                gain_now += (gain - gain_now) * 0.004f;
            if (!(x - x == 0.0f)) {      /* NaN or infinity: silence, never an undefined cast */
                out_bad++;
                x = 0.0f;
            }
            if (hush)
                x = 0.0f;
            if (x > 0.001f || x < -0.001f)
                out_sound = 1;
            if (x >= 1.0f || x <= -1.0f)
                out_clips++;
            x = x > 1.0f ? 1.0f : x < -1.0f ? -1.0f : x;
            lr[2u * done + i] = (int32_t)(x * gain_now);
        }
        done += m;
    }
    shown_step = sk_step(&core);
}

void app_panic(void) { hush = 1; }

/* ------------------------------------------------------------------- words --- */
static char *put_s(char *b, const char *s)
{
    while (*s)
        *b++ = *s++;
    *b = 0;
    return b;
}

static char *put_n(char *b, int32_t v, int dec)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do {
        t[n++] = (char)('0' + u % 10u);
        u /= 10u;
        if (n == dec)
            t[n++] = '.';
    } while ((u || (dec && n < dec + 2)) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
    return b;
}

void app_say(const char *a, const char *b)   /* to a screen reader only */
{
    char t[80];
    uint32_t i = 0, j;
    if (!ann_on())
        return;
    for (j = 0; a && a[j] && i < 78u; j++)
        t[i++] = a[j];
    if (b && b[0] && i < 78u)
        t[i++] = ' ';
    for (j = 0; b && b[j] && i < 78u; j++)
        t[i++] = b[j];
    t[i] = 0;
    ann_say(t, 0, ANN_NOW);
}

static void note(const char *a, const char *b)
{
    put_s(put_s(ui.note, a), b);         /* (55 letters at most) */
    ui.note_at = plat_ms();
    ui.redraw = 1;
    app_say(ui.note, "");
}

/* ----------------------------------------------------------------- what is --- */
static const tn_sound *seen;             /* (the page's: another sound to say in words) */
static const tn_sound *mine(void) { static tn_sound now; if (seen) return seen; tn_now(&core, core.picked, &now); return &now; }   /* as far as it leans: a hand goes on from what is heard */
static const tn_sound *heard(tn_sound *own) { hd_heard(&core, core.picked, own); return own; }   /* and as it sounds, with what loops do to it too: what a screen draws of it is this one */
static const tn_sound *named(int moved)  /* for the names of its presets */
{
    static tn_sound own;
    hd_named(&core, core.picked, moved, &own);
    return &own;
}
static int engine_of(const tn_sound *s) { return K_CUT[s->cut].voice; }
static int is_shut(int l) { return core.alone ? core.alone != l + 1 : core.mute >> l & 1; }   /* a hand put it out */
static int is_away(int l) { return !core.alone && (!tn_plays(&core, l) || tn_ebbs(&core, l)); }   /* the take has it, and does not play it now */
static int is_off(int l) { return is_shut(l) || is_away(l); }
static int station(void) { return tn_station(&core); }   /* DEPARTURES: each sound but the kick is a train */
static int a_train(void) { return station() && core.picked != KL_FLOOR; }
static int one_sound(int page) { return page == PG_NOO || (page >= PG_VOICE && page <= PG_SEQ); }   /* a page about the one in hand */

static int id_of(int page, int k)        /* the dial under knob k there; a role is one of the voice's props */
{
    int id = PAGE[page].k[k], r;
    if (id < D_ROLE && !(page == PG_NOO && a_train()))
        return id;
    if (page == PG_NOO && a_train())
        return D_FIELD + F_NEAR + k;     /* (NEAR, LATE, NAME, STUCK; its voice's own dials are on EDIT) */
    r = tn_role(engine_of(mine()), id - D_ROLE);
    return D_FIELD + (r < 0 ? -1 - r : r);
}

static int dial(int id) { return id >= D_FIELD ? tn_field(mine(), id - D_FIELD) : tn_dial(&core, id); }

static void ends(int id, int *lo, int *hi)
{
    if (id >= D_FIELD) {
        tn_ends_of(&core, core.picked, mine(), id - D_FIELD, lo, hi);
        return;
    }
    *lo = SK_PAR[id].lo;
    *hi = SK_PAR[id].hi;
}
/* a dial as the looper knows it: its sound * 64 + its field; one of the big four: HD_BIG * 64 + which. -1: no loop has it */
static int hand_of(int id)
{
    return id < 0 || id == D_FIELD + F_STUCK ? -1 : id <= P_BIG4 ? HD_BIG * 64 + id : id >= D_FIELD ? core.picked * 64 + id - D_FIELD : P_IS_LEVEL(id) ? (id - P_LEVEL) * 64 + F_LEVEL : -1;
}
static int hand_on(int id)               /* which of the looper's hands is on it, or -1 */
{
    int i, h = hand_of(id);
    for (i = 0; i < HD_HANDS && h >= 0; i++)
        if (core.hands.hand[i].on == 2 && core.hands.hand[i].over && core.hands.hand[i].lane == h >> 6 && core.hands.hand[i].f == (h & 63))
            return i;
    return -1;
}
static int taped(int id) { int h = hand_of(id); return h >= 0 && (core.hands.rec || hd_looped(&core, h >> 6, h & 63)); }
static int dial_now(int id) { int i = hand_on(id); return i < 0 ? dial(id) : (int)(core.hands.hand[i].v + (core.hands.hand[i].v < 0.0f ? -0.5f : 0.5f)); }   /* (under a hand that a loop knows, the dial itself stands where it stood) */
static int dial_heard(int id)            /* and with what the loops do to it */
{
    tn_sound own;
    int h = hand_of(id);
    if (hand_on(id) >= 0 || !taped(id))
        return dial_now(id);
    if (id <= P_BIG4)
        return (int)(core.dial[id] + 0.5f);
    hd_heard(&core, h >> 6, &own);
    return tn_field(&own, h & 63);
}
static int loop_has(int l)               /* so many lines */
{
    int i, n = 0;
    for (i = 0; i < HD_LAYERS; i++)
        n += core.hands.s.layer[i].on && core.hands.s.layer[i].loop == l;
    for (i = 0; i < HD_SIGNS; i++)
        n += core.hands.s.sign[i].on == l + 1;
    return n;
}
static int loops_any(void) { int l, n = 0; for (l = 0; l < HD_LOOPS; l++) n += loop_has(l); return n; }

/* FROM has small loops in it: the first knob is how far they go. Without them it is LEAN, as it was */
static int small_far(void) { return core.p[P_ROAM] & (TN_YOURS | TN_ITS); }
static char *put_from(char *b, int v)
{
    static const char *const ONE[3] = { "SCENE", "OTHER", "ANY" }, *const LOOPS[3] = { "YOURS", "OWN", "LOOPS" };
    const int s = v & 3, l = v >> 2 & 3;
    if (!l)
        return put_s(b, !s ? "NOWHERE" : s == 3 ? "ANYWHERE" : s == 2 ? "OTHERS" : ONE[s - 1]);
    return put_s(s ? put_s(put_s(b, ONE[s - 1]), "+") : b, LOOPS[l - 1]);
}
static const char *label(int id) { return id <= P_BIG4 ? big(id)->name : id == P_LEAN && small_far() ? "HOW FAR" : id == P_REACT ? TN_REACT[core.hand.name / TN_TAKES].name : id < D_FIELD ? LABEL[id] : id < D_FIELD + K_PROPS ? tn_prop(mine(), id - D_FIELD)->label : FLABEL[id - D_FIELD - K_PROPS]; }
static const char *says(int id) { return id <= P_BIG4 ? big(id)->say : id == P_REACT ? TN_REACT[core.hand.name / TN_TAKES].say : id == P_LINGER && ui.page == PG_HAB2 ? "HOW LONG IT STAYS HERE, AND OVER THERE" : id == P_LEAN && !small_far() ? "HOW FAR A SOUND LEANS TOWARD ITS RELATIVES" : id == P_ROAM ? "SEL + KEYS 13-16: SCENE OTHERS YOURS ITS OWN" : id == D_FIELD + F_HABIT ? TN_HABIT[within(mine()->habit, 0, TN_HABITS - 1)].say : id < D_FIELD ? SK_PAR[id].say : id < D_FIELD + K_PROPS ? tn_prop(mine(), id - D_FIELD)->say : FSAY[id - D_FIELD - K_PROPS]; }

static const char *needs(int id)         /* a dial of the sound in hand that does nothing as things are: which other one it needs, or 0 */
{
    static char t[32];
    const tn_wait *w = id >= D_FIELD && id < D_FIELD + F_N ? tn_waits_now(&core, core.picked, id - D_FIELD) : 0;
    if (!w) return 0;
    put_s(put_s(t, w->less ? "NEEDS LESS " : "NEEDS MORE "), w->on >= TN_PLACE ? w->on == TN_PLACE + P_ECHO ? "SCENE ECHO" : "SCENE ROOM" : label(D_FIELD + w->on));
    return t;
}

static char *put_unit(char *b, int v, int dec, const char *unit)
{
    if (unit[0] == 'H' && v >= 1000 && !dec)
        return put_s(put_n(b, v / 100, 1), " KHZ");
    if (unit[0] == 'M' && unit[1] == 'S' && v >= 1000)
        return put_s(put_n(b, v / 100, 1), " S");
    if (unit[0] == 'S' && v > 0)
        *b++ = '+';
    b = put_n(b, v, dec);
    return unit[0] ? put_s(put_s(b, unit[0] == '%' ? "" : " "), unit) : b;
}

static char *put_value(char *b, int id, int v)
{
    int f = id - D_FIELD;
    if (id < D_FIELD) {
        if (id == P_ROAM)
            return put_from(b, v);
        if (id == P_LEAN && !v && small_far())
            return put_s(b, "HOME");
        if (id == P_OFTEN && !v)
            return put_s(b, "NEVER");
        if ((id >= P_LEVEL || id == P_REACT || id == P_WANDER || id == P_MINDS) && !v)   /* (JOBS too) */
            return put_s(b, "OFF");
        if (id == P_LINGER && ui.page != PG_HAB2)   /* (the sounds differ, so that they don't all change together) */
            b = put_s(put_n(b, tn_lingers(v, 0), 0), "-");
        if (id == P_LINGER)
            v = ui.page == PG_HAB2 ? tn_turn_stays(v) : tn_lingers(v, 1);
        return put_unit(b, v, 0, SK_PAR[id].unit);
    }
    if (f < K_PROPS) {
        const char *name = k_prop_name(K_CUT[mine()->cut].voice, f, v);
        return name ? put_s(b, name) : put_unit(b, v, tn_prop(mine(), f)->dec, tn_prop(mine(), f)->unit);
    }
    switch (f) {
    case F_ATTACK: case F_HOLD: case F_FADE: return put_unit(b, v, 0, "MS");
    case F_RATE: return put_s(b, RATE[within(v, 0, TN_RATES - 1)]);
    case F_SHAPE: return put_s(b, SHAPE[within(v, 0, SH_N - 1)]);
    case F_TO: return put_s(b, tn_to_name(K_CUT[mine()->cut].voice, v));
    case F_HABIT: return put_s(b, TN_HABIT[within(v, 0, TN_HABITS - 1)].name);
    case F_TURN: return put_s(put_n(b, v, 0), "/16");
    case F_LOOP: return v ? put_s(put_n(b, v, 0), "/16") : put_s(b, "ITS OWN");
    case F_NAME: return put_s(b, K_PHRASE[k_phrase_first(KL_N) + within(v, 0, TN_NAMES - 1)].name);
    case F_STUCK: {
        static const char *const ON[7] = { "FREE", "7 LETTERS", "5 LETTERS", "4 LETTERS", "3 LETTERS", "2 LETTERS", "1 LETTER" };
        return put_s(b, ON[within(v, 0, 6)]);
    }
    case F_ECHO: case F_ROOM: if (v == -100) return put_s(b, "NONE"); if (!v) return put_s(b, "AS MADE"); if (v > 0) *b++ = '+'; return put_s(put_n(b, v, 0), "%");
    default: return put_s(put_n(b, v, 0), "%");
    }
}

/* where the preset wheels stand on a page about one sound: a kind, and a preset in it */
static int engine_ok(int engine)         /* the kick's place is for kicks, and only for them */
{
    return (core.picked == KL_FLOOR) == (engine == KV_KICK);
}

static const char *voice_name(char *t, int i)
{
    if (i >= 200)
        return TN_BEND[i - 200].name;
    if (i < 100)
        return i < 0 ? "BENT BY HAND" : K_CUT[i].name;
    put_n(put_s(t, "YOURS "), i - 99, 0);
    return t;
}

static const char *preset_of(char *t, int page, const tn_sound *s)   /* what that page's preset is called; "BENT" when a hand has been at it */
{
    int i;
    if (page == PG_ENV) {
        i = tn_env_is(s);
        if (i >= 0)
            return TN_ENV[i].name;
        for (i = 0; i < core.owns_env; i++)
            if (core.own_env[i].attack == s->env.attack && core.own_env[i].hold == s->env.hold && core.own_env[i].fade == s->env.fade && core.own_env[i].floor == s->env.floor) {
                put_n(put_s(t, "YOURS "), i + 1, 0);
                return t;
            }
        return "BENT BY HAND";
    }
    if (page == PG_LFO) {
        i = tn_lfo_is(s);
        if (i >= 0)
            return TN_LFO[i].name;
        for (i = 0; i < core.owns_lfo; i++)
            if (core.own_lfo[i].rate == s->lfo.rate && core.own_lfo[i].depth == s->lfo.depth && core.own_lfo[i].shape == s->lfo.shape) {
                put_n(put_s(t, "YOURS "), i + 1, 0);
                return t;
            }
        return "BENT BY HAND";
    }
    if (page == PG_SEQ)
        return K_PHRASE[s->phrase].name;
    return voice_name(t, tn_preset_is(&core, s));
}
static const char *preset_name(char *t, int page) { return preset_of(t, page, named(1)); }

/* ------------------------------------------------------------------- hands --- */
static void go(int page)
{
    ui.page = page;
    ui.bare = 0;
    ui.home_at = 0;                      /* (another button while HOME was down: HOME is done) */
    ui.turned = -1;
    ui.note[0] = 0;
    ui.redraw = 1;
    app_say(SECT[PAGE[page].sect], PAGE[page].name);
}

static void event(int e) { ask(O_EVENT, e, 0); }

static void mode_by(int by)              /* the next mode, or the one before */
{
    int m = (tn_mode(&core) + by + M_N) % M_N;
    event(EV_GEN + m);
}

static int steps(int32_t e, int lo, int hi)   /* a detent is one; spun, it covers the dial in some fifty */
{
    int32_t dt = since(ui.spun_at), r = (hi - lo) / 90 + 1;
    ui.spun_at = plat_ms();
    if (hi - lo < 34)
        return (int)e;
    return (int)(e * (dt < 28 ? 2 * r + 2 : dt < 60 ? r + 1 : dt < 110 ? (r + 1) / 2 : r > 7 ? 2 : 1));
}

static void turned(int id)
{
    ui.turned = id;
    ui.turned_at = plat_ms();
    ui.redraw = 1;
}

static void turn(int id, int32_t e)
{
    int lo, hi, v, was;
    if (id < 0) {
        note("NO DIAL ON THIS KNOB", "");
        return;
    }
    ends(id, &lo, &hi);
    was = dial_heard(id);
    v = was + steps(e, lo, hi);
    if (hi - lo > 700 && was > 100)      /* a wide one goes by its own size: a step is as much to hear low down as high up */
        v = was + (v - was) * (was / 24 + 4) / ((hi - lo) / 90 + 4);
    v = v == was ? was + (e > 0 ? 1 : -1) : v;
    ui.edge = v < lo || v > hi;
    v = within(v, lo, hi);
    if (hand_of(id) >= 0)                /* the looper's, from where it is heard; with no loop on it, the dial itself (and the looper's diary: REC held catches it) */
        ask(O_HAND, hand_of(id), v - was);
    else if (id < D_FIELD)
        ask(O_DIAL, id, v);
    else
        ask(O_FIELD, id - D_FIELD, v);
    turned(id);
}

/* ---------------------------------------------------------------- the loop --- */
static const uint8_t LONG[8] = { 1, 2, 3, 4, 6, 8, 12, 16 };
static const char *const KIND[3] = { "GOES ROUND", "UNDER", "ONCE" }, *const AFTER[3] = { "STAYS", "IN ORDER", "WANDERS" };
static const hd_loop *loop_open(void) { return &core.hands.s.loop[core.hands.s.cur]; }
static int row_is(void)                  /* the layer SELECT is on, or -1: the loop itself */
{
    int y = ui.row - 1;
    return y >= 0 && y < HD_LAYERS && core.hands.s.layer[y].on && core.hands.s.layer[y].loop == core.hands.s.cur ? y : -1;
}
static int sign_is(void)                 /* or the preset it is on, or -1 */
{
    int i = ui.row - 1 - HD_LAYERS;
    return i >= 0 && i < HD_SIGNS && core.hands.s.sign[i].on == core.hands.s.cur + 1 ? i : -1;
}
static int loop_places(int y) { return y >= 0 && core.hands.s.layer[y].lane == HD_KEY ? hd_period(&core, core.hands.s.cur) : HD_PT * loop_open()->bars; }
static const char *const LOOP_KNOB[4][4] = { { "BARS", "SPEED", "MUTATE", "AFTER" }, { "AMOUNT", "LATER", "SMOOTH", "LOCK" }, { "GLIDE", "-", "-", "-" }, { "AMOUNT", "CHANCE", "EACH", "-" } };
static const char *const EACH[3] = { "BAR", "BEAT", "ROUND" };
#define MUCH (1 + HD_LAYERS + HD_SIGNS)  /* the row after the loop itself: how much of it there is, and its steps on the keys */
static const char *const GLIDES[4] = { "CUT", "1 BEAT", "1 BAR", "ALL" };
static int much(void) { return ui.row == MUCH && loop_has(core.hands.s.cur); }
static int loop_what(void) { return much() ? 3 : sign_is() >= 0 ? 2 : row_is() >= 0; }
static const char *loop_says(int k)
{
    static const char *const SAY[4][4] = {
        { "HOW LONG IT IS.  SHORTER: THE REST IS KEPT", "HOW FAST ITS DIALS GO ROUND", "HOW FREELY IT IS PLAYED AGAIN", "THEN: THIS ONE, THE NEXT, OR ANY" },
        { "HOW FAR IT GOES.  UNDER 0: UPSIDE DOWN", "IT COMES SO MANY 16THS LATER", "ROUNDS ITS CORNERS OFF", "MUTATE LEAVES THIS ONE ALONE" },
        { "HOW IT GETS FROM ONE PRESET TO THE NEXT", "", "", "" },
        { "LESS: NEARER THE PRESET, ALL OF IT", "HOW OFTEN IT COMES.  ELSE: THE PRESET", "IT THROWS THE DICE AGAIN EVERY SO OFTEN", "" } };
    return SAY[loop_what()][k];
}
static char *loop_value(char *b, int k, float *at)   /* what a knob of THE LOOP is at, in words, and 0..1 */
{
    const hd_loop *o = loop_open();
    int y = row_is(), i;
    const hd_layer *z = &core.hands.s.layer[y < 0 ? 0 : y];
    if (much()) {
        const hd_nudge *g = &core.hands.s.nudge[core.hands.s.cur];
        if (k < 2) {
            i = 100 - (k ? g->miss : g->less);
            *at = 0.01f * (float)i;
            return put_s(put_n(b, i, 0), "%");
        }
        *at = k == 2 ? 0.5f * (float)g->roll : 0.0f;
        return put_s(b, k == 2 ? EACH[within(g->roll, 0, 2)] : "-");
    }
    if (sign_is() >= 0) {
        i = k ? 0 : core.hands.s.slide[core.hands.s.cur] & 3;
        *at = (float)i / 3.0f;
        return put_s(b, k ? "-" : GLIDES[i]);
    }
    if (y < 0) switch (k) {
        case 0: *at = (float)(o->bars - 1) / 15.0f; return put_s(put_n(b, o->bars, 0), o->bars == 1 ? " BAR" : " BARS");
        case 1: *at = (float)o->speed / 3.0f; return put_s(b, SPEEDS[o->speed & 3]);
        case 2: *at = 0.01f * (float)o->mutate; return o->mutate ? put_s(put_n(b, o->mutate, 0), "%") : put_s(b, "OFF");
        default: *at = 0.5f * (float)core.hands.s.chain; return put_s(b, AFTER[within(core.hands.s.chain, 0, 2)]);
    }
    if (z->lane == HD_KEY && (k == 0 || k == 2)) { *at = 0.0f; return put_s(b, "-"); }
    i = loop_places(y);
    switch (k) {
    case 0: *at = (float)(z->amount + 100) / 250.0f; return put_s(put_n(b, z->amount, 0), "%");
    case 1: *at = 0.5f + 0.5f * (float)z->shift / (float)i; return put_n(b, 5 * z->shift, 1);
    case 2: *at = (float)z->smooth / 32.0f; return z->smooth ? put_n(b, z->smooth, 0) : put_s(b, "OFF");
    default: *at = z->lock ? 1.0f : 0.0f; return put_s(b, z->lock ? "ON" : "OFF");
    }
}
static void loop_turn(int k, int32_t e)
{
    const hd_loop *o = loop_open();
    const int y = row_is(), by = e > 0 ? 1 : -1;
    int i;
    ui.turned = k;                       /* (on this page: which knob) */
    ui.turned_at = plat_ms();
    ui.redraw = 1;
    ui.edge = 0;
    if (much()) {
        const hd_nudge *g = &core.hands.s.nudge[core.hands.s.cur];
        if (k < 2)
            ask(O_LOOP_SET, k ? HS_CHANCE : HS_PULL, within(100 - (k ? g->miss : g->less) + steps(e, 0, 100), 0, 100));
        else if (k == 2)
            ask(O_LOOP_SET, HS_ROLL, within(g->roll + by, 0, 2));
        return;
    }
    if (sign_is() >= 0) {
        if (!k)
            ask(O_LOOP_SET, HS_SLIDE, within(core.hands.s.slide[core.hands.s.cur] + by, 0, 3));
        return;
    }
    if (y < 0) {
        if (k == 0) {
            for (i = 0; i < 7 && LONG[i] < o->bars; i++) { }
            ask(O_LOOP, HO_BARS, LONG[within(i + by, 0, 7)]);
        } else if (k == 1)
            ask(O_LOOP_SET, HS_SPEED, within(o->speed + by, 0, 3));
        else if (k == 2)
            ask(O_LOOP_SET, HS_MUTATE, within(o->mutate + steps(e, 0, 100), 0, 100));
        else
            ask(O_LOOP_SET, HS_CHAIN, within(core.hands.s.chain + by, 0, 2));
        return;
    }
    if (core.hands.s.layer[y].lane == HD_KEY && (k == 0 || k == 2)) {
        note("A HELD KEY IS DOWN OR IT IS NOT", "");
        return;
    }
    i = k == 0 ? within(core.hands.s.layer[y].amount + steps(e, -100, 150), -100, 150) : k == 1 ? core.hands.s.layer[y].shift + 2 * (int)e :
        k == 2 ? within(core.hands.s.layer[y].smooth + (int)e, 0, 32) : by > 0;
    ask(O_LOOP_EDIT, y * 8 + (k == 0 ? HE_AMOUNT : k == 1 ? HE_SHIFT : k == 2 ? HE_SMOOTH : HE_LOCK), i);
}
static void loop_row(int by)             /* SELECT: the loop itself, and down through its lines */
{
    int y = within(ui.row - 1, -1, MUCH - 1), i = y;
    if (loop_has(core.hands.s.cur) && (much() || (y < 0 && by > 0))) {   /* (between the loop itself and its first line) */
        ui.row = much() ? 0 : MUCH;
        ui.turned = -1;
        ui.redraw = 1;
        if (!ui.row && by > 0)
            y = i = -1;
        else
            return;
    }
    do {
        i += by;
        if (i < -1) i = HD_LAYERS + HD_SIGNS - 1;
        if (i >= HD_LAYERS + HD_SIGNS) i = -1;
    } while (i >= 0 && !(i < HD_LAYERS ? core.hands.s.layer[i].on && core.hands.s.layer[i].loop == core.hands.s.cur : core.hands.s.sign[i - HD_LAYERS].on == core.hands.s.cur + 1));
    ui.row = i < 0 && by < 0 && loop_has(core.hands.s.cur) && y >= 0 ? MUCH : i + 1;
    ui.turned = -1;
    ui.redraw = 1;
    if (y < 0 && i < 0)
        note("NOTHING IN IT YET.  REC, AND TURN A DIAL", "");
}
static char *row_name(char *b, int y)
{
    const hd_layer *z = &core.hands.s.layer[y];
    const int f = hd_target(&core, y);
    if (z->lane == HD_KEY)
        return put_s(b, HELD_BY[z->f % HG_N]);
    if (z->lane == HD_BIG)
        return put_s(b, big(z->f & 3)->name);
    b = put_s(put_s(b, LANE[z->lane % KL_N]), " ");
    return put_s(b, f < 0 ? "(ASLEEP)" : f < K_PROPS ? tn_prop(tn_heard(&core, z->lane % KL_N), f)->label : FLABEL[f - K_PROPS]);
}
static void speed_key(int v)             /* a speed; again, and all eight go at it */
{
    const int all = loop_open()->speed == v;
    ask(O_LOOP_SET, all ? HS_SPEEDS : HS_SPEED, v);
    note(all ? "ALL EIGHT LOOPS GO AT " : "THIS LOOP, AGAIN: ALL EIGHT.  IT GOES AT ", SPEEDS[v]);
}
static void loop_key(int k)              /* a white key on THE LOOP */
{
    const int y = row_is(), cur = core.hands.s.cur;
    ui.redraw = 1;
    if (much()) {
        if (k < 16 * loop_open()->bars / hd_cell(loop_open()->bars)) {
            note(hd_holes(&core, k) == 1 ? "THE LOOP PLAYS THERE AGAIN" : "SKIPPED: THE PRESET PLAYS THERE", "");
            ask(O_LOOP, HO_HOLE, k);
        }
    } else if (k < 8) {
        if (k == cur && loop_open()->kind == HL_ONCE) {
            ask(O_LOOP, HO_FIRE, k);
            note("IT COMES ON THE NEXT BAR", "");
        } else {
            ask(O_LOOP, HO_PICK, k);
            ui.row = 0;
            note("LOOP ", NUM[k]);
        }
    } else if (k < 11) {
        static const char *const WHAT[3] = { "NEXT: IT TAKES ITS TURN GOING ROUND", "UNDER: IT GOES ROUND BELOW THE OTHERS", "ONCE: IT COMES WHEN YOU PRESS ITS KEY" };
        ask(O_LOOP_SET, HS_KIND, k - 8);
        note(WHAT[k - 8], "");
    } else if (k == 11) {
        if (sign_is() >= 0)
            note("A PRESET: KEY 16 TAKES IT OUT", "");
        else if (y >= 0) {
            note(core.hands.s.layer[y].rest ? "IT MOVES AGAIN" : "THIS ONE RESTS", "");
            ask(O_LOOP, HO_REST, y);
        } else {
            ask(O_LOOP, HO_KEEP, 0);
            note(loop_open()->mutate ? "KEPT: IT IS WRITTEN AS YOU HEARD IT" : "MUTATE IS OFF: IT IS AS WRITTEN", "");
        }
    } else if (k < 15) {
        speed_key(k - 12);
    } else if (sign_is() >= 0) {
        ask(O_LOOP, HO_SIGN, sign_is());
        note("THAT PRESET IS OUT.  OCT- BRINGS IT BACK", "");
        ui.row = 0;
    } else {
        ask(O_LOOP, HO_WIPE, y);
        note(y >= 0 ? "GONE.  OCT- BRINGS IT BACK" : "EMPTY.  OCT- BRINGS IT BACK", "");
        ui.row = 0;
    }
}
static void loop_told(void)              /* what the looper made of it, a moment later */
{
    const hd_state *h = &core.hands;
    if (hd_wait(&core) != ui.beats) {    /* an empty loop, counted in */
        ui.beats = (uint8_t)hd_wait(&core);
        ui.redraw = 1;
    }
    if (h->full && !ui.full)
        note("NO ROOM LEFT: EMPTY A LOOP FIRST", "");
    ui.full = h->full;
    if (h->said == ui.said)
        return;
    ui.said = h->said;
    ui.redraw = 1;
    if (h->what == HO_GRAB && !h->full)
        note(h->answer < 0 ? "NOTHING TO CATCH: TURN SOMETHING FIRST" : "CAUGHT, AND GOING ROUND.  LOOP ", h->answer < 0 ? "" : NUM[h->answer & 7]);
    if (h->what == HO_LIFT && !h->full)
        note(h->answer < 0 ? "NO EMPTY LOOP TO PUT IT IN" : "LIFTED OUT: IT COMES ONCE.  LOOP ", h->answer < 0 ? "" : NUM[h->answer & 7]);
}

static void take(int name)
{
    ask(O_TAKE, name, 0);
    ui.turned = -1;
    put_s(put_s(put_s(ui.note, TN_SCENE[name / TN_TAKES]), ": "), tn_take_name(name));
    ui.note_at = plat_ms();
    ui.redraw = 1;
    app_say(ui.note, "");
}

static int coming(void) { return core.land >= 0 ? core.land & 63 : core.hand.name; }   /* the take on its way, or the one here */

static void pick(int l)
{
    ask(O_PICK, l, 0);
    ui.turned = -1;
    note(LANE[l], "");
}

static void wheel(int preset, int e)     /* PRESET (1) or ALGO (0), a detent */
{
    const tn_sound *s = named(0);
    int sel = (int)(plat_buttons() >> B_SEL & 1u), i, n, now = coming();
    if (sel || !one_sound(ui.page) || ui.page == PG_NOO) {
        ui.used |= (uint8_t)sel;
        if (preset)
            take(((now / TN_TAKES + e + TN_SCENES) % TN_SCENES) * TN_TAKES);
        else
            take((now & ~3) + ((now + e) & 3));
        return;
    }
    ui.turned = -1;
    ui.redraw = 1;
    switch (ui.page) {
    case PG_ENV: {
        static const char *const KIND[2] = { "SHORT ONES", "LONG ONES" };
        i = tn_env_is(s);
        n = TN_ENVS + core.owns_env;
        if (preset) {
            i = i >= 4 ? 1 : 4;          /* (the first short one that is one: AS MADE is none at all) */
            note(KIND[i >> 2], "");
        } else {
            i = i < 0 ? 0 : (i + e + n) % n;
            for (int k = 0; k < core.owns_env && tn_env_is(s) < 0; k++)   /* standing on one of a person's own */
                if (core.own_env[k].attack == s->env.attack && core.own_env[k].fade == s->env.fade && core.own_env[k].hold == s->env.hold && core.own_env[k].floor == s->env.floor)
                    i = (TN_ENVS + k + e + n) % n;
        }
        ask(O_ENV, i < TN_ENVS ? i : 100 + i - TN_ENVS, 0);
        break;
    }
    case PG_LFO:
        if (preset) {
            n = tn_tos(K_CUT[s->cut].voice);
            i = (tn_field(s, F_TO) + e % n + n) % n;
            ask(O_FIELD, F_TO, i);
            note("IT MOVES ITS ", tn_to_name(K_CUT[s->cut].voice, i));
            break;
        }
        n = TN_LFOS + core.owns_lfo;
        i = tn_lfo_is(s);
        i = i < 0 ? 0 : (i + e + n) % n;
        for (int k = 0; k < core.owns_lfo && tn_lfo_is(s) < 0; k++)
            if (core.own_lfo[k].rate == s->lfo.rate && core.own_lfo[k].depth == s->lfo.depth && core.own_lfo[k].shape == s->lfo.shape)
                i = (TN_LFOS + k + e + n) % n;
        ask(O_LFO, i < TN_LFOS ? i : 100 + i - TN_LFOS, 0);
        break;
    case PG_SEQ:
        i = s->phrase;
        if (preset) {                    /* another sound's patterns: the first of them */
            int l = (K_PHRASE[i].lane + e + KL_N) % KL_N;
            for (i = 0; K_PHRASE[i].lane != l; i++) { }
            note("PATTERNS MADE FOR ", LANE[l]);
        } else
            do
                i = (i + e + K_PHRASES) % K_PHRASES;
            while (K_PHRASE[i].lane != K_PHRASE[s->phrase].lane);
        ask(O_PHRASE, i, 0);
        break;
    default:                             /* the voice: which generator; which of its cuts, and then one's own */
        if (preset && core.picked != KL_FLOOR) {   /* (the floor has one generator: there both knobs go through the kicks) */
            n = tn_kind(engine_of(s));
            do
                n = (n + e + KV_N) % KV_N;
            while (!engine_ok(n) || tn_kind(n) != n);
            for (i = 0; K_CUT[i].voice != n; i++) { }
            ask(O_CUT, i, 0);
            note(K_VOICE[n].name, "");
        } else {
            uint8_t all[TN_MANY];
            int at, is = tn_preset_is(&core, s);
            n = tn_presets(&core, engine_of(s), all);
            is = is < 0 ? s->cut : is;
            for (at = 0; at < n - 1 && all[at] != is; at++) { }
            ask(O_CUT, all[(at + e + n) % n], 0);
        }
        break;
    }
}

static void keep(void)                   /* SAVE, let go soon: on a sound's own page a preset of yours; anywhere else the take */
{
    const tn_sound *s = mine();
    int i, k, saved;
    char t[16];
    if (ui.page == PG_VOICE || ui.page == PG_VOICE2) {
        k = core.owns < TN_OWN ? core.owns : TN_OWN - 1;
        set.own[k].cut = (uint8_t)s->cut;
        for (i = 0; i < K_PROPS; i++)
            set.own[k].v[i] = s->v[i];
        set.owns = (uint8_t)(k + 1);
    } else if (ui.page == PG_ENV) {
        k = core.owns_env < TN_OWN ? core.owns_env : TN_OWN - 1;
        set.env[k].attack = s->env.attack; set.env[k].hold = s->env.hold; set.env[k].fade = s->env.fade; set.env[k].floor = s->env.floor;
        set.owns_env = (uint8_t)(k + 1);
    } else if (ui.page == PG_LFO) {
        k = core.owns_lfo < TN_OWN ? core.owns_lfo : TN_OWN - 1;
        set.lfo[k].rate = (uint8_t)s->lfo.rate; set.lfo[k].depth = (uint8_t)s->lfo.depth; set.lfo[k].shape = (uint8_t)s->lfo.shape;
        set.owns_lfo = (uint8_t)(k + 1);
    } else {
        static tn_take heard;
        int name = core.hand.name;
        for (k = 0; k < set.keeps && kept[k].name != name; k++) { }
        if (k >= KEEPS) {                /* the one kept longest ago makes room */
            k = set.next;
            set.next = (uint8_t)((set.next + 1) % KEEPS);
            core.kept[kept[k].name] = 0;
        }
        core.kept[name] = 0;
        tn_caught(&core, &heard);        /* as it is heard, and it starts from where the dials are now */
        pack(&set.kept[k], set.sends[1 + k], &heard);
        unpack(&kept[k], &set.kept[k], set.sends[1 + k]);
#ifdef TN_ROOMY
        for (int l = 0; l < KL_N; l++) kept[k].s[l].line = heard.s[l].line;
#endif
        core.kept[name] = &kept[k];
        if (k >= set.keeps)
            set.keeps = (uint8_t)(k + 1);
        saved = save();
        note(saved ? "KEPT, IN THE PLACE OF " : "IT COULD NOT BE SAVED", saved ? tn_take_name(name) : "");
        return;
    }
    owns_in();
    saved = save();
    put_n(t, k + 1, 0);
    note(saved ? "KEPT.  ALGO HAS IT, AS YOURS " : "IT COULD NOT BE SAVED ", t);
}

enum { SAVE_HELD = 1, SAVE_TOLD, SAVE_SOON };
static void save_key(int down)
{
    if (ui.saving == SAVE_SOON) {        /* let go: once the core has taken what was turned in the same look */
        if ((int32_t)(order_out - ui.save_order) >= 0) {
            int page = ui.page;          /* (a page button may have been faster) */
            ui.saving = 0;
            ui.page = ui.save_page;
            keep();
            ui.page = page;
        }
        return;
    }
    if (!ui.saving)
        return;
    if (down) {
        if (since(ui.save_at) > 2000) {
            int i;
            ui.saving = 0;
            for (i = 0; i < TN_SCENES * TN_TAKES; i++)
                core.kept[i] = 0;
            sk_zero(&set, sizeof set);
            owns_in();
            note(plat_store_save(OBJ_SETTINGS, &set, sizeof set) < 0 ? "IT COULD NOT BE SAVED" : "FORGOTTEN: EVERYTHING YOU KEPT", "");
        } else if (since(ui.save_at) > 600 && ui.saving != SAVE_TOLD) {   /* (whatever else is being said) */
            ui.saving = SAVE_TOLD;
            note("KEEP HOLDING TO FORGET ALL YOU KEPT", "");
        }
        return;
    }
    ui.saving = 0;
    if (since(ui.save_at) > 600)
        note("NOTHING CHANGED", "");
    else {
        ui.saving = SAVE_SOON;
        ui.save_page = ui.page;
        ui.save_order = order_in;
    }
}

static int stays(void) { return tn_mode(&core) <= M_TAB && ui.page != PG_LOOP && !core.hands.rec; }   /* the modes that go on by themselves: there REC and the OCTs hold on to what you hear */

static void still(void)
{
    ask(O_STAY, 2, 0);
    note(core.still ? "IT MAY CHANGE BY ITSELF AGAIN" : "STAY: NOTHING CHANGES BY ITSELF", "");
}

static void rec_key(int down)
{
    if (!ui.rec_at)
        return;
    if (!stays()) {                      /* it records, or no longer; held: what was just played, whether it did or not */
        if (!down) {
            ui.rec_at = 0;
            ask(O_LOOP_SET, HS_REC, core.hands.rec ? 0 : 2);
            note(core.hands.rec ? "IT GOES ROUND.  SEQ: WHAT IS IN IT" : loop_has(core.hands.s.cur) ? "REC: WHAT YOU TURN AND HOLD GOES ROUND" : "A NEW LOOP BEGINS ON THE NEXT BAR", "");
        } else if (since(ui.rec_at) > 500) {
            ui.rec_at = 0;
            ask(O_LOOP, HO_GRAB, loop_open()->bars);
        }
        return;
    }
    if (!down) {
        ui.rec_at = 0;
        if (core.again) {
            ask(O_AGAIN, 0, 0);
            note("ON FROM HERE", "");
        } else
            still();
    } else if (since(ui.rec_at) > 500) {
        ui.rec_at = 0;
        ask(O_AGAIN, 2, 0);
        note(core.again ? "ON FROM HERE" : "AGAIN: THE LAST 8 BARS GO ROUND", "");
    }
}

static void button(int b)
{
    int m = tn_mode(&core), on;
    ui.redraw = 1;
    if (b != B_SEL && plat_buttons() >> B_SEL & 1u && b != B_HOME)
        ui.used = 1;
    switch (b) {
    case B_SEL: ui.used = 0; break;      /* (what it does, it does when it is let go: input) */
    case B_HOME:
        if (plat_buttons() >> B_SEL & 1u) {
            ui.used = 1;
            event(EV_NEXT);
        } else if (ui.bare)
            go(ui.page);
        else
            ui.home_at = plat_ms() | 1u; /* (a tap or a hold: home_key) */
        break;
    case B_EDIT: case B_ENV: case B_LFO: case B_SEQ:
        if (b == B_SEQ && ui.page == PG_LOOP && m != M_NOO) {
            go(m);
            break;
        }
        if (b == B_SEQ && ui.page != PG_LOOP && (m == M_PER || ui.page == PG_SEQ || (ui.turned >= 0 && taped(ui.turned)))) {
            on = hand_of(ui.turned);
            ui.row = on < 0 ? 0 : 1 + hd_layer_of(&core, on >> 6, on & 63);
            go(PG_LOOP);
            break;
        }
        if (m != M_NOO) {
            event(EV_NOO);
            ui.stay = 1;
        }
        go(b == B_ENV ? PG_ENV : b == B_LFO ? PG_LFO : b == B_SEQ ? PG_SEQ : ui.page == PG_VOICE ? PG_VOICE2 : PG_VOICE);
        break;
    case B_FX: go(ui.page == PG_FX ? PG_FX2 : PG_FX); break;
    case B_GLO:
        on = ui.page == PG_GLO ? core.hands.s.wait != 0 : -1;
        go(PG_GLO);
        if (on >= 0) {
            ask(O_LOOP_SET, HS_WAIT, !on);
            note(on ? "LOOPS GO ROUND" : "LOOPS WAIT", "");
        }
        break;
    case B_PLAY:
        ask(O_STOP, 0, !core.stopped);
        note(core.stopped ? "PLAYING" : "STOPPED", "");
        break;
    case B_REC:
        ui.rec_at = plat_ms() | 1u;      /* (a tap or a hold: rec_key) */
        break;
    case B_OCTDN:
        if (stays()) {
            if (tn_can_back(&core)) {
                ask(O_BACK, 1, 0);
                note("BACK, AND IT STAYS.  OCT+: FORWARD", "");
            } else
                note(core.went ? "THAT IS AS FAR BACK AS IT GOES" : "NOTHING TO GO BACK TO YET", "");
        } else if (core.hands.marked == 1 && (m == M_PER || ui.page == PG_LOOP || core.hands.rec)) {
            ask(O_LOOP, HO_BACK, 1);
            note("THE LOOPS AS THEY WERE.  OCT+: PUT BACK", "");
        } else if (ui.page == PG_LOOP)
            note("NOTHING TO UNDO", "");
        else if (!core.had)
            note("NOTHING TO UNDO", "");
        else {
            ask(O_UNDO, 0, 0);
            note("AS IT WAS BEFORE.  AGAIN: PUT IT BACK", "");
        }
        break;
    case B_OCTUP:
        if (stays() && core.went) {
            ask(O_BACK, -1, 0);
            note(core.went > 2 ? "ONE FORWARD" : "WHERE YOU WERE", "");
            break;
        }
        if (core.hands.marked == 2 && (m == M_PER || ui.page == PG_LOOP || core.hands.rec)) {
            ask(O_LOOP, HO_BACK, -1);
            note("PUT BACK.  OCT-: UNDO", "");
            break;
        }
        ask(O_TAKE, core.hand.name, 1);
        note(stays() ? "THE TAKE AS IT CAME.  OCT-: BACK" : "THE TAKE AS IT CAME.  OCT-: UNDO", "");
        break;
    case B_ARP:
        if (ui.page == PG_LOOP) {
            if (row_is() >= 0)
                ask(O_LOOP, HO_LIFT, row_is());
            else
                note("SELECT A LINE: ARP LIFTS IT OUT", "");
        } else if (m == M_NOO) {
            ask(O_THROW, 0, 0);
            note(LANE[core.picked], ": THROWN.  OCT- TAKES IT BACK");
        } else {
            uint32_t r = (plat_ms() * 2654435761u >> 16) % (TN_SCENES * TN_TAKES);
            take((int)(r == (uint32_t)core.hand.name ? (r + 5u) % (TN_SCENES * TN_TAKES) : r));
        }
        break;
    case B_SAVE:
        ui.save_at = plat_ms();
        ui.saving = SAVE_HELD;
        break;
    default: note("NOTHING ON THIS BUTTON", ""); break;
    }
}

static void home_key(int down)
{
    int m = tn_mode(&core);
    if (!ui.home_at)
        return;
    if (!down) {
        ui.home_at = 0;
        if (ui.page == m)                /* home already: the next mode */
            event(EV_NEXT);
        else
            go(m);
    } else if (since(ui.home_at) > 400) {
        ui.home_at = 0;
        if (ui.page >= PG_WAS)           /* (pages of words, and THE LOOP: nothing on the knobs) */
            go(m);
        ui.bare = 1;
        app_say("JUST THE PICTURE.", "HOME ENDS IT");
    }
}

#include "board.h"

static const int8_t PENTA[16] = { -12, -9, -7, -5, -2, 0, 3, 5, 7, 10, 12, 15, 17, 19, 22, 24 };

static void white(int k, int down)
{
    int m = tn_mode(&core), scene = coming() / TN_TAKES;
    if (!down) {
        if (ui.held[k])
            ask(O_HOLD, ui.held[k] - 1, 0);
        ui.held[k] = 0;
        return;
    }
    if (ui.page == PG_LOOP) {
        loop_key(k);
        return;
    }
    if (m == M_NOO) {
        if (ui.page == PG_SEQ)
            ask(O_STEP, k, 0);
        else
            ask(O_NOTE, PENTA[k], 0);
        ui.redraw = 1;
        return;
    }
    if (k >= 8 && k < 12) {
        take(scene * TN_TAKES + k - 8);
        return;
    }
    if (m == M_PER) {
        if (k >= 12 && plat_buttons() >> B_SEL & 1u) {   /* (as those keys do in COFFEE TABLE) */
            ui.used = 1;
            ask(O_LOOP, HO_HOME, k - 12);
            note(label(k - 12), ": BACK ON THE PRESET");
        } else if (k < 8) {
            ask(O_HOLD, k, 1);
            ui.held[k] = (int8_t)(k + 1);
            if (ui.page != PG_PER)
                note(TN_HOLD[k], "");
        } else if (k < 15) {
            speed_key(k - 12);
        } else {
            ask(O_LOOP, HO_WIPE, -1);
            note("THE LOOP IS EMPTY.  OCT- BRINGS IT BACK", "");
        }
        return;
    }
    if (k == 7 && scene >= 7)            /* the last key has two: again, and it is the other */
        take((15 - scene) * TN_TAKES);
    else if (k < 8)
        take(k * TN_TAKES + (k == scene ? coming() & 3 : 0));
    else if (m == M_GEN && plat_buttons() >> B_SEL & 1u) {   /* FROM, one at a time */
        const int v = core.p[P_ROAM] ^ 1 << (k - 12);
        ui.used = 1;
        ask(O_DIAL, P_ROAM, v);
        note(FROM[k - 12], v >> (k - 12) & 1 ? ": YES" : v ? ": NO" : ": NO.  JUST THE PRESET");
    } else if (m == M_TAB) {
        ask(O_LOOP, HO_HOME, k - 12);    /* (and no loop pushes it any more) */
        note(label(k - 12), ": BACK WHERE IT STARTS");
    } else if (k == 12) {
        ask(O_NOW, 0, 0);
        note("SOMETHING CHANGES ON THE NEXT BAR", "");
    } else if (k == 13) {
        still();
    } else if (k == 14) {
        ask(O_CALM, 0, 0);
        note("BACK TO THE TAKE, AND OFF AGAIN", "");
    } else
        take((scene * TN_TAKES + 4 * (1 + (int)(plat_ms() % (TN_SCENES - 1u))) + (int)(plat_ms() / 7u % 4u)) % (TN_SCENES * TN_TAKES));
}

static void solo(int l, int on)
{
    ask(O_ALONE, l, on ? 1 : 2);
    note(on ? "SOLO: " : "THE REST AGAIN", on ? LANE[l] : "");
}

#define OUT_MS 2800u                     /* so long the note is about it */
static int out_again(int k) { return ui.out_at && ui.out == k && since(ui.out_at) < OUT_MS && tn_mode(&core) == M_GEN && !core.alone; }
static int out_by_hand(int k)            /* GENERATIVE: out for now, as the machine does it; again, while the note says so: off until a hand has it back */
{
    const char *name = station() && k ? board_name(k) : LANE[k];
    const int again = out_again(k);
    ui.out_at = 0;
    if (tn_mode(&core) != M_GEN || core.alone || (!again && is_off(k)))
        return 0;
    ask(O_OUT, k, again ? 2 : 1);
    note(name, again ? ": OFF UNTIL YOU PRESS IT" : ": OUT FOR NOW. AGAIN: OFF");
    if (!again) {
        ui.out = (uint8_t)k;
        ui.out_at = plat_ms() | 1u;
    }
    return 1;
}

static void black_up(int k)              /* a sound's key let go before it was a hold */
{
    int was = ui.black_was[k];
    if (!ui.black_at[k])
        return;
    ui.black_at[k] = 0;
    if (tn_mode(&core) == M_NOO && !station()) {
        if (was & 1)
            solo(k, !(was & 2));
    } else if (tn_mode(&core) == M_NOO && !(was & 1)) {   /* (a train is taken in hand first, and sent off with the next) */
    } else if (core.alone) {
        ask(O_ALONE, k, 2);
        note("THE REST AGAIN", "");
    } else if (!out_by_hand(k)) {
        ask(O_MUTE, k, 0);
        if (station() && k)
            note(board_name(k), core.mute >> k & 1 ? " IS COMING BACK" : is_away(k) ? " IS COMING IN" : " IS LEAVING");
        else
            note(LANE[k], core.mute >> k & 1 ? ": BACK" : is_away(k) ? ": IN" : ": OFF");
    }
}

static void black_held(void)
{
    int k;
    for (k = 0; k < 6; k++)
        if (ui.black_at[k] && since(ui.black_at[k]) > 350) {
            ui.black_at[k] = 0;
            solo(k, !(ui.black_was[k] & 2));
        }
}

static void black(int k)
{
    int m = tn_mode(&core), l = core.picked;
    if (k < 6) {
        ui.black_at[k] = plat_ms() | 1u;
        ui.black_was[k] = (uint8_t)((l == k ? 1 : 0) | (core.alone == k + 1 ? 2 : 0));
        if (m == M_NOO && l != k) {
            pick(k);
            if (core.alone)
                note("SOLO: ", LANE[k]);
        }
    } else if (k == 6) {
        for (l = 0; l < KL_N && !core.d[l].rests; l++) { }
        note(core.mute || core.alone || l < KL_N ? "WHAT YOU PUT OUT IS BACK" : "ALL SIX ARE IN", "");
        ask(O_ALL, 0, 0);
    } else if (k == 7) {
        note(core.alone ? "THE REST AGAIN" : LANE[l], core.alone ? "" : core.mute >> l & 1 ? ": BACK" : is_away(l) ? ": IN" : ": OFF");
        ask(O_MUTE, l, 0);
    } else if (k == 8)
        solo(l, core.alone != l + 1);
    else
        mode_by(k == 9 ? -1 : 1);
}

/* --------------------------------------------------- what each key does now --- */
static const uint8_t BTN_AT[14] = { B_SEL, B_HOME, B_EDIT, B_ENV, B_LFO, B_SEQ, B_FX, B_GLO, B_PLAY, B_REC, B_OCTDN, B_OCTUP, B_ARP, B_SAVE };
static const char *const BTN_IS[14] = { "SEL", "HOME", "EDIT", "ENV", "LFO", "SEQ", "FX", "GLO", "PLAY", "REC", "OCT-", "OCT+", "ARP", "SAVE" };
static const char *btn_says(int i)
{
    static const char *const SAYS[14] = { "LEVELS", "SCREEN", "VOICE", "SHAPE", "MOVES", "STEPS", "ROOM", "TIME", "STOP", "RECORD", "UNDO", "FRESH", "THROW", "KEEP" };
    if (BTN_AT[i] == B_HOME && !ui.bare && (ui.page == tn_mode(&core) || plat_buttons() >> B_SEL & 1u))
        return "MODE";                   /* (from home it goes to the next one) */
    if (BTN_AT[i] == B_GLO && !ui.bare && ui.page == PG_GLO)
        return core.hands.s.wait ? "LOOPS ON" : "LOOPS OFF";   /* (once more) */
    if (BTN_AT[i] == B_SEQ && ui.page != PG_LOOP && (tn_mode(&core) == M_PER || ui.page == PG_SEQ || (ui.turned >= 0 && taped(ui.turned))))
        return "LOOP";
    if (BTN_AT[i] == B_ARP && ui.page == PG_LOOP)
        return "LIFT";
    if (stays() && BTN_AT[i] == B_REC)
        return core.again ? "GO ON" : core.still ? "LET GO" : "STAY";
    if (stays() && (BTN_AT[i] == B_OCTDN || (BTN_AT[i] == B_OCTUP && core.went)))
        return BTN_AT[i] == B_OCTDN ? "BACK" : "AHEAD";
    return BTN_AT[i] == B_PLAY && core.stopped ? "START" : BTN_AT[i] == B_REC && core.hands.rec ? "DONE" : SAYS[i];
}

#ifdef PLAT_WEB
static char *put_who(char *b, char kind, int i, int state)
{
    *b++ = kind;
    return put_s(put_n(put_s(put_n(b, i, 0), " "), state, 0), " ");
}

static char *put_white(char *b, int k)   /* two lines on a key: what it does now */
{
    static const char *const GEN[4] = { "CHANGE|NOW", "STAY|SO", "AS THE|TAKE", "GO|AWAY" };
    static const char *const HOLD[8] = { "NO|KICK", "ONLY|KICK", "LID|DOWN", "WASH", "STUT|TER", "STUTTER|4", "BONES", "THROW" };
    static const char *const LOOP[4] = { "LOOP|1/4", "LOOP|1/2", "LOOP|1X", "EMPTY|LOOP" };
    static const char *const OPEN[8] = { "GO|ROUND", "UNDER", "ONCE", "KEEP|IT", "SPEED|1/4", "SPEED|1/2", "SPEED|1X", "EMPTY|IT" };
    int m = tn_mode(&core), scene = coming() / TN_TAKES;
    if (ui.page == PG_LOOP && much())
        return k < 16 * loop_open()->bars / hd_cell(loop_open()->bars) ? put_s(put_n(put_s(b, "STEP "), k + 1, 0), hd_holes(&core, k) == 1 ? "|SKIPPED" : "|") : b;
    if (ui.page == PG_LOOP)
        return k < 8 ? put_s(put_s(b, "LOOP|"), NUM[k]) : put_s(b, k == 11 && row_is() >= 0 ? "REST" : k == 15 && row_is() >= 0 ? "DELETE|LINE" : OPEN[k - 8]);
    if (m == M_NOO)
        return ui.page == PG_SEQ ? put_n(put_s(b, "STEP|"), k + 1, 0) : put_s(b, "PLAY");
    if (k >= 8 && k < 12)
        return put_s(put_n(put_s(b, "TAKE "), k - 7, 0), "|");
    if (k < 8) {
        const char *s = m == M_PER ? HOLD[k] : TN_SCENE[k == 7 && scene == 7 ? TN_STATION : k];
        while (*s) {
            *b++ = *s == ' ' ? '|' : *s;
            s++;
        }
        *b = 0;
        return b;
    }
    return m == M_PER && !(plat_buttons() >> B_SEL & 1u) ? put_s(b, LOOP[k - 12]) : m == M_TAB || m == M_PER ? put_s(put_s(b, label(k - 12)), "|START") : put_s(b, k == 13 && core.still ? "LET|GO" : GEN[k - 12]);
}

[[clang::export_name("web_labels")]] const char *web_labels(void);   /* (the host build takes __attribute__ away: plat_host.c) */
const char *web_labels(void)
{
    static const char *const REST[5] = { "ALL|BACK", "THIS|OFF", "SOLO", "MODE|BEFORE", "NEXT|MODE" };
    static char all[2560];
    char *b = all, t[48];
    int i, m = tn_mode(&core), own = one_sound(ui.page) && ui.page != PG_NOO && !(plat_buttons() >> B_SEL & 1u);
    for (i = 0; i < 16; i++)
        b = put_s(put_white(put_who(b, 'w', i, (m == M_GEN || m == M_TAB) && i < 12 ? (i == (coming() / 4 < 8 ? coming() / 4 : 7) || i == 8 + (coming() & 3) ? 2 : 1) : 1), i), "\n");
    for (i = 0; i < 11; i++) {
        b = put_who(b, 'k', i, i < 6 ? (m == M_NOO ? (core.picked == i ? 2 : 1) : is_off(i) ? 1 : 2) : i == 8 && core.alone ? 2 : 1);
        b = i < 6 ? put_s(put_s(b, LANE[i]), core.alone ? (core.alone == i + 1 ? "|SOLO" : "") : m == M_NOO ? (core.picked != i ? "" : station() ? (core.mute >> i & 1 ? "|BACK" : is_away(i) ? "|IN" : "|OFF") : "|SOLO?") : core.mute >> i & 1 ? "|BACK" : out_again(i) ? "|OFF" : is_away(i) ? "|IN" : m == M_GEN ? "|FOR NOW" : "|OFF") : put_s(b, REST[i - 6]);
        *b++ = '\n';
    }
    for (i = 0; i < 14; i++)
        if (BTN_AT[i] != B_PLAY)         /* (PLAY STOP says so itself) */
            b = put_s(put_s(put_who(b, 'b', BTN_AT[i], 1), btn_says(i)), "\n");
    b = put_s(put_who(b, 'e', EN_SELECT, 1), plat_buttons() >> B_SEL & 1u ? "MODE\n" : ui.page == PG_LOOP ? "WHICH LINE\n" : m == M_NOO ? "WHICH SOUND\n" : "PAGE\n");
    b = put_who(b, 'e', EN_ALGO, 1);
    b = own ? put_s(put_s(b, "PRESET: "), preset_name(t, ui.page)) : put_s(put_s(b, "TAKE: "), tn_take_name(coming()));
    b = put_who(put_s(b, "\n"), 'e', EN_PRESET, 1);
    b = own ? put_s(b, ui.page == PG_ENV ? "SHORT / LONG" : ui.page == PG_LFO ? "WHAT IT MOVES" : ui.page == PG_SEQ ? "WHOSE PATTERNS" : K_VOICE[engine_of(mine())].name)
            : put_s(put_s(b, "SCENE: "), TN_SCENE[coming() / 4]);
    *b++ = '\n';
    for (i = 0; i < 4; i++) {
        int id = id_of(ui.page, i);
        b = put_who(b, 'e', EN_K1 + i, 1);
        if (id >= 0)
            b = put_value(put_s(put_s(b, label(id)), ": "), id, dial_now(id));
        else if (ui.page == PG_LOOP) {
            float at;
            b = loop_value(put_s(put_s(b, LOOP_KNOB[loop_what()][i]), ": "), i, &at);
        }
        *b++ = '\n';
    }
    *b = 0;
    return all;
}
#endif

static void lights(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    uint32_t lit = 1u << SECT_BTN[PAGE[ui.page].sect], keys = 0, dim = 0, blink = plat_ms() / 250u & 1u;
    int k, m = tn_mode(&core), s = shown_step, now = coming();
    if (core.stopped ? blink : s >= 0 && s % 4 == 0)
        lit |= 1u << B_PLAY;
    if (core.hands.rec)
        lit |= 1u << B_REC;
    if (stays() && (core.again ? blink : core.still))
        lit |= 1u << B_REC;
    for (k = 0; k < 16; k++) {
        int on = 0;
        if (ui.page == PG_LOOP) {
            const hd_loop *o = loop_open();
            on = much() ? k < 16 * o->bars / hd_cell(o->bars) && hd_holes(&core, k) != 1 : k < 8 ? (core.hands.s.cur == k ? blink || !loop_has(k) : loop_has(k) != 0) : k < 11 ? o->kind == k - 8 : k == 11 ? row_is() >= 0 && core.hands.s.layer[row_is()].rest : k < 15 && o->speed == k - 12;
        } else if (m == M_NOO) {
            if (ui.page == PG_SEQ) {
                tn_sound own;
                const tn_sound *q = heard(&own);
                k_how how = { 0, 0, 0.0f, q->off, q->add };
                k_read_t o;
                k_read_in(&K_PHRASE[q->phrase], core.picked, &how, (uint32_t)k, &o);
                on = (o.c != '.') != (s % 16 == k);
            }
        } else if (k >= 8 && k < 12)
            on = (now & 3) == k - 8 && (core.land < 0 || blink);
        else if (m == M_PER)
            on = k < 8 ? TN_HELD(&core) >> k & 1 : k < 15 ? loop_open()->speed == k - 12 && loop_has(core.hands.s.cur) : 0;
        else
            on = (k == 13 && m == M_GEN && core.still) || (k < 8 && (now / 4 == k || (k == 7 && now / 4 > 7 && plat_ms() / 125u & 1u)));   /* (the ninth scene: the eighth key, winking) */
        if (on)
            keys |= 1u << WHITE[k];
        else
            dim |= 1u << WHITE[k];
    }
    for (k = 0; k < 11; k++)
        if (k < 6 ? (m == M_NOO ? core.picked == k : !is_off(k)) : k == 8 && core.alone)
            keys |= 1u << BLACK[k];
        else
            dim |= 1u << BLACK[k];
    plat_lights(lit, keys, (1u << NB) - 1u, dim, 1);
}

static void input(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    uint32_t btn = plat_buttons(), keys = plat_keys(), hit = btn & ~ui.btn, off = ui.btn & ~btn, down = keys & ~ui.keys, up = ui.keys & ~keys;
    int32_t e;
    int k, m = tn_mode(&core);
    ui.btn = btn;
    ui.keys = keys;
    if (m != ui.mode) {                  /* the machine has moved: its own screen, unless a button asked for another of its pages */
        ui.mode = m;
        if (!ui.stay)
            go(m);
        ui.stay = 0;
        app_say(TN_MODE[m], "");
    }
    for (k = 0; k < 4; k++)
        if ((e = plat_enc(EN_K1 + k)) != 0) {
            if (ui.page == PG_LOOP)
                loop_turn(k, e);
            else if (!k && ui.page == PG_TAB && btn >> B_SEL & 1u) {   /* COFFEE TABLE's one more: how far from home. Turned with no small loops in FROM, they come */
                ui.used = 1;
                if (!small_far())
                    ask(O_DIAL, P_ROAM, core.p[P_ROAM] | TN_YOURS | TN_ITS);
                turn(P_LEAN, e);
            } else
                turn(id_of(ui.page, k), e);
        }
    if (hit >> B_SEL & 1u)               /* (first: another button in the same look counts it as held) */
        button(B_SEL);
    for (k = 0; k < NB; k++)
        if (k != B_SEL && hit >> k & 1u)
            button(k);
    if ((hit | off) >> B_SEL & 1u)
        ui.redraw = 1;
    if (off >> B_SEL & 1u && !ui.used)
        go(ui.page == PG_SEL ? PG_SEL2 : ui.page == PG_SEL2 ? PG_MIX : ui.page == PG_MIX ? PG_HAB : ui.page == PG_HAB ? PG_HAB2 : ui.page == PG_HAB2 ? PG_WAS : ui.page == PG_WAS ? PG_KEYS : ui.page == PG_KEYS ? m : PG_SEL);
    save_key((int)(btn >> B_SAVE & 1u));
    home_key((int)(btn >> B_HOME & 1u));
    rec_key((int)(btn >> B_REC & 1u));
    for (k = 0; k < 16; k++)
        if ((down | up) >> WHITE[k] & 1u)
            white(k, (int)(down >> WHITE[k] & 1u));
    for (k = 0; k < 11; k++)
        if (down >> BLACK[k] & 1u)
            black(k);
        else if (k < 6 && up >> BLACK[k] & 1u)
            black_up(k);
    black_held();
    if ((e = plat_enc(EN_SELECT)) != 0) {
        int by = e > 0 ? 1 : -1;
        if (btn >> B_SEL & 1u) {
            ui.used = 1;
            mode_by(by);
        } else if (ui.bare && ui.page == PG_TAB && m == M_TAB && other_picture()) {
        } else if (ui.page == PG_LOOP) {
            loop_row(by);
        } else if (m == M_NOO) {
            pick((core.picked + by + KL_N) % KL_N);
            if (!one_sound(ui.page) && ui.page != PG_FX2)
                go(PG_NOO);
        } else {                         /* this mode's screen, the levels, the room, the time, and the two to read */
            static const uint8_t ROUND[11] = { 0, PG_SEL, PG_SEL2, PG_MIX, PG_HAB, PG_HAB2, PG_FX, PG_FX2, PG_GLO, PG_WAS, PG_KEYS };
            for (k = 10; k > 0 && ROUND[k] != ui.page; k--) { }
            k = (k + by + 11) % 11;
            go(k ? ROUND[k] : m);
        }
    }
    if ((e = plat_enc(EN_ALGO)) != 0)
        wheel(0, e > 0 ? 1 : -1);
    if ((e = plat_enc(EN_PRESET)) != 0)
        wheel(1, e > 0 ? 1 : -1);
    lights();
}

void app_input_only(void) { input(); }

/* ----------------------------------------------------------------- picture --- */
static uint16_t hue(int m, int pct)      /* a mode's colour, so much of it over the ground */
{
    const uint8_t *h = HUE[m & 3];
    return RGB(16 + (h[0] - 16) * pct / 100, 15 + (h[1] - 15) * pct / 100, 19 + (h[2] - 19) * pct / 100);
}
static uint16_t ink(const k_cut *k, int pct)
{
    return RGB(16 + (k->r - 16) * pct / 100, 15 + (k->g - 15) * pct / 100, 19 + (k->b - 19) * pct / 100);
}

static void line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, uint16_t c)
{
    int32_t dx = x1 - x0, dy = y1 - y0, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, n = ax > ay ? ax : ay, i;
    if (!n)
        cv_rect(x0, y0, w, w, c);
    for (i = 0; i < n; i++)
        cv_rect(x0 + (dx * i * 2 + (dx < 0 ? -n : n)) / (2 * n), y0 + (dy * i * 2 + (dy < 0 ? -n : n)) / (2 * n), w, w, c);
}

static void ball(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t y;
    for (y = -r; y <= r; y++) {
        int32_t w = (int32_t)p_sqrt((float)(r * r + r - y * y));
        cv_rect(cx - w, cy + y, 2 * w + 1, 1, c);
    }
}

static void fit(int32_t x, int32_t y, int32_t w, const char *s, uint16_t c)   /* a name in FONT_T, its end left off where it does not fit */
{
    char t[24];
    int n = 0;
    while (s[n] && n < 22) {
        t[n] = s[n];
        n++;
    }
    t[n] = 0;
    while (n > 1 && text_w(&FONT_T, t) > w)
        t[--n] = 0;
    cv_text(x, y, &FONT_T, t, c);
}

static const char *const REC_IN[4] = {"REC IN 1", "REC IN 2", "REC IN 3", "REC IN 4"};   /* a new loop begins on the bar */

static void draw_head(void)
{
    char t[64];
    const page_t *g = &PAGE[ui.page];
    const tn_state *q = &TN_STATE[core.state];
    int m = q->mode, i, main = ui.page <= PG_PER, sel = (int)(plat_buttons() >> B_SEL & 1u), now = coming();
    int32_t x;
    const char *s = t;
    uint16_t c = SAND;
    cv_begin(240, Y_PIC, GROUND);
    if (main) {                          /* the mode, and the state it is in */
        x = text_w(&FONT_B, TN_MODE[m]) + 9;
        cv_rect(X0, 0, x, 16, hue(m, 100));
        cv_text(X0 + 5, 0, &FONT_B, TN_MODE[m], GROUND);
        if (m <= M_TAB && core.went && !core.again)
            put_n(put_s(t, "BACK "), core.went - 1, 0);
        s = m > M_TAB ? q->name : core.again ? "AGAIN" : core.went ? t : core.still ? "STAYS" : q->name;
        cv_text(X0 + x + 7, 3, &FONT_T, s, hue(m, 100));
        x += X0 + 7 + text_w(&FONT_T, s);
        s = core.hands.s.wait ? "LOOPS WAIT" : "LOOPS";
        if (core.hands.rec)
            s = !ui.beats ? "REC" : ui.beats > 4 ? "REC: START" : REC_IN[ui.beats - 1];
        if ((core.hands.rec || loops_any()) && x + 8 + text_w(&FONT_T, s) < 199)   /* there are some: they go round in every mode */
            cv_text(198 - text_w(&FONT_T, s), 3, &FONT_T, s, core.hands.rec ? RED : core.hands.s.wait ? SAND : hue(M_PER, 100));
        s = t;
    } else {
        x = text_w(&FONT_XS, SECT[g->sect]) + 8;
        cv_rect(X0, 1, x, 15, hue(m, 100));
        cv_text(X0 + 4, 1, &FONT_XS, SECT[g->sect], GROUND);
        cv_text(X0 + x + 7, 1, &FONT_XS, g->name, PALE);
        s = ui.page == PG_VOICE ? "1/2" : ui.page == PG_VOICE2 ? "2/2" : ui.page < PG_SEL || ui.page > PG_HAB2 ? "" : 0;
        if (!s) {                        /* (the mixer is a third page where there is one) */
            put_s(put_n(put_s(put_n(t, ui.page - PG_SEL + 1, 0), "/"), 5, 0), "");
            s = t;
        }
        cv_text(X0 + x + 13 + text_w(&FONT_XS, g->name), 2, &FONT_T, s, SAND);
        if (core.hands.rec)
            cv_text(198 - text_w(&FONT_T, ui.beats ? "WAIT" : "REC"), 3, &FONT_T, ui.beats ? "WAIT" : "REC", RED);
    }
    for (i = 0; i < M_N; i++)            /* four squares: which of the modes it is */
        cv_rect(203 + 8 * i, 5, 6, 6, i == m ? hue(i, 100) : hue(i, 28));
    if (sel) {
        s = "SELECT: MODE   PRESET: SCENE";
        c = hue(m, 100);
    } else if (ui.note[0]) {
        s = ui.note;
        c = PALE;
    } else if (core.stopped)
        s = "STOPPED.  PLAY STARTS IT";
    else if (ui.page == PG_GLO && plat_cpu_pct())
        put_s(put_n(put_s(t, "CHIP "), (int32_t)plat_cpu_pct(), 0), "% BUSY");
    else if (ui.page == PG_KEYS || ui.page == PG_WAS)
        s = ui.page == PG_WAS ? "NEWEST FIRST.  SEL: THE KEYS" : "THEY WORK FROM HERE TOO";
    else if (core.alone) {               /* it stays on the screen for as long as it is so */
        put_s(put_s(put_s(t, "SOLO: "), LANE[core.alone - 1]), m == M_NOO ? ".  ITS KEY AGAIN: ALL BACK" : ".  A SOUND'S KEY: ALL BACK");
        s = t;
        c = PALE;
    } else {
        put_s(put_s(put_s(t, TN_SCENE[now / 4]), " / "), tn_take_name(now));
        put_s(put_n(put_s(t + 60, ""), (now & 3) + 1, 0), "/4");
        cv_text(232 - text_w(&FONT_T, t + 60), Y_NOTE + 2, &FONT_T, t + 60, SAND);
        c = RGB(TN_HUE[now / 4][0], TN_HUE[now / 4][1], TN_HUE[now / 4][2]);
    }
    cv_text(X0, Y_NOTE + 1, &FONT_T, s, c);
    cv_blit(0, 0);
}

static int small_ones(void)              /* does anything play over the kick and the low? */
{
    int l;
    for (l = KL_DUST; l < KL_N; l++)
        if (core.d[l].in > 0.1f && !is_shut(l))
            return 1;
    return 0;
}

static void draw_line(void)              /* under the picture: what is being turned, or what to try */
{
    static const char *const TRY[NPAGE][2] = {
        { "KEYS: 1-8 SCENES  9-12 TAKES  13 CHANGE NOW", "HOME: NEXT MODE   HOLD IT: JUST THE PICTURE" }, { "", "" },
        { "SELECT: WHICH SOUND   BLACK KEY TWICE: SOLO", "EDIT VOICE  ENV SHAPE  LFO MOVES  SEQ STEPS" }, { "", "" },
        { "PRESET: THE GENERATOR   ALGO: ITS PRESETS", "SAVE: MAKE THIS ONE OF YOURS" }, { "PRESET: THE GENERATOR   ALGO: ITS PRESETS", "SAVE: MAKE THIS ONE OF YOURS" },
        { "PRESET: SHORT OR LONG   ALGO: WHICH", "SAVE: MAKE THIS ONE OF YOURS" }, { "PRESET: WHAT IT MOVES   ALGO: HOW", "SAVE: MAKE THIS ONE OF YOURS" },
        { "KEYS: STEPS ON AND OFF", "PRESET: WHOSE PATTERNS   ALGO: WHICH" }, { "BLACK KEYS: OFF AND ON.  HOLD: SOLO", "SEL AGAIN: THE OTHER TWO" }, { "BLACK KEYS: OFF AND ON.  HOLD: SOLO", "SEL AGAIN: WHAT ELSE THERE IS" }, { "THE ONE YOU TURN COMES TO THE FRONT", "PLAYING BY ITSELF, IT MOVES ON, SLOWLY" }, { "ALL OFF AS IT COMES.  THE PICTURE: HOW FAR", "HABIT IS THE PICKED SOUND'S.  NOODLE PICKS" }, { "IT DRIFTS TO THE ONE, HOME, TO THE OTHER", "LINGER: HOW LONG IT STAYS.  REC: STAY HERE" },
        { "THE KICK STAYS OUTSIDE THE LID", "FX AGAIN: EACH SOUND'S OWN SHARE" }, { "", "GLO AGAIN: THE LOOPS WAIT" }, { "", "" }, { "", "" }, { "", "" },
        { "THE PICKED SOUND'S.  NOODLE PICKS", "TOP BAR: ECHO   UNDER IT: ROOM" } };
    static const char *const QUIET[QT_N] = { "", "NOT HEARD IN THIS SOLO", "HEARD ONCE MORE THAN KICK AND LOW PLAYS",
        "NOT HEARD WHILE WANDER AND TWO MINDS ARE OFF", "NOT HEARD WHILE FROM IS NOWHERE", "NOT HEARD WHILE IT STAYS", "NOT HEARD: NOBODY IS IN THE WAY JUST NOW", "NOT HEARD WHILE ROOM IS AT NOTHING",
        "NOT HEARD: NO HIT BETWEEN THE EIGHTHS", "NOT HEARD: NO SOUND WITH A NOTE PLAYS" };   /* (core.c, tn_quiet) */
    char t[72];
    int id = ui.turned;
    cv_begin(240, Y_DIAL - Y_LINE, GROUND);
    if (id >= 0) {
        const char *s = 0;
        put_value(put_s(put_s(t, label(id)), "  "), id, dial_heard(id));
        if (core.stopped)
            s = "STOPPED.  PLAY STARTS IT";
        else if (id >= D_FIELD ? core.mute >> core.picked & 1 || (core.alone && core.alone != core.picked + 1) : P_IS_LEVEL(id) && core.mute >> (id - P_LEVEL) & 1)
            s = station() ? "IT HAS LEFT.  ITS KEY CALLS IT BACK" : id >= D_FIELD ? "IT IS OFF.  TURN ON, AND IT COMES BACK" : "NOT HEARD: IT IS OFF (BLACK KEYS)";
        else if (id >= D_FIELD && id < D_FIELD + F_LEVEL && !mine()->level)
            s = "NOT HEARD: ITS LEVEL IS AT NOTHING";
        else if (needs(id))
            s = needs(id);
        else if (ui.edge)
            s = "THAT IS AS FAR AS IT GOES";
        else if (hand_on(id) >= 0)
            s = core.hands.rec ? "RECORDED.  SEQ: ITS LINE" : "YOURS WHILE YOU TURN IT.  SEQ: ITS LINE";
        else if ((id == P_SPACE || id == P_DEPTH) && !small_ones())
            s = "HEARD ONCE MORE THAN KICK AND LOW PLAYS";
        else if (id < D_FIELD && tn_quiet(&core, id))
            s = QUIET[tn_quiet(&core, id)];
        else if (id == P_ROAM && !core.p[P_OFTEN] && core.p[P_ROAM] && !small_far())
            s = "NOT HEARD WHILE OFTEN IS NEVER";
        else if (id >= P_LEAN && id < P_ROAM && !core.p[P_ROAM])
            s = "NOT HEARD WHILE FROM IS NOWHERE";
        cv_text(X0, 0, &FONT_XS, t, PALE);
        cv_text(X0, 15, &FONT_T, s ? s : says(id), s ? WARN : SAND);
    } else {
        cv_text(X0, 2, &FONT_T, one_sound(ui.page) && is_away(core.picked) ? "THIS SOUND WAITS.  TURN A DIAL: IT COMES IN" :
                station() && ui.page == PG_NOO ? "SELECT: WHICH TRAIN   ITS KEY AGAIN: IT LEAVES" : TRY[ui.page][0], SAND);
        cv_text(X0, 15, &FONT_T, station() && ui.page == PG_NOO ? "HOLD ITS KEY: SOLO   EDIT: ITS VOICE" :
                ui.page == PG_HAB2 && !stays() ? "LINGER: HOW LONG IT STAYS THERE" :
                ui.page == PG_GLO && core.hands.s.wait ? "GLO AGAIN: THE LOOPS GO ROUND" : TRY[ui.page][1], SAND);
    }
    cv_blit(0, Y_LINE);
}

static void dial_dot(int32_t cx, int32_t cy, int i, int r, int32_t w, uint16_t c)
{
    uint32_t ph = (uint32_t)(225 + 2 * i) * 11930465u;   /* 270 degrees from the lower left, 2 a step; r in half pixels */
    float sn = p_sin(ph), cs = p_sin(ph + 0x40000000u);
    cv_rect(cx + (int32_t)(sn * 0.5f * (float)r + 64.5f) - 64 - w / 2, cy - (int32_t)(cs * 0.5f * (float)r + 64.5f) + 64 - w / 2, w, w, c);
}

/* what something else moves (an LFO, a loop, the wandering, the four big dials) shows where it is as well as where it was set, as in GNOMON:
 * a thin ring for how far it has been lately, and a dot for now. a < 0: nothing moves it */
static int look_ways(void)               /* 1: it is time to draw them again */
{
    float w = p_clamp((float)since(ui.way_at) * (1.0f / 3000.0f), 0.0f, 1.0f);
    int k, sum = 0;
    ui.way_at = plat_ms();
    for (k = 0; k < 4; k++) {
        int id = id_of(ui.page, k), lo, hi;
        float at, set;
        if (id < 0) {
            ui.way[k].id = id;
            continue;
        }
        ends(id, &lo, &hi);
        at = id >= D_FIELD ? tn_field_live(&core, id - D_FIELD) : tn_live(&core, id);
        at = 135.0f * p_clamp((at - (float)lo) / (float)(hi - lo), 0.0f, 1.0f);
        set = 135.0f * p_clamp((float)(dial(id) - lo) / (float)(hi - lo), 0.0f, 1.0f);
        if (ui.way[k].id != id || ui.way[k].who != core.picked) {
            ui.way[k].id = id;           /* (from the next look on: the core may not have come to this sound yet) */
            ui.way[k].who = core.picked;
            at = ui.way[k].lo = ui.way[k].hi = set;
        } else if (ui.way[k].set != dial(id))
            ui.way[k].lo = ui.way[k].hi = at;   /* the hand turned it: how far it went before was round another place */
        ui.way[k].set = dial(id);
        ui.way[k].lo += w * (at - ui.way[k].lo);
        ui.way[k].hi += w * (at - ui.way[k].hi);
        ui.way[k].lo = at < ui.way[k].lo ? at : ui.way[k].lo;
        ui.way[k].hi = at > ui.way[k].hi ? at : ui.way[k].hi;
        ui.way[k].at = (int)(at + 0.5f);
        /* (a scene's dials lean on a sound a little all the time: standing still and near by, that is not worth a ring) */
        ui.way[k].a = ui.way[k].hi - ui.way[k].lo > 2.0f || set - ui.way[k].lo > 13.0f || ui.way[k].hi - set > 13.0f ? (int)(ui.way[k].lo + 0.5f) : -1;
        ui.way[k].b = (int)(ui.way[k].hi + 0.5f);
        sum = sum * 137 + (ui.way[k].a < 0 ? 0 : 1 + ui.way[k].at + 7 * ui.way[k].a + 11 * ui.way[k].b);
    }
    if (sum == ui.ways || since(ui.ways_at) < 70)
        return 0;
    ui.ways = sum;
    ui.ways_at = plat_ms();
    return 1;
}

static void one_dial(int k, const char *s, const char *t, int at, int hot, uint16_t c)   /* its name, where it is, 0..135, and in words */
{
    int i, r;
    int32_t cx = 30 + 60 * k;
    cv_text(cx - text_w(&FONT_T, s) / 2, 0, &FONT_T, s, hot ? PALE : SAND);
    for (i = 0; i <= 135; i++)
        for (r = 20; r <= 26; r++)
            dial_dot(cx, 28, i, r, 1, i <= at ? (hot ? PALE : c) : RIM);
    for (r = 6; r <= 21; r++)
        dial_dot(cx, 28, at, r, 2, PALE);
    cv_text(within(cx - text_w(&FONT_T, t) / 2, 1, 239 - text_w(&FONT_T, t)), 48, &FONT_T, t, PALE);
}

static void draw_dials(void)
{
    char t[48];
    int k, i, m = tn_mode(&core);
    cv_begin(240, 240 - Y_DIAL, GROUND);
    for (k = 0; k < 4; k++) {
        int id = id_of(ui.page, k), v, lo, hi;
        int32_t cx = 30 + 60 * k;
        if (id < 0)
            continue;
        v = dial_now(id);
        ends(id, &lo, &hi);
        if (id == D_FIELD + F_NAME)      /* (its row says it, and the line over the dial) */
            put_n(put_s(put_n(t, v + 1, 0), "/"), TN_NAMES, 0);
        else
            put_value(t, id, v);
        one_dial(k, PAGE[ui.page].k[k] >= D_ROLE && !a_train() ? ROLE_LABEL[PAGE[ui.page].k[k] - D_ROLE] : label(id), t,
                 (int)(135.0f * p_clamp((float)(v - lo) / (float)(hi - lo), 0.0f, 1.0f) + 0.5f), ui.turned == id, hand_on(id) >= 0 && core.hands.rec ? RED : hue(m, 100));
        if (ui.way[k].id == id && ui.way[k].a >= 0) {
            for (i = ui.way[k].a; i <= ui.way[k].b; i++)
                dial_dot(cx, 28, i, 31, 1, WARN);
            dial_dot(cx, 28, ui.way[k].at, 24, 5, WARN);
        }
    }
    cv_blit(0, Y_DIAL);
}

static float lit_of(int l) { return p_clamp(core.b.lane[l].lit, 0.0f, 1.0f); }
#include "look.h"                        /* what a sound's own dials do to its pictures */

static void draw_cut(const k_cut *k, int l, int32_t x, int32_t y, int32_t w, int32_t h, float dim, uint16_t ground)
{
    k_cell q;
    q.x = x; q.y = y; q.w = w; q.h = h;
    {
        uint8_t was[3] = { k->r, k->g, k->b }, c[3];
        dyed(&looks_[l], was, c);
        q.r = c[0]; q.g = c[1]; q.b = c[2];
    }
    q.lit = lit_of(l);
    q.weight = looks_[l].push;
    q.dim = dim * (0.45f + 0.55f * looks_[l].level);
    q.seed = (uint32_t)(l * 16 + 3);
    q.ms = plat_ms();
    k_look(k->look, &q);
    slits(l, x, y, w, h, ground);
}

/* the four dials' places, and the board (GENERATIVE and NOODLE draw it too). The middle of a dial is the take as it was written */
#include "world.h"

/* GENERATIVE: the six of them, each on its way from one sound to another. In DEPARTURES, the board */
static const char *put_loop(char *t, int n) { put_n(put_s(t, "LOOP "), n, 0); return t; }
static void draw_gen(void)
{
    int l;
    cv_begin(240, H_PIC, GROUND);
    for (l = 0; l < KL_N && station(); l++)
        board_row(l, 19 * l, 19, 240, 0);
    for (l = station() ? KL_N : 0; l < KL_N; l++) {
        const tn_drift *d = &core.d[l];
        const k_cut *k = &K_CUT[tn_heard(&core, l)->cut];
        int32_t x = 2 + 79 * (l % 3), y = 57 * (l / 3), w;
        float in = is_shut(l) ? 0.0f : d->in;
        char t2[12];
        cv_rect(x, y, 78, 55, FAINT);
        draw_cut(k, l, x + 3, y + 3, 72, 27, 0.25f + 0.75f * in, FAINT);
        edge_of(l, x, y, 78, 55, ink(k, (int)(80.0f * in * looks_[l].hit)));
        fit(x + 4, y + 30, 72, k->name, in > 0.5f ? PALE : RIM);
        if (is_shut(l))
            fit(x + 4, y + 41, 72, "OFF", WARN);
        else if (hd_loops_on(&core, l) && (!(plat_ms() >> 11 & 1u) || !(d->kin >= 0 && d->lean > 0.04f))) {   /* (in turn with what it leans to) */
            char t[12];
            int on = hd_loops_on(&core, l), n = 1;
            if (on & (on - 1))
                put_s(t, "LOOPS");
            else {
                while (on >>= 1) n++;
                put_n(put_s(t, "LOOP "), n, 0);
            }
            fit(x + 4, y + 41, 72, t, hue(M_PER, 100));
        } else if (tn_small(&core, l) && d->on)   /* what passes just now: one of theirs, or its own */
            fit(x + 4, y + 41, 72, tn_small(&core, l) > HD_LOOPS ? "A SMALL LOOP" : put_loop(t2, tn_small(&core, l)), hue(M_PER, 100));
        else if (!d->on || in < 1.0f)
            fit(x + 4, y + 41, 72, d->on ? "COMING IN" : d->wants ? "CHANGING" : in > 0.0f ? "GOING" : "FOR NOW", hue(M_GEN, 80));
        else if (d->kin >= 0 && d->lean > 0.04f)
            fit(x + 4, y + 41, 72, K_CUT[d->kin].name, ink(&K_CUT[d->kin], 30 + (int)(110.0f * d->lean) > 100 ? 100 : 30 + (int)(110.0f * d->lean)));
        w = (int32_t)(78.0f * d->lean);  /* how far it has come toward that one */
        cv_rect(x, y + 53, 78, 2, RIM);
        cv_rect(x, y + 53, w, 2, d->kin >= 0 ? ink(&K_CUT[d->kin], 100) : hue(M_GEN, 100));
    }
    cv_blit(0, Y_PIC);
}

/* COFFEE TABLE: the place, with its four dials in it (world.h). The middle is the take as it was written */
#include "shapes.h"                      /* and lf1m's own picture for it, where there is one */
static int drawn(void) { int s = core.hand.name / TN_TAKES; return SHAPED[s] && set.looks[s >> 3] >> (s & 7) & 1; }
static void place(const float *v, int32_t top, int32_t h)
{
    int s = core.hand.name / TN_TAKES;
    if (drawn())
        shape_of(s, v, top, 240, h);
    else
        world(s, v, top, 240, h);
}
static int other_picture(void)           /* in just the picture, SELECT: the place, or lf1m's. SAVE keeps it, with the rest */
{
    int s = core.hand.name / TN_TAKES;
    if (!SHAPED[s])
        return 0;
    set.looks[s >> 3] ^= (uint8_t)(1u << (s & 7));
    ui.named_at = plat_ms() | 1u;
    ui.redraw = 1;
    app_say(drawn() ? SHAPED[s] : "THE PLACE", "");
    return 1;
}

static void dials_now(float *v)          /* the four, 0..1, as they are heard */
{
    int i;
    for (i = 0; i < 4; i++)
        v[i] = 0.01f * p_clamp(core.dial[i], 0.0f, 100.0f);
}

static void draw_tab(void)
{
    const uint8_t *hues = TN_HUE[core.hand.name / TN_TAKES];
    float v[4];
    char far[40];
    int i;
    put_value(put_s(far, "HOW FAR FROM HOME  "), P_LEAN, core.p[P_LEAN]);
    cv_begin(240, 240 - Y_PIC, GROUND);
    dials_now(v);
    place(v, 0, 110);
    cv_rect(0, 110, 240, 240 - Y_PIC - 110, GROUND);   /* (what is in it may hang out of it) */
    for (i = 0; i < 4; i++) {
        const tn_big *q = big(i);
        int32_t x = 4 + 59 * i, now = x + (int32_t)(54.0f * v[i]), set = x + 54 * tn_dial(&core, i) / 100, hot = ui.turned == i;
        const felucca_font_t *f = text_w(&FONT_B, q->name) > 57 ? &FONT_XS : &FONT_B;
        cv_text(x + 28 - text_w(f, q->name) / 2, 113, f, q->name, hot ? PALE : SAND);
        cv_rect(x, 134, 55, 5, FAINT);
        cv_rect(x, 134, now - x + 1, 5, of_scene(hues, hot ? 1.0f : 0.6f));
        cv_rect(x + 54 * core.hand.big[i] / 100, 140, 1, 3, RIM);   /* where it starts */
        cv_rect(set - 1, 131, 3, 11, PALE);
        if (now - set > 2 || set - now > 2) {   /* moved by something else: it was set there, and it is here */
            cv_rect(now - 3, 131, 7, 1, WARN);
            cv_rect(now - 3, 141, 7, 1, WARN);
            cv_rect(now - 3, 131, 1, 11, WARN);
            cv_rect(now + 3, 131, 1, 11, WARN);
        }
        cv_text(x + 28 - text_w(&FONT_T, v[i] < 0.5f ? q->lo : q->hi) / 2, 145, &FONT_T, v[i] < 0.5f ? q->lo : q->hi, v[i] < 0.4f || v[i] > 0.6f ? of_scene(hues, 0.95f) : RIM);
    }
    cv_text(X0, 163, &FONT_T, ui.turned >= 0 && ui.turned < 4 ? says(ui.turned) : ui.turned == P_LEAN ? far : tn_says(&core), hue(M_TAB, 100));
    cv_text(X0, 177, &FONT_T, "PRESET: ANOTHER SCENE   ALGO: ITS TAKES", SAND);
    cv_text(X0, 191, &FONT_T, "SEL + FIRST KNOB: HOW FAR FROM HOME", SAND);
    cv_blit(0, Y_PIC);
}

static void draw_strip(int l, int32_t x, int32_t y, int32_t cw, int32_t h, int from, int n)   /* a pattern, as it plays */
{
    const tn_sound *s = tn_heard(&core, l);
    const k_cut *k = &K_CUT[s->cut];
    k_how how = core.b.lane[l].how;
    k_read_t o;
    uint32_t base = core.b.step ? (core.b.step - 1u) & ~15u : 0u;
    int i, at = shown_step;
    float lit = lit_of(l);
    for (i = 0; i < n; i++) {
        int here = at >= 0 && at == i;
        k_read_in(&K_PHRASE[s->phrase], l, &how, base + (uint32_t)(from + i), &o);
        if (o.c == '.')
            cv_rect(x + i * cw, y + h - 3, cw - 1, 2, here ? SAND : i % 4 ? RGB(44, 40, 48) : RIM);
        else {
            int32_t bh = o.c == 'X' ? h - 1 : o.c == 'o' ? h / 2 : h * 3 / 4;
            cv_rect(x + i * cw, y + h - 1 - bh, cw - 1, bh, here ? PALE : ink(k, is_off(l) ? 22 : 55 + (int)(30.0f * lit)));
        }
    }
}

/* NOODLE: the six patterns, and the one in hand */
static void draw_noo(void)
{
    int l;
    cv_begin(240, H_PIC, GROUND);
    for (l = 0; l < KL_N; l++) {
        int32_t y = 19 * l, on = core.picked == l;
        const k_cut *k = &K_CUT[tn_heard(&core, l)->cut];
        if (station()) {
            board_row(l, y, 19, 240, on);
            continue;
        }
        if (on) {
            cv_rect(0, y, 240, 18, RGB(46, 42, 56));
            cv_rect(0, y, 3, 18, hue(M_NOO, 100));
        }
        fit(X0, y + 3, 70, k->name, on ? PALE : is_off(l) ? RIM : SAND);
        draw_strip(l, 80, y + 2, 9, 15, 0, 16);
        cv_rect(228, y + 16 - (int32_t)(14.0f * lit_of(l)), 7, (int32_t)(14.0f * lit_of(l)) + 1, ink(k, 90));
    }
    cv_blit(0, Y_PIC);
}

/* PERFORMANCE: two pads (knobs 1 2 and 3 4), and what the first eight keys do while they are down */
static void draw_per(void)
{
    int p, i;
    char t[40];
    cv_begin(240, 240 - Y_PIC, GROUND);
    for (p = 0; p < 2; p++) {
        int32_t x = 2 + 120 * p, y = 0, w = 116, h = 104, ix = x + 6, iy = y + 16, iw = w - 13, ih = h - 34, cx, cy, px = 0, py = 0;
        int a = 2 * p, b = a + 1, ya = hd_layer_of(&core, HD_BIG, a), yb = hd_layer_of(&core, HD_BIG, b), n = HD_PT * loop_open()->bars;
        int round = tn_round(&core, a) | tn_round(&core, b) << 1, live = core.hands.rec && (hand_on(a) >= 0 || hand_on(b) >= 0);
        cv_rect(x, y, w, h, FAINT);
        cv_rect(x, y, w, 1, live ? RED : round ? hue(M_PER, 100) : RIM);
        cv_rect(ix + iw / 2, iy, 1, ih + 1, RGB(60, 54, 64));
        cv_rect(ix, iy + ih / 2, iw, 1, RGB(60, 54, 64));
        if (round && (ya >= 0 || yb >= 0))
            for (i = 0; i < 80; i++) {   /* the way the open loop takes them: one on one of the two is a line across the other */
                const int at = i * (n - 1) / 79;
                float xv = p_clamp((float)core.p[a] + core.sway[a] + (ya < 0 ? 0.0f : 100.0f * hd_line_at(&core, ya, at)), 0.0f, 100.0f);
                float yv = p_clamp((float)core.p[b] + core.sway[b] + (yb < 0 ? 0.0f : 100.0f * hd_line_at(&core, yb, at)), 0.0f, 100.0f);
                cx = ix + (int32_t)(0.01f * xv * (float)iw);
                cy = iy + ih - (int32_t)(0.01f * yv * (float)ih);
                if (i)
                    line(px, py, cx, cy, 1, hue(M_PER, 30 + 65 * i / 80));
                px = cx;
                py = cy;
            }
        cx = ix + iw * core.hand.big[a] / 100;   /* where the preset has it */
        cy = iy + ih - ih * core.hand.big[b] / 100;
        cv_rect(cx - 3, cy, 7, 1, SAND);
        cv_rect(cx, cy - 3, 1, 7, SAND);
        cx = ix + (int32_t)(0.01f * core.dial[a] * (float)iw);
        cy = iy + ih - (int32_t)(0.01f * core.dial[b] * (float)ih);
        ball(cx, cy, 3 + (int32_t)(4.0f * lit_of(p ? KL_LOW : KL_DUST)), live ? RED : hue(M_PER, 100));
        ball(cx, cy, 1, PALE);
        put_s(put_s(put_s(t, label(a)), " X "), label(b));
        cv_text(x + 6, y + 2, &FONT_T, t, SAND);
        put_n(put_s(put_n(t, (int32_t)(core.dial[a] + 0.5f), 0), "  "), (int32_t)(core.dial[b] + 0.5f), 0);
        cv_text(x + 6, y + h - 15, &FONT_T, t, PALE);
        if (live)
            put_s(t, "REC");
        else if (round)
            put_s(put_n(t, loop_open()->bars, 0), loop_open()->bars == 1 ? " BAR" : " BARS");
        else
            t[0] = 0;
        cv_text(x + w - 6 - text_w(&FONT_T, t), y + h - 15, &FONT_T, t, live ? RED : hue(M_PER, 100));
    }
    if (core.hands.rec || loop_has(core.hands.s.cur)) {   /* how far round the open one is */
        cv_rect(2, 106, 236, 2, FAINT);
        cv_rect(2, 106, (int32_t)(236.0f * core.hands.play[core.hands.s.cur].at / (float)(HD_PT * loop_open()->bars)), 2, core.hands.rec ? RED : hue(M_PER, 100));
    }
    for (i = 0; i < TN_HOLDS; i++) {
        int32_t x = 2 + 59 * (i & 3), y = 110 + 27 * (i >> 2);
        int on = TN_HELD(&core) >> i & 1;
        cv_rect(x, y, 57, 24, on ? hue(M_PER, 100) : FAINT);
        cv_text(x + 3, y + 1, &FONT_T, NUM[i], on ? GROUND : hue(M_PER, 100));
        cv_text(x + 3, y + 11, &FONT_T, TN_HOLD[i], on ? GROUND : PALE);
    }
    for (i = 0; i < TN_HOLDS && !(TN_HELD(&core) >> i & 1); i++) { }
    if (i < TN_HOLDS)
        cv_text(X0, 168, &FONT_T, TN_HOLD_SAY[i], PALE);
    else if (ui.turned >= 0 && ui.turned < 4)
        cv_text(X0, 168, &FONT_T, says(ui.turned), PALE);
    else
        cv_text(X0, 168, &FONT_T, tn_says(&core), hue(M_PER, 100));
    cv_text(X0, 184, &FONT_T, plat_buttons() >> B_SEL & 1u ? "13-16: THAT DIAL BACK ON THE PRESET" : "SEQ: THE LOOP   SEL + 13-16: DOTS HOME", SAND);
    cv_blit(0, Y_PIC);
}

static void draw_which(void)             /* which sound the page is about: all six, that one lit */
{
    int l;
    for (l = 0; l < KL_N; l++) {
        int on = core.picked == l;
        cv_rect(2 + 40 * l, 0, 37, 13, on ? hue(M_NOO, 100) : FAINT);
        cv_text(2 + 40 * l + 18 - text_w(&FONT_T, LANE[l]) / 2, 0, &FONT_T, LANE[l], on ? GROUND : SAND);
    }
}

static void draw_voice(void)
{
    const tn_sound *s = mine();
    const k_cut *k = &K_CUT[s->cut];
    char t[24];
    uint8_t all[TN_MANY];
    int i, is = tn_preset_is(&core, named(1)), n = tn_presets(&core, k->voice, all), at, x = 104, y = 34;
    cv_begin(240, H_PIC, GROUND);
    draw_which();
    cv_rect(2, 17, 94, 94, FAINT);
    draw_cut(k, core.picked, 8, 23, 82, 82, 1.0f, FAINT);
    cv_text(104, 16, &FONT_B, K_VOICE[k->voice].name, hue(M_NOO, 100));
    for (at = 0; at < n - 1 && all[at] != (is < 0 ? s->cut : is); at++) { }
    put_n(put_s(put_n(t, at + 1, 0), "/"), n, 0);
    cv_text(236 - text_w(&FONT_T, t), 18, &FONT_T, t, SAND);
    for (i = within(at - 3, 0, n > 6 ? n - 6 : 0); i < n && y < 108; i++, y += 13) {   /* its presets, one under the other */
        if (i == at)
            cv_rect(x - 3, y, 137, 13, RGB(46, 42, 56));
        cv_text(x, y, &FONT_T, voice_name(t, all[i]), i == at ? PALE : all[i] >= 100 && all[i] < 200 ? hue(M_NOO, 100) : SAND);
        if (i == at && is < 0)
            cv_text(236 - text_w(&FONT_T, "BENT"), y, &FONT_T, "BENT", WARN);
    }
    cv_blit(0, Y_PIC);
}

static void draw_env(void)               /* a hit, over time: the width is as long as it takes */
{
    tn_sound own;
    const tn_env *e = &heard(&own)->env;
    const k_shape *w = &core.b.lane[core.picked].env;
    char t[24];
    float all, a = (float)e->attack, h = (float)e->hold, f = (float)e->fade, fl = 0.01f * (float)e->floor;
    int32_t x, px = 6, py = a > 0.0f ? 106 : 40, y;   /* up over ATTACK, HOLD, down over DECAY to SUSTAIN, there it stays */
    const int flat = !e->attack && e->floor >= 100;
    cv_begin(240, H_PIC, GROUND);
    draw_which();
    cv_rect(2, 17, 236, 94, FAINT);
    all = a + h + f * 1.15f;
    all = all < 60.0f ? 60.0f : all;
    for (x = 0; x < 228; x += 3) {
        float at = all * (float)x / 228.0f, v = at < a ? at / a : at < a + h ? 1.0f : fl + (1.0f - fl) * p_exp2(-10.0f * (at - a - h) / (f > 1.0f ? f : 1.0f));
        y = 106 - (int32_t)(66.0f * v);
        cv_rect(6 + x, y, 3, 107 - y, hue(M_NOO, 24));
        line(px, py, 6 + x, y, 2, hue(M_NOO, 100));
        px = 6 + x;
        py = y;
    }
    y = 106 - (int32_t)(66.0f * p_clamp(w->now, 0.0f, 1.0f));   /* where it is, now */
    cv_rect(2, y, 236, 1, flat ? RIM : PALE);
    cv_text(X0, 19, &FONT_B, preset_name(t, PG_ENV), PALE);
    if (!flat) {
        char u[16];
        put_unit(u, (int)all, 0, "MS");
        cv_text(232 - text_w(&FONT_T, u), 21, &FONT_T, u, SAND);
    }
    cv_blit(0, Y_PIC);
}

static void draw_lfo(void)
{
    const char *to;
    tn_sound own;
    const tn_sound *s = heard(&own);
    const tn_lfo *w = &s->lfo;
    char t[24];
    uint32_t lap = core.lfo_lap[core.picked];
    int32_t x, px = 0, py = 0, y, amp = 34 * w->depth / 100;
    cv_begin(240, H_PIC, GROUND);
    draw_which();
    cv_rect(2, 17, 236, 94, FAINT);
    cv_rect(6, 74, 228, 1, RIM);
    for (x = 0; x < 228; x += 2) {       /* two rounds, the one it is in and the next */
        float at = (float)x / 114.0f, u, v, a, b;
        uint32_t q = lap + (at >= 1.0f);
        u = at >= 1.0f ? at - 1.0f : at;
        a = 2.0f * k_hash(q, core.picked, 71u) - 1.0f;
        b = 2.0f * k_hash(q + 1u, core.picked, 71u) - 1.0f;
        v = w->shape == SH_FALLS ? 1.0f - 2.0f * u : w->shape == SH_RISES ? 2.0f * u - 1.0f : w->shape == SH_STEPS ? a : w->shape == SH_SQUARE ? (u < 0.5f ? 1.0f : -1.0f) :
            w->shape == SH_WANDERS ? a + (b - a) * u * u * (3.0f - 2.0f * u) : w->shape == SH_FLOODS ? 2.0f * p_clamp((0.38f - 0.5f * p_sin((uint32_t)(u * 4294900000.0f) + 0x40000000u)) * 1.25f, 0.0f, 1.0f) - 1.0f :
            p_sin((uint32_t)(u * 4294900000.0f));
        y = 74 - (int32_t)(v * (float)amp);
        if (x)
            line(px, py, 6 + x, y, 2, hue(M_NOO, at < 1.0f ? 100 : 40));
        px = 6 + x;
        py = y;
    }
    if (w->depth)
        ball(6 + (int32_t)(114.0f * core.lfo_at[core.picked]), 74 - (int32_t)(34.0f * core.lfo[core.picked]), 4, PALE);
    cv_text(X0, 19, &FONT_B, preset_name(t, PG_LFO), PALE);
    to = tn_to_name(K_CUT[s->cut].voice, tn_field(s, F_TO));
    cv_text(232 - text_w(&FONT_T, to), 21, &FONT_T, to, hue(M_NOO, 100));
    if (w->depth && tn_by_hits(s))   /* (the ball jumps: this dial is read as a hit begins, so each hit has a place of its own) */
        cv_text(X0, 97, &FONT_T, "A NEW PLACE WITH EVERY HIT", SAND);
    cv_blit(0, Y_PIC);
}

static void draw_seq(void)
{
    tn_sound own;
    const tn_sound *s = heard(&own);
    char t[40];
    cv_begin(240, H_PIC, GROUND);
    draw_which();
    cv_text(X0, 17, &FONT_B, K_PHRASE[s->phrase].name, PALE);
    put_s(put_s(t, "MADE FOR "), LANE[K_PHRASE[s->phrase].lane]);
    cv_text(232 - text_w(&FONT_T, t), 19, &FONT_T, t, SAND);
    draw_strip(core.picked, 8, 38, 14, 40, 0, 16);
    cv_text(X0, 80, &FONT_T, "NEXT BAR", RIM);
    draw_strip(core.picked, 78, 82, 9, 13, 16, 16);
    if (s->add | s->off)
        cv_text(X0, 98, &FONT_T, "STEPS CHANGED BY HAND", hue(M_NOO, 100));
    cv_blit(0, Y_PIC);
}

static void draw_loud(void)
{
    int l;
    cv_begin(240, H_PIC, GROUND);
    for (l = 0; l < KL_N; l++) {
        const tn_sound *s = tn_heard(&core, l);
        const k_cut *k = &K_CUT[s->cut];
        int32_t y = 19 * l, w = 130 * s->level / 100;
        fit(X0, y + 2, 80, k->name, is_off(l) ? RIM : PALE);
        if (ui.page == PG_FX2) {         /* its share of the echo, and of the room: the middle is as it was made */
            int i;
            for (i = 0; i < 2; i++) {
                w = 65 * (i ? s->room : s->echo) / 100;
                cv_rect(94, y + 3 + 7 * i, 130, 5, FAINT);
                cv_rect(w < 0 ? 159 + w : 159, y + 3 + 7 * i, w < 0 ? -w : w, 5, ink(k, 90));
                cv_rect(159, y + 2 + 7 * i, 1, 7, SAND);
            }
            if (l == core.picked)
                cv_rect(228, y + 4, 6, 9, PALE);
            continue;
        }
        cv_rect(94, y + 3, 130, 11, FAINT);
        cv_rect(94, y + 3, (int32_t)((float)w * lit_of(l)), 11, ink(k, 90));
        cv_rect(94 + w, y + 1, 2, 15, is_off(l) ? RIM : PALE);
        if (ui.page == PG_HAB) {         /* how many changes from its own pattern it is: none, it is home */
            for (w = 0; w < tn_astray(&core, l); w++)
                cv_rect(94 + 8 * w, y + 14, 6, 3, hue(tn_mode(&core), 100));
            if (l == core.picked)
                cv_rect(228, y + 4, 6, 9, PALE);
        } else if (!is_off(l)) {   /* where the mixer has it now, and who is in front */
            cv_rect(94, y + 14, (int32_t)(1.3f * core.loud[l]), 2, l + 1 == core.lead ? PALE : SAND);
            if (l + 1 == core.lead)
                cv_rect(228, y + 4, 6, 9, hue(tn_mode(&core), 100));
        }
    }
    cv_blit(0, Y_PIC);
}

static void draw_turn(void)              /* TWO MINDS: home in the middle, its thinner state to the left, its fuller one to the right, and where it is */
{
    const uint16_t on = hue(tn_mode(&core), 100);
    const float at = tn_turned(&core);
    const int32_t far = core.p[P_MINDS], x = 120 + (int32_t)(88.0f * at + (at < 0.0f ? -0.5f : 0.5f));
    const char *s = !far ? "OFF: IT KEEPS TO THE ONE" : core.still && !core.again ? "HELD WHERE IT IS" : core.turn.to ? core.turn.x < 1.0f ? "ON ITS WAY THERE" : "THERE FOR A WHILE" : core.turn.x > 0.0f ? "ON ITS WAY HOME" : "HOME FOR A WHILE";
    cv_begin(240, H_PIC, GROUND);
    cv_text(X0, 20, &FONT_T, "THINNER", at < 0.0f ? on : RIM);
    cv_text(120 - text_w(&FONT_T, "HOME") / 2, 20, &FONT_T, "HOME", at == 0.0f ? on : RIM);
    cv_text(232 - text_w(&FONT_T, "FULLER"), 20, &FONT_T, "FULLER", at > 0.0f ? on : RIM);
    cv_rect(32, 50, 177, 1, RIM);
    cv_rect(120 - 88 * far / 100, 49, 176 * far / 100 + 1, 3, SAND);   /* as far as the dial lets it go */
    cv_rect(120, 44, 1, 13, SAND);
    cv_rect(x - 4, 42, 9, 17, far ? on : RIM);
    cv_text(X0, 82, &FONT_T, s, far ? PALE : SAND);
    cv_blit(0, Y_PIC);
}

static void draw_was(void)               /* the machine's own diary: every state it has been in, and what moved it */
{
    int i, n = core.was_n < TN_WAS ? (int)core.was_n : TN_WAS;
    char t[24];
    uint32_t now = core.b.step;
    cv_begin(240, 240 - Y_PIC, GROUND);
    cv_rect(X0, 1, 6, 11, hue(tn_mode(&core), 100));
    cv_text(X0 + 11, 0, &FONT_T, TN_MODE[tn_mode(&core)], PALE);
    cv_text(110, 0, &FONT_T, TN_STATE[core.state].name, hue(tn_mode(&core), 100));
    cv_text(X0, 14, &FONT_T, tn_says(&core), SAND);
    for (i = 0; i < n && i < 12; i++) {
        const tn_was *w = &core.was[(core.was_n - 1u - (uint32_t)i) % TN_WAS];
        int32_t y = 34 + 14 * i;
        cv_rect(X0, y + 3, 6, 6, hue(TN_STATE[w->to].mode, 100));
        cv_text(X0 + 11, y, &FONT_T, TN_STATE[w->to].name, i ? SAND : PALE);
        cv_text(84, y, &FONT_T, TN_EVENT[w->event], hue(TN_STATE[w->to].mode, 75));
        put_s(put_n(t, (int32_t)((now - w->step) / 16u), 0), " BARS AGO");
        cv_text(232 - text_w(&FONT_T, t), y, &FONT_T, t, RIM);
    }
    if (!n)
        cv_text(X0, 34, &FONT_T, "NOWHERE ELSE YET", SAND);
    cv_blit(0, Y_PIC);
}

/* THE LOOP: all eight on top, the open one's lines under them, and what the knobs do to the one SELECT is on */
#define ROWS 5
static void draw_loop(void)
{
    const hd_state *h = &core.hands;
    const hd_loop *o = loop_open();
    const int cur = h->s.cur, y = row_is(), n = loop_has(cur);
    int i, k, l, j = 0, first = 0, at = -1;
    char t[48];
    cv_begin(240, Y_DIAL - Y_PIC, GROUND);
    for (l = 0; l < HD_LOOPS; l++) {
        const int32_t x = 4 + 29 * l;
        const int has = loop_has(l), goes = has && hd_sounds(&core, l);
        cv_rect(x, 0, 27, 14, goes ? hue(M_PER, 100) : has ? hue(M_PER, 40) : FAINT);
        if (h->queue == l)
            cv_rect(x, 12, 27, 2, plat_ms() / 125u & 1u ? PALE : FAINT);
        cv_text(x + 14 - text_w(&FONT_T, NUM[l]) / 2, 1, &FONT_T, NUM[l], goes ? GROUND : PALE);
        if (l == cur)
            cv_rect(x, 15, 27, 2, PALE);
    }
    put_s(put_s(put_s(t, "LOOP "), NUM[cur]), "  ");
    put_s(put_s(t + 8, much() ? "HOW MUCH OF IT" : KIND[within(o->kind, 0, 2)]), h->s.wait && !much() ? ": WAITS" : "");
    cv_text(X0, 19, &FONT_XS, t, y < 0 ? PALE : SAND);
    for (i = 0; i < HD_LAYERS; i++)
        if (h->s.layer[i].on && h->s.layer[i].loop == cur)
            at = i == y ? j : at, j++;
    for (i = 0; i < HD_SIGNS; i++)
        if (h->s.sign[i].on == cur + 1)
            at = i == sign_is() ? j : at, j++;
    if (at >= ROWS)
        first = at - ROWS + 1;
    if (n) {
        put_s(put_n(t, n, 0), n == 1 ? " LINE" : " LINES");
        cv_text(232 - text_w(&FONT_T, t), 20, &FONT_T, t, SAND);
    } else {
        cv_text(X0, 48, &FONT_XS, "NOTHING IN IT YET", PALE);
        cv_text(X0, 66, &FONT_T, "REC, THEN TURN A DIAL OR HOLD A KEY", SAND);
        cv_text(X0, 80, &FONT_T, "OR HOLD REC: WHAT YOU JUST PLAYED", SAND);
    }
    if (much()) {                        /* its steps, as the keys have them: what is skipped is the preset's */
        const int cells = 16 * o->bars / hd_cell(o->bars), w = 236 / cells;
        for (k = 0; k < cells; k++) {
            const int gone = hd_holes(&core, k);
            cv_rect(2 + k * w, 42, w - 2, 30, gone == 1 ? FAINT : hue(M_PER, gone ? 40 : 100));
            if (gone == 1)
                cv_rect(2 + k * w, 56, w - 2, 1, RIM);
        }
        cv_rect(2 + cells * w * h->play[cur].at / (HD_PT * o->bars), 38, 2, 38, h->rec ? RED : PALE);
        k = within(100 - (int)(100.0f * h->play[cur].off + 0.5f), 0, 100);
        cv_text(X0, 84, &FONT_T, !hd_sounds(&core, cur) ? "IT IS NOT PLAYING" : k ? "NOW: THE LOOP" : "NOW: THE PRESET", SAND);
        cv_rect(2, 100, 236, 6, FAINT);
        if (hd_sounds(&core, cur))
            cv_rect(2, 100, 236 * k / 100, 6, hue(M_PER, 100));
        cv_text(X0, 114, &FONT_T, "KEYS: THE STEPS IT SKIPS", SAND);
    }
    for (i = j = 0; i < HD_LAYERS && !much(); i++) {
        const hd_layer *z = &h->s.layer[i];
        const int32_t x = 98, w = 138, top = 36 + 19 * (j - first);
        const int here = i == y;
        uint16_t c = hue(M_PER, z->rest || (z->lane != HD_KEY && h->asleep[i]) ? 38 : 100);
        if (!z->on || z->loop != cur || j++ < first || top > 36 + 19 * (ROWS - 1))
            continue;
        cv_rect(2, top, 236, 17, here ? RIM : FAINT);
        if (here)
            cv_rect(2, top, 2, 17, PALE);
        row_name(t, i);
        fit(6, top + 2, 90, t, here ? PALE : SAND);
        if (z->lane == HD_KEY) {
            const int all = hd_period(&core, cur);
            for (k = 0; k < HD_TAPS; k++) {
                int a, m;
                if (h->s.tap[k].layer != i + 1 || !hd_tap_at(&core, k, &a, &m))
                    continue;
                a = ((a % all) + all) % all;
                cv_rect(x + a * w / all, top + 4, within(m * w / all, 1, w - a * w / all), 9, c);
                if (a + m > all)
                    cv_rect(x, top + 4, within((a + m - all) * w / all, 1, w), 9, c);
            }
        } else {
            const int all = HD_PT * o->bars;
            int32_t was = 0;
            cv_rect(x, top + 8, w, 1, RIM);
            for (k = 0; k <= w / 2; k++) {
                const int32_t v = top + 8 - (int32_t)(7.0f * p_clamp(1.6f * hd_line_at(&core, i, k * (all - 1) / (w / 2)), -1.0f, 1.0f));
                if (k)
                    line(x + 2 * k - 2, was, x + 2 * k, v, 1, c);
                was = v;
            }
        }
        cv_rect(x + (int32_t)((float)w * h->play[cur].at / (float)(HD_PT * o->bars)), top, 1, 17, h->rec ? RED : PALE);
    }
    for (i = 0; i < HD_SIGNS && !much(); i++) {     /* and the presets that were put in: where, and what they are called */
        static const uint8_t PAGE_OF[SG_PHRASE + 1] = { PG_VOICE, PG_ENV, PG_LFO, PG_SEQ };
        static const char *const PART[SG_PHRASE + 1] = { " VOICE", " ENVELOPE", " LFO", " PATTERN" };
        const hd_sign *z = &h->s.sign[i];
        const int32_t top = 36 + 19 * (j - first), all = HD_PT * o->bars;
        const int here = i == sign_is();
        char u[24];
        const char *is;
        tn_sound own;
        int32_t x;
        if (z->on != cur + 1 || z->part > SG_PHRASE || j++ < first || top > 36 + 19 * (ROWS - 1))
            continue;
        cv_rect(2, top, 236, 17, here ? RIM : FAINT);
        if (here)
            cv_rect(2, top, 2, 17, PALE);
        put_s(put_s(t, LANE[z->lane]), PART[z->part]);
        fit(6, top + 2, 90, t, here ? PALE : SAND);
        hd_sign_is(&core, i, &own);
        is = preset_of(u, PAGE_OF[z->part], &own);
        x = 98 + z->at * 138 / all;
        if (z->at < all) {
            cv_rect(x, top + 1, 2, 15, hue(M_PER, core.hands.by[z->lane][z->part] == i ? 100 : 50));
            x = x + 5 + text_w(&FONT_T, is) > 236 ? x - 3 - text_w(&FONT_T, is) : x + 5;
        }
        cv_text(within(x, 98, 236), top + 3, &FONT_T, is, here ? PALE : SAND);
        cv_rect(98 + (int32_t)(138.0f * h->play[cur].at / (float)all), top, 1, 17, h->rec ? RED : PALE);
    }
    cv_text(X0, 133, &FONT_T, ui.turned >= 0 && ui.turned < 4 ? loop_says(ui.turned) : much() ? "" : sign_is() >= 0 ? "A PRESET, FROM THERE ON   16 TAKES IT OUT" : y >= 0 ? "12 REST   16 DELETE IT   ARP: LIFT IT OUT" : "SELECT: ITS LINES   KEYS 1-8: THE LOOPS", ui.turned >= 0 ? PALE : SAND);
    cv_blit(0, Y_PIC);
    if (!ui.redraw)
        return;
    cv_begin(240, 240 - Y_DIAL, GROUND);
    for (k = 0; k < 4; k++) {
        float v = 0.0f;
        loop_value(t, k, &v);
        one_dial(k, LOOP_KNOB[loop_what()][k], t, (int)(135.0f * p_clamp(v, 0.0f, 1.0f) + 0.5f), ui.turned == k, hue(M_PER, 100));
    }
    cv_blit(0, Y_DIAL);
}

static void draw_keys(void)
{
    static const char *const SAYS[M_N][4] = {
        { "WHITE 1-8  SCENES, 8 AGAIN: A NINTH", "9-12  THE TAKES", "13 CHANGE NOW   14 STAY", "15 AS THE TAKE   16 FAR AWAY" },
        { "WHITE 1-8  SCENES, 8 AGAIN: A NINTH", "9-12  THE TAKES", "13-16  A DIAL BACK TO THE MIDDLE", "REC STAY   HOLD REC: 8 BARS AGAIN" },
        { "WHITE  PLAY THE SOUND IN HAND", "ON SEQ: ITS STEPS, ON AND OFF", "BLACK 1-6  THAT SOUND IN HAND", "AGAIN: SOLO   8 OFF" },
        { "WHITE 1-8  HOLD: SEE THE SCREEN", "9-12  THE TAKES", "13-15 LOOP SPEED   16 EMPTY IT", "REC, TURN, REC: A LOOP.  SEQ: OPEN" } };
    int i, m = tn_mode(&core);
    cv_begin(240, 240 - Y_PIC, GROUND);
    for (i = 0; i < 4; i++)
        cv_text(X0, 15 * i, &FONT_XS, SAYS[m][i], PALE);
    if (station())
        cv_text(X0, 47, &FONT_T, "BLACK 1-6: A TRAIN LEAVES, OR COMES BACK", WARN);
    cv_text(X0, 62, &FONT_XS, m == M_NOO ? "BLACK 7 ALL BACK   10, 11 MODES" : "BLACK 1-6 OFF, ON.  HOLD: SOLO   7 ALL", PALE);
    cv_text(X0, 79, &FONT_XS, "HOME, AND HOME AGAIN: NEXT MODE", hue(m, 100));
    for (i = 0; i < 14; i++) {
        int32_t x = X0 + 77 * (i % 3), y = 102 + 15 * (i / 3);
        cv_text(x, y, &FONT_T, BTN_IS[i], SAND);
        cv_text(x + text_w(&FONT_T, BTN_IS[i]) + 5, y, &FONT_T, btn_says(i), PALE);
    }
    cv_text(X0, 178, &FONT_T, "HOLD HOME: JUST THE PICTURE", PALE);
    cv_text(X0, 191, &FONT_T, "HOLD SAVE: FORGET ALL YOU KEPT", SAND);
    cv_blit(0, Y_PIC);
}

/* JUST THE PICTURE: the house from the street. Six windows, each with its sound's own look in it, filling the screen; a sound that is alone
 * has all of it. The colour goes where the sound does, toward its relative; one that is off is a dark window */
static void look_big(int l, int32_t x, int32_t y, int32_t w, int32_t h)
{
    const tn_drift *d = &core.d[l];
    const k_cut *k = &K_CUT[tn_heard(&core, l)->cut], *to = d->kin >= 0 ? &K_CUT[d->kin] : k;
    float on = lit_of(l), in = is_shut(l) ? 0.0f : core.alone ? 1.0f : d->in, lean = p_clamp(d->lean, 0.0f, 1.0f);
    int32_t r = (w < h ? w : h) / 2 - 2, cx = x + w / 2, cy = y + h / 2, n, i;
    k_cell q;
    q.x = x + 3; q.y = y + 5; q.w = w - 6; q.h = h - 10;
    q.lit = w > 120 ? 0.75f * on : on;   /* (a whole screen of it need not go white) */
    q.weight = looks_[l].push;
    q.dim = (0.12f + 0.88f * in) * (0.45f + 0.55f * looks_[l].level);
    q.r = (uint8_t)(k->r + (int)(lean * (float)(to->r - k->r)));
    q.g = (uint8_t)(k->g + (int)(lean * (float)(to->g - k->g)));
    q.b = (uint8_t)(k->b + (int)(lean * (float)(to->b - k->b)));
    {
        uint8_t c[3] = { q.r, q.g, q.b }, d[3];
        dyed(&looks_[l], c, d);
        q.r = d[0]; q.g = d[1]; q.b = d[2];
    }
    q.seed = (uint32_t)(l * 16 + 3);
    q.ms = plat_ms();
    if (k->look != LK_DISC && k->look != LK_RING) {
        k_look(k->look, &q);
        slits(l, x, y, w, h, RGB(8, 7, 10));
        return;
    }
    if (k->look == LK_DISC) {            /* the kit's own stops at 44 pixels: here it has as much room as there is, and rings that the hit pushes out */
        n = (int32_t)((float)r * (0.34f + 0.42f * on));
        for (i = 4; i > 0; i--)
            k_disc(cx, cy, n + (r - n) * i / 4, n + (r - n) * i / 4 - 1 - (int32_t)(2.0f * on + 2.0f * looks_[l].push), k_ink(&q, q.dim * (0.1f + 0.75f * on) * (1.0f - 0.18f * (float)i)));
        k_disc(cx, cy, n, 0, k_ink(&q, q.dim * (0.5f + 0.75f * q.lit)));
        k_disc(cx, cy, n * 3 / 4, n * 3 / 4 - 2, k_ink(&q, q.dim * 0.3f));
        slits(l, x, y, w, h, RGB(8, 7, 10));
        return;
    }
    k_disc(cx, cy, 3 + r / 14, 0, k_ink(&q, q.dim * (0.6f + q.lit)));
    for (i = 0; i < 4; i++) {            /* rings that run out as it fades */
        n = 4 + r / 14 + (int32_t)((float)r * (1.0f - on * on)) - i * r / 5;
        if (n > 4 + r / 14 && on > 0.02f)
            k_disc(cx, cy, n < r ? n : r, (n < r ? n : r) - 1 - (int32_t)(2.9f * looks_[l].push), k_ink(&q, q.dim * (1.1f - 0.24f * (float)i) * (0.35f + 0.65f * on)));
    }
    slits(l, x, y, w, h, RGB(8, 7, 10));
}

static void draw_bare(void)
{
    int l, half;
    for (half = 0; half < 2; half++) {   /* (the canvas holds little more than half a screen) */
        cv_begin(240, 120, RGB(8, 7, 10));
        if (tn_mode(&core) == M_TAB) {   /* the place itself */
            float v[4];
            dials_now(v);
            place(v, -120 * half, 240);
            if (!half && ui.named_at && since(ui.named_at) < 2000) {
                const char *s = drawn() ? SHAPED[core.hand.name / TN_TAKES] : "THE PLACE";
                cv_rect(6, 6, text_w(&FONT_T, s) + 8, 15, GROUND);
                cv_text(10, 8, &FONT_T, s, PALE);
            }
        } else if (station()) {
            for (l = 0; l < KL_N; l++)
                board_row(l, 40 * l - 120 * half, 40, 240, 0);
        } else if (core.alone)
            look_big(core.alone - 1, 0, -120 * half, 240, 240);
        else
            for (l = 3 * half; l < 3 * half + 3; l++)
                look_big(l, 80 * (l % 3), 0, 80, 120);
        cv_blit(0, 120u * (uint32_t)half);
    }
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, GROUND);
    br_init();
    ui.turned = -1;
    ui.mode = tn_mode(&core);
    ui.page = ui.mode;
    ui.redraw = 1;
}

void app_frame(void)
{
    input();
    loop_told();
    ann_tick(plat_ms());
    if (core.state != ui.state || ui.held_by != (core.still | core.again << 1 | core.went << 3)) {
        ui.state = core.state;
        ui.held_by = core.still | core.again << 1 | core.went << 3;
        ui.redraw = 1;
    }
    if (asked && since(asked_at) > 40) {
        asked = 0;
        ui.redraw = 1;
    }
    if (ui.turned >= 0 && since(ui.turned_at) > 4000) {
        ui.turned = -1;
        ui.redraw = 1;
    }
    if (ui.note[0] && since(ui.note_at) > 2500) {
        ui.note[0] = 0;
        ui.redraw = 1;
    }
    if (!ui.redraw && since(ui.drawn_at) < 40)
        return;
    if (ui.redraw && since(ui.drawn_at) < 16)
        return;                          /* (a spun knob asks more often than a screen can show) */
    looks();
    if (ui.bare) {
        draw_bare();
        ui.redraw = 0;
        ui.drawn_at = plat_ms();
        return;
    }
    if (ui.redraw)
        draw_head();
    switch (ui.page) {
    case PG_GEN: draw_gen(); break;
    case PG_TAB: draw_tab(); break;
    case PG_NOO: draw_noo(); break;
    case PG_PER: draw_per(); break;
    case PG_VOICE: case PG_VOICE2: draw_voice(); break;
    case PG_ENV: draw_env(); break;
    case PG_LFO: draw_lfo(); break;
    case PG_SEQ: draw_seq(); break;
    case PG_WAS: if (ui.redraw) draw_was(); break;
    case PG_KEYS: if (ui.redraw) draw_keys(); break;
    case PG_HAB2: draw_turn(); break;
    case PG_LOOP: draw_loop(); break;
    default: draw_loud(); break;
    }
    if (ui.page != PG_TAB && ui.page != PG_PER && (ui.page < PG_WAS || ui.page == PG_FX2)) {
        int moved = look_ways();
        if (ui.redraw)
            draw_line();
        if (ui.redraw || moved)
            draw_dials();
    }
    ui.redraw = 0;
    ui.drawn_at = plat_ms();
}

#ifdef PLAT_HOST
/* the host's expect: any value by its name; mode, state (from 0, as modes.h has them); page (from 1); scene, take (from 1); picked; cut, phrase,
 * env, lfo (-1: bent) of the one in hand; f0..f19 its fields; held, mute, alone, stopped, had, owns, keeps; wide (words too wide for
 * their place); rec, waiting, loop, lines, row (99: HOW MUCH), bars, speed, kind, less, miss, roll, holes (bits), marked, round (bits: which big dials go round): the looper's; bare; drawn (lf1m's own picture, not the place), looks (the scenes that have it, in bits); ways (bits: which dials here show that something else moves them); sound, clips, bad */
static int too_wide(void)
{
    int i, k, m, n = 0, lo, hi, was = core.hand.s[core.picked].cut;
    char t[96];
#define WIDE(f, s, w) do { if (text_w(f, s) > (w)) { n++; printf("too wide by %d: %s\n", (int)(text_w(f, s) - (w)), s); } } while (0)
    for (i = 0; i < NPAGE; i++)
        for (k = 0; k < 4; k++) {
            int id = PAGE[i].k[k];
            if (id < 0 || id >= D_ROLE || (id >= D_FIELD && id < D_FIELD + K_PROPS))
                continue;
            WIDE(&FONT_T, label(id), 59);
            WIDE(&FONT_T, says(id), 230);
            ends(id, &lo, &hi);
            for (m = lo; m <= hi; m++) {
                put_value(t, id, m);
                if (text_w(&FONT_T, t) > 60) {
                    WIDE(&FONT_T, t, 60);
                    break;
                }
            }
        }
    for (i = F_NEAR; i <= F_STUCK; i++) {   /* a train's */
        WIDE(&FONT_T, label(D_FIELD + i), 59);
        WIDE(&FONT_T, says(D_FIELD + i), 230);
        ends(D_FIELD + i, &lo, &hi);
        for (m = lo; i != F_NAME && m <= hi; m++) {
            put_value(t, D_FIELD + i, m);
            WIDE(&FONT_T, t, 60);
        }
    }
    for (i = 0; i < K_CUTS; i++) {       /* every voice's props, through its first cut */
        if (i && K_CUT[i].voice == K_CUT[i - 1].voice)
            continue;
        core.hand.s[core.picked].cut = (int16_t)i;
        for (k = 0; k < K_PROPS; k++) {
            ends(D_FIELD + k, &lo, &hi);
            WIDE(&FONT_T, label(D_FIELD + k), 59);
            WIDE(&FONT_T, says(D_FIELD + k), 230);
            put_value(t, D_FIELD + k, hi);
            WIDE(&FONT_T, t, 59);
        }
    }
    core.hand.s[core.picked].cut = (int16_t)was;
    for (i = 0; i < ST_N; i++) {
        WIDE(&FONT_T, TN_STATE[i].say, 230);
        WIDE(&FONT_T, TN_STATE[i].name, 186 - text_w(&FONT_B, TN_MODE[TN_STATE[i].mode]));
    }
    for (i = 0; i < TN_SCENES * TN_TAKES; i++) {
        put_s(put_s(put_s(t, TN_SCENE[i / 4]), " / "), tn_take_name(i));
        WIDE(&FONT_T, t, 196);
    }
    for (i = 0; i < TN_HOLDS; i++) {
        WIDE(&FONT_T, TN_HOLD[i], 53);
        WIDE(&FONT_T, TN_HOLD_SAY[i], 230);
    }
    for (i = 0; i < TN_SCENES * 4; i++) {
        const tn_big *q = &TN_BIG[i / 4][i & 3];
        WIDE(&FONT_T, q->lo, 56);
        WIDE(&FONT_T, q->hi, 56);
        WIDE(&FONT_XS, q->name, 57);
        WIDE(&FONT_T, q->say, 230);
    }
    for (i = 0; i < 14; i++) {
        put_s(put_s(put_s(t, BTN_IS[i]), "  "), btn_says(i));
        WIDE(&FONT_T, t, 76);
    }
    for (i = 0; i < KL_N; i++)
        WIDE(&FONT_T, LANE[i], 36);
    return n;
}

int app_expect(const char *what, int *got)
{
    int p;
    for (p = 0; p < SK_DEEP; p++)
        if (!strcmp(what, SK_PAR[p].name)) {
            *got = tn_dial(&core, p);
            return 1;
        }
    if (what[0] == 'f' && what[1] >= '0' && what[1] <= '9') {
        p = what[1] - '0';
        if (what[2])
            p = 10 * p + what[2] - '0';
        *got = tn_field(mine(), within(p, 0, F_N - 1));
    }
    else if (!strcmp(what, "mode")) *got = tn_mode(&core);
    else if (!strcmp(what, "state")) *got = core.state;
    else if (!strcmp(what, "page")) *got = ui.page + 1;
    else if (!strcmp(what, "from")) *got = core.p[P_ROAM];
    else if (!strcmp(what, "far")) *got = core.p[P_LEAN];
    else if (!strcmp(what, "still")) *got = core.still;
    else if (!strcmp(what, "again")) *got = core.again;
    else if (!strcmp(what, "went")) *got = core.went;
    else if (!strcmp(what, "bare")) *got = ui.bare;
    else if (!strcmp(what, "drawn")) *got = drawn();
    else if (!strcmp(what, "looks")) *got = set.looks[0] | set.looks[1] << 8;
    else if (!strcmp(what, "ways")) *got = (ui.way[0].id >= 0 && ui.way[0].a >= 0) | (ui.way[1].id >= 0 && ui.way[1].a >= 0) << 1 | (ui.way[2].id >= 0 && ui.way[2].a >= 0) << 2 | (ui.way[3].id >= 0 && ui.way[3].a >= 0) << 3;
    else if (!strcmp(what, "scene")) *got = core.hand.name / 4 + 1;
    else if (!strcmp(what, "take")) *got = (core.hand.name & 3) + 1;
    else if (!strcmp(what, "picked")) *got = core.picked + 1;
    else if (!strcmp(what, "cut")) *got = mine()->cut;
    else if (!strcmp(what, "phrase")) *got = mine()->phrase;
    else if (!strcmp(what, "env")) *got = tn_env_is(named(1));
    else if (!strcmp(what, "lfo")) *got = tn_lfo_is(named(1));
    else if (!strcmp(what, "held")) *got = TN_HELD(&core);
    else if (!strcmp(what, "mute")) *got = core.mute;
    else if (!strcmp(what, "out")) *got = (core.d[0].rests > 0) | (core.d[1].rests > 0) << 1 | (core.d[2].rests > 0) << 2 | (core.d[3].rests > 0) << 3 | (core.d[4].rests > 0) << 4 | (core.d[5].rests > 0) << 5;
    else if (!strcmp(what, "alone")) *got = core.alone;
    else if (!strcmp(what, "waits")) *got = core.hand.waits;
    else if (!strcmp(what, "plays")) for (*got = p = 0; p < KL_N; p++) *got |= tn_plays(&core, p) ? 1 << p : 0;
    else if (!strcmp(what, "rec")) *got = core.hands.rec;
    else if (!strcmp(what, "waiting")) *got = core.hands.s.wait;
    else if (!strcmp(what, "loop")) *got = core.hands.s.cur + 1;
    else if (!strcmp(what, "lines")) *got = loop_has(core.hands.s.cur);
    else if (!strcmp(what, "row")) *got = much() ? 99 : row_is() + 1;
    else if (!strcmp(what, "bars")) *got = loop_open()->bars;
    else if (!strcmp(what, "speed")) *got = loop_open()->speed;
    else if (!strcmp(what, "kind")) *got = loop_open()->kind;
    else if (!strcmp(what, "less")) *got = core.hands.s.nudge[core.hands.s.cur].less;
    else if (!strcmp(what, "miss")) *got = core.hands.s.nudge[core.hands.s.cur].miss;
    else if (!strcmp(what, "roll")) *got = core.hands.s.nudge[core.hands.s.cur].roll;
    else if (!strcmp(what, "holes")) for (*got = p = 0; p < 16; p++) *got |= (hd_holes(&core, p) == 1) << p;
    else if (!strcmp(what, "marked")) *got = core.hands.marked;
    else if (!strcmp(what, "round")) for (*got = p = 0; p < 4; p++) *got |= tn_round(&core, p) << p;
    else if (!strcmp(what, "stopped")) *got = core.stopped;
    else if (!strcmp(what, "had")) *got = core.had;
    else if (!strcmp(what, "owns")) *got = core.owns;
    else if (!strcmp(what, "keeps")) *got = set.keeps;
    else if (!strcmp(what, "front")) *got = core.lead;
    else if (!strcmp(what, "wide")) *got = too_wide();
    else if (!strcmp(what, "sound")) *got = (int)out_sound;
    else if (!strcmp(what, "clips")) *got = (int)out_clips;
    else if (!strcmp(what, "bad")) *got = (int)out_bad;
    else
        return 0;
    return 1;
}
#endif
