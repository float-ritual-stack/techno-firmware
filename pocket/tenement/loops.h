/* SPDX-License-Identifier: MPL-2.0 */
/* The looper (sketches/tenement/hands.h) as a page asks for it: pg_* functions, one set of them for TENEMENT's page (web.c) and HANDS' (page.c).
 * Whoever includes this says what LOOPS_CORE is, how a function is exported (OUT), and has mine(), FLABEL, words_at() and row_says(). */
#ifndef PH_LOOPS_H
#define PH_LOOPS_H
#define LC LOOPS_CORE
enum { HEAD = 50, LOOP = 18, DIAL = 5, ROW = 14 };   /* the numbers of all of it; of a loop; of a dial of the sound in hand; of a layer or a press */
static struct {
    float st[HEAD + HD_LOOPS * LOOP + F_N * DIAL + HD_LAYERS];
    int32_t row[(HD_LAYERS + HD_TAPS + HD_SIGNS + 1) * ROW];
    int8_t line[HD_BARS * HD_PT];
} lp;
static const char *const LOOP_KEYS[HG_N] = { "KICK KEYS", "STUTTER", "LID DOWN", "WASH", "BONES", "THROW" };

void OUT(pg_touch)(int id, int lane, int f) { hd_touch(&LC, id, lane, f); }
void OUT(pg_move)(int id, float v) { hd_move(&LC, id, v); }
void OUT(pg_off)(int id) { hd_lift_off(&LC, id); }
void OUT(pg_key)(int k, int down) { hd_key(&LC, k, down); }
void OUT(pg_pick)(int l) { hd_pick(&LC, l); }
void OUT(pg_fire)(int l) { hd_fire(&LC, l); }
void OUT(pg_bars)(int n) { hd_bars(&LC, n); }
void OUT(pg_wipe)(int y, int a, int b) { hd_wipe(&LC, y, a, b); }
void OUT(pg_draw)(int y, int from, int to, float a, float b) { hd_draw(&LC, y, from, to, a, b); }
int OUT(pg_tap_add)(int y, int a, int b, int v) { return hd_tap_add(&LC, y, a, b, v); }
void OUT(pg_tap_off)(int t) { hd_tap_off(&LC, t); }
void OUT(pg_edit)(int y, int what, int v) { hd_edit(&LC, y, what, v); }
void OUT(pg_set)(int what, int v) { hd_set_to(&LC, what, v); LC.hands.rev++; }
int OUT(pg_copy)(void) { return hd_copy(&LC); }
int OUT(pg_lift)(int y) { return hd_lift(&LC, y); }
void OUT(pg_keep)(void) { hd_keep(&LC); }
int OUT(pg_last)(void) { return hd_last(&LC); }
static void shelve(void)                 /* a core that has just begun has nowhere for a catch to wait yet, and nothing waits */
{
    static hd_shelf on;
    int i;
    if (LC.hands.shelf) return;
    for (i = 0; i < TN_SCENES; i++) on.of[i].kind = HA_NONE;
    hd_shelve(&LC, &on);
}
int OUT(pg_grab)(int bars) { shelve(); return hd_grab(&LC, bars); }
int OUT(pg_catch)(int bars) { shelve(); return hd_catch(&LC, bars); }   /* what was heard, whoever did it (catch.h) */
int OUT(pg_take)(int bars) { shelve(); return hd_take(&LC, bars); }   /* what the hands did, or else what was heard */
int OUT(pg_aside)(int l) { return hd_aside_in(&LC, l); }   /* what there was no loop for, into this one now (-1: an empty one) */
void OUT(pg_aside_off)(void) { hd_aside_off(&LC); }
void OUT(pg_empty)(int l) { hd_empty(&LC, l); }
void OUT(pg_let)(void) { hd_let_go(&LC); }
int OUT(pg_goes)(void) { return LC.goes_on; }
void OUT(pg_outs)(int mute, int alone, int goes) { LC.mute = (uint8_t)mute; LC.alone = (uint8_t)alone; LC.goes_on = (uint8_t)goes; }   /* a catch taken back: who was off and who was alone, before it was in the loop */

