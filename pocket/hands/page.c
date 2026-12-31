/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT with the looper for the hands (sketches/tenement/hands.h), as a small wasm for worklet.js: the core alone, without the
 * FM-1's screens. The page asks through pg_*; what it draws from is in pg_state, pg_rows and pg_line. */
#include "core.h"

#define OUT(n) __attribute__((export_name(#n))) n
static sk_core c;
static float mem[SK_MEM_FLOATS], lr[2 * 128];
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
static const char *const FLABEL[F_N - K_PROPS] = { "ATTACK", "HOLD", "DECAY", "SUSTAIN", "RATE", "DEPTH", "SHAPE", "MOVES", "LEVEL", "START", "LOOP", "THIN", "NEAR", "LATE", "NAME", "STUCK", "HABIT", "ECHO", "ROOM" };
static const char *const RATE[TN_RATES] = { "1/16", "1/8", "3/16", "1 BEAT", "3/8", "HALF", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "26 BARS", "34 BARS", "40 BARS", "56 BARS" };
static const char *const SHAPE[SH_N] = { "SINE", "FALLS", "RISES", "STEPS", "WANDERS", "SQUARE", "FLOODS" };
static const tn_sound *mine(void) { static tn_sound now; tn_now(&c, c.picked, &now); return &now; }   /* where a hand goes on from */
static const tn_sound *seen;              /* a sound that is asked about instead: a preset in a loop */
static const tn_sound *heard(void) { static tn_sound now; if (seen) return seen; hd_heard(&c, c.picked, &now); return &now; }   /* and as it sounds, with what loops and hands do to it: what is said of it is about this one */
static const char *words_at(int i), *row_says(int preset, int i), *sound_says(const tn_sound *s, int lane, int what, int f, int v), *sound_is(int part, const tn_sound *s);
#define LOOPS_CORE c
/* HANDS has loops of your own only. The small ones GENERATIVE plays by itself (nudges.h) are TENEMENT's: here the room drifts as it did before them */
#define LOOPS_BACK (c.p[P_ROAM] &= TN_HERE | TN_ELSEWHERE)
#define LOOPS_KEPT (s->p[P_ROAM] &= ~TN_FROM_KEPT)      /* (so a set opened in TENEMENT has its loops pass in GENERATIVE, as one of its own does) */
#include "loops.h"

static const char *preset_of(int part, const tn_sound *s)   /* what a sound has for its voice (0), its envelope, its LFO, its pattern */
{
    const int i = part == SG_VOICE ? tn_preset_is(&c, s) : part == SG_ENV ? tn_env_is(s) : part == SG_LFO ? tn_lfo_is(s) : s->phrase;
    return i < 0 ? "BENT BY HAND" : part == SG_ENV ? TN_ENV[i].name : part == SG_LFO ? TN_LFO[i].name : part == SG_PHRASE ? K_PHRASE[i].name : i >= 200 ? TN_BEND[i - 200].name : K_CUT[i].name;
}
static int kinds(int k, int by) { do k = (k + by + KV_N) % KV_N; while ((c.picked == KL_FLOOR) != (k == KV_KICK) || tn_kind(k) != k); return k; }   /* the kick's place is for kicks, and only for them */
void OUT(pg_wheel)(int part, int by)     /* the next preset of the sound in hand; past the last of its kind of voice, the next kind */
{
    tn_sound s;
    uint8_t all[TN_MANY];
    int i, at, n;
    by = by < 0 ? -1 : 1;
    hd_named(&c, c.picked, 0, &s);
    if (part == SG_ENV || part == SG_LFO) {
        n = part == SG_ENV ? TN_ENVS : TN_LFOS;
        i = part == SG_ENV ? tn_env_is(&s) : tn_lfo_is(&s);
        tn_do(&c, part == SG_ENV ? O_ENV : O_LFO, i < 0 ? 0 : (i + by + n) % n, 0);
        return;
    }
    i = tn_preset_is(&c, &s);
    if (i < 0) i = s.cut;
    n = tn_presets(&c, K_CUT[s.cut].voice, all);
    for (at = 0; at < n - 1 && all[at] != i; at++) { }
    at += by;
    if (at < 0 || at >= n) {
        n = tn_presets(&c, kinds(tn_kind(K_CUT[s.cut].voice), by), all);
        at = by > 0 ? 0 : n - 1;
    }
    tn_do(&c, O_CUT, all[at], 0);
}

