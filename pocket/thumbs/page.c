/* SPDX-License-Identifier: MPL-2.0 */
/* pocket/thumbs/page.c - THUMBS: the cube (cube.h), playing the kit (parts/k_play.h). Six faces are six sounds, the kick is its core.
 * The page calls these functions between two blocks of sound and draws what th_state says. Everything that moves a tile is in here, on
 * the clock: a finger's turns as they come, SOLVE on the beat, DRIFT by the bar. Nothing else turns it.
 * WRECK turns a copy (`bent`), so a page closed meanwhile has saved none of it. Let go, it stays: the two change places, and UNDO is the other one again. */
#define K_DRUMS
#define K_CLAP
#include "k_play.h"
#include "cube.h"
#include "path.h"
#include "kits.h"
#include "sounds.h"
#include "pcm.h"
#ifdef THUMBS_3D                         /* pocket/thumbs3d: the same cube and the same sounds, read and drifting in more ways. What is its own is in its folder; here is only where it takes over */
#include "../thumbs3d/plan.h"
#include "../thumbs3d/owner.h"
#endif

#define OUT(name) __attribute__((export_name(#name))) name
#define BLOCK 128

#ifdef THUMBS_3D
enum { SAVE_MAGIC = 0x54483344 };
#else
enum { SAVE_MAGIC = 0x54484d31 };
#endif
enum { AT_KICK = CF_N, PLACES };         /* where a sound can be: the six sides, and the kick's place */
enum { RECORDED = 160, KITS_OWN = PCM_KITS + SETS_OURS, WHOLE = KITS_OWN + KITS };   /* a sound's number: K_CUT's, or from RECORDED on, PCM's. WHOLE: the kits to flip through: recorded, ours, and what each cube came with */
typedef enum { TH_PLAY, TH_SOLVE = 2, TH_HELD, TH_HOMING } th_doing;   /* HELD: a thumb wrecks it. HOMING: UNDO, on the beat */
typedef struct { float x, y; } th_dial;  /* dark..bright, short and close..long and far. 0.5: as made */
typedef struct {                         /* what a hand has put where. All of it 0: as the cube came */
    uint8_t cut[PLACES];                 /* the sound's number, and one more */
    int8_t kick[2], level[PLACES];       /* the kick's th_dial, -100 .. 100: lower or higher, short or long. level: half a dB */
} th_sounds;
typedef struct {
    uint32_t magic, size;
    int32_t kit;
    uint32_t mute;                       /* bit a face; bit 6: the kick */
    int32_t drift;                       /* bit 0: DRIFT. bit 1: a tile plays the side it is on, and not the one it is of. bits 2, 3: the pt_path */
    cube c[KITS];
    th_dial dial[KITS][CF_N];
    pt_route route[KITS];                /* (what is new goes at the end: a shorter one from before is read, and has none of it) */
    int8_t bend[KITS][CB_CELLS];         /* the second cube: what a hit on this place does to its sound, -100 dark and short .. 100 bright and long. It turns by itself, apart from the tiles */
    th_sounds sounds[KITS];
    uint8_t mine[KITS][PLACES];          /* the kit a hand put together, when a whole one went over it. One more, as above */
#ifdef THUMBS_3D
    pl_choice plan;
#endif
} th_save;
#define UP_TO(what) ((__builtin_offsetof(th_save, what) + 3u) & ~3u)   /* how long one was from before that was in it: a whole number of words */
typedef struct {                         /* what the page draws from, floats all of it */
    float step, kit, bpm, mute, drift, doing, turned, kick, loud, next;
    float lit[CF_N], turn[CB_RINGS], spin[CB_RINGS], dial[CF_N][2], cell[CB_CELLS], lives[CB_CELLS], spare, by_side, path, head, steps, order[CB_CELLS], bend[CB_CELLS], bend_turn[CB_RINGS], ordering, sound[PLACES], kind[PLACES], level[PLACES], kick_dial[2], came[PLACES], whole, mine[PLACES], have;
#ifdef THUMBS_3D
    float heads[CF_N], way, sides, who, when;   /* heads: the tiles that are read now, or -1 */
#endif
} th_state_t;

static struct {
    k_band a, b;                         /* the second one only for TICK: the kit has one lane of dust */
    k_tile tile, tile_b;
    th_save s;
    th_state_t st;
    th_doing doing;
    cube bent;                           /* the copy that is wrecked; and when that is done, the cube from before it */
    int8_t net[CB_RINGS];                /* how far each ring is from where it was before the wreck */
    pt_route bent_route, old_route;      /* and the two cubes' own paths, which go with them */
    int head, steps, beat_at, mine_at, gap;   /* on a path: the tile it is at, or -1; how many it has been at; which beat of the line, which of MINE; 16ths to MINE's next */
    int8_t old_bend[CB_CELLS], bend_spin[CB_RINGS];
    int old_flat;                        /* NEW on the second cube made it flat: again brings it back, until something is drawn */
    int32_t bend_turn[CB_RINGS];
    th_sounds old_sounds; int old_came;  /* NEW on the sounds: as the cube came, and again: as a hand had put them */
    int try_;                            /* bit a place: a sound is new there, and is heard once on the next 16th */
    float bent_by[PLACES];                 /* what the last hit of a sound was bent by */
    int asking;                          /* MINE is being made: KEEP or UNDO. What UNDO brings back, each tile by its id */
    pt_route ask_route; cb_tile ask_tile[CB_CELLS];
    int spare;                           /* there is a wreck to UNDO, until a hand moves something or says KEEP */
    cube old; th_dial old_dial[CF_N]; uint32_t old_mute; int old_had;   /* what NEW took away: NEW again brings it back, until a hand moves something */
    int hush;                            /* 16ths until what still rang is gone for good */
    struct { int ticks; float note, hard, by; } second[CF_N];   /* two of one sound on a step: the other one half a step later */
    uint8_t whole[WHOLE][PLACES];        /* whole_at, looked up once */
    const pcm_sound *comes[PLACES];      /* the recorded sound a place is changing to, or 0: one of ours */
    int peek;                            /* bit a sound: a thumb stays on it, and it is heard, also when it is off */
    int beat, beat_side;                 /* the thumb rests on this row: its four 16ths over and over. -1: the bar as it is */
    int next, left, hand, last, way;   /* next: the kit to come on the beat, or -1. left: what SOLVE has to go, 16ths */
    int8_t spin[CB_RINGS];
    int32_t turn[CB_RINGS];
#ifdef THUMBS_3D
    int heads[CF_N];
    pl_queue queue[2]; uint32_t flicks;  /* the rows that drift, of the cube and of the bends */
    uint32_t pushed;                     /* a bit a row: a hit of its own was heard */
    uint8_t just[CB_CELLS]; int shoved;  /* the tiles that were struck a 16th ago, by id; and whether hits have moved a row since: those aren't struck twice */
#endif
} t;
static float mem_a[K_BAND_FLOATS], mem_b[K_BAND_FLOATS], mem_t[KB_TILE_FLOATS], mem_u[KB_TILE_FLOATS], out_lr[2 * BLOCK], out_l[BLOCK], out_r[BLOCK];

