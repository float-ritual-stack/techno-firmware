/* SPDX-License-Identifier: MPL-2.0 */
/* JOBS (a part of core.c): every sound in its own place. lf1m, 2026-12-29: dust, voice, metal and air "all tend towards the higher sounds --but not
 * feeling defined like if they are a lead, pad, stab, perc, snare, hat type sound".
 *
 * Measured over the 36 takes: a dry VOICE, METAL or AIR hardly covers another, but most of them are strongest in the same octave, round 500 Hz, and all
 * four small sounds sent the same share into one echo and one room, which filled what was left between them. So:
 *   sends        a job has its own share of the echo and of the room: a tick next to none, a stab the echo, a bed nearly dry (it fills the bar as it is)
 *   making way   what lies under the rest dips for a moment when something is struck in the same part of the spectrum
 *                (the echo, the room and the tiles do so too when a voice or a pipe is struck: `parts`. lf1m, 2026-12-30: "like everything is routed
 *                into a wet room and standing around soggy")
 *   taking turns in GENERATIVE, two that would start on the same 16th in the same part of the spectrum: one lets it go by. Never twice in a row, so no
 *                pattern is gone; never METAL, nor the one in front. In the other modes a pattern plays as a hand wrote it
 *   choosing     GENERATIVE listens before it brings something in: of a few it could bring, the one that covers least of what plays, on 16ths that are free
 * The fewer there are, the less of it: a small sound with no other beside it has its place already, and is as written. The dial JOBS (the mixer's
 * fourth) says how much, and at 0 none of it is there, to the bit. None of it is ever written into a take (tests/take_test.c).
 * METAL's sound, and what it sends, stay as lf1m picked them: the others move round it. A hand's own ECHO and ROOM (F_ECHO, F_ROOM) go on top. */

