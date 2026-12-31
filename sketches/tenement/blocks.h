/* SPDX-License-Identifier: MPL-2.0 */
/* The presets in a loop as blocks (hands.h includes this; a phone's page has them, the FM-1 has no room). A preset pressed under REC is a sign that holds until the
 * next of its kind: seen as blocks, they fill the loop, a ring for each part of each sound. Here they are shoved about, stretched, cut in two, changed for another,
 * and opened: a dial of one is set for all of it, or drawn along it. What is drawn is a line of the loop's own (a layer), so whatever plays loops plays this. The
 * preset it came from is never touched: what is bent is this block, and it knows what it came from (spare), so it can go back.
 * (lf1m, 2026-12-31: "break out the name into the values ... so whatever settings make up 'dot' ... i could then go and wiggle and draw on it") */
#define EAR_TOPS 0.6f                    /* the open one's sound: its hits up to here, */
#define EAR_NEAR 7.0f                    /* + 17 dB at most, and never down */
#define EAR_REST 0.3f                    /* the others, - 10 dB */
#define BK_LEAST 2                       /* a 16th of the loop's own is as short as one gets */
#define BK_FROM 0x7Fu                    /* spare: what it came from + 1, as below; 0: its voice's cut, or nobody has bent it */

static int bk_is(const sk_core *c, int i) { return i >= 0 && i < HD_SIGNS && c->hands.s.sign[i].on && c->hands.s.sign[i].at < hd_len(&c->hands.s.loop[c->hands.s.sign[i].on - 1]); }
static int bk_code(int what) { return what < 40 ? what + 1 : what < 200 ? what - 100 + 60 : what - 200 + 80; }   /* preset_in's numbers in seven bits */
static int bk_what(int code) { return code < 60 ? code - 1 : code < 80 ? code - 60 + 100 : code - 80 + 200; }
static int bk_known(const sk_core *c, const tn_sound *t, int part)   /* the preset that part of a sound is, yours too; -1: none */
{
    int i;
    if (part == SG_VOICE) return tn_preset_is(c, t);
    if (part == SG_PHRASE) return t->phrase;
    i = part == SG_ENV ? tn_env_is(t) : part == SG_LFO ? tn_lfo_is(t) : -1;
    if (i >= 0) return i;
    for (i = 0; i < c->owns_env && part == SG_ENV; i++)
        if (t->env.attack == c->own_env[i].attack && t->env.hold == c->own_env[i].hold && t->env.fade == c->own_env[i].fade && t->env.floor == c->own_env[i].floor) return 100 + i;
    for (i = 0; i < c->owns_lfo && part == SG_LFO; i++)
        if (t->lfo.rate == c->own_lfo[i].rate && t->lfo.depth == c->own_lfo[i].depth && t->lfo.shape == c->own_lfo[i].shape) return 100 + i;
    return -1;
}
static void bk_from(const sk_core *c, hd_sign *q)   /* it is about to be bent: what it is until then */
{
    tn_sound t;
    int what;
    if (q->spare & BK_FROM || q->part >= SG_PHRASE) return;
    tn_copy(&t, tn_heard(c, q->lane), sizeof t);
    hd_sign_on(q, &t, 0);
    what = bk_known(c, &t, q->part);
    if (what >= 0 && !(q->part == SG_VOICE && what == q->cut)) q->spare = (uint8_t)((q->spare & ~BK_FROM) | (unsigned)bk_code(what));
}
static int bk_came(const sk_core *c, const hd_sign *q)   /* the preset it is, or was before it was bent. -1: nobody knows */
{
    tn_sound t;
    if (q->part == SG_PHRASE) return q->v[0];
    if (q->part > SG_PHRASE) return -1;
    if (q->spare & BK_FROM) return bk_what(q->spare & BK_FROM);
    tn_copy(&t, tn_heard(c, q->lane), sizeof t);
    hd_sign_on(q, &t, 0);
    { const int what = bk_known(c, &t, q->part); return what < 0 && q->part == SG_VOICE ? q->cut : what; }
}
static int bk_span(const sk_core *c, int i, int *next)   /* how many points it holds, round the loop's end if need be; and who comes then */
{
    const hd_sign *q = &c->hands.s.sign[i];
    const int n = hd_len(&c->hands.s.loop[q->on - 1]), k = hd_sign_next(&c->hands, q->on - 1, q->lane, q->part, q->at, 1, 1);
    if (next) *next = k;
    return k < 0 || k == i ? n : (int)hd_mod(c->hands.s.sign[k].at - q->at, (uint32_t)n);
}
static int bk_mine(const hd_layer *y, const hd_sign *q) { return y->on && y->loop == q->on - 1 && y->lane == q->lane && q->lane < KL_N && hd_part(y->f) == q->part; }
static int bk_moves(const hd_layer *y, const hd_sign *q, int f) { return bk_mine(y, q) && hd_field_on(y, q->part == SG_VOICE ? K_CUT[q->cut].voice : y->voice) == f; }
static void bk_own(sk_core *c, int i) { hd_owned(c, c->hands.s.sign[i].on - 1, c->hands.s.sign[i].lane, c->hands.s.sign[i].part, 1); }   /* whoever shoves one about has made that row theirs: a preset pressed later is one among them, also in a catch (hd_press) */
static int bk_alone(const sk_core *c, int i) { int k; bk_span(c, i, &k); return k < 0 || k == i; }