void *memset(void *p, int c, __SIZE_TYPE__ n) { uint8_t *d = p; while (n--) *d++ = (uint8_t)c; return p; }
void *memcpy(void *p, const void *q, __SIZE_TYPE__ n) { uint8_t *d = p; const uint8_t *s = q; while (n--) *d++ = *s++; return p; }

static int wrecked(void) { return t.doing == TH_HELD; }
static cube *now(void) { return wrecked() ? &t.bent : &t.s.c[t.s.kit]; }
static pt_route *route(void) { return wrecked() ? &t.bent_route : &t.s.route[t.s.kit]; }
static pt_path path(void) { return (pt_path)(t.s.drift >> 2 & 3); }
static void from_the_top(void) { t.head = t.beat_at = t.mine_at = -1; t.gap = 0; }
static int for_order(void) { return path() == PT_MINE && !wrecked() && (t.asking || !route()->n); }   /* a tap is for MINE's order. There being none yet, always */
static void ordering(void)               /* the order is being made, and UNDO is the one from before */
{
    int i;
    t.asking = 1; t.ask_route = *route();
    for (i = 0; i < CB_CELLS; i++) t.ask_tile[now()->at[i].id] = now()->at[i];
}
static void not_ordered(void)            /* and the tiles the taps lit, wherever they are by now */
{
    int i;
    t.asking = 0; *route() = t.ask_route; from_the_top();
    for (i = 0; i < CB_CELLS; i++) now()->at[i] = t.ask_tile[now()->at[i].id];
}
static int by_side(void) { return t.s.drift >> 1 & 1; }
static int plays(const cube *c, int cell) { return by_side() ? cell >> 4 : c->at[cell].id >> 4; }   /* whose sound the tile there has */
static uint32_t reads(uint32_t at) { return t.doing == TH_HELD && t.beat >= 0 ? (uint32_t)t.beat * 4u + (at & 3u) : at & 15u; }   /* the kick doesn't: it goes on */
static k_lane *lane_of(int f)
{
    static const uint8_t LANE[PLACES] = { KL_LOW, KL_DUST, KL_VOICE, KL_DUST, KL_METAL, KL_AIR, KL_FLOOR };
    return &(f == CF_TICK ? &t.b : &t.a)->lane[LANE[f]];
}