enum { JB_LOW, JB_TICK, JB_HIT, JB_STAB, JB_LEAD, JB_BED, JB_N };
typedef struct { uint32_t band; uint8_t job, fills; } tn_fit;   /* band: how strong it is, 0..15, in eight octaves from 62 Hz up (the lowest four bits); fills: how much of a bar it takes, 0..15 */
static const tn_fit FIT[K_CUTS] = {      /* in the order of K_CUT. Measured in the takes, as loud as an ear has it (A) */
    { 0x00000000u, JB_LOW, 0 },     /* HEARTBEAT */
    { 0x00000000u, JB_LOW, 0 },     /* WAREHOUSE */
    { 0x00000000u, JB_LOW, 0 },     /* RED LINE */
    { 0x00000000u, JB_LOW, 0 },     /* BUNKER */
    { 0x00000000u, JB_LOW, 0 },     /* SHYPHT */
    { 0x00000000u, JB_LOW, 0 },     /* NIGHT WALK */
    { 0x00000000u, JB_LOW, 0 },     /* SIMMER */
    { 0x00004F8Au, JB_LOW, 6 },     /* ONE LINE */
    { 0x000AF600u, JB_LOW, 4 },     /* LATEX */
    { 0x000004FDu, JB_LOW, 14 },    /* DROWNED */
    { 0x00000AF2u, JB_LOW, 8 },     /* RUN-OUT */
    { 0x00029FB0u, JB_LOW, 11 },    /* THE STONES */
    { 0x0002AF21u, JB_LOW, 4 },     /* SILT */
    { 0x000001EFu, JB_LOW, 12 },    /* HUM */
    { 0x0003BF61u, JB_LOW, 12 },    /* UNDERTOW */
    { 0xFF200000u, JB_TICK, 1 },    /* SHARP CLICK */
    { 0x28F20000u, JB_TICK, 2 },    /* SHAKER */
    { 0x1DF20000u, JB_TICK, 2 },    /* SURFACE */
    { 0x05F10000u, JB_TICK, 1 },    /* RIM */
    { 0x16AF0000u, JB_TICK, 2 },    /* DOT */
    { 0xF9100000u, JB_TICK, 4 },    /* HATS */
    { 0x47B5F000u, JB_TICK, 2 },    /* BRUSH */
    { 0x02F40000u, JB_TICK, 2 },    /* INSECTS */
    { 0x2F910000u, JB_TICK, 5 },    /* IN THE TILES */
    { 0x08F10000u, JB_HIT, 6 },     /* STEAM */
    { 0x1F300000u, JB_TICK, 3 },    /* TILE MIST */
    { 0x05F20000u, JB_TICK, 2 },    /* CONDENSE */
    { 0x1BF20000u, JB_HIT, 5 },     /* BREATH */
    { 0x02F00000u, JB_TICK, 6 },    /* THIN METAL */
    { 0x17F60000u, JB_HIT, 9 },     /* GRIT */
    { 0x0014F000u, JB_HIT, 8 },     /* DRIPS */
    { 0x03CF4000u, JB_HIT, 5 },     /* WET CLOTH */
    { 0x000BF300u, JB_HIT, 8 },     /* LONG DROP */
    { 0x001F1000u, JB_STAB, 1 },    /* PIP */
    { 0x0006F800u, JB_STAB, 3 },    /* DRIP */
    { 0x0016F300u, JB_STAB, 4 },    /* LOCKED BELL */
    { 0x0026F200u, JB_STAB, 2 },    /* WET DOT */
    { 0x3212FE00u, JB_HIT, 4 },     /* TABLA */
    { 0x0026F000u, JB_LEAD, 11 },   /* FAR SONG */
    { 0x0019F300u, JB_LEAD, 6 },    /* REED */
    { 0x123462F0u, JB_LEAD, 11 },   /* MAIN PIPE */
    { 0x7EF94200u, JB_HIT, 3 },     /* LOCKER */
    { 0x5BF935A3u, JB_LEAD, 13 },   /* BIG DUCT */
    { 0x124AFA00u, JB_LEAD, 11 },   /* SPRINKLER */
    { 0x0124F500u, JB_HIT, 3 },     /* BUZZ */
    { 0x0259EF00u, JB_HIT, 2 },     /* CRUSHED */
    { 0x17FA2000u, JB_BED, 10 },    /* WHITE WALL */
    { 0x3FF61000u, JB_BED, 13 },    /* SPECKS */
    { 0x0029F400u, JB_BED, 13 },    /* THE AC */
    { 0x0017F300u, JB_BED, 14 },    /* BOWED */
    { 0x0016F300u, JB_BED, 9 },     /* REACH */
    { 0x00029F80u, JB_BED, 14 },    /* GARBAGE BAGS */
    { 0x000008F0u, JB_BED, 15 },    /* LONG NOTES */
    { 0x01AFE000u, JB_LEAD, 1 },    /* TANNOY */
    { 0x003AF200u, JB_BED, 14 },    /* PLATFORM HUM */
#ifdef K_DRUMS
    { 0x0038FA10u, JB_HIT, 2 },     /* KNOCK */
    { 0x0039D8F0u, JB_HIT, 3 },     /* LOW TOM */
    { 0x0029FD10u, JB_HIT, 2 },     /* OLD SKIN */
    { 0x01AF5A00u, JB_HIT, 2 },     /* DULL SNARE */
#ifdef K_CLAP
    { 0x005FA300u, JB_HIT, 2 },     /* DIRTY CLAP */
#endif
#endif
};
#ifdef TN_ROOMY
/* COMING IN. lf1m, 2026-12-30: "often there's something that comes in a bit loud and there's no way for a quick lower volume". Of the sounds GENERATIVE or
 * CHANGE NOW put in another's place a quarter came in more than 3 dB louder than what they replaced, one in ten more than 6, the worst 24. So one that
 * would is held down, most of the way: of what is over 1 dB, TN_COMES is left, and no more than 12 dB is taken. Never up: what is quieter comes in quieter.
 * It is that sound's for as long as it stands there (tn_drift.down), and nothing is written into the preset: picked by hand it is as written.
 * Not the kick, nor DROWNED, which is the kick through its room: the floor is as it is written (and no kick is more than 4 dB over another).
 * How loud each is, by itself, with LEVEL at 70: dB under full scale, as an ear has it (K-weighted), the mean of the 2440 that came in, in all the takes */
static const uint8_t UNDER[K_CUTS] = {   /* in the order of K_CUT, a line for each place */
    16, 13, 11, 12, 13, 11, 10,
    17, 21, 13, 16, 16, 22, 15, 20,
    30, 21, 22, 22, 23, 24, 22, 22, 12, 11, 15, 12, 9, 6, 10, 6, 11, 11,
    19, 14, 19, 18, 16, 16, 15,
    17, 16, 14, 15, 14, 17,
    26, 31, 16, 25, 27, 22, 15, 24, 20,
#ifdef K_DRUMS                  /* (no take has them, so these and FIT's are from each alone on BACK OF IT, set beside TABLA, BUZZ and CRUSHED: studies/drums/fit.py) */
    21, 16, 21, 18,
#ifdef K_CLAP
    18,
#endif
#endif
};
#define TN_COMES 0.3f
static float loud_db(const tn_sound *s) { return 12.0412f * lg2((float)(s->level > 1 ? s->level : 1) * (1.0f / 70.0f)) - (float)UNDER[s->cut]; }
static float stood(const sk_core *c, int l) { return loud_db(tn_heard(c, l)) - (float)down_by(c, l); }   /* before another takes its place: as loud as it is */
static void comes_in(sk_core *c, int l, float was)   /* it is there now, in the place of one that was that loud */
{
    const tn_sound *s = heard_bare(c, l);
    const float over = loud_db(s) - was - 1.0f;
    c->d[l].down = (uint8_t)(!l || K_CUT[s->cut].voice == KV_RUMBLE || over <= 0.0f ? 0.0f : 2.0f * p_clamp((1.0f - TN_COMES) * over, 0.0f, 12.0f) + 0.5f);
}
#endif
static const float SHARE[JB_N][2] = {    /* octaves of 6 dB: more or less of the echo, of the room */
    { 0.0f, 0.0f }, { -3.0f, -1.6f }, { -2.0f, -0.8f }, { 0.0f, -1.4f }, { -0.5f, -1.0f }, { -4.0f, 0.0f }
};                                       /* (a bed was 10 dB drier than the rest, in front of the room they all stand in. lf1m, 2026-12-31: "not sitting well in the mix") */