float *OUT(pg_init)(uint32_t seed) { sk_init(&c, seed, mem); c.p[P_ROAM] = TN_HERE; return lr; }
void OUT(pg_render)(uint32_t n) { sk_render(&c, lr, n > 128u ? 128u : n); }
void OUT(pg_do)(int what, int a, int b) { tn_do(&c, what, a, b); }
void OUT(pg_dial)(int p, int v) { tn_do(&c, O_DIAL, p, v); }
int OUT(pg_count)(int what)
{
    static const int16_t N[] = { sizeof lp.st / sizeof lp.st[0], HEAD, LOOP, HD_LOOPS, DIAL, F_N, HD_LAYERS, ROW, TN_SCENES, TN_TAKES, KL_N, K_PROPS, F_ATTACK, F_RATE, F_LEVEL, F_TO, O_STOP, O_STAY, O_TAKE, O_MUTE, HD_PT, HD_LOG, O_PICK };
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
    case 6: s = loop_layer(a); break;    /* what a layer moves */
    case 7: s = a < K_PROPS ? tn_prop(heard(), a)->label : FLABEL[within(a, K_PROPS, F_N - 1) - K_PROPS]; break;   /* a dial of the sound in hand */
    case 8:                              /* and that, at b */
        if (a < K_PROPS && (s = k_prop_name(K_CUT[heard()->cut].voice, a, b)) != 0) break;   /* (a place in a list has a name) */
        if (a < K_PROPS) { put_unit(t, b, tn_prop(heard(), a)->dec, tn_prop(heard(), a)->unit); return text; }
        switch (a) {
        case F_ATTACK: case F_HOLD: case F_FADE: put_unit(t, b, 0, "MS"); return text;
        case F_RATE: s = RATE[within(b, 0, TN_RATES - 1)]; break;
        case F_SHAPE: s = SHAPE[within(b, 0, SH_N - 1)]; break;
        case F_TO: s = tn_to_name(K_CUT[heard()->cut].voice, b); break;
        case F_HABIT: s = TN_HABIT[within(b, 0, TN_HABITS - 1)].name; break;
        case F_LOOP: if (!b) { s = "ITS OWN"; break; }   /* fall through */
        case F_TURN: put_s(put_n(t, b, 0), "/16"); return text;
        default: put_s(put_n(t, b, 0), "%"); return text;
        }
        break;
    case 9: { tn_sound own; hd_named(&c, c.picked, 1, &own); s = preset_of(a, &own); break; }   /* the preset of the sound in hand, a part of it */
    case 11: { const tn_wait *w = tn_waits_now(&c, c.picked, a);   /* a dial of the sound in hand that does nothing as things are: which other one it needs */
        if (w) put_s(put_s(t, w->less ? "NEEDS LESS " : "NEEDS MORE "), w->on >= TN_PLACE ? w->on == TN_PLACE + P_ECHO ? "SCENE ECHO" : "SCENE ROOM" : w->on < K_PROPS ? tn_prop(heard(), w->on)->label : FLABEL[w->on - K_PROPS]);
        return text; }
    case 10: s = sign_says(within(a, 0, HD_SIGNS - 1)); break;   /* and of one in a loop */
    default: break;
    }
    put_s(t, s ? s : "");
    return text;
}
static const char *words_at(int i)       /* loops.h's pg_words: the names of its presets, then three of each dial: its name, its value, what it waits for */
{
    const int f = i / 3 - 1;
    return i < 3 ? pg_text(9, i, 0) : f >= F_N ? 0 : i % 3 == 0 ? pg_text(7, f, 0) : i % 3 == 1 ? pg_text(8, f, tn_field(heard(), f)) : pg_text(11, f, 0);
}
static const char *row_says(int preset, int i) { return pg_text(preset ? 10 : 6, i, 0); }   /* and what a row of a loop is called */
static const char *sound_says(const tn_sound *s, int lane, int what, int f, int v) { const char *t; (void)lane; seen = s; t = pg_text(what ? 8 : 7, f, v); seen = 0; return t; }   /* a dial of any sound: its name, or its value at v */
static const char *sound_is(int part, const tn_sound *s) { return preset_of(part, s); }