/* ---- the sound of a face: its cut, as the kit has it and as the thumb has leaned on it */
static const struct { int8_t tone, length; } PROP[KV_N] = {
    [KV_KICK] = { -1, 4 }, [KV_BASS] = { 2, 1 }, [KV_RUBBER] = { 1, 4 }, [KV_MURK] = { 3, 2 }, [KV_RUMBLE] = { 1, 7 }, [KV_GRAIN] = { 0, 3 }, [KV_PING] = { -1, 1 }, [KV_DRIP] = { 1, 3 },
    [KV_METAL] = { 1, 2 }, [KV_BUZZ] = { 5, 2 }, [KV_HUM] = { -1, 7 }, [KV_WALL] = { 0, 3 }, [KV_STRINGS] = { 2, 7 }, [KV_HISS] = { 0, 1 }, [KV_THROAT] = { 2, 1 }, [KV_DRUM] = { 5, 2 },
};
static void lean(k_lane *l, const k_cut *c, int prop, float times)
{
    const k_prop *p = &K_VOICE[c->voice].prop[prop < 0 ? 0 : prop];
    if (prop >= 0) l->v[prop] = p_clamp((float)c->v[prop] * times, (float)p->lo, (float)p->hi);
}
static float even(int voice, float x)    /* dB: darker is not quieter, and a hum is not louder for being brighter */
{
    if (x < 0.0f) return voice == KV_GRAIN ? -12.0f * x : voice == KV_HISS ? -5.0f * x : 0.0f;
    return voice == KV_HUM ? -5.0f * x : 0.0f;
}
static uint32_t muted(void)
{
#ifdef THUMBS_STRICT_MUTE
    return t.s.mute;
#else
    return t.s.mute & ~(uint32_t)t.peek;
#endif
}
static th_sounds *put_(void) { return &t.s.sounds[t.s.kit]; }
static const char *own(int p) { const kit *k = &KIT[t.s.kit]; return p == AT_KICK ? k->kick : k->face[p].cut; }
static int cut_of(int p) { const int c = put_()->cut[p]; return c ? c - 1 : k_cut_at(own(p)); }
static const pcm_sound *recorded(int cut) { return cut >= RECORDED ? &PCM[cut - RECORDED] : 0; }
static int exists(int cut) { return (cut >= 0 && cut < K_CUTS) || (cut >= RECORDED && cut < RECORDED + PCM_N); }
static uint8_t shelved[K_CUTS];          /* where on the shelves each cut is, looked up once */
static void shelve(void) { int i; for (i = 0; i < SHELVES * SHELF_N; i++) if (SHELF[i].cut) shelved[k_cut_at(SHELF[i].cut)] = (uint8_t)i; }
static int whole_at(int i, int p)        /* the sound a whole kit has in a place. WHOLE: the one a hand put together, or -1 */
{
    if (i < 0 || i > WHOLE) return -1;
    if (i == WHOLE) return t.s.mine[t.s.kit][p] - 1;
    if (i < PCM_KITS) return RECORDED + PCM_SET[i][(p + 1) % PLACES];   /* (the kick is first there) */
    if (i < KITS_OWN) return k_cut_at(OURS[i - PCM_KITS].cut[p]);
    return k_cut_at(p == AT_KICK ? KIT[i - KITS_OWN].kick : KIT[i - KITS_OWN].face[p].cut);
}
static sk_kind kind_of(int cut) { const pcm_sound *q = recorded(cut); return q ? q->kind : SHELF[shelved[cut]].kind; }
static const shelf_sound *shelf_of(int cut) { return &SHELF[shelved[cut]]; }
static kit_face made(int cut)            /* how loud and long a sound is, and how much goes into the room: this cube's own way with it, wherever it is now, or the shelf's */
{
    const kit *k = &KIT[t.s.kit];
    const shelf_sound *q = shelf_of(cut);
    kit_face m = { .db = q->db, .length = q->length, .send = 1.0f };
    int f;
    for (f = 0; f < CF_N; f++) if (k_cut_at(k->face[f].cut) == cut) return k->face[f];
    if (k_cut_at(k->kick) == cut) m.db = k->kick_db;
    return m;
}
static float share(int low, int kick) { return kick ? 0.1f : low ? 0.15f : 1.0f; }   /* what the lanes send (k_play.h). A sound takes its own along */
static th_dial dial_of(int p)
{
    if (p == AT_KICK) return (th_dial){ 0.5f + 0.005f * (float)put_()->kick[0], 0.5f + 0.005f * (float)put_()->kick[1] };
    return t.s.dial[t.s.kit][p];
}
static void set_dial(int p, th_dial d)
{
    if (p != AT_KICK) { t.s.dial[t.s.kit][p] = d; return; }
    put_()->kick[0] = (int8_t)(200.0f * d.x - 100.0f); put_()->kick[1] = (int8_t)(200.0f * d.y - 100.0f);
}
static int tuned(k_lane *l, const k_cut *c, float oct)   /* lower or higher. 0: it has no note */
{
    int i;
    if (c->voice == KV_KICK) { lean(l, c, 1, p_exp2(0.6f * oct)); lean(l, c, 0, p_exp2(0.6f * oct)); return 1; }
    for (i = 0; i < K_PROPS; i++) {
        const k_prop *p = &K_VOICE[c->voice].prop[i];
        if (p->label[0] == 'T' && p->label[1] == 'U') { l->v[i] = p_clamp((float)c->v[i] + 12.0f * oct, (float)p->lo, (float)p->hi); return 1; }
    }
    return 0;
}
static void toned(k_lane *l, const k_cut *c, float x, int low)   /* darker or brighter */
{
    lean(l, c, PROP[c->voice].tone, p_exp2(x > 0.0f ? 1.5f * x : 1.1f * x));
    if (c->voice == KV_PING) lean(l, c, 2, 1.0f), l->v[2] += x > 0.0f ? 90.0f * x : 0.0f;   /* a sine has no tone to open: it goes to metal */
    if (c->voice == KV_HUM) l->v[4] = (float)c->v[4] * p_exp2(x > 0.0f ? 2.2f * x : 0.0f);
    l->shut = x < -0.04f ? 9000.0f * p_exp2(4.6f * x) * (low ? 0.25f : 1.0f) : 0.0f;
}
static float bent(float d, float by) { return p_clamp(2.0f * d - 1.0f + by, -1.0f, 1.0f); }
static float sends(int p, int low, int kick, float y) { return p_exp2(y > 0.0f ? 1.6f * y : 3.0f * y) * share(low, kick) / share(p == CF_LOW, p == AT_KICK); }
static float loud(int p, float db) { return (t.hush && p != AT_KICK) || muted() >> p & 1u ? 0.0f : k_gain(db + 0.5f * (float)put_()->level[p]); }
static void dress_recorded(int p, const pcm_sound *q)
{
    const float x = bent(dial_of(p).x, t.bent_by[p]), y = bent(dial_of(p).y, 0.7f * t.bent_by[p]);
    const int kick = q->kind == SK_KICK, tunes = kick || p == AT_KICK;
    k_lane *l = lane_of(p);
    l->v[PV_RATE] = tunes ? p_exp2(0.6f * x) : 1.0f;
    l->v[PV_LENGTH] = p_exp2(1.9f * y);
    l->v[PV_BRIGHT] = tunes || x < 0.0f ? 0.0f : 2.0f * x;
    l->shut = !tunes && x < -0.04f ? 9000.0f * p_exp2(4.6f * x) : 0.0f;
    l->send = kick && p == AT_KICK ? 1.0f : sends(p, 0, kick, y);
    l->level = loud(p, q->db + PCM_DB);
}
/* A loose metal is shaken by every kick, and its screws are noise. In the kit that is beside a whole floor; here it was most of what LONG BLOCK's
 * Metal was: 16 dB more hiss than its own hits had, all the time (lf1m, 2027-01-01: "the metal on this one sounds bad"). A fifth of the
 * shaking, half the screws. And only while it has hits: it went on for half a minute after the last */