/* what is kept: a scene's loops, as bytes. The page puts them back where pg_kept said they are, and says so */
uint8_t *OUT(pg_kept)(void) { hd_set *s = hd_kept(&LC); LOOPS_KEPT; return (uint8_t *)s; }
int OUT(pg_kept_n)(void) { return (int)sizeof(hd_set); }
int OUT(pg_kept_at)(int what) { return what == 2 ? (int)__builtin_offsetof(hd_set, off) : what ? (int)__builtin_offsetof(hd_set, loop) : (int)__builtin_offsetof(hd_set, chain); }
/* Bytes just put there that are n long, kept by a page before this one. Oldest first: before a sound had its own share of echo and room; before a loop had
 * room for the preset; before there were caught loops, less of everything; before a hand could draw on the steps of a pattern (k_line); and before there
 * were sixteen loops. What wasn't there reads as 0: as written. pg_fits: it can be read. pg_fit: and is moved to where it is now */
typedef struct { uint32_t w[__builtin_offsetof(tn_sound, line) / 4]; } hd_was_sound;
typedef struct { hd_was_sound s[KL_N]; uint8_t rest[sizeof(tn_take) - __builtin_offsetof(tn_take, bpm)]; } hd_was_take;
typedef struct { uint8_t b[__builtin_offsetof(hd_sign, line)]; } hd_was_sign;
#define HD_WAS(layers, taps, pages, signs) \
    uint32_t head[__builtin_offsetof(hd_set, hand) / 4]; hd_was_take hand; hd_loop loop[8]; \
    hd_layer layer[layers]; hd_tap tap[taps]; int8_t pt[pages][HD_PT]; hd_was_sign sign[signs]; uint8_t slide[8]; hd_nudge nudge[8]
typedef struct { HD_WAS(72, 192, 512, 96); } hd_was_small;
typedef struct { HD_WAS(144, 192, 1024, 256); hd_from from[8]; } hd_was_plain;
typedef struct {
    uint8_t head[__builtin_offsetof(hd_set, loop)]; hd_loop loop[8]; hd_layer layer[144]; hd_tap tap[192]; int8_t pt[1024][HD_PT];
    hd_sign sign[256]; uint8_t slide[8]; hd_nudge nudge[8]; hd_from from[8];
} hd_was_eight;
enum { SET_EIGHT = sizeof(hd_was_eight), SET_PLAIN = sizeof(hd_was_plain), SET_WAS1 = sizeof(hd_was_small), SET_WAS = SET_WAS1 - sizeof(((hd_was_small *)0)->nudge), SET_WAS2 = SET_WAS - 4 * KL_N };
static int fits(int n) { return n == (int)sizeof(hd_set) || n == SET_EIGHT || n == SET_PLAIN || n == SET_WAS1 || n == SET_WAS || n == SET_WAS2; }
int OUT(pg_fits)(int n) { return fits(n); }
static void fit_put(void *to, const void *from, uint32_t n) { uint32_t i; for (i = 0; i < n; i++) ((uint8_t *)to)[i] = ((const uint8_t *)from)[i]; }
#define PUT(what) fit_put(t->what, old->what, sizeof old->what)
#define FIT_SAME PUT(loop); PUT(layer); PUT(tap); PUT(pt); PUT(slide); PUT(nudge); fit_put(t, old->head, sizeof old->head)
#define FIT_OLD(old) do { \
    FIT_SAME; \
    for (i = 0; i < KL_N; i++) fit_put(&t->hand.s[i], &old->hand.s[i], sizeof(hd_was_sound)); \
    fit_put(&t->hand.bpm, old->hand.rest, sizeof old->hand.rest); \
    for (i = 0; i < (int)(sizeof old->sign / sizeof old->sign[0]); i++) fit_put(&t->sign[i], &old->sign[i], sizeof(hd_was_sign)); } while (0)