static float over(int a, int b)          /* how far one lies over the other, 0..1 of the narrower */
{
    uint32_t x = FIT[a].band, y = FIT[b].band;
    int i, both = 0, n = 0, m = 0;
    for (i = 0; i < 8; i++, x >>= 4, y >>= 4) {
        const int p = (int)(x & 15u), q = (int)(y & 15u);
        both += p < q ? p : q; n += p; m += q;
    }
    n = n < m ? n : m;
    return n ? (float)both / (float)n : 0.0f;
}
static uint32_t falls(const tn_sound *s, int turn)   /* the 16ths its pattern hits in two bars */
{
    const k_phrase *p = &K_PHRASE[s->phrase];
    const int own = k_length(p), loop = s->loop > 0 ? s->loop : own;
    uint32_t is = 0;
    int i, at;
    for (i = 0; i < 32 && own > 0; i++) {
        at = (i + turn) % loop;
        if (!(s->off >> at & 1u) && (s->add >> at & 1u || k_is_hit(p->grid[at % own])))
            is |= 1u << i;
    }
    return is;
}
static int ones(uint32_t x) { int n = 0; for (; x; x &= x - 1u) n++; return n; }
static float met(uint32_t a, uint32_t b) /* how many of the fewer hits fall on the other's, 0..1 */
{
    int n = ones(a), m = ones(b);
    n = n < m ? n : m;
    return n ? (float)ones(a & b) / (float)n : 0.0f;
}
/* how badly that sound would sit in that place, with what else is to be heard. 0: nothing in its way */
static float clash(const sk_core *c, int l, const tn_sound *s, int turn)
{
    const tn_fit *is = &FIT[s->cut];
    float all = 0.0f;
    int m;
    if (l < KL_LOW)
        return 0.0f;
    for (m = KL_LOW; m < KL_N; m++) {
        const tn_sound *o = tn_heard(c, m);
        const tn_fit *at = &FIT[o->cut];
        float w;
        if (m == l || !heard(c, m))
            continue;
        w = (float)(is->fills < at->fills ? is->fills : at->fills) * (1.0f / 15.0f);
        all += over(s->cut, o->cut) * (0.4f + 0.6f * w) + (is->job == at->job ? 0.35f : 0.0f);
        if (is->fills < 12 && at->fills < 12 && !tn_station(c))   /* (what goes on all the time has no first moment to share) */
            all += 0.5f * met(falls(s, turn), falls(o, o->turn));
    }
    return all;
}
static float jobs(const sk_core *c) { return 0.02f * (float)c->p[P_JOBS]; }
static void sits(const sk_core *c, int l, tn_sound *s)   /* the same pattern from another 16th on, if that leaves the others more room */
{
    static const int8_t BY[4] = { 0, 2, 1, 3 };
    float least = 0.0f, w;
    int i, best = 0;
    if (!c->p[P_JOBS] || l < KL_DUST || tn_station(c) || FIT[s->cut].fills >= 12)
        return;
    for (i = 0; i < 4; i++) {
        w = clash(c, l, s, s->turn + BY[i]) + (i ? 0.12f : 0.0f);
        if (!i || w < least) { least = w; best = BY[i]; }
    }
    if (best)
        s->turn = (int16_t)((s->turn + best) % 32);
}