static void loose(k_lane *l, const k_cut *c, int has)
{
#ifdef THUMBS_3D
    l->v[KT_SHAKE] = has && !(t.s.mute >> AT_KICK & 1u) ? OW_SHAKE * (float)c->v[KT_SHAKE] : 0.0f;
#else
    l->v[KT_SHAKE] = has ? 0.2f * (float)c->v[KT_SHAKE] : 0.0f;
#endif
    l->v[KT_RATTLE] = 0.5f * (float)c->v[KT_RATTLE];
}
static int lit(const cube *c, int f);
static void dress(int p)
{
    const int cut = cut_of(p);
    if (recorded(cut)) { dress_recorded(p, recorded(cut)); return; }
    const k_cut *c = &K_CUT[cut];
    const kit_face m = made(cut);
    const sk_kind kind = shelf_of(cut)->kind;
    const th_dial d = dial_of(p);
    const float x = bent(d.x, t.bent_by[p]), y = bent(d.y, 0.7f * t.bent_by[p]);
    k_lane *l = lane_of(p);
    int i;
    for (i = 0; i < K_PROPS; i++) l->v[i] = (float)c->v[i];   /* (k_band_put leaves the last one's when a sound is back before it had gone) */
    if (c->voice == KV_METAL) loose(l, c, p == AT_KICK || lit(now(), p));
    l->shut = 0.0f;
    if (!((p == AT_KICK || kind == SK_KICK) && tuned(l, c, x))) toned(l, c, x, kind == SK_LOW);
    lean(l, c, PROP[c->voice].length, m.length * p_exp2(1.9f * y));
    l->send = m.send * sends(p, kind == SK_LOW, kind == SK_KICK, y);
    if (p == AT_KICK && kind == SK_KICK) l->send = 1.0f;   /* (a long kick, not a far one) */
    l->level = loud(p, m.db + even(c->voice, x));
}
static void put(int p)
{
    k_band *b = p == CF_TICK ? &t.b : &t.a;
    const pcm_sound *q = recorded(cut_of(p));
    const int beat = p == AT_KICK ? k_phrase_at(KIT[t.s.kit].beat) : 0;
    k_lane *l = lane_of(p);
    int cut = cut_of(p);
    if (q) {                             /* a lane fades from one cut to another, so a recorded one stands behind one of two that nobody plays */
        const int a = k_cut_at("DROWNED"), two = k_cut_at("DIRTY CLAP");
        cut = l->cut == a ? two : a;
        if (l->next == l->cut && l->as && pcm_voices[p].is == q) cut = l->cut;
    }
    t.comes[p] = q;
    k_band_put(b, (int)(l - b->lane), cut, beat);
    dress(p);
}
static void seats(void)                  /* the tick in which the old sound has faded out (k_band_tick): the lane's voice changes with it */
{
    int p;
    for (p = 0; p < PLACES; p++) {
        k_lane *l = lane_of(p);
        if (l->next == l->cut || (l->cut >= 0 && l->amp - 0.2f > 0.0f)) continue;
        l->as = t.comes[p] ? &PCM_VOICE : 0; l->at = &pcm_voices[p]; l->hold_gain = !!t.comes[p];
        if (t.comes[p]) l->gain = 1.0f;
        memset(&pcm_voices[p], 0, sizeof pcm_voices[p]); pcm_voices[p].is = t.comes[p];
    }
}
static void space_out(k_space *s)
{
    int i;
    memset(s->echo, 0, KR_SPACE_FLOATS * sizeof(float));   /* (k_space_init lays the lines and the rest behind it) */
    for (i = 0; i < KR_LINES; i++) s->ld[i] = 0.0f;
    s->e_lp = s->e_hp = s->h1 = 0.0f; s->part_to = 1.0f;
}
static void settled(void);
static void wear(int n)                  /* another cube */
{
    const kit *k = &KIT[n];
    k_band *b;
    int f;
    settled();
    t.s.kit = n; t.asking = 0;
    for (b = &t.a; b; b = b == &t.a ? &t.b : 0) { b->bpm = k->bpm; b->swing = k->swing; b->room = k->room; }
    for (f = 0; f < PLACES; f++) put(f);
    t.old_came = 0;
    for (f = 0; f < CB_RINGS; f++) t.spin[f] = t.bend_spin[f] = 0;
    t.old_flat = 0;
    t.doing = TH_PLAY;
    t.spare = t.old_had = 0;
    t.last = -1;
    from_the_top();
}

/* ---- turning */
static void turn(int ring, int n) { cb_do(now(), ring, n); t.turn[ring] += n; t.net[ring] = (int8_t)cb_wrap(t.net[ring] + n); }
static void back(void) { cb_turn u = cb_back(now()); t.turn[u.ring] += u.n; }
static void still(void) { int r; for (r = 0; r < CB_RINGS; r++) t.spin[r] = t.bend_spin[r] = 0; }
static int8_t *bends(void) { return t.s.bend[t.s.kit]; }
static void turn_bends(int ring, int n)
{
    int8_t was[16];
    int p;
    for (p = 0; p < 16; p++) was[p] = bends()[cb_ring[ring][p]];
    for (p = 0; p < 16; p++) bends()[cb_ring[ring][(p + n) & 15]] = was[p];
    t.bend_turn[ring] += n;
}