static void bk_told(sk_core *c, int i, uint32_t fields)   /* it is another one now: where it plays, a hand's own on those dials is over */
{
    hd_state *h = &c->hands;
    const hd_sign *q = &h->s.sign[i];
    if (h->by[q->lane][q->part] == i) {
        h->bent[q->lane] &= ~fields; h->kept[q->lane] &= ~fields; h->ever[q->lane] &= ~fields;
        if (q->part == SG_VOICE && fields == HD_PART[SG_VOICE]) c->d[q->lane].lean = 0.0f;
    }
    if (tn_stands_still(c)) h->dress = h->pass = 1;
    h->rev++;
}
static void bk_empty(sk_core *c, int l)  /* a line with nothing left in it is none */
{
    hd_state *h = &c->hands;
    int i, j, some;
    const hd_layer *y = &h->s.layer[l];
    for (i = some = 0; i < HD_BARS && !some; i++) for (j = 0; j < HD_PT && y->page[i] && !some; j++) some = h->s.pt[y->page[i] - 1][j];
    if (!some) hd_drop(h, l);
}
static void bk_flat(sk_core *c, int i, uint32_t fields)   /* nothing drawn on those dials along it */
{
    hd_state *h = &c->hands;
    const hd_sign *q = &h->s.sign[i];
    const int n = hd_len(&h->s.loop[q->on - 1]), len = bk_span(c, i, 0);
    int l, j;
    for (l = 0; l < HD_LAYERS; l++) {
        hd_layer *y = &h->s.layer[l];
        const int f = bk_mine(y, q) ? hd_field_on(y, q->part == SG_VOICE ? K_CUT[q->cut].voice : y->voice) : -1;
        if (!bk_mine(y, q) || !(f < 0 ? fields == HD_PART[q->part] : fields >> f & 1u)) continue;
        hd_bake(h, y);
        for (j = 0; j < len; j++) hd_put(h, y, (q->at + j) % n, 0);
        bk_empty(c, l);
    }
}

void hd_as(const sk_core *c, tn_sound *t, int part, int what) { preset_in(c, t, part, what); }
int hd_block(const sk_core *c, int i) { return bk_is(c, i) ? bk_span(c, i, 0) : 0; }
int hd_block_came(const sk_core *c, int i, tn_sound *own)   /* a sound with the preset it came from. 0: it came from none that is known, and own has it as it is */
{
    const hd_sign *q = &c->hands.s.sign[lim(i, 0, HD_SIGNS - 1)];
    const int what = bk_came(c, q);
    hd_sign_is(c, lim(i, 0, HD_SIGNS - 1), own);
    if (what < 0) return 0;
    if (q->part == SG_LFO && !(q->spare & BK_FROM)) return 1;   /* (not bent: it is it) */
    preset_in(c, own, q->part, what);
    return 1;
}
int hd_block_bent(const sk_core *c, int i)
{
    const hd_state *h = &c->hands;
    const hd_sign *q = &h->s.sign[lim(i, 0, HD_SIGNS - 1)];
    tn_sound was;
    hd_sign as;
    int l, j, n, len;
    if (!bk_is(c, i) || q->part > SG_PHRASE) return 0;
    if (hd_block_came(c, i, &was)) {
        as = *q;
        hd_sign_of(&as, &was);
        if (as.cut != q->cut && q->part == SG_VOICE) return 1;
        for (j = 0; j < K_PROPS; j++) if (as.v[j] != q->v[j] && !(q->part == SG_LFO && j == 3)) return 1;   /* (what an LFO moves is no preset's) */
        if (q->part == SG_PHRASE && !tn_line_same(&as.line, &q->line)) return 1;
    }
    n = hd_len(&h->s.loop[q->on - 1]); len = bk_span(c, i, 0);
    for (l = 0; l < HD_LAYERS; l++) for (j = 0; j < len && bk_mine(&h->s.layer[l], q); j++) if (hd_raw(h, &h->s.layer[l], (q->at + j) % n)) return 1;
    return 0;
}