static void jobs_look(sk_core *c)        /* every TN_CTL samples: how much of a crowd it is, and who was struck just now */
{
    float n = 0.0f;
    int l;
    for (l = KL_DUST; l < KL_N; l++) {
        if (c->alone ? c->alone == l + 1 : !(c->mute >> l & 1))
            n += c->d[l].in * c->sea[l];
        c->gave[l] *= 0.982f;            /* (160 ms) */
        if (c->b.lane[l].hits != c->gave_hits[l]) {
            c->gave_hits[l] = c->b.lane[l].hits;
            c->gave_to[l] = c->b.lane[l].level > 0.02f ? 8 : 0;
        }
        if (c->gave_to[l]) {
            c->gave_to[l]--;
            c->gave[l] += 0.3f * (1.0f - c->gave[l]);
        }
    }
    c->throng += 0.01f * (p_clamp(0.5f * (n - 1.0f), 0.0f, 1.0f) - c->throng);   /* one: none of it; three or more: all */
}
static float gives(const sk_core *c, int l, int cut)   /* how loud what lies under the rest still is, just now */
{
    float most = 0.0f, w;
    int m;
    if (!c->p[P_JOBS] || l != KL_AIR || FIT[cut].job != JB_BED || tn_station(c))
        return 1.0f;
    for (m = KL_VOICE; m <= KL_METAL; m++) {
        w = c->gave[m] * over(cut, tn_heard(c, m)->cut);
        most = w > most ? w : most;
    }
    return 1.0f - p_clamp(0.55f * jobs(c), 0.0f, 0.85f) * c->throng * most;
}
static float parts(const sk_core *c)     /* how loud the echo, the room and the tiles are, just now: they step back where a voice or a pipe is struck, as far as they stand in its way */
{
    float most = 0.0f, w, hit;
    int m;
    if (!c->p[P_JOBS] || c->alone || tn_station(c))
        return 1.0f;
    for (m = KL_VOICE; m <= KL_METAL; m++) {
        hit = 0.25f * c->b.lane[m].lit;  /* (its peak: k_play.h's SEE) */
        w = c->gave[m] * p_clamp(4.0f * c->b.space.wet / (hit + 0.02f), 0.0f, 1.0f);
        most = w > most ? w : most;
    }
    return 1.0f - p_clamp(0.7f * jobs(c), 0.0f, 0.85f) * most;
}
static void shares(const sk_core *c, int l, const tn_sound *s, float *echo, float *room)   /* of the echo and of the room, times what it sends anyway */
{
    const float front = c->lead == l + 1 ? 0.4f : 1.0f, w = c->p[P_JOBS] && l >= KL_DUST && l != KL_METAL ? jobs(c) * c->throng * front : 0.0f;
    const float *q = SHARE[FIT[s->cut].job];
    const float e = 1.0f + 0.01f * (float)s->echo, r = 1.0f + 0.01f * (float)s->room;
    *echo = (w > 0.0f ? p_exp2(w * q[0]) : 1.0f) * e * e;
    *room = (w > 0.0f ? p_exp2(w * (tn_station(c) && l == KL_AIR ? -1.6f : q[1])) : 1.0f) * r * r;   /* (the station is a hall already) */
}
static void by_turns(sk_core *c)         /* after the layers, every TN_CTL samples: what the next 16th leaves out */
{
    k_band *b = &c->b;
    int l, m, i, gone[KL_N];
    if (!c->p[P_JOBS] || tn_mode(c) != M_GEN || tn_station(c) || c->alone)
        return;
    if (c->let_step != b->step) {
        const uint32_t read = k_band_read(b);
        const float near = 0.6f - 0.3f * jobs(c);   /* how much of one has to lie on the other */
        k_read_t at[KL_N];
        c->let_step = b->step;
        for (l = KL_DUST; l < KL_N; l++) {
            const k_lane *n = &b->lane[l];
            c->lets[l] = 0;
            gone[l] = 0;
            at[l].c = '.';
            if (n->cut >= 0 && n->level > 0.02f && c->d[l].in * c->sea[l] > 0.2f && !n->stuck)
                k_read_in(&K_PHRASE[n->phrase], l, &n->how, read, &at[l]);
        }
        for (l = KL_DUST; l < KL_N; l++)
            for (m = l + 1; m < KL_N; m++) {
                if (at[l].c == '.' || at[m].c == '.' || gone[l] || gone[m] || over(b->lane[l].cut, b->lane[m].cut) <= near)
                    continue;
                i = c->lead == l + 1 || (l == KL_METAL && c->lead != m + 1) ? m : c->lead == m + 1 || m == KL_METAL ? l : FIT[b->lane[l].cut].fills > FIT[b->lane[m].cut].fills ? m : l;   /* (the shorter one is missed less) */
                if (i == KL_METAL || FIT[b->lane[i].cut].fills >= 12)   /* (a bed has one start in a long while) */
                    continue;
                gone[i] = !(c->let_last >> i & 1u);
                c->let_last ^= (uint8_t)(1u << i);
                if (gone[i])
                    c->lets[i] = 1u << (at[i].at & 31u);
            }
    }
    for (l = KL_DUST; l < KL_N; l++)
        b->lane[l].how.cut |= c->lets[l];
}