static void finish(void)                 /* what is half solved is solved */
{
    if (t.doing != TH_SOLVE) return;
    while (now()->turns) back();
    cb_home(now());
    t.doing = TH_PLAY;
}
static void undo(void);
static void wreck(void)
{
    int r;
    finish();
    if (t.doing == TH_HOMING) undo();
    if (!wrecked()) { t.bent = *now(); t.bent_route = *route(); for (r = 0; r < CB_RINGS; r++) t.net[r] = 0; }
    t.doing = TH_HELD; t.beat = -1; t.left = t.asking = t.spare = t.old_had = 0;
}
static int differ(const void *a, const void *b, __SIZE_TYPE__ n) { const uint8_t *p = a, *q = b; while (n--) if (*p++ != *q++) return 1; return 0; }
static void stays(void)                  /* the wreck is the cube now, and the one from before is kept for UNDO */
{
    const cube was = t.s.c[t.s.kit];
    const pt_route way = t.s.route[t.s.kit];
    t.s.c[t.s.kit] = t.bent; t.bent = was;
    t.s.route[t.s.kit] = t.bent_route; t.bent_route = way;
    t.doing = TH_PLAY;
    t.spare = differ(&was, &t.s.c[t.s.kit], sizeof was) || differ(&way, &t.s.route[t.s.kit], sizeof way);   /* nothing moved: nothing to ask */
}
static void undo(void)
{
    int r;
    t.s.c[t.s.kit] = t.bent; t.s.route[t.s.kit] = t.bent_route;
    for (r = 0; r < CB_RINGS; r++) { t.turn[r] -= t.net[r]; t.net[r] = 0; t.spin[r] = 0; }
    t.doing = TH_PLAY; t.spare = 0;
}
static void settled(void)                /* before anything else is done to the cube: what is half done is done */
{
    if (t.doing == TH_HOMING) undo();
    if (wrecked()) stays();
    t.spare = t.old_had = 0;
}
static void solve_16th(void)             /* so many turns back a 16th that the last one is done as the bar is */
{
    cube *c = now();
    uint32_t n = t.left > 0 ? (c->turns + (uint32_t)t.left - 1u) / (uint32_t)t.left : c->turns;
    while (n-- && c->turns) back();
    if (--t.left > 0) return;
    while (c->turns) back();
    cb_home(c);
    t.doing = TH_PLAY;
}
static void hands(void) { if (!wrecked()) settled(); }   /* the other thumb, while it is being wrecked: what it does is part of the wreck, and of its UNDO */
#ifdef THUMBS_3D
#include "../thumbs3d/drift.h"
#else
static void drift_bends(void) { int r; for (r = 0; r < CB_RINGS; r++) if (t.bend_spin[r]) turn_bends(r, t.bend_spin[r]); }
static void bar(void)                    /* what moves by the bar: what was flicked while DRIFT is on */
{
    int r;
    for (r = 0; r < CB_RINGS; r++) if (t.spin[r] && r != t.hand) turn(r, t.spin[r]);
}
static void drifts(uint32_t at) { if (!(at & 15u) && t.doing == TH_PLAY) { drift_bends(); bar(); } }
#endif
static void clock_16th(uint32_t at)
{
    drifts(at);
    switch (t.doing) {
    case TH_PLAY: break;
    case TH_SOLVE: solve_16th(); break;
    case TH_HELD: break;
    case TH_HOMING: if (!(at & 3u)) undo(); break;
    }
}
static int lit(const cube *c, int f)     /* how many tiles of a sound */
{
    int i, n = 0;
    for (i = 0; i < CB_CELLS; i++) n += c->at[i].hit && plays(c, i) == f;
    return n;
}
static void rattle(void)
{
    int f;
    for (f = 0; f < CF_N; f++) {
        k_lane *l = lane_of(f);
        if (l->next == l->cut && K_CUT[l->cut].voice == KV_METAL) loose(l, &K_CUT[l->cut], lit(now(), f));
    }
}
static void hushed(void)                 /* faded by now: what rings is put out, and the echo and the room emptied */
{
    int f;
    if (!t.hush || --t.hush) return;
    for (f = 0; f < CF_N; f++) { k_lane *l = lane_of(f); memset(&l->s, 0, sizeof l->s); pcm_voices[f].on = 0; dress(f); }
    space_out(&t.a.space); space_out(&t.b.space);
}
#ifndef THUMBS_3D
static int mine(uint32_t at)             /* MINE's tile for this 16th, or -1: on the way to the next */
{
    const pt_route *m = route();
    const int next = t.mine_at + 1 < m->n ? t.mine_at + 1 : 0;
    if (!m->n) { from_the_top(); return -1; }
    if (t.gap > 1) { t.gap--; return -1; }
    if (!next && at & 3u) return -1;
    t.mine_at = next;
    t.gap = next + 1 < m->n ? pt_far(m->at[next], m->at[next + 1]) : 1;
    return t.head = m->at[next];
}
static int walk(uint32_t at)             /* the one tile a path is at, or -1 */
{
    if (t.doing == TH_HELD && t.beat >= 0) return t.head = t.beat_side * 16 + (int)reads(at);
    if (path() == PT_MINE) return mine(at);
    if (!(at & 3u)) t.beat_at = pt_beat(path(), now(), t.beat_at);
    return t.beat_at < 0 ? -1 : (t.head = pt_cell(path(), t.beat_at * 4 + (int)(at & 3u)));
}
#endif
static const float HARD[4] = { 0.0f, 0.5f, 1.0f, 1.15f };
static void hit(int f, float hard, float note, float by)
{
    if (by != t.bent_by[f]) { t.bent_by[f] = by; dress(f); }
    lane_of(f)->poke = hard; lane_of(f)->poke_note = note;
}
static float bend_at(int cell) { return 0.01f * (float)bends()[cell]; }
static void sound_out(const int *cell, int n)   /* these tiles, at once. Two of one sound: the softer one half a step later */
{
    const cube *c = now();
    const cb_tile *first[CF_N] = { 0 };
    int f, i;
    for (i = 0; i < n; i++) {
        const int who = plays(c, cell[i]);
        const cb_tile *q = &c->at[cell[i]], *p = first[who];
        if (!q->hit) continue;
        if (!p) { first[who] = q; continue; }
        if (q->hit > p->hit) { first[who] = q; q = p; }
        t.second[who].ticks = (int)(P_SR * 7.5f / KIT[t.s.kit].bpm / (float)K_TICK); t.second[who].note = (float)q->note; t.second[who].hard = 0.7f * HARD[q->hit & 3]; t.second[who].by = bend_at((int)(q - c->at));
    }
    for (f = 0; f < CF_N; f++) if (first[f]) hit(f, HARD[first[f]->hit & 3], (float)first[f]->note, bend_at((int)(first[f] - c->at)));
}
#ifdef THUMBS_3D
static void strike(uint32_t at)
{
    int cell[CF_N], play[CF_N], f, n, m = 0;
    for (f = 0; f < CF_N; f++) t.second[f].ticks = 0;
    n = reading(at, cell);
    for (f = 0; f < n; f++) if (!again(cell[f])) play[m++] = cell[f];
    sound_out(play, m);
    noted(play, m);
}
#else
static void step(uint32_t at)            /* on a path */
{
    const int cell = walk(at);
    const cb_tile *q = &now()->at[cell < 0 ? 0 : cell];
    if (cell < 0) return;
    t.steps = (t.steps + 1) & 1023;
    if (q->hit) hit(plays(now(), cell), HARD[q->hit & 3], (float)q->note, bend_at(cell));
}
static void strike(uint32_t at)          /* all six sides */
{
    int cell[CF_N], f;
    for (f = 0; f < CF_N; f++) { t.second[f].ticks = 0; cell[f] = f * 16 + (int)reads(at); }
    if (path() == PT_ALL) sound_out(cell, CF_N); else step(at);
}
#endif
static void tries(void)                  /* a sound just put there, in time with the rest. What is fading over waits for the next 16th */
{
    int p;
    for (p = 0; p < PLACES; p++) {
        k_lane *l = lane_of(p);
        if (!(t.try_ >> p & 1) || l->next != l->cut) continue;
        t.try_ &= ~(1 << p); l->poke = 1.0f; l->poke_note = 0.0f;
    }
}
static void seconds(void)
{
    int f;
    for (f = 0; f < CF_N; f++)
        if (t.second[f].ticks && !--t.second[f].ticks) hit(f, t.second[f].hard, t.second[f].note, t.second[f].by);
}
static void tick(float *lr)
{
    float two[2 * K_TICK];
    int i;
    if (t.next >= 0 && !(t.a.step & 3u) && t.a.due < 12.0f * K_TICK) { wear(t.next); t.next = -1; }   /* (a cut fades over in a few ticks, and is there on the beat) */
    seconds();
    if (t.a.due < 1.0f) { hushed(); clock_16th(t.a.step); rattle(); tries(); strike(t.a.step); }
    seats();
    k_band_run(&t.a, lr, K_TICK);
    t.b.duck = t.a.duck;
    k_band_run(&t.b, two, K_TICK);
    for (i = 0; i < 2 * (int)K_TICK; i++) lr[i] = p_ceil(0.86f * (lr[i] + two[i]));
}