/* where the one before hands over to it, by points later (or sooner). Nothing is lost but what was drawn where the other one is now */
void hd_block_edge(sk_core *c, int i, int by)
{
    hd_state *h = &c->hands;
    hd_sign *q;
    int n, l, j, was;
    if (!bk_is(c, i) || bk_alone(c, i)) return;
    q = &h->s.sign[i];
    n = hd_len(&h->s.loop[q->on - 1]);
    l = hd_sign_next(h, q->on - 1, q->lane, q->part, q->at, -1, 1);
    by = lim(by, BK_LEAST - (int)hd_mod(q->at - h->s.sign[l].at, (uint32_t)n), bk_span(c, i, 0) - BK_LEAST);
    if (!by) return;
    bk_own(c, i);
    was = q->at;
    for (l = 0; l < HD_LAYERS; l++) {
        hd_layer *y = &h->s.layer[l];
        int v;
        if (!bk_mine(y, q)) continue;
        hd_bake(h, y);
        v = hd_raw(h, y, by < 0 ? was : (int)hd_mod(was - 1, (uint32_t)n));   /* the nearest of the one that has it now goes on */
        for (j = by < 0 ? by : 0; j < (by < 0 ? 0 : by); j++) hd_put(h, y, (int)hd_mod(was + j, (uint32_t)n), v);
        bk_empty(c, l);
    }
    q->at = (int16_t)hd_mod(was + by, (uint32_t)n);
    if (tn_stands_still(c)) h->dress = h->pass = 1;
    h->rev++;
}
/* it is the to-th of its ring now, from 0; each keeps its length, and what was drawn on it goes with it */
void hd_block_order(sk_core *c, int i, int to)
{
    hd_state *h = &c->hands;
    int16_t id[HD_BARS * HD_PT / BK_LEAST], len[HD_BARS * HD_PT / BK_LEAST], was[HD_BARS * HD_PT / BK_LEAST];
    int n, k = 0, l, j, a, at, from = 0;
    const hd_sign *q;
    if (!bk_is(c, i) || bk_alone(c, i)) return;
    q = &h->s.sign[i];
    n = hd_len(&h->s.loop[q->on - 1]);
    for (j = -1; (l = hd_sign_next(h, q->on - 1, q->lane, q->part, j, 1, 0)) >= 0 && k < (int)(sizeof id / sizeof id[0]); j = h->s.sign[l].at) {
        if (l == i) from = k;
        id[k] = (int16_t)l; was[k] = h->s.sign[l].at; len[k++] = (int16_t)bk_span(c, l, 0);
    }
    to = lim(to, 0, k - 1);
    if (to == from) return;
    bk_own(c, i);
    at = was[0];
    { const int16_t a1 = id[from], a2 = was[from], a3 = len[from];
      for (j = from; j != to; j += to > from ? 1 : -1) { const int g = j + (to > from ? 1 : -1); id[j] = id[g]; was[j] = was[g]; len[j] = len[g]; }
      id[to] = a1; was[to] = a2; len[to] = a3; }
    for (l = 0; l < HD_LAYERS; l++) {
        hd_layer *y = &h->s.layer[l];
        if (!bk_mine(y, q)) continue;
        hd_bake(h, y);
        for (j = 0, a = at; j < k; a += len[j++]) { int x; for (x = 0; x < len[j]; x++) h->tmp[(a + x) % n] = (int8_t)hd_raw(h, y, (was[j] + x) % n); }
        hd_write_tmp(h, y, n);
    }
    for (j = 0, a = at; j < k; a += len[j++]) h->s.sign[id[j]].at = (int16_t)(a % n);
    if (tn_stands_still(c)) h->dress = h->pass = 1;
    h->rev++;
}
int hd_block_split(sk_core *c, int i)    /* in two, the same twice. Gives the second; -1: it is too short, or there is no room */
{
    hd_state *h = &c->hands;
    int j, len;
    if (!bk_is(c, i) || (len = bk_span(c, i, 0)) < 2 * BK_LEAST) return -1;
    for (j = 0; j < HD_SIGNS && h->s.sign[j].on; j++) { }
    if (j == HD_SIGNS) { h->full = 1; return -1; }
    h->s.sign[j] = h->s.sign[i];
    bk_own(c, i);
    h->s.sign[j].at = (int16_t)((h->s.sign[i].at + len / 2 / BK_LEAST * BK_LEAST) % hd_len(&h->s.loop[h->s.sign[i].on - 1]));
    h->rev++;
    return j;
}
void hd_block_off(sk_core *c, int i)     /* gone: the one before goes on. (The last of its ring takes nothing with it: what hands recorded there is theirs) */
{
    if (!bk_is(c, i)) return;
    bk_own(c, i);
    if (!bk_alone(c, i)) bk_flat(c, i, HD_PART[c->hands.s.sign[i].part]);
    hd_sign_off(c, i);
}
void hd_block_swap(sk_core *c, int i, int what)   /* another preset in its place, as it came. what: preset_in's numbers */
{
    hd_sign *q;
    tn_sound t;
    if (!bk_is(c, i) || c->hands.s.sign[i].part > SG_PHRASE) return;
    q = &c->hands.s.sign[i];
    bk_own(c, i);
    bk_flat(c, i, HD_PART[q->part]);
    hd_sign_is(c, i, &t);
    preset_in(c, &t, q->part, what);
    hd_sign_of(q, &t);
    q->spare = (uint8_t)(q->spare & ~BK_FROM);
    bk_told(c, i, HD_PART[q->part]);
    if (q->part == SG_LFO && q->v[2] == SH_FLOODS && c->hands.by[q->lane][SG_LFO] == i) flood_in(c, q->lane, 2.0f);
}
void hd_block_plain(sk_core *c, int i)   /* back to the preset it came from; with none known, only what was drawn is gone */
{
    int what;
    if (!bk_is(c, i)) return;
    what = bk_came(c, &c->hands.s.sign[i]);
    if (what >= 0) { hd_block_swap(c, i, what); return; }
    bk_flat(c, i, HD_PART[c->hands.s.sign[i].part]);
    bk_told(c, i, HD_PART[c->hands.s.sign[i].part]);
}
void hd_block_set(sk_core *c, int i, int f, int v)   /* a dial of it, all along it */
{
    hd_sign *q;
    tn_sound t;
    int lo, hi;
    if (!bk_is(c, i) || f < 0 || f >= F_N || hd_part(f) != c->hands.s.sign[i].part || f == F_NAME) return;
    q = &c->hands.s.sign[i];
    if (f < K_PROPS && !is_prop(K_CUT[q->cut].voice, f)) return;
    bk_own(c, i);
    bk_from(c, q);
    hd_sign_is(c, i, &t);
    tn_ends(&t, f, &lo, &hi);
    v = lim(v, lo, hi);
    if (f == F_TO) { v = to_prop(voice_of(&t), v); v = v < 0 ? TO_LEVEL : to_of(voice_of(&t), v); }
    *hd_in(q, f) = (int16_t)v;
    bk_flat(c, i, 1u << f);
    bk_told(c, i, 1u << f);
}
void hd_block_step(sk_core *c, int i, int a)   /* a step of its pattern, on or off, as O_STEP has it */
{
    hd_sign *q;
    tn_sound t;
    uint32_t bit;
    int len;
    if (!bk_is(c, i) || c->hands.s.sign[i].part != SG_PHRASE || a < 0 || a > 31) return;
    q = &c->hands.s.sign[i];
    bk_own(c, i);
    hd_sign_is(c, i, &t);
    len = k_length(&K_PHRASE[t.phrase]); bit = 1u << a;
    if (a < len && k_is_hit(K_PHRASE[t.phrase].grid[a])) t.off ^= bit; else t.add ^= bit;
    hd_sign_of(q, &t);
    bk_told(c, i, 1u << F_NAME);
}
static float bk_stands(const sk_core *c, int i, int f)   /* where all of it has that dial, 0..1 */
{
    tn_sound t;
    int lo, hi;
    hd_sign_is(c, i, &t);
    tn_ends(&t, f, &lo, &hi);
    return hd_place((float)tn_field(&t, f), (float)lo, (float)hi);
}
int hd_block_value(const sk_core *c, int i, int f, float at)   /* that dial at 0..1 of its way, in its own numbers */
{
    tn_sound t;
    int lo, hi;
    float x;
    hd_sign_is(c, i, &t);
    tn_ends(&t, f, &lo, &hi);
    x = hd_value(p_clamp(at, 0.0f, 1.0f), (float)lo, (float)hi);
    return (int)(x + (x < 0.0f ? -0.5f : 0.5f));
}
float hd_block_at(const sk_core *c, int i, int f, int x)   /* and at a point of it, with what is drawn there */
{
    const hd_state *h = &c->hands;
    const hd_sign *q;
    int l;
    float v;
    if (!bk_is(c, i)) return 0.0f;
    q = &h->s.sign[i];
    v = bk_stands(c, i, f);
    for (l = 0; l < HD_LAYERS; l++) if (bk_moves(&h->s.layer[l], q, f)) v += hd_line_at(c, l, (q->at + x) % hd_len(&h->s.loop[q->on - 1]));
    return p_clamp(v, 0.0f, 1.0f);
}
int hd_block_lined(const sk_core *c, int i, int f)   /* is anything drawn on that dial along it */
{
    const hd_state *h = &c->hands;
    int l, j, len;
    if (!bk_is(c, i)) return 0;
    len = bk_span(c, i, 0);
    for (l = 0; l < HD_LAYERS; l++) for (j = 0; j < len && bk_moves(&h->s.layer[l], &h->s.sign[i], f); j++)
        if (hd_raw(h, &h->s.layer[l], (h->s.sign[i].at + j) % hd_len(&h->s.loop[h->s.layer[l].loop]))) return 1;
    return 0;
}
void hd_block_draw(sk_core *c, int i, int f, int from, int to, float a, float b)   /* a finger along it, from a to b, 0..1 of the dial's way */
{
    hd_state *h = &c->hands;
    hd_sign *q;
    hd_layer *y;
    int l, k, n, len, d;
    float is;
    if (!bk_is(c, i) || f < 0 || f >= F_N || hd_part(f) != h->s.sign[i].part) return;
    q = &h->s.sign[i];
    if (f < K_PROPS && !is_prop(K_CUT[q->cut].voice, f)) return;
    for (l = 0; l < HD_LAYERS && !bk_moves(&h->s.layer[l], q, f); l++) { }
    if (l == HD_LAYERS) {
        if ((l = hd_new(c, q->on - 1, q->lane, f)) < 0) return;
        h->s.layer[l].on = 2;
        if (q->part == SG_VOICE) h->s.layer[l].voice = K_CUT[q->cut].voice;
    }
    y = &h->s.layer[l];
    hd_bake(h, y);
    bk_own(c, i);
    bk_from(c, q);
    n = hd_len(&h->s.loop[q->on - 1]); len = bk_span(c, i, 0);
    is = bk_stands(c, i, f);
    if (to < from) { const float t = a; k = from; from = to; to = k; a = b; b = t; }
    d = to > from ? to - from : 1;
    for (k = from < 0 ? 0 : from; k <= to && k < len; k++) {
        const int at = (q->at + k) % n;
        const float others = hd_block_at(c, i, f, k) - is - (float)hd_raw(h, y, at) * (1.0f / 127.0f);   /* (another line of the loop on the same dial adds to this one) */
        hd_put(h, y, at, hd_int(p_clamp(a + (b - a) * (float)(k - from) / (float)d, 0.0f, 1.0f) - is - (others > 0.01f || others < -0.01f ? others : 0.0f)));
    }
    bk_empty(c, l);
    bk_told(c, i, 1u << f);
}
/* Bends of a sound that sits 25 dB under the rest can't be heard (lf1m's session, 2026-12-31: METAL's DRUNK bent for a minute, and the mix as good as the same).
 * So while one is open its sound is nearer to whoever listens, and the rest further off. That is done after everything that knows a level: the mixer, a solo, what a
 * catch writes down, what the sounds make of each other. Closed, it is as it was */
float hd_ear(const sk_core *c, int l)
{
    const hd_state *h = &c->hands;
    const int i = h->open - 1;
    if (h->buried || !h->pin || !bk_is(c, i) || h->s.sign[i].on != h->s.cur + 1 || h->s.sign[i].part > SG_PHRASE) return 1.0f;
    if (c->alone || c->mute >> h->s.sign[i].lane & 1) return 1.0f;   /* (it is alone already, or a hand has it off) */
    if (h->s.sign[i].lane != l) return EAR_REST;
    { const float tops = c->b.lane[l].tops; return tops * EAR_NEAR < EAR_TOPS ? EAR_NEAR : tops > EAR_TOPS ? 1.0f : EAR_TOPS / tops; }
}
void hd_block_hear(sk_core *c, int i)    /* it is opened (-1: closed): where a solo stands still it is put on, so what is done to it is heard */
{
    c->hands.open = (int16_t)(i < 0 || i >= HD_SIGNS ? 0 : i + 1);
    if (bk_is(c, i) && c->hands.s.sign[i].part <= SG_PHRASE && tn_stands_still(c)) hd_dressed(c, c->hands.s.sign[i].lane, c->hands.s.sign[i].part, i);
}
