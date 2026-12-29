/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT with the looper for the hands (sketches/tenement/hands.h, built in by TN_HANDS), as a small wasm for worklet.js: the core alone, without the
 * FM-1's screens. The page asks through pg_*; what it draws from is in pg_state, pg_rows and pg_line. */
#include "core.h"

#define OUT(n) __attribute__((export_name(#n))) n
enum { HEAD = 40, LOOP = 14, DIAL = 5, ROW = 14 };   /* the numbers of all of it; of a loop; of a dial of the sound in hand; of a layer or a press */
static sk_core c;
static float mem[SK_MEM_FLOATS], lr[2 * 128], st[HEAD + HD_LOOPS * LOOP + F_N * DIAL + HD_LAYERS];
static int32_t row[(HD_LAYERS + HD_TAPS) * ROW];
static int8_t line[HD_BARS * HD_PT];
static char text[96];

static int within(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static char *put_s(char *b, const char *s) { while (*s) *b++ = *s++; *b = 0; return b; }
static char *put_n(char *b, int v, int dec)
{
    char t[12];
    int n = 0;
    if (v < 0) { *b++ = '-'; v = -v; }
    do { t[n++] = (char)('0' + v % 10); v /= 10; if (n == dec) t[n++] = '.'; } while (v || (dec && n <= dec + 1));
    while (n) *b++ = t[--n];
    *b = 0;
    return b;
}
static char *put_unit(char *b, int v, int dec, const char *unit)   /* (app.c's) */
{
    if (unit[0] == 'H' && v >= 1000 && !dec) return put_s(put_n(b, v / 100, 1), " KHZ");
    if (unit[0] == 'M' && unit[1] == 'S' && v >= 1000) return put_s(put_n(b, v / 100, 1), " S");
    if (unit[0] == 'S' && v > 0) *b++ = '+';
    b = put_n(b, v, dec);
    return unit[0] ? put_s(put_s(b, unit[0] == '%' ? "" : " "), unit) : b;
}
static const char *const LANE[KL_N + 2] = { "KICK", "LOW", "DUST", "VOICE", "METAL", "AIR", "ROOM", "KEYS" };
static const char *const FLABEL[F_N - K_PROPS] = { "ATTACK", "HOLD", "FADE", "LEFT", "RATE", "DEPTH", "SHAPE", "MOVES", "LEVEL", "START", "LOOP", "THIN", "NEAR", "LATE", "NAME", "STUCK", "HABIT" };
static const char *const KEYS[HG_N] = { "KICK KEYS", "STUTTER", "LID DOWN", "WASH", "BONES", "THROW" };
static const char *const RATE[TN_RATES] = { "1/16", "1/8", "3/16", "1 BEAT", "3/8", "HALF", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "26 BARS", "34 BARS", "40 BARS", "56 BARS" };
static const char *const SHAPE[SH_N] = { "SINE", "FALLS", "RISES", "STEPS", "WANDERS", "SQUARE", "FLOODS" };
static const tn_sound *mine(void) { return &c.hand.s[c.picked]; }
static int voice(int lane) { return K_CUT[tn_heard(&c, lane)->cut].voice; }

float *OUT(pg_init)(uint32_t seed) { sk_init(&c, seed, mem); return lr; }
void OUT(pg_render)(uint32_t n) { sk_render(&c, lr, n > 128u ? 128u : n); }
void OUT(pg_do)(int what, int a, int b) { tn_do(&c, what, a, b); }
void OUT(pg_dial)(int p, int v) { tn_do(&c, O_DIAL, p, v); }
void OUT(pg_touch)(int id, int lane, int f) { hd_touch(&c, id, lane, f); }
void OUT(pg_move)(int id, float v) { hd_move(&c, id, v); }
void OUT(pg_off)(int id) { hd_lift_off(&c, id); }
void OUT(pg_key)(int k, int down) { hd_key(&c, k, down); }
void OUT(pg_pick)(int l) { hd_pick(&c, l); }
void OUT(pg_fire)(int l) { hd_fire(&c, l); }
void OUT(pg_bars)(int n) { hd_bars(&c, n); }
void OUT(pg_wipe)(int y, int a, int b) { hd_wipe(&c, y, a, b); }
void OUT(pg_draw)(int y, int from, int to, float a, float b) { hd_draw(&c, y, from, to, a, b); }
int OUT(pg_tap_add)(int y, int a, int b, int v) { return hd_tap_add(&c, y, a, b, v); }
void OUT(pg_tap_off)(int t) { hd_tap_off(&c, t); }
void OUT(pg_edit)(int y, int what, int v) { hd_edit(&c, y, what, v); }
void OUT(pg_set)(int what, int v) { hd_set_to(&c, what, v); c.hands.rev++; }
int OUT(pg_copy)(void) { return hd_copy(&c); }
int OUT(pg_lift)(int y) { return hd_lift(&c, y); }
void OUT(pg_keep)(void) { hd_keep(&c); }
int OUT(pg_last)(void) { return hd_last(&c); }
int OUT(pg_grab)(int bars) { return hd_grab(&c, bars); }

/* what is kept: a scene's loops, as bytes. The page puts them back where pg_kept said they are, and says so */
uint8_t *OUT(pg_kept)(void) { return (uint8_t *)hd_kept(&c); }
int OUT(pg_kept_n)(void) { return (int)sizeof(hd_set); }
int OUT(pg_kept_at)(int what) { return what ? (int)__builtin_offsetof(hd_set, loop) : (int)__builtin_offsetof(hd_set, chain); }
int OUT(pg_back)(int all) { int ok = hd_back(&c, all); c.hands.rev++; return ok; }
int OUT(pg_scene)(void) { return c.hand.name / TN_TAKES; }
uint32_t OUT(pg_rev)(void) { return c.hands.rev; }

int OUT(pg_count)(int what)
{
    static const int16_t N[] = { sizeof st / sizeof st[0], HEAD, LOOP, HD_LOOPS, DIAL, F_N, HD_LAYERS, ROW, TN_SCENES, TN_TAKES, KL_N, K_PROPS, F_ATTACK, F_RATE, F_LEVEL, F_TO, O_STOP, O_STAY, O_TAKE, O_MUTE, HD_PT, HD_LOG, O_PICK };
    return what >= 0 && what < (int)(sizeof N / sizeof N[0]) ? N[what] : 0;
}
int OUT(pg_hue)(int s) { return TN_HUE[s][0] << 16 | TN_HUE[s][1] << 8 | TN_HUE[s][2]; }
const char *OUT(pg_text)(int kind, int a, int b)
{
    const char *s = "";
    char *t = text;
    t[0] = 0;
    switch (kind) {
    case 0: s = LANE[within(a, 0, KL_N + 1)]; break;
    case 1: s = TN_SCENE[within(a, 0, TN_SCENES - 1)]; break;
    case 2: s = tn_take_name(within(a, 0, TN_SCENES * TN_TAKES - 1)); break;
    case 3: s = TN_HOLD[within(a, 0, TN_HOLDS - 1)]; break;
    case 4: s = TN_HOLD_SAY[within(a, 0, TN_HOLDS - 1)]; break;
    case 5: { const tn_big *q = &TN_BIG[c.hand.name / TN_TAKES][a & 3]; s = b == 0 ? q->name : b == 1 ? q->lo : b == 2 ? q->hi : q->say; break; }
    case 6:                              /* what a layer moves */
        a = within(a, 0, HD_LAYERS - 1);
        { const hd_layer *y = &c.hands.s.layer[a];
          const int f = hd_target(&c, a);
          s = y->lane == HD_KEY ? KEYS[within(y->f, 0, HG_N - 1)] : y->lane == HD_BIG ? TN_BIG[c.hand.name / TN_TAKES][y->f & 3].name
            : y->f >= K_PROPS ? FLABEL[y->f - K_PROPS] : f >= 0 ? tn_prop_of(voice(y->lane), f)->label : tn_prop_of(y->voice, y->f)->label; }
        break;
    case 7: s = a < K_PROPS ? tn_prop(mine(), a)->label : FLABEL[within(a, K_PROPS, F_N - 1) - K_PROPS]; break;   /* a dial of the sound in hand */
    case 8:                              /* and that, at b */
        if (a < K_PROPS) { put_unit(t, b, tn_prop(mine(), a)->dec, tn_prop(mine(), a)->unit); return text; }
        switch (a) {
        case F_ATTACK: case F_HOLD: case F_FADE: put_unit(t, b, 0, "MS"); return text;
        case F_RATE: s = RATE[within(b, 0, TN_RATES - 1)]; break;
        case F_SHAPE: s = SHAPE[within(b, 0, SH_N - 1)]; break;
        case F_TO: s = tn_to_name(voice(c.picked), b); break;
        case F_HABIT: s = TN_HABIT[within(b, 0, TN_HABITS - 1)].name; break;
        case F_LOOP: if (!b) { s = "ITS OWN"; break; }   /* fall through */
        case F_TURN: put_s(put_n(t, b, 0), "/16"); return text;
        default: put_s(put_n(t, b, 0), "%"); return text;
        }
        break;
    default: break;
    }
    put_s(t, s ? s : "");
    return text;
}

float *OUT(pg_state)(void)
{
    const hd_state *h = &c.hands;
    const uint32_t step = c.b.step ? c.b.step - 1u : 0u;
    float *s = st;
    int i, k, n;
    s[0] = c.stopped; s[1] = (float)(step & 63u); s[2] = c.hand.name; s[3] = c.land < 0 ? -1.0f : (float)(c.land & 63);
    s[4] = h->s.main; s[5] = h->s.cur; s[6] = h->queue; s[7] = h->rec; s[8] = h->erase; s[9] = h->s.chain; s[10] = h->s.rounds; s[11] = h->s.wait;
    s[12] = c.still; s[13] = h->full; s[14] = TN_HELD(&c); s[15] = h->by_hand; s[16] = (float)(h->rev & 0xFFFFFu); s[17] = c.picked; s[18] = c.mute; s[19] = c.b.bpm;
    s[20] = 0.0f;                        /* how many bars back CATCH HANDS has something: 0 nothing */
    for (n = 0, i = 0; i < HD_LOG && (uint32_t)i < h->log_n; i++) {
        const uint32_t ago = h->now - h->log[(h->log_n - 1u - (uint32_t)i) % HD_LOG].at;
        if (ago > HD_BARS * HD_PT) break;
        n = (int)ago / HD_PT + 1;
    }
    s[20] = (float)n;
    for (i = 0; i < 4; i++) { s[21 + i] = c.p[i]; s[25 + i] = c.dial[i]; }
    for (i = 0; i < KL_N; i++) s[29 + i] = c.b.lane[i].lit;
    for (s = st + HEAD, i = 0; i < HD_LOOPS; i++, s += LOOP) {
        const hd_loop *o = &h->s.loop[i];
        const int all = hd_period(&c, i);
        const uint32_t been = step - h->play[i].begun;
        s[0] = o->kind; s[1] = o->bars; s[2] = o->speed; s[3] = o->mutate; s[4] = o->often; s[5] = o->rest;
        for (k = n = 0; k < HD_LAYERS; k++) n += h->s.layer[k].on && h->s.layer[k].loop == i;
        s[6] = (float)n; s[7] = h->play[i].on; s[8] = h->play[i].fire; s[9] = (float)hd_sounds(&c, i);
        s[10] = (2.0f * (float)(been % (uint32_t)(all / 2)) + h->in) / (float)all;   /* how far round, 0..1 */
        s[11] = (float)all; s[12] = (float)(been / (uint32_t)(all / 2) & 1023u); s[13] = 0.0f;
    }
    for (i = 0; i < F_N; i++, s += DIAL) {
        int lo, hi;
        tn_ends(mine(), i, &lo, &hi);
        s[0] = (float)tn_field(mine(), i); s[1] = (float)lo; s[2] = (float)hi; s[3] = tn_field_live(&c, i); s[4] = 0.0f;   /* and how far hands and loops have it, of its whole way */
        for (k = 0; k < HD_OUTS; k++) if (h->out[k].used && h->out[k].lane == c.picked && h->out[k].f == i) s[4] = h->out[k].now;
    }
    for (i = 0; i < HD_LAYERS; i++) s[i] = h->is[i];
    return st;
}
/* the rows of the open loop: its layers, 0 id lane f lock smooth rest amount shift asleep voice; then its presses, 1 id layer from length which */
int32_t *OUT(pg_rows)(void) { return row; }
int OUT(pg_rows_n)(void)
{
    const hd_state *h = &c.hands;
    int i, a, n, k = 0;
    int32_t *r = row;
    for (i = 0; i < HD_LAYERS; i++) {
        const hd_layer *y = &h->s.layer[i];
        if (!y->on || y->loop != h->s.cur) continue;
        r[0] = 0; r[1] = i; r[2] = y->lane; r[3] = y->f; r[4] = y->lock; r[5] = y->smooth; r[6] = y->rest; r[7] = y->amount; r[8] = y->shift;
        r[9] = hd_target(&c, i) < 0; r[10] = hd_target(&c, i);
        r += ROW; k++;
    }
    for (i = 0; i < HD_TAPS; i++) {
        const hd_tap *q = &h->s.tap[i];
        if (!q->layer || h->s.layer[q->layer - 1].loop != h->s.cur || !hd_tap_at(&c, i, &a, &n)) continue;
        r[0] = 1; r[1] = i; r[2] = q->layer - 1; r[3] = a; r[4] = n; r[5] = q->v;
        r += ROW; k++;
    }
    return k;
}
int8_t *OUT(pg_line)(int y)              /* a layer as it is written and edited, a number a point, -127..127 */
{
    int i;
    for (i = 0; i < c.hands.s.loop[c.hands.s.cur].bars * HD_PT; i++) line[i] = (int8_t)(127.0f * hd_line_at(&c, y, i));
    return line;
}