void OUT(pg_fit)(int n)
{
    static union { hd_was_small small; hd_was_plain plain; hd_was_eight eight; uint8_t b[sizeof(hd_was_eight)]; } was;
    hd_set *t = &LC.hands.s;
    uint8_t *b = (uint8_t *)t;
    int i, l, to = SET_WAS - 1, from = n - 1;
    if (n == (int)sizeof(hd_set) || !fits(n)) return;
    if (n == SET_WAS2)
        for (l = KL_N - 1; l >= 0; l--) {
            const int gap = (int)(__builtin_offsetof(hd_set, hand) + sizeof(hd_was_sound) * (uint32_t)l + __builtin_offsetof(tn_sound, echo));
            while (to >= gap + 4) b[to--] = b[from--];
            for (i = 0; i < 4; i++) b[to--] = 0;
        }
    if (n == SET_WAS2) n = SET_WAS;
    for (i = 0; i < (int)sizeof was; i++) was.b[i] = i < n ? b[i] : 0;
    for (i = 0; i < (int)sizeof(hd_set); i++) b[i] = 0;
    if (n == SET_EIGHT) { const hd_was_eight *old = &was.eight; FIT_SAME; PUT(sign); PUT(from); }
    else if (n == SET_PLAIN) { const hd_was_plain *old = &was.plain; FIT_OLD(old); PUT(from); }
    else { const hd_was_small *old = &was.small; FIT_OLD(old); }
    for (i = 8; i < HD_LOOPS; i++) { t->loop[i].bars = 4; t->loop[i].speed = 2; }   /* (as hd_init has them) */
}
#undef FIT_OLD
#undef FIT_SAME
#undef PUT
int OUT(pg_back)(int all) { int ok = hd_back(&LC, all); LC.hands.rev++; LOOPS_BACK; return ok; }
/* the sounds that were off and a hand's move has brought back since that was last asked: bits. And a step back, with which were off then */
int OUT(pg_woke)(void) { return LC.woke & ~LC.mute; }
void OUT(pg_doze)(int off) { hd_doze(&LC, off); }
void OUT(pg_hole)(int from, int to, int on) { hd_hole(&LC, from, to, on); }   /* 16ths of the open loop */
int OUT(pg_home)(int f) { return hd_home(&LC, f); }
/* one sound as its preset made it (hd_reset), and for the step back what it was: pg_one says where that is written, as bytes; pg_one_was has it so again */
static hd_one one;
int OUT(pg_reset)(int l) { return hd_reset(&LC, l); }
uint8_t *OUT(pg_one)(int l) { if (l >= 0) hd_one_is(&LC, l, &one); return (uint8_t *)&one; }
int OUT(pg_one_n)(void) { return (int)sizeof one; }
void OUT(pg_one_was)(void) { hd_one_was(&LC, &one); }
int OUT(pg_here)(int f, float v) { return hd_here(&LC, f, v); }
void OUT(pg_sign_off)(int i) { hd_sign_off(&LC, i); }
int OUT(pg_scene)(void) { return tn_loops_of(&LC); }   /* whose loops these are: the scene that plays, or, where home moved on by itself, the one they came along from */
void OUT(pg_scene_is)(int s) { LC.loops_of = (uint8_t)(s >= 0 && s < TN_SCENES && s != LC.hand.name / TN_TAKES ? s + 1 : 0); }
uint32_t OUT(pg_rev)(void) { return LC.hands.rev; }
int OUT(pg_quiet)(int p) { return p >= 0 && p < P_ALL ? tn_quiet(&LC, p) : P_ALL; }   /* why a dial of the whole does nothing just now (QT_), or 0. Past the last: how many there are */

int OUT(pg_size)(int what)               /* 0 all the numbers, then how they are laid out */
{
    static const int16_t N[] = { sizeof lp.st / sizeof lp.st[0], HEAD, LOOP, HD_LOOPS, DIAL, F_N, HD_LAYERS, ROW, HD_PT };
    return what >= 0 && what < (int)(sizeof N / sizeof N[0]) ? N[what] : 0;
}
static const char *loop_layer(int a)     /* what a layer moves */
{
    const hd_layer *y = &LC.hands.s.layer[a < 0 ? 0 : a >= HD_LAYERS ? HD_LAYERS - 1 : a];
    const int f = hd_target(&LC, (int)(y - LC.hands.s.layer));
    return y->lane == HD_KEY ? (y->f < HG_N ? LOOP_KEYS[y->f] : "OUT") : y->lane == HD_BIG ? TN_BIG[LC.hand.name / TN_TAKES][y->f & 3].name
        : y->f == F_LOOP ? "LENGTH" : y->f == F_TURN ? "STARTS ON" : y->f == F_TRIM ? "THIN OUT" : y->f >= K_PROPS ? FLABEL[y->f - K_PROPS] : f >= 0 ? tn_prop_of(K_CUT[tn_heard(&LC, y->lane)->cut].voice, f)->label : tn_prop_of(y->voice, y->f)->label;
}