/* ---- what the page calls */
static void boxes(void)
{
    int k, f;
    for (k = 0; k < KITS; k++) { kit_fill(&t.s.c[k], &KIT[k]); for (f = 0; f < CF_N; f++) t.s.dial[k][f] = (th_dial){ 0.5f, 0.5f }; }
    t.s.magic = SAVE_MAGIC; t.s.size = sizeof t.s;
}
static int sane_cube(const cube *c, const pt_route *m)
{
    int i;
    if (c->turns > CB_LOG || m->n > CB_CELLS) return 0;
    for (i = 0; i < CB_CELLS; i++) if (c->at[i].id >= CB_CELLS || m->at[i] >= CB_CELLS) return 0;
    for (i = 0; i < CB_LOG; i++) if ((uint32_t)i < c->turns && (uint8_t)c->log[i].ring >= CB_RINGS) return 0;
    return 1;
}
static int exists_(int one_more) { return !one_more || exists(one_more - 1); }
#ifdef THUMBS_3D
static void first_plan(void) { t.s.plan.who = DW_TURNS; }     /* until a hand says otherwise the rows that drift take turns */
static int sane_plan(const th_save *s) { return s->size == sizeof *s && s->plan.way < WY_N && s->plan.sides < SD_N && s->plan.who < DW_N && s->plan.when < DN_N; }
#else
static void first_plan(void) { }
static int sane_plan(const th_save *s) { return s->size == sizeof *s || s->size == UP_TO(route) || s->size == UP_TO(bend) || s->size == UP_TO(sounds) || s->size == UP_TO(mine); }
#endif
static int sane(const th_save *s)        /* a kept one is only taken whole */
{
    int k;
    if (s->magic != SAVE_MAGIC || s->kit < 0 || s->kit >= KITS) return 0;
    if (!sane_plan(s)) return 0;
    for (k = 0; k < KITS; k++) if (!sane_cube(&s->c[k], &s->route[k])) return 0;
    for (k = 0; k < KITS * PLACES; k++) if (!exists_(s->sounds[k / PLACES].cut[k % PLACES]) || !exists_(s->mine[k / PLACES][k % PLACES])) return 0;
    return 1;
}
uint8_t *OUT(th_save_at)(void) { return (uint8_t *)&t.s; }
int OUT(th_save_n)(void) { return (int)sizeof t.s; }
void OUT(th_boot)(void)          /* after th_save_at is filled, or not */
{
    if (!sane(&t.s)) { memset(&t.s, 0, sizeof t.s); boxes(); first_plan(); }
    t.s.size = sizeof t.s;
    cb_build(); shelve();
    for (int i = 0; i < WHOLE * PLACES; i++) t.whole[i / PLACES][i % PLACES] = (uint8_t)whole_at(i / PLACES, i % PLACES);
    k_band_init(&t.a, mem_a);
    k_band_init(&t.b, mem_b);
    k_tile_init(&t.tile, mem_t);
    k_tile_set(&t.tile, 46.0f, 900.0f, 1.0f, 2600.0f, 0.18f, 0.6f);
    t.a.tile = &t.tile;
    k_tile_init(&t.tile_b, mem_u);
    k_tile_set(&t.tile_b, 46.0f, 900.0f, 1.0f, 2600.0f, 0.18f, 0.6f);
    t.b.tile = &t.tile_b;
    t.a.ghost = 1;
    t.a.due = t.b.due = 40.0f * K_TICK;
    for (int l = 0; l < KL_N; l++) if (l != KL_FLOOR) t.a.lane[l].how.cut = t.b.lane[l].how.cut = ~0u;   /* the cube is the pattern */
   
    t.next = t.hand = t.beat = -1;
    wear(t.s.kit);
}
void OUT(th_turn)(int ring, int n) { if (ring < 0 || ring >= CB_RINGS) return; hands(); turn(ring, n); t.spin[ring] = 0; }
void OUT(th_flick)(int ring, int n)   /* the rest of a flick: with DRIFT it goes on by itself */
{
    th_turn(ring, n);
    t.way = n < 0 ? -1 : 1; t.last = ring;
    if (t.s.drift & 1) t.spin[ring] = (int8_t)t.way;
}
void OUT(th_hand)(int ring) { t.hand = ring; if (ring >= 0 && ring < CB_RINGS) t.spin[ring] = 0; }
void OUT(th_tap)(int cell)               /* lit, or not. While it is ordered: the next of MINE, or no longer on it */
{
    pt_route *m;
    int i, lit_;
    hands();
    if (cell < 0 || cell >= CB_CELLS) return;
    m = route(); i = pt_find(m, cell); lit_ = now()->at[cell].hit;
    if (!for_order()) { cb_tap(now(), cell); return; }
    if (!t.asking) ordering();
    if (i < 0) m->at[m->n++] = (uint8_t)cell;
    if (i < 0 && lit_) return;
    cb_tap(now(), cell);
    if (i < 0 || !lit_) return;
    pt_drop(m, i);
    if (t.mine_at >= i) t.mine_at--;
}
void OUT(th_lift)(int f) { if (f >= 0 && f < PLACES) { t.peek &= ~(1 << f); dress(f); } }
void OUT(th_lean)(int f, float x, float y)
{
    if (f < 0 || f >= PLACES) return;
    set_dial(f, (th_dial){ p_clamp(x, 0.0f, 1.0f), p_clamp(y, 0.0f, 1.0f) });
    t.peek |= 1 << f;
    dress(f);
}
void OUT(th_mute)(int f, int on)
{
    t.s.mute = (t.s.mute & ~(1u << f)) | (on ? 1u << f : 0u);
    dress(f);
}
static void puts_(int p, int cut) { put_()->cut[p] = (uint8_t)(cut == k_cut_at(own(p)) ? 0 : cut + 1); t.old_came = 0; }
void OUT(th_wear)(int p, int cut)        /* this sound in that place. What is lit there, and how it is bent, stays */
{
    if (p < 0 || p >= PLACES || !exists(cut)) return;
    puts_(p, cut); put(p); t.try_ |= 1 << p;
}
static int whole_on(void)                /* which of them is on, or -1: it is a hand's own */
{
    int i, p;
    for (i = 0; i < WHOLE; i++) {
        for (p = 0; p < PLACES && t.whole[i][p] == cut_of(p); p++) { }
        if (p == PLACES) return i;
    }
    return -1;
}
static void keeps_mine(void) { int p; if (whole_on() < 0) for (p = 0; p < PLACES; p++) t.s.mine[t.s.kit][p] = (uint8_t)(cut_of(p) + 1); }
void OUT(th_whole)(int i)                /* all seven at once. What is lit, how it is bent, how loud, the path and the tempo stay */
{
    int p;
    if (whole_at(i, 0) < 0) return;
    keeps_mine();
    for (p = 0; p < PLACES; p++) { puts_(p, whole_at(i, p)); put(p); }
}
void OUT(th_swap)(int p, int q)          /* two sounds change places, each as loud and as bent as it was */
{
    if (p < 0 || p >= PLACES || q < 0 || q >= PLACES || p == q) return;
    const int cut = cut_of(p), level = put_()->level[p];
    const th_dial d = dial_of(p);
    puts_(p, cut_of(q)); puts_(q, cut);
    set_dial(p, dial_of(q)); set_dial(q, d);
    put_()->level[p] = put_()->level[q]; put_()->level[q] = (int8_t)level;
    put(p); put(q);
}
void OUT(th_louder)(int p, float db) { if (p < 0 || p >= PLACES) return; put_()->level[p] = (int8_t)(2.0f * p_clamp(db, -24.0f, 9.0f)); t.old_came = 0; dress(p); }
int OUT(th_came)(void)           /* NEW on the sounds: as the cube came. Again: as a hand had put them. 0: nothing was changed */
{
    static const th_sounds NONE;
    int p;
    if (!t.old_came && !differ(put_(), &NONE, sizeof NONE)) return 0;
    keeps_mine();
    if (t.old_came) *put_() = t.old_sounds; else { t.old_sounds = *put_(); *put_() = NONE; }
    t.old_came = !t.old_came;
    for (p = 0; p < PLACES; p++) put(p);
    return 1;
}
void OUT(th_draw)(int cell, float v) { if (cell < 0 || cell >= CB_CELLS) return; bends()[cell] = (int8_t)(100.0f * p_clamp(v, -1.0f, 1.0f)); t.old_flat = 0; }
void OUT(th_bends)(int ring, int n, int flicked)   /* the second cube, turned. By a flick, with DRIFT: it goes on */
{
    if (ring < 0 || ring >= CB_RINGS) return;
    turn_bends(ring, n);
    t.bend_spin[ring] = (int8_t)(!flicked || !(t.s.drift & 1) ? 0 : n < 0 ? -1 : 1);
}
static void flat(void) { memset(bends(), 0, CB_CELLS); }
void OUT(th_flat)(void)          /* NEW, on the second cube: every hit as made. Again: as drawn */
{
    int r;
    for (r = 0; r < CB_RINGS; r++) t.bend_spin[r] = 0;
    t.old_flat = !t.old_flat;
    if (!t.old_flat) { memcpy(bends(), t.old_bend, CB_CELLS); return; }
    memcpy(t.old_bend, bends(), CB_CELLS); flat();
}
void OUT(th_drift)(int on) { t.s.drift = (t.s.drift & ~1) | !!on; if (!on) still(); else if (t.last >= 0 && t.way) t.spin[t.last] = (int8_t)t.way; }
void OUT(th_by_side)(int on) { t.s.drift = (t.s.drift & ~2) | (on ? 2 : 0); }   /* the cube is the same: who hears it is not */
void OUT(th_path)(int p) { t.s.drift = (t.s.drift & 3) | (p & 3) << 2; t.asking = 0; from_the_top(); }   /* nor is it here: only when */
#ifdef THUMBS_3D
void OUT(th_way)(int i) { if (i >= 0 && i < WY_N) { t.s.plan.way = (uint8_t)i; from_the_top(); } }
void OUT(th_sides)(int i) { if (i >= 0 && i < SD_N) { t.s.plan.sides = (uint8_t)i; from_the_top(); } }
void OUT(th_goes)(int who, int when) { if (who >= 0 && who < DW_N && when >= 0 && when < DN_N) { t.s.plan.who = (uint8_t)who; t.s.plan.when = (uint8_t)when; } }
void OUT(th_rest)(int cell) { t.beat = cell < 0 || cell >= CB_CELLS ? -1 : pl_find(&t.s.plan, cell); }   /* WRECK: the beat under the thumb, over and over, whatever the way */
int OUT(th_reads)(int way, int i) { return pl_place((pl_way)way, i); }
#endif
void OUT(th_order)(void) { if (path() == PT_MINE && !wrecked() && !t.asking) { hands(); ordering(); } }   /* from now on a tap is for the order, until KEEP or UNDO */
void OUT(th_held)(void) { wreck(); }                          /* WRECK: th_pull and th_beat are the thumb in the cube */
void OUT(th_pull)(int ring, int n) { if (t.doing == TH_HELD && ring >= 0 && ring < CB_RINGS) turn(ring, n); }
void OUT(th_beat)(int row, int side) { t.beat = row < 0 || row > 3 ? -1 : row; t.beat_side = side < 0 || side >= CF_N ? 0 : side; }
void OUT(th_let_go)(void) { if (t.doing == TH_HELD) stays(); }   /* and it stays. Then: KEEP, or UNDO, or go on, which keeps it */
void OUT(th_keep)(void) { t.spare = t.asking = 0; }
void OUT(th_undo)(void) { if (t.asking) not_ordered(); if (t.spare) { t.spare = 0; t.doing = TH_HOMING; } }
void OUT(th_solve)(void)
{
    settled(); still();
    t.doing = TH_SOLVE;
    t.left = 16 - (int)(t.a.step & 15u) + (now()->turns > 4u ? 16 : 0);
}
void OUT(th_fresh)(void)        /* this cube as it came out of the box, its sounds too */
{
    int f;
    still(); t.doing = TH_PLAY; t.spare = t.old_had = t.asking = 0;
    kit_fill(now(), &KIT[t.s.kit]); route()->n = 0; flat(); t.old_flat = 0;
    for (f = 0; f < CF_N; f++) { t.s.dial[t.s.kit][f] = (th_dial){ 0.5f, 0.5f }; dress(f); }
}
int OUT(th_new)(void)           /* an empty cube, home, and quiet but for the kick. On an empty one: what was there before, or as it came. 1, 2, 3: which */
{
    const int k = t.s.kit, had = t.old_had;
    int f, n = 0;
    settled();
    for (f = 0; f < CF_N; f++) n += lit(now(), f);
    if (!n && !had) { th_fresh(); return 3; }
    still(); t.doing = TH_PLAY; t.old_had = !had; t.asking = 0;
    if (had) { *now() = t.old; *route() = t.old_route; memcpy(bends(), t.old_bend, CB_CELLS); memcpy(t.s.dial[k], t.old_dial, sizeof t.old_dial); t.s.mute = (t.s.mute & 1u << CF_N) | t.old_mute; }
    else {
        t.old = *now(); t.old_route = *route(); route()->n = 0; memcpy(t.old_bend, bends(), CB_CELLS); flat(); t.old_flat = 0; memcpy(t.old_dial, t.s.dial[k], sizeof t.old_dial); t.old_mute = t.s.mute & ~(1u << CF_N);
        cb_home(now()); now()->turns = 0;
        for (f = 0; f < CB_CELLS; f++) now()->at[f] = (cb_tile){ 0, 0, (uint8_t)f, 0 };
        for (f = 0; f < CF_N; f++) t.s.dial[k][f] = (th_dial){ 0.5f, 0.5f };
        t.s.mute &= 1u << CF_N; t.hush = 2; t.a.space.part_to = t.b.space.part_to = 0.0f;
    }
    for (f = 0; f < CF_N; f++) dress(f);
    return had ? 2 : 1;
}
void OUT(th_next)(int way) { t.next = ((t.next >= 0 ? t.next : t.s.kit) + way + KITS) % KITS; }
void OUT(th_run)(void)            /* BLOCK frames */
{
    float top = 0.0f;
    int i;
    for (i = 0; i < BLOCK; i += (int)K_TICK) tick(out_lr + 2 * i);
    for (i = 0; i < BLOCK; i++) { out_l[i] = out_lr[2 * i]; out_r[i] = out_lr[2 * i + 1]; top = k_abs(out_l[i]) > top ? k_abs(out_l[i]) : top; }
    t.st.loud = top;
}
float *OUT(th_l)(void) { return out_l; }
float *OUT(th_r)(void) { return out_r; }
float *OUT(th_state)(void)
{
    th_state_t *s = &t.st;
    int i;
    s->step = (float)reads((uint32_t)k_band_step(&t.a)); s->kit = (float)t.s.kit; s->bpm = KIT[t.s.kit].bpm; s->mute = (float)muted(); s->drift = (float)(t.s.drift & 1);
    s->doing = (float)t.doing; s->turned = (float)now()->turns; s->kick = t.a.lane[KL_FLOOR].lit; s->next = (float)t.next;
    for (i = 0; i < CF_N; i++) { s->lit[i] = lane_of(i)->lit; s->dial[i][0] = t.s.dial[t.s.kit][i].x; s->dial[i][1] = t.s.dial[t.s.kit][i].y; }
    for (i = 0; i < CB_RINGS; i++) { s->turn[i] = (float)t.turn[i]; s->spin[i] = (float)t.spin[i]; }
    for (i = 0; i < CB_CELLS; i++) { s->cell[i] = (float)now()->at[i].hit; s->lives[i] = (float)plays(now(), i); }
    s->spare = (float)(t.spare || t.asking); s->by_side = (float)by_side();
    s->path = (float)path(); s->head = (float)t.head; s->steps = (float)t.steps;
    for (i = 0; i < CB_CELLS; i++) { s->order[i] = 0.0f; s->bend[i] = bend_at(i); }
    for (i = 0; i < CB_RINGS; i++) s->bend_turn[i] = (float)t.bend_turn[i];
    s->ordering = (float)for_order();
    for (i = 0; i < PLACES; i++) { s->sound[i] = (float)cut_of(i); s->kind[i] = (float)kind_of(cut_of(i)); s->level[i] = 0.5f * (float)put_()->level[i]; s->came[i] = (float)!!put_()->cut[i]; }
    s->whole = (float)whole_on(); for (i = 0; i < PLACES; i++) s->mine[i] = (float)(t.s.mine[t.s.kit][i] - 1); s->have = (float)pcm_have;
    s->kick_dial[0] = dial_of(AT_KICK).x; s->kick_dial[1] = dial_of(AT_KICK).y;
#ifdef THUMBS_3D
    for (i = 0; i < CF_N; i++) s->heads[i] = (float)t.heads[i];
    s->way = (float)t.s.plan.way; s->sides = (float)t.s.plan.sides; s->who = (float)t.s.plan.who; s->when = (float)t.s.plan.when;
#endif
    for (i = 0; i < route()->n; i++) s->order[route()->at[i]] = (float)(i + 1);
    return (float *)s;
}
int OUT(th_state_n)(void) { return (int)(sizeof t.st / sizeof(float)); }
int OUT(th_ring)(int ring, int place) { return cb_ring[ring][place & 15]; }
int OUT(th_line)(int face, int line) { const cb_line *l = &cb_lines[face][line]; return l->ring * 64 + l->from * 2 + (l->way > 0); }
int OUT(th_kits)(void) { return KITS; }
int OUT(th_opens)(int k) { return KIT[k].opens; }
const char *OUT(th_name)(int k) { return KIT[k].name; }
const char *OUT(th_sound)(int cut) { return recorded(cut) ? recorded(cut)->name : K_CUT[cut].name; }
int OUT(th_shelf)(int i)                 /* what stands there: our four shelves, then the recorded ones, the last two kits on one */
{
    const int n = i - SHELVES * SHELF_N, page = n >> 4;
    int k, from = 0;
    if (i < 0) return -1;
    if (n < 0) return SHELF[i].cut ? k_cut_at(SHELF[i].cut) : -1;
    for (k = 0; k < PCM_N && (PCM[k].kit < 2 ? PCM[k].kit : 2) < page; k++) from++;
    k = from + (n & 15);
    return k < PCM_N && (PCM[k].kit < 2 ? PCM[k].kit : 2) == page ? RECORDED + k : -1;
}
int OUT(th_shelves)(void) { return SHELVES + 3; }
int OUT(th_kind)(int cut) { return kind_of(cut); }
int OUT(th_wholes)(void) { return WHOLE; }
const char *OUT(th_whole_name)(int i) { return i < PCM_KITS ? PCM_NAME[i] : i < KITS_OWN ? OURS[i - PCM_KITS].name : i < WHOLE ? KIT[i - KITS_OWN].name : "MINE"; }
int OUT(th_whole_at)(int i, int p) { return whole_at(i, p); }
int OUT(th_kit_of)(int cut) { return recorded(cut) ? recorded(cut)->kit : -1; }   /* which recorded kit it is from, or -1 */
int OUT(th_pcm_kits)(void) { return PCM_KITS; }
const char *OUT(th_pcm_file)(int kit) { return PCM_FILE[kit]; }
int16_t *OUT(th_pcm_at)(int kit) { return pcm_data + PCM_FROM[kit]; }
int OUT(th_pcm_n)(int kit) { return (int)(2u * (PCM_FROM[kit + 1] - PCM_FROM[kit])); }   /* bytes */
void OUT(th_pcm_here)(int kit) { pcm_have |= 1u << kit; }