float *OUT(pg_state)(void)
{
    const hd_state *h = &LC.hands;
    const uint32_t step = LC.b.step ? LC.b.step - 1u : 0u;
    float *s = lp.st;
    int i, k, n;
    tn_sound heard;
    s[0] = LC.stopped; s[1] = (float)(step & 63u); s[2] = LC.hand.name; s[3] = LC.land < 0 ? -1.0f : (float)(LC.land & 63);
    s[4] = h->s.main; s[5] = h->s.cur; s[6] = h->queue; s[7] = h->rec ? (float)(1 + hd_wait(&LC)) : 0.0f; s[8] = h->erase; s[9] = h->s.chain; s[10] = h->s.rounds; s[11] = h->s.wait;
    s[12] = LC.still; s[13] = h->full; s[14] = TN_HELD(&LC); s[15] = h->by_hand; s[16] = (float)(h->rev & 0xFFFFFu); s[17] = LC.picked; s[18] = LC.mute; s[19] = LC.b.bpm;
    s[20] = 0.0f;                        /* how many bars back CATCH HANDS has something: 0 nothing */
    for (n = 0, i = 0; i < HD_LOG && (uint32_t)i < h->log_n; i++) {
        const uint32_t ago = h->now - h->log[(h->log_n - 1u - (uint32_t)i) % HD_LOG].at;
        if (ago > HD_BARS * HD_PT) break;
        n = (int)ago / HD_PT + 1;
    }
    s[20] = (float)n;
    for (i = 0; i < 4; i++) { s[21 + i] = (float)tn_dial(&LC, i); s[25 + i] = LC.dial[i]; }
    for (i = 0; i < KL_N; i++) s[29 + i] = LC.b.lane[i].lit;
    for (i = 0; i < 4; i++) {            /* how far hands and loops have each of the four */
        s[35 + i] = 0.0f;
        for (k = 0; k < HD_OUTS; k++) if (h->out[k].used && h->out[k].lane == HD_BIG && h->out[k].f == i) s[35 + i] = 100.0f * h->out[k].now;
    }
    for (i = 0; i < 4; i++) s[40 + i] = LC.hand.big[i];   /* where the preset has them */
    s[44] = TN_LED(&LC); s[45] = (float)(h->seen / HD_PT); s[46] = LC.alone;   /* the sounds a caught loop has all of; the bars that can be caught; the one that is alone */
    for (s[47] = 0.0f, i = 0; i < HD_LOOPS; i++) s[47] += (float)(hd_caught(&LC, i) << i);   /* the loops that are catches */
    s[48] = (float)hd_waits(&LC); s[49] = (float)hd_tight(&LC);   /* a catch that waits for a loop to make way: HA_; there is little room left, however many loops are free */
    for (s = lp.st + HEAD, i = 0; i < HD_LOOPS; i++, s += LOOP) {
        const hd_loop *o = &h->s.loop[i];
        const int all = hd_period(&LC, i);
        const int parked = i == h->s.cur && hd_parked(&LC);   /* (an empty loop stands at its start) */
        const uint32_t been = parked ? 0u : step - h->play[i].begun;
        s[0] = o->kind; s[1] = o->bars; s[2] = o->speed; s[3] = o->mutate; s[4] = o->often; s[5] = o->rest;
        for (k = n = 0; k < HD_LAYERS; k++) n += h->s.layer[k].on && h->s.layer[k].loop == i;
        for (k = 0; k < HD_SIGNS; k++) n += h->s.sign[k].on == i + 1;
        s[6] = (float)n; s[7] = h->play[i].on; s[8] = h->play[i].fire; s[9] = (float)hd_sounds(&LC, i);
        s[10] = (2.0f * (float)(been % (uint32_t)(all / 2)) + (parked ? 0.0f : h->in)) / (float)all;   /* how far round, 0..1 */
        s[11] = (float)all; s[12] = (float)(been / (uint32_t)(all / 2) & 1023u); s[13] = h->s.slide[i];
        s[14] = 100.0f - h->s.nudge[i].less; s[15] = 100.0f - h->s.nudge[i].miss; s[16] = h->s.nudge[i].roll; s[17] = 1.0f - h->play[i].off;   /* and how much of it is there now */
    }
    hd_heard(&LC, LC.picked, &heard);
    for (i = 0; i < F_N; i++, s += DIAL) {
        int lo, hi;
        tn_ends_of(&LC, LC.picked, mine(), i, &lo, &hi);
        s[0] = (float)tn_field(mine(), i); s[1] = (float)lo; s[2] = (float)hi; s[3] = tn_field_live(&LC, i); s[4] = 0.0f;   /* and how far hands and loops have it, of its whole way */
        for (k = 0; k < HD_OUTS; k++) if (h->out[k].used && h->out[k].lane == LC.picked && h->out[k].f == i) s[4] = h->out[k].now;
        if (i <= F_DEPTH) {              /* a dial that one of them woke, as a hand does (Attack in a loop, and there is an envelope): it stands where it is heard */
            const float x = hd_off_by(mine(), &heard, i), d = x - s[4];
            if ((d < 0.0f ? -d : d) * (float)(hi - lo) > 1.0f && (d < 0.0f ? -d : d) > 0.02f) s[4] = x;
        }
    }
    for (i = 0; i < HD_LAYERS; i++) s[i] = h->is[i];
    return lp.st;
}
/* all the words about the sound in hand, a line each (words_at's, the host's). The worklet holds them against the ones it told the page last, and tells it when
 * they differ: what they depend on is nobody's to know, so nothing that changes them can be forgotten */
const char *OUT(pg_words)(void)
{
    static char all[8192];
    char *b = all;
    const char *s;
    int i;
    for (i = 0; (s = words_at(i)) != 0; i++) {
        while (*s && b < all + sizeof all - 2) *b++ = *s++;
        if (b < all + sizeof all - 2) *b++ = '\n';
    }
    *b = 0;
    return all;
}
/* a sound as it is heard, with what loops, presets in them and hands do to it: its fields, which sound it is, its pattern. The check that holds all of the page to it asks (pocket/tests/agrees.mjs) */
int32_t *OUT(pg_heard)(int lane)
{
    static int32_t is[F_N + 2];
    tn_sound own;
    int i;
    lane = lane < 0 ? 0 : lane >= KL_N ? KL_N - 1 : lane;
    hd_heard(&LC, lane, &own);
    for (i = 0; i < F_N; i++) is[i] = tn_field(&own, i);
    is[F_N] = own.cut; is[F_N + 1] = own.phrase;
    return is;
}
/* the rows of the open loop: its layers, 0 id lane f lock smooth rest amount shift asleep voice; its presses, 1 id layer from length which; its presets, 2 id lane part from playing; its holes, 3 and two bars a number */
int32_t *OUT(pg_rows)(void) { return lp.row; }
int OUT(pg_rows_n)(void)
{
    const hd_state *h = &LC.hands;
    int i, a, n, k = 0;
    int32_t *r = lp.row;
    for (i = 0; i < HD_LAYERS; i++) {
        const hd_layer *y = &h->s.layer[i];
        if (!y->on || y->loop != h->s.cur) continue;
        r[0] = 0; r[1] = i; r[2] = y->lane; r[3] = y->f; r[4] = y->lock; r[5] = y->smooth; r[6] = y->rest; r[7] = y->amount; r[8] = y->shift;
        r[9] = hd_target(&LC, i) < 0; r[10] = hd_target(&LC, i);
        r += ROW; k++;
    }
    for (i = 0; i < HD_TAPS; i++) {
        const hd_tap *q = &h->s.tap[i];
        if (!q->layer || h->s.layer[q->layer - 1].loop != h->s.cur || !hd_tap_at(&LC, i, &a, &n)) continue;
        r[0] = 1; r[1] = i; r[2] = q->layer - 1; r[3] = a; r[4] = n; r[5] = q->v;
        r += ROW; k++;
    }
    for (i = 0; i < HD_SIGNS; i++) {
        const hd_sign *q = &h->s.sign[i];
        if (q->on != h->s.cur + 1 || q->at >= HD_PT * h->s.loop[h->s.cur].bars) continue;
        r[0] = 2; r[1] = i; r[2] = q->lane; r[3] = q->part; r[4] = q->at; r[5] = h->by[q->lane][q->part] == i;
        r += ROW; k++;
    }
    r[0] = 3;
    for (i = 0; i < HD_BARS / 2; i++) r[1 + i] = (int32_t)(h->s.nudge[h->s.cur].hole[2 * i] | (uint32_t)h->s.nudge[h->s.cur].hole[2 * i + 1] << 16);
    return k + 1;
}
/* the same rows and what they are called as one number: another one, and the page has old ones. (A row falls asleep when its sound becomes another kind of voice, though nobody touched the loop) */
uint32_t OUT(pg_rows_is)(void)
{
    const int n = pg_rows_n();
    uint32_t is = 2166136261u;
    int i;
    const char *s;
    for (i = 0; i < n * ROW; i++) is = (is ^ (uint32_t)lp.row[i]) * 16777619u;
    for (i = 0; i < n; i++)
        if (lp.row[i * ROW] == 0 || lp.row[i * ROW] == 2)
            for (s = row_says(lp.row[i * ROW], lp.row[i * ROW + 1]); *s; s++) is = (is ^ (uint8_t)*s) * 16777619u;
    return is;
}
int8_t *OUT(pg_line)(int y)              /* a layer as it is written and edited, a number a point, -127..127 */
{
    int i;
    for (i = 0; i < LC.hands.s.loop[LC.hands.s.cur].bars * HD_PT; i++) lp.line[i] = (int8_t)(127.0f * hd_line_at(&LC, y, i));
    return lp.line;
}
#endif
