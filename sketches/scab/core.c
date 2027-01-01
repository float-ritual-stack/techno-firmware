/* SPDX-License-Identifier: MPL-2.0 */
/* SCAB's sound core. See core.h. */
#include "core.h"

const char *const SK_KNOB[] = { "HEALS", "ITCH", "MURK", "ROOM" };
const float SK_DEF[] = { 0.57f, 0.43f, 0.5f, 0.5f };

#define NEED(p, not, use) (p) + 1, not, use
#define NONE 0, 0, 0
#define LOUD(n, say) { n, "DB", say, -300, 90, 0, 1, NONE }
const sk_par SK_PAR[SK_DEEP] = {
    { "heals", "", "HOW FAST LOOSE HITS GO BACK, ONE BY ONE", 0, SC_SPEEDS - 1, 4, 0, NONE },
    { "itch", "", "HOW OFTEN IT KNOCKS A FEW HITS LOOSE BY ITSELF", 0, SC_ITCHES - 1, 3, 0, NONE },
    { "murk", "%", "LEFT: CLEARER.  RIGHT: DARKER, DEEPER", 0, 100, 50, 0, NONE },
    { "room", "%", "LEFT: CLOSE AND DRY.  RIGHT: ONLY THE WALLS", 0, 100, 50, 0, NONE },
    { "knock", "HITS", "HOW MANY HITS ONE BIG KNOCK SHAKES LOOSE", 1, 24, 9, 0, NONE },
    { "sore", "%", "HOW WRONG A LOOSE HIT SOUNDS UNTIL IT IS BACK", 0, 100, 60, 0, NONE },
    { "stays", "BARS", "HOW LONG BEFORE IT HAS HAD ENOUGH OF A BAR.  0: IT STAYS", 0, 128, 28, 0, NONE },
    { "scars", "HITS", "HOW MANY HITS OF A BAR HEAL A LITTLE WRONG", 0, SC_SCARS, 2, 0, NONE },
    { "forgets", "BARS", "HOW OFTEN IT SWAPS ONE BAR IT KNOWS FOR A NEW ONE.  0: NEVER", 0, 256, 96, 0, NONE },
    { "swells", "%", "THE TONE AND THE ROOM COME AND GO OVER MANY BARS", 0, 100, 50, 0, NONE },
    { "slips", "", "MAY THE KICK BE KNOCKED LOOSE TOO?  NEVER ITS FIRST BEAT", 0, 1, 0, 0, NONE },
    { "wander", "%", "HOW FAR A LOOSE HIT IS THROWN", 0, 100, 40, 0, NONE },
    { "kick.tune", "HZ", "THE NOTE THE KICK LANDS ON", 280, 700, 375, 1, NONE },
    { "kick.knock", "%", "HOW HIGH IT FALLS FROM, AND ITS CLICK", 0, 100, 50, 0, NONE },
    { "kick.length", "MS", "HOW LONG THE KICK LASTS", 120, 1400, 430, 0, NONE },
    { "kick.rumble", "%", "THE KICK IN A LOW ROOM, UNDER ITSELF", 0, 150, 70, 0, NONE },
    { "bass.tone", "HZ", "HOW MUCH OF THE BASS COMES THROUGH", 60, 2400, 330, 0, NONE },
    { "bass.length", "%", "HOW LONG EACH BASS NOTE IS HELD", 15, 300, 100, 0, NONE },
    { "bass.body", "%", "THE GRAINY PART OVER THE LOW PART", 0, 200, 100, 0, NONE },
    { "bass.glide", "%", "HOW LAZILY IT SLIDES TO THE NEXT NOTE", 0, 100, 25, 0, NONE },
    { "snare.tone", "HZ", "HOW HIGH THE BACKBEAT SITS", 300, 5000, 1150, 0, NONE },
    { "snare.length", "MS", "HOW LONG IT LASTS BEFORE THE ROOM", 15, 500, 95, 0, NONE },
    { "snare.wet", "%", "LEFT: IN FRONT OF YOU.  RIGHT: ONLY ITS ECHO OFF THE TILES", 0, 100, 70, 0, NONE },
    { "snare.thud", "%", "FROM CLOTH TO A DULL DRUM", 0, 100, 35, 0, NONE },
    { "hat.tone", "HZ", "HOW HIGH THE HATS SIT", 700, 8000, 2700, 0, NONE },
    { "hat.length", "MS", "HOW LONG A HAT LASTS BEFORE THE ROOM", 8, 400, 60, 0, NONE },
    { "hat.wet", "%", "LEFT: IN YOUR EAR.  RIGHT: ONLY THE WALLS", 0, 100, 60, 0, NONE },
    { "hat.vary", "%", "HOW DIFFERENT EACH HAT IS FROM THE LAST", 0, 200, 100, 0, NONE },
    { "bell.tune", "ST", "THE DULL BELL, HIGHER OR LOWER", -12, 24, 0, 0, NONE },
    { "bell.length", "MS", "HOW LONG THE BELL RINGS", 30, 3000, 260, 0, NONE },
    { "bell.echo", "%", "HOW MUCH OF IT COMES BACK", 0, 150, 70, 0, NONE },
    { "bell.metal", "%", "FROM WOOD TO TIN", 0, 200, 45, 0, NONE },
    { "size", "%", "LEFT: A TOILET STALL.  RIGHT: AN EMPTY POOL", 40, 200, 95, 0, NONE },
    { "ring", "MS", "HOW LONG THE TILES RING ON", 150, 12000, 1100, 0, NONE },
    { "duck", "%", "HOW HARD THE KICK PUSHES THE REST DOWN", 0, 100, 75, 0, NONE },
    { "again", "%", "HOW MANY TIMES THE ECHO COMES BACK", 0, 90, 48, 0, NEED(T_CECHO, 0, 70) },
    LOUD("kick.level", "HOW LOUD THE KICK IS"), LOUD("bass.level", "HOW LOUD THE BASS IS"), LOUD("snare.level", "HOW LOUD THE BACKBEAT IS"),
    LOUD("hat.level", "HOW LOUD THE HATS ARE"), LOUD("bell.level", "HOW LOUD THE BELL IS"), LOUD("hum.level", "HOW LOUD THE HUM UNDER IT ALL IS"),
    { "tempo", "BPM", "HOW FAST", 66, 160, 118, 0, NONE },
    { "swing", "%", "50 IS STRAIGHT.  MORE: EVERY SECOND 16TH COMES LATER", 50, 70, 56, 0, NONE },
    { "key", "ST", "EVERYTHING BUT THE KICK, HIGHER OR LOWER", -7, 7, 0, 0, NONE },
    { "at.once", "", "HOW MANY PLAY OVER THE KICK.  5: ALL, AS IT USED TO BE", 1, 5, 3, 0, NONE },
};
const uint16_t SC_HEAL16[SC_SPEEDS] = { 0, 64, 32, 16, 8, 4, 2, 1 };
const uint8_t SC_ITCHBARS[SC_ITCHES] = { 0, 64, 32, 16, 8, 4, 2, 1 };

/* the bars it can learn. X loud, x, o soft. The notes go to the bass's hits in turn */
const sc_def SC_POOL[SC_POOLN] = {
    { "LIMP",    { "X...x...x...x...", "..x...x....x..x.", "....x.......x...", "x.o.x..ox.o.x..o", ".......x......o." }, { 0, 0, 3, 0 }, { 0, 0, 0, 0 } },
    { "WADE",    { "X...x...x...x...", "x..x......x.....", "....x.......x..o", "..x...x...x...x.", "...........x...." }, { 0, 0, -2 }, { -5, 20, -2, 0 } },
    { "KNUCKLE", { "X...x...x...x..o", "...x..x...x..x..", "....x..o....x...", "o.x.o.x.o.x.o.xo", "......x..x......" }, { 0, 3, 0, 5 }, { 4, -20, 1, 0 } },
    { "DRAIN",   { "X...x...x...x...", "..x..x........x.", "............x...", "..x.o...o.x...x.", "....x.......x..." }, { 0, -4, 0 }, { -6, 35, -3, -4 } },
    { "GRAVEL",  { "X...x...x...x...", ".x.x...x.x.x...x", "....x.......x...", "x.xox.xox.xox.xo", "..............x." }, { 0, 0, 0, 3, 0, -2 }, { 3, -10, -1, 0 } },
    { "HUSK",    { "X...x...x...x...", "......x.........", "....x..o....x...", "..x...x..ox...x.", "x.....o...x....." }, { 0 }, { -3, 30, 2, 5 } },
    { "MOLAR",   { "X...x...x.o.x...", "x.....x.....x.x.", "....x.......x...", "....x.o.....x.o.", "..x..x....x....." }, { 0, 0, 3, 5 }, { 2, 0, -2, 0 } },
    { "SOOT",    { "X...x...x...x...", ".......x.......x", "....x.........x.", "xoxoxoxoxoxoxoxo", "................" }, { 0, -2 }, { -7, 10, -4, -2 } },
    { "GULLY",   { "X...x...x...x...", "..xx..x...xx..x.", "....x.......x...", "..x...x...x.o.x.", ".x.............." }, { 0, 0, 0, 0, 0, 3 }, { 1, 5, 0, 0 } },
    { "CELLAR",  { "X...x...x...x...", "x.........x..x..", "....x.......x...", "...x..x..x..x..x", "........x......." }, { 0, 0, -5 }, { -4, 25, -1, -5 } },
    { "MARROW",  { "X...x...x..ox...", "..x..x..x..x..x.", "....x.......x...", "x...x...x...x.o.", "...o.......x...." }, { 0, 0, 3, 0, 5 }, { 5, -15, 0, 0 } },
    { "SILT",    { "X...x...x...x...", "..x.......x.....", "....o.......x...", "......x.......x.", ".....x.......x.." }, { 0, 3 }, { -5, 40, -3, 3 } },
    { "RUST",    { "X...x...x...x...", "...x...x...x...x", "....x.......x.o.", "..x.o.x...x.o.x.", "x..x..x........." }, { 0, 0, 0, -2 }, { 2, 10, 1, 0 } },
    { "GAUZE",   { "X...x...x...x...", "x......x..x.....", "....x.......x...", "o...x...o...x..o", "..x.......o....." }, { 0, 7, 3 }, { -2, 45, 0, 0 } },
};
#define FIRST { 0, 1, 2, 3 }

#define V(p) ((float)c->v[p])
#define PC(p) (0.01f * (float)c->v[p])

/* ---------------------------------------------------------------- memory --- */
static const float WEIGHT[SC_LANES] = { 1.0f, 1.5f, 1.5f, 0.8f, 1.0f };

static void bar_copy(sc_bar *a, const sc_bar *b)
{
    int l, s;
    for (s = 0; s < 16; s++) {
        for (l = 0; l < SC_LANES; l++)
            a->v[l][s] = b->v[l][s];
        a->note[s] = b->note[s];
    }
    for (s = 0; s < 4; s++)
        a->tint[s] = b->tint[s];
    a->from = b->from;
}
static void bar_from(sc_bar *b, int k)
{
    const sc_def *d = &SC_POOL[k];
    int l, s, n = 0, nn = 8;
    for (l = 0; l < SC_LANES; l++)
        for (s = 0; s < 16; s++) {
            char q = d->grid[l][s];
            b->v[l][s] = q == 'X' ? 3u : q == 'x' ? 2u : q == 'o' ? 1u : 0u;
        }
    while (nn > 1 && !d->note[nn - 1])   /* (a table's zeroes at the end are no notes) */
        nn--;
    for (s = 0; s < 16; s++)
        b->note[s] = b->v[L_BASS][s] ? d->note[n++ % nn] : 0;
    for (s = 0; s < 4; s++)
        b->tint[s] = d->tint[s];
    b->from = (int8_t)k;
}
static int scale(int i) { static const int8_t S[6] = { 0, 3, 5, 7, -2, -5 }; return S[i % 6]; }

static void scar_on(sc_bar *b, const sc_scar *z)
{
    uint8_t *v = b->v[z->lane], was = v[z->at];
    if (!was)
        return;
    if (z->kind == 0)
        v[z->at] = was == 1u ? 2u : 1u;
    else if (z->kind == 1 && !v[z->to]) {
        v[z->to] = was;
        v[z->at] = 0;
        if (z->lane == L_BASS)
            b->note[z->to] = b->note[z->at];
    } else if (z->kind == 2 && !v[z->to]) {
        v[z->to] = 1u;
        if (z->lane == L_BASS)
            b->note[z->to] = b->note[z->at];
    } else if (z->kind == 3 && z->lane == L_BASS)
        b->note[z->at] = (int8_t)scale(z->to);
}
static void rebuild(sk_core *c, int m)   /* as it was taught, and its scars over that */
{
    int i, n = c->v[T_SCARS] < c->scars[m] ? c->v[T_SCARS] : c->scars[m];
    bar_copy(&c->mem[m], &c->base[m]);
    for (i = 0; i < n; i++)              /* the newest first: one that finds its place taken is not seen */
        scar_on(&c->mem[m], &c->scar[m][(c->scar_at[m] + SC_SCARS - 1 - i) % SC_SCARS]);
}
static void event(sk_core *c, int ev, int lane, int from, int to)
{
    c->ev = (uint8_t)ev;
    c->ev_lane = (uint8_t)lane;
    c->ev_from = (uint8_t)from;
    c->ev_to = (uint8_t)to;
    c->ev_n++;
}
static void new_scar(sk_core *c, int m)
{
    sc_scar *z = &c->scar[m][c->scar_at[m]];
    int i, l = 0, s = 0, t;
    if (!c->v[T_SCARS])
        return;
    for (i = 0; i < 40; i++) {           /* not the kick, nor the backbeat's two */
        t = (int)(p_rnd(&c->dice) >> 28);
        l = 1 + (int)(p_rndf(&c->dice) * 3.999f);
        s = t;
        if (c->base[m].v[l][s] && l != L_SNARE)
            break;
    }
    if (i == 40)
        return;
    z->lane = (uint8_t)l;
    z->at = (uint8_t)s;
    z->kind = (uint8_t)(p_rndf(&c->dice) * (l == L_BASS ? 3.999f : 2.999f));
    z->to = z->kind == 3 ? (uint8_t)(p_rndf(&c->dice) * 5.99f) : (uint8_t)((s + (p_chance(&c->dice, 0.5f) ? 1 : 15)) & 15);
    c->scar_at[m] = (uint8_t)((c->scar_at[m] + 1) % SC_SCARS);
    if (c->scars[m] < SC_SCARS)
        c->scars[m]++;
    rebuild(c, m);                       /* (it is in that bar now: so the bar is one hit off again, and that hit moves to where the scar has it) */
    event(c, EV_SCAR, l, s, z->to);
}

/* how much what plays is like each bar, and the pull that makes of them */
static void weigh(sk_core *c)
{
    float top = -9.0f, sum = 0.0f, w = 0.0f;
    int m, l, s;
    for (l = 1; l < SC_LANES; l++)
        w += 16.0f * WEIGHT[l];
    for (m = 0; m < SC_MEM; m++) {
        float k = 0.0f;
        for (l = 1; l < SC_LANES; l++)
            for (s = 0; s < 16; s++)
                k += !c->now.v[l][s] == !c->mem[m].v[l][s] ? WEIGHT[l] : -WEIGHT[l];
        c->like[m] = k / w;
        top = c->like[m] > top ? c->like[m] : top;
    }
    for (m = 0; m < SC_MEM; m++)
        sum += c->mix[m] = p_exp2(p_clamp(14.0f * (c->like[m] - top), -30.0f, 0.0f));
    for (m = 0; m < SC_MEM; m++)
        c->mix[m] /= sum;
}
static float weary(float t) { return 0.6f * t * t; }
static int likeliest(const sk_core *c, int but)
{
    int m, best = -1;
    float x, top = -99.0f;
    for (m = 0; m < SC_MEM; m++) {
        x = c->like[m] - weary(c->tired[m]) + (m == c->to ? 0.01f : 0.0f);
        if (m != but && x > top)
            top = x, best = m;
    }
    return best;
}
static float had_enough(const sk_core *c, int m, float t, float o)   /* over 0: another bar pulls harder. t: how tired of m; o: how far the others have rested since */
{
    float best = -9.0f, x;
    int i;
    for (i = 0; i < SC_MEM; i++)
        if (i != m) {
            x = c->tired[i] - o;
            x = c->like[i] - weary(x > 0.0f ? x : 0.0f);
            best = x > best ? x : best;
        }
    return best - (c->like[m] - weary(t));
}
int sc_next(const sk_core *c, int *bars)
{
    float per;
    int n, i, best = -1;
    float x, top = -9.0f;
    *bars = 0;
    if (c->at < 0 || !c->v[T_STAYS] || c->keep || c->stopped || !c->v[T_HEALS])
        return -1;
    per = 1.0f / V(T_STAYS);
    for (n = 0; n < 200; n++)
        if (had_enough(c, c->at, c->tired[c->at] + per * (float)n, 0.4f * per * (float)n) > 0.0f)
            break;
    if (n == 200)
        return -1;
    for (i = 0; i < SC_MEM; i++)
        if (i != c->at) {
            x = c->tired[i] - 0.4f * per * (float)n;
            x = c->like[i] - weary(x > 0.0f ? x : 0.0f);
            if (x > top)
                top = x, best = i;
        }
    *bars = n;
    return best;
}

static int near16(int a, int b) { int d = a > b ? a - b : b - a; return d > 8 ? 16 - d : d; }
int sc_plan(const sk_core *c, int m, sc_op *op, int max)
{
    const sc_bar *t = &c->mem[m];
    int l, s, k, n = 0;
    for (l = 0; l < SC_LANES; l++) {
        uint32_t extra = 0, gone = 0;
        for (s = 0; s < 16; s++) {
            if (c->now.v[l][s] && !t->v[l][s]) extra |= 1u << s;
            if (!c->now.v[l][s] && t->v[l][s]) gone |= 1u << s;
        }
        while (extra && gone && n < max) {   /* the nearest pair first */
            int a = 0, b = 0, best = 99;
            for (s = 0; s < 16; s++)
                for (k = 0; k < 16; k++)
                    if (extra >> s & 1u && gone >> k & 1u && near16(s, k) < best)
                        best = near16(s, k), a = s, b = k;
            extra &= ~(1u << a);
            gone &= ~(1u << b);
            op[n].lane = (uint8_t)l; op[n].from = (uint8_t)a; op[n].to = (uint8_t)b; op[n].kind = 0; op[n++].pull = 0.0f;
        }
        for (s = 0; s < 16 && n < max; s++) {
            if (!(extra >> s & 1u) && !(gone >> s & 1u) && !(c->now.v[l][s] && t->v[l][s] && (c->now.v[l][s] != t->v[l][s] || (l == L_BASS && c->now.note[s] != t->note[s]))))
                continue;
            op[n].lane = (uint8_t)l; op[n].from = op[n].to = (uint8_t)s;
            op[n].kind = extra >> s & 1u ? 2u : gone >> s & 1u ? 1u : 3u;
            op[n++].pull = 0.0f;
        }
    }
    return n;
}
#define OPS 80
static float field(const sk_core *c, int l, int s)   /* the four bars' pull on a cell, -1..1 */
{
    float h = 0.0f;
    int m;
    for (m = 0; m < SC_MEM; m++)
        h += (m == c->to ? 0.5f * c->mix[m] + 0.5f : 0.5f * c->mix[m]) * (c->mem[m].v[l][s] ? 1.0f : -1.0f);
    return h;
}

static void settle(sk_core *c)           /* a loose hit that fell where another belongs is home too */
{
    int l, s;
    for (l = 0; l < SC_LANES; l++)
        for (s = 0; s < 16; s++)
            c->sore[l][s] = 0.0f;
}

static void arrive(sk_core *c)
{
    int m = c->to;
    settle(c);
    c->at = (int8_t)m;
    c->tired[m] = c->itched ? c->tired[m] : 0.0f;   /* (a scratch does not rest it) */
    c->heal_in = 0;
    if (c->knocks)
        new_scar(c, m);
    c->knocks = 0;
    c->itched = 0;
    if (c->ev != EV_SCAR)
        event(c, EV_HOME, 0, 0, m);
}

static void heal_one(sk_core *c)         /* the hit that is pulled hardest goes where it belongs */
{
    sc_op op[OPS];
    const sc_bar *t = &c->mem[c->to];
    int i, best = 0, n = sc_plan(c, c->to, op, OPS), l, a, b;
    c->left = n;
    if (!n) {
        settle(c);
        if (c->at < 0)
            arrive(c);
        return;
    }
    for (i = 0; i < n; i++) {
        float x = 0.0f;
        l = op[i].lane;
        if (op[i].kind == 0 || op[i].kind == 2) x -= field(c, l, op[i].from);
        if (op[i].kind < 2) x += field(c, l, op[i].to);
        x = WEIGHT[l] * x + 0.9f * c->sore[l][op[i].from] + 0.3f * p_rndf(&c->dice) - (op[i].kind == 3 ? 1.0f : 0.0f);
        op[i].pull = x;
        if (x > op[best].pull)
            best = i;
    }
    l = op[best].lane, a = op[best].from, b = op[best].to;
    if (op[best].kind != 1 && a != b)
        c->now.v[l][a] = 0;
    if (op[best].kind == 2)
        c->now.v[l][a] = 0;
    else {
        c->now.v[l][b] = t->v[l][b];
        if (l == L_BASS)
            c->now.note[b] = t->note[b];
        c->fresh[l][b] = 1;
    }
    c->sore[l][a] = c->sore[l][b] = 0.0f;
    event(c, EV_HEALED, l, a, b);
    weigh(c);
    if (--c->left == 0) {
        settle(c);
        if (c->at < 0)
            arrive(c);
    }
}

static void adrift(sk_core *c, int by_hand)   /* something was knocked: where does it go now? */
{
    sc_op op[OPS];
    int was = c->at >= 0 ? c->at : c->to;
    weigh(c);
    c->to = (int8_t)likeliest(c, -1);
    if (c->to != was)
        event(c, EV_LEAVES, 0, was, c->to);
    c->left = sc_plan(c, c->to, op, OPS);
    c->at = c->left ? -1 : c->to;
    if (by_hand)
        c->itched = 0;
    c->knocks++;
}

static int loosen(sk_core *c, int l, int s)   /* one hit, thrown somewhere else in its lane */
{
    int far = 1 + (int)(p_rndf(&c->dice) * (0.99f + 0.07f * V(T_WANDER))), i, d, t = -1;
    uint8_t v = c->now.v[l][s];
    if (!v || (l == L_KICK && (!c->v[T_SLIPS] || !s)))
        return 0;
    d = p_chance(&c->dice, 0.5f) ? 1 : 15;
    for (i = 0; i < 16; i++) {           /* the first empty place from there on */
        t = (s + d * (far + i)) & 15;
        if (!c->now.v[l][t] && t != s)
            break;
    }
    if (i == 16 || c->now.v[l][t])
        return 0;
    c->now.v[l][s] = 0;
    c->sore[l][s] = 0.0f;
    c->now.v[l][t] = v;
    c->sore[l][t] = 1.0f;
    if (l == L_BASS)
        c->now.note[t] = (int8_t)(c->now.note[s] + (p_chance(&c->dice, 0.4f) ? scale((int)(p_rndf(&c->dice) * 5.99f)) - c->now.note[s] : 0));
    event(c, EV_KNOCK, l, s, t);
    return 1;
}
static void knock(sk_core *c, int n, int by_hand)
{
    int i, l, s, k, tries;
    for (i = 0; i < n; i++) {
        for (tries = 0; tries < 60; tries++) {
            l = (int)(p_rndf(&c->dice) * 4.999f);
            s = (int)(p_rnd(&c->dice) >> 28);
            if (c->rest.g[l] <= 0.0f && tries < 40)
                continue;                /* one that sits out is not where it itches */
            if (c->now.v[l][s] && (c->sore[l][s] < 0.5f || tries > 40) && loosen(c, l, s))
                break;
        }
    }
    k = SC_HEAL16[c->v[T_HEALS]];
    c->heal_in = k < 8 ? 8 : k;          /* the mess is heard once before it mends */
    adrift(c, by_hand);
}

/* ------------------------------------------------------------------ dials --- */
static void walls(sk_core *c, float swell)
{
    float size = PC(T_SIZE), room = 0.01f * (V(T_ROOM) - 50.0f) + 0.006f * c->tint[1] + swell;
    k_tile_set(&c->tile, 30.0f + 40.0f * p_clamp(room + 0.5f, 0.0f, 1.5f), p_clamp(V(T_RING) * p_exp2(1.2f * room), 100.0f, 20000.0f) * p_sqrt(size), size,
               p_clamp(2500.0f * p_exp2(-0.030f * (V(T_MURK) - 50.0f)), 500.0f, 11000.0f), 0.2f, 0.4f);
}
static void hear(sk_core *c)             /* the dials that stand still between bars */
{
    float knock = PC(T_KKNOCK);
    kx_vals *k = &c->kv;                 /* THUMP's SIMMER, which lf1m left it on; KNOCK at 50 is that kick */
    k->rest = 0.1f * V(T_KTUNE);
    k->top = k->rest * k_semis(7.0f + 25.0f * knock);
    k->drop = 74.0f; k->bend = 0.4f;
    k->click = 100.0f * knock; k->click_at = 1200.0f + 1200.0f * knock; k->click_ms = 3.0f; k->glue = 0.6f;
    k->square = k->fold = k->growl = k->skin = 0.0f;
    k->drive = 3.0f; k->dark = 2600.0f; k->shut = 0.2f; k->noise = 0.1f;
    k->hold = 40.0f; k->length = V(T_KLENGTH); k->shape = 0.0f; k->drift = 0.04f;
    c->rv[KU_FROM] = 100.0f; c->rv[KU_TONE] = 110.0f; c->rv[KU_WIDTH] = 14.0f; c->rv[KU_GRIT] = 40.0f;
    c->rv[KU_BACK] = 170.0f; c->rv[KU_DUCK] = 82.0f; c->rv[KU_FLOOR] = 34.0f; c->rv[KU_LENGTH] = 100.0f;
    c->bv[KB_TUNE] = 12.0f; c->bv[KB_LENGTH] = 80.0f; c->bv[KB_DRIVE] = 20.0f;
    c->bv[KB_CORNER] = 30.0f; c->bv[KB_SLIDE] = 4.0f * V(T_BGLIDE); c->bv[KB_SOFT] = 4.0f; c->bv[KB_BREATHE] = 0.0f;
    c->mv[KM_TUNE] = 24.0f; c->mv[KM_LEAN] = 14.0f; c->mv[KM_LENGTH] = p_clamp(3.4f * V(T_BLENGTH), 40.0f, 1400.0f);
    c->mv[KM_RESO] = 16.0f; c->mv[KM_DRIVE] = 16.0f; c->mv[KM_APART] = 9.0f;
    c->cv[KP_TUNE] = 24.0f + V(T_CTUNE); c->cv[KP_LENGTH] = V(T_CLENGTH); c->cv[KP_METAL] = V(T_CMETAL); c->cv[KP_RATIO] = 141.0f;
    c->cv[KP_SKIN] = 25.0f; c->cv[KP_SOFT] = 12.0f; c->cv[KP_WIDE] = 45.0f;
    c->uv[KH_TUNE] = 12.0f; c->uv[KH_FIFTH] = 30.0f; c->uv[KH_OCTAVE] = 22.0f; c->uv[KH_BEAT] = 3.0f; c->uv[KH_DRIVE] = 14.0f;
    c->uv[KH_SWELL] = 2500.0f; c->uv[KH_FADE] = 2500.0f; c->uv[KH_LENGTH] = 100.0f;
    c->len = P_SR * 15.0f / V(T_TEMPO);
    c->e_n = (uint32_t)p_clamp(0.5f * 3.0f * c->len, 64.0f, (float)(SC_ECHO - 2u));
    c->e_fb = PC(T_AGAIN);
    c->e_c = p_op_coef(p_clamp(3200.0f * p_exp2(-0.026f * (V(T_MURK) - 50.0f)), 300.0f, 14000.0f));
}

static int lane_of(int p)                /* whose dial it is: a lane, 5 the hum, 0 the kick's or everyone's */
{
    if (p >= T_LKICK && p <= T_LHUM)
        return p - T_LKICK;
    return p < T_BTONE || p >= T_SIZE ? 0 : p < T_STONE ? L_BASS : p < T_HTONE ? L_SNARE : p < T_CTUNE ? L_HAT : L_BELL;
}
static void set_dial(sk_core *c, int p, int v)
{
    const sk_par *q = &SK_PAR[p];
    int m;
    v = v < q->lo ? q->lo : v > q->hi ? q->hi : v;
    if (c->v[p] == v)
        return;
    c->v[p] = (int16_t)v;
    if (p == T_SCARS) {
        for (m = 0; m < SC_MEM; m++)
            rebuild(c, m);
        weigh(c);
    }
    if (p == T_HEALS)
        c->heal_in = SC_HEAL16[v];
    hear(c);
}
void sk_deep(sk_core *c, int p, int v) { set_dial(c, p, v); }
void sk_set(sk_core *c, int k, float v)
{
    const sk_par *q = &SK_PAR[k];
    set_dial(c, k, q->lo + (int)(p_clamp(v, 0.0f, 1.0f) * (float)(q->hi - q->lo) + 0.5f));
}
int sk_step(const sk_core *c) { return c->stopped ? -1 : (int)((c->step - 1u) & 15u); }

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    static const uint8_t F[SC_MEM] = FIRST;
    int i;
    sk_zero(c, sizeof *c);
    p_rng_seed(&c->dice, seed * 2654435761u + 7u);
    for (i = 0; i < SK_DEEP; i++)
        c->v[i] = SK_PAR[i].def;
    for (i = 0; i < SC_MEM; i++) {
        bar_from(&c->base[i], F[i]);
        rebuild(c, i);
    }
    bar_copy(&c->now, &c->mem[0]);
    c->pool_next = SC_MEM;
    for (i = 0; i < SC_LANES; i++)
        c->wait[i] = -1;
    c->k.nz = c->rum.nz = seed;
    for (i = 0; i < 4; i++)
        c->h[i].nz = seed + 71u * (uint32_t)i + 5u;
    k_lowroom_init(&c->low, mem);
    k_tile_init(&c->tile, mem + KR_LOW_FLOATS);
    c->echo = mem + KR_LOW_FLOATS + KB_TILE_FLOATS;
    c->at_n = K_TICK;
    k_rest_init(&c->rest, 6, L_BASS, 1u << L_BASS | 1u << L_HAT, seed);
    weigh(c);
    hear(c);
    walls(c, 0.0f);
    for (i = 0; i < 6; i++)
        c->g[i] = k_gain(0.1f * V(T_LKICK + i));
    for (i = 0; i < 6; i++)
        c->g[i] *= c->rest.g[i];
    c->g[6] = 1.0f;
}

const char *sc_name(const sk_core *c, int m) { int k = c->base[m].from; return k < 0 ? "YOURS" : SC_POOL[k].name; }

static void taught(sk_core *c, int m)
{
    c->scars[m] = c->scar_at[m] = 0;
    c->tired[m] = 0.0f;
    rebuild(c, m);
    weigh(c);
}
void sc_restore(sk_core *c, int m, const sc_bar *b)
{
    bar_copy(&c->base[m], b);
    taught(c, m);
    adrift(c, 1);
    c->knocks = 0;
}

void sc_do(sk_core *c, sk_cmd what, int a, int b)
{
    int l, s, i, n;
    switch (what) {
    case SC_KNOCK: knock(c, a, 1); break;
    case SC_POKE:                        /* what is in this column goes somewhere else; with nothing there, the nearest hit comes */
        if (b > 0)
            k_rest_touch(&c->rest, b);   /* a finger on one sound: it is heard */
        for (n = 0, l = 1 - (c->v[T_SLIPS] ? 1 : 0); l < SC_LANES; l++)
            if (b < 0 || b == l)
                n += loosen(c, l, a & 15);
        if (!n && b)
            for (i = 1, l = b > 0 ? b : 1 + (int)(p_rndf(&c->dice) * 3.999f); i < 9 && !n; i++)
                for (s = -1; s < 2 && !n; s += 2) {
                    int t = (a + s * i) & 15;
                    if (c->now.v[l][t] && !c->now.v[l][a & 15]) {
                        c->now.v[l][a & 15] = c->now.v[l][t];
                        c->now.v[l][t] = 0;
                        c->sore[l][t] = 0.0f;
                        c->sore[l][a & 15] = 1.0f;
                        c->now.note[a & 15] = l == L_BASS ? c->now.note[t] : c->now.note[a & 15];
                        event(c, EV_KNOCK, l, t, a & 15);
                        n = 1;
                    }
                }
        if (n) {
            i = SC_HEAL16[c->v[T_HEALS]];
            c->heal_in = i < 8 ? 8 : i;
            adrift(c, 1);
        }
        break;
    case SC_HEAL: while (a-- > 0) heal_one(c); break;
    case SC_HEAL_ALL: for (i = 0; i < 2 * OPS && (c->left || c->at < 0); i++) { heal_one(c); if (c->at >= 0 && c->ev != EV_HEALED) break; } break;
    case SC_ON:
    case SC_PULL:
        n = what == SC_PULL ? a & 3 : likeliest(c, c->at >= 0 ? c->at : c->to);
        c->tired[n] = 0.0f;
        c->keep = 0;
        if (c->at >= 0 && c->at != n)
            c->tired[c->at] = 1.0f;
        if (c->at != n) {
            sc_op op[OPS];
            event(c, EV_LEAVES, 0, c->at < 0 ? c->to : c->at, n);
            c->to = (int8_t)n;
            c->at = -1;
            c->itched = 0;
            c->knocks = 0;
            c->heal_in = 1;
            c->left = sc_plan(c, n, op, OPS);
        }
        break;
    case SC_TEACH:
        bar_copy(&c->base[a & 3], &c->now);
        for (i = 0; i < 4; i++)
            c->base[a & 3].tint[i] = (int8_t)c->tint[i];
        c->base[a & 3].from = -1;
        taught(c, a & 3);
        settle(c);
        c->at = c->to = (int8_t)(a & 3);
        c->left = 0;
        c->knocks = 0;
        event(c, EV_LEARNED, 0, 0, a & 3);
        break;
    case SC_CELL:
        if (a)
            k_rest_touch(&c->rest, a);
        i = c->now.v[a][b & 15];
        c->now.v[a][b & 15] = (uint8_t)(i == 0 ? 2 : i == 2 ? 3 : i == 3 ? 1 : 0);
        c->sore[a][b & 15] = 0.0f;
        adrift(c, 1);
        c->knocks = 0;
        break;
    case SC_WAIT: c->waiting = (uint8_t)a; break;
    case SC_KEEP: c->keep = (uint8_t)a; break;
    case SC_MUTE:
        for (i = 1; i < SC_LANES; i++)
            if (c->mute >> i & 1u && !(a >> i & 1))
                k_rest_touch(&c->rest, i);
        c->mute = (uint8_t)a;
        break;
    case SC_SET: set_dial(c, a, b);      /* and, as with HAND: */
        /* fall through */
    case SC_HAND:                        /* a hand is on it: it is there */
        if (lane_of(a))
            k_rest_touch(&c->rest, lane_of(a));
        break;
    case SC_STOP:
        if (!a && c->stopped)
            c->step = 0, c->due = 0.0f;
        c->stopped = (uint8_t)a;
        break;
    case SC_CMDS: break;
    }
}

/* ------------------------------------------------------------------ hits --- */
/* how hit s leans now, -1..1: its own, and it changes into another one over sixteen bars. So a line of hats has a shape the ear can hold */
static float lean(const sk_core *c, uint32_t what, uint32_t s)
{
    uint32_t e = (c->step >> 8) + 1000u;
    float t = (float)(c->step & 255u) * (1.0f / 256.0f), a = k_hash(s, what, e), b = k_hash(s, what, e + 1u);
    return PC(T_HVARY) * (2.0f * k_mix(a, b, t) - 1.0f);
}
static float wave(const sk_core *c, float bars, float at)   /* -1..1, slow */
{
    float x = (float)(c->step & 0xFFFFFu) * (1.0f / 16.0f) / bars + at;
    return p_sin((uint32_t)((x - (float)(int32_t)x) * 4294967040.0f));
}

static void airy(sk_core *c, int two, const kh_vals *v, float vel, float side, float wet, float level)   /* two: 0 the backbeat, 1 the hats */
{
    int i = 2 * two + (c->hi[two] ^= 1u);
    float l, r, room = 0.01f * (V(T_ROOM) - 50.0f) + 0.006f * c->tint[1], far = p_clamp(wet + 0.75f * room, 0.0f, 1.25f), dry = level * (1.0f - far) * (1.0f - far) * (far < 1.0f ? 1.6f : 0.0f), in = level * 2.4f * p_clamp(0.12f + far, 0.0f, 1.2f);
    kh_strike(&c->h[i], v, vel);
    p_pan(side, &l, &r);
    c->hd[i][0] = dry * l; c->hd[i][1] = dry * r;
    c->hs[i][0] = in * l; c->hs[i][1] = in * r;
}

static void strike(sk_core *c, int l, uint32_t s)
{
    static const float VEL[4] = { 0.0f, 0.55f, 1.0f, 1.2f };
    k_env e = { c->dry, c->wet, 1.0f, 0.0f, 0 };
    float sore = c->sore[l][s] * PC(T_SORE), vel = VEL[c->now.v[l][s]] * (c->fresh[l][s] ? 1.2f : 1.0f), dark = p_exp2(-0.030f * (V(T_MURK) - 50.0f));
    float slow = 0.01f * V(T_SWELLS), key = V(T_KEY);
    k_hit h = { vel, 43.6535f, c->len, (uint8_t)s, 0, 0, c->step };
    kh_vals v;
    if (!c->now.v[l][s])
        return;
    c->fresh[l][s] = 0;
    if (c->mute >> l & 1u || c->rest.g[l] <= 0.0f)
        return;
    c->struck[l][s] = c->now_n | 1u;
    switch (l) {
    case L_KICK: {
        kx_vals t;
        float f = c->now.v[l][s] == 1u ? -1.0f : c->now.v[l][s] == 3u ? 0.25f : 0.0f;
        vel = kx_touch(&t, &c->kv, f - 0.6f * sore);
        kx_strike(&c->k, &t, vel);
        h.vel = 1.0f;
        h.len = 8.0f * P_SR;
        kv_rumble_strike(&c->rum, c->rv, &e, &h);
        c->duck = 1.0f;
        break;
    }
    case L_BASS: {
        float open = V(T_BTONE) * dark * p_exp2(0.1f * c->tint[0] + 0.8f * slow * wave(c, 23.0f, 0.1f)) * (1.0f - 0.35f * sore);
        h.hz *= k_semis((float)c->now.note[s] + key);
        h.len *= (1.2f - 0.5f * sore) * PC(T_BLENGTH);
        c->bv[KB_TONE] = p_clamp(0.6f * open, 70.0f, 3000.0f);
        c->mv[KM_CUT] = p_clamp(open, 60.0f, 6000.0f);
        c->mv[KM_OPENS] = p_clamp(0.7f * open, 40.0f, 6000.0f);
        {
            kv_murk_v *q;
            float was = c->bass.to;
            kv_bass_strike(&c->bass, c->bv, &e, &h);
            kv_murk_strike(&c->murk, c->mv, &e, &h);
            q = &c->murk.v[c->murk.i & 1u];
            q->k = 1.0f - p_fall(0.0004f * V(T_BGLIDE) + 0.001f);
            if (sore > 0.0f)             /* a loose one is not on its note yet: it slides up into it */
                c->bass.f = c->bass.to * k_semis(-3.0f * sore), q->hz = q->to * k_semis(-2.0f * sore);
            else if (was > 0.0f && c->v[T_BGLIDE])
                c->bass.f = was, q->hz = q->to * (was / c->bass.to);
        }
        break;
    }
    case L_SNARE:
        v.tone = V(T_STONE) * p_exp2(-0.014f * (V(T_MURK) - 50.0f)) * k_semis(-7.0f * sore + 1.5f * lean(c, 9u, s));
        v.length = V(T_SLENGTH) * (1.0f + 0.6f * sore);
        v.soft = 3.0f + 14.0f * sore; v.fall = 0.25f; v.narrow = 0.16f; v.metal = 0.0f; v.grit = 0.12f; v.ping = 0.6f * PC(T_STHUD);
        airy(c, 0, &v, vel, 0.15f * lean(c, 8u, s), PC(T_SWET) + 0.3f * sore, 1.0f);
        break;
    case L_HAT: {
        float db = 3.5f * lean(c, 1u, s) - (s & 3u ? 0.0f : 2.5f);   /* the ones on the beat sit under the kick */
        v.tone = V(T_HTONE) * p_exp2(-0.017f * (V(T_MURK) - 50.0f)) * k_semis(c->tint[2] + 3.0f * lean(c, 2u, s) + 0.4f * db - 8.0f * sore + 3.0f * slow * wave(c, 37.0f, 0.4f));
        v.length = p_clamp(V(T_HLENGTH) * p_exp2(0.7f * lean(c, 3u, s) + 0.7f * sore), 5.0f, 700.0f);
        v.soft = 3.0f + 8.0f * sore; v.fall = 0.2f - 0.7f * sore; v.narrow = 0.2f; v.metal = 0.2f; v.grit = 0.08f + 0.3f * sore; v.ping = 0.0f;
        airy(c, 1, &v, vel * k_gain(db), p_clamp(0.65f * lean(c, 4u, s), -1.0f, 1.0f), PC(T_HWET) + 0.22f * lean(c, 5u, s) + 0.3f * sore, 1.0f);
        break;
    }
    default:
        h.hz *= k_semis(key + (float)scale((int)(4.0f * k_hash(s, (uint32_t)(c->to + 3), 1u))) - 0.7f * sore);
        c->cv[KP_BEND] = 8.0f + 60.0f * sore;
        c->bell_send = PC(T_CECHO) * (1.0f + 0.5f * sore);
        kv_ping_strike(&c->bell, c->cv, &e, &h);
        break;
    }
}

/* ------------------------------------------------------------------ clock --- */
static void bar_line(sk_core *c)
{
    int m, i, k, per = SC_ITCHBARS[c->v[T_ITCH]], best = -1;
    float x;
    if (c->keep || c->waiting)
        return;
    {                                    /* who plays: one that comes back is there from its first hit */
        unsigned back = k_rest_bar(&c->rest, c->v[T_MANY], c->mute);
        for (i = 1; i < 6; i++)
            if (back >> i & 1u && c->g[i] < 0.01f)
                c->g[i] = k_gain(0.1f * V(T_LKICK + i));
    }
    if (c->owed) {
        c->owed = 0;
        knock(c, c->v[T_KNOCK], 1);
    }
    c->since_itch++;
    c->since_forget++;
    if (c->v[T_FORGETS] && c->since_forget >= (uint32_t)c->v[T_FORGETS] && c->at >= 0) {   /* the one it is furthest from goes; never one that was taught */
        for (x = 9.0f, m = 0; m < SC_MEM; m++)
            if (m != c->at && c->base[m].from >= 0 && c->like[m] - c->tired[m] < x)
                x = c->like[m] - c->tired[m], best = m;
        if (best >= 0) {
            for (i = 0; i < SC_POOLN; i++) {
                int there = 0;
                k = (int)(c->pool_next++ % SC_POOLN);
                for (m = 0; m < SC_MEM; m++)
                    there |= c->base[m].from == k;
                if (!there) {
                    bar_from(&c->base[best], k);
                    taught(c, best);
                    event(c, EV_LEARNED, 0, 0, best);
                    break;
                }
            }
        }
        c->since_forget = 0;
        return;
    }
    if (per && c->since_itch >= (uint32_t)per && c->at >= 0) {
        c->since_itch = 0;
        m = c->at;
        knock(c, 2 + (int)(p_rndf(&c->dice) * 2.99f), 0);
        c->to = (int8_t)m;               /* a scratch: it goes back where it was */
        c->itched = 1;
        {
            sc_op op[OPS];
            c->left = sc_plan(c, m, op, OPS);
            if (!c->left) c->at = (int8_t)m;
        }
        event(c, EV_ITCH, 0, 0, m);
    }
}

static void think(sk_core *c, uint32_t s)   /* once a 16th, before it sounds */
{
    int m, n, per = SC_HEAL16[c->v[T_HEALS]], held = c->waiting || c->keep;
    sc_op op[OPS];
    float up = c->v[T_STAYS] ? 1.0f / (16.0f * V(T_STAYS)) : 0.0f;
    if (!s)
        bar_line(c);
    if (!held)
        for (m = 0; m < SC_MEM; m++) {
            c->tired[m] += m == c->at ? up : -0.4f * up;
            c->tired[m] = c->tired[m] < 0.0f ? 0.0f : c->tired[m];
        }
    if (held || !per)
        return;
    if (c->at >= 0) {
        if (!s && c->v[T_STAYS] && had_enough(c, c->at, c->tired[c->at], 0.0f) > 0.0f) {
            n = c->at;
            c->to = (int8_t)likeliest(c, n);
            c->at = -1;
            c->knocks = 0;
            c->heal_in = per;
            c->left = sc_plan(c, c->to, op, OPS);
            event(c, EV_LEAVES, 0, n, c->to);
        } else if (c->left > 0 || c->heal_in > 0 || !(s & 15u)) {
            c->left = sc_plan(c, c->at, op, OPS);   /* a new scar, or a dial: it is in this bar but not quite as it is remembered */
            if (c->left && --c->heal_in <= 0) {
                c->heal_in = per;
                heal_one(c);
            }
        }
    } else if (--c->heal_in <= 0 || !c->left) {
        c->heal_in = c->knocks ? per : per < 8 ? 2 * per : per;   /* going of its own accord it takes its time */
        heal_one(c);
    }
}

static void clock(sk_core *c)
{
    uint32_t s;
    int l;
    if (c->stopped)
        return;
    if (c->due < 1.0f) {
        int32_t late;
        c->due += c->len;
        s = c->step & 15u;
        think(c, s);
        late = s & 1u ? (int32_t)((0.02f * V(T_SWING) - 1.0f) * c->len * (1.0f / (float)K_TICK)) : 0;
        for (l = 0; l < SC_LANES; l++)
            if (c->now.v[l][s]) {
                float ms = l == L_HAT ? 3.0f + 3.0f * lean(c, 6u, s) : l == L_SNARE ? 4.0f : 0.0f;
                ms += l == L_KICK ? 0.0f : 14.0f * PC(T_SORE) * c->sore[l][s];   /* never early */
                c->wait[l] = late + (int32_t)(0.001f * P_SR * (ms > 0.0f ? ms : 0.0f) * (1.0f / (float)K_TICK));
                c->wait_s[l] = (uint8_t)s;
            }
        if (!(s & 15u)) {
            k_hit h = { 1.0f, 43.6535f * k_semis(V(T_KEY) + c->tint[3]), 17.0f * c->len, 0, 0, 0, 0 };
            k_env e = { 0, 0, 1.0f, 0.0f, 0 };
            kv_hum_strike(&c->hum, c->uv, &e, &h);
        }
        c->step++;
        for (l = 0; l < 4; l++) {        /* the light of the bars it is most like */
            float t = 0.0f;
            int m;
            for (m = 0; m < SC_MEM; m++)
                t += c->mix[m] * (float)c->mem[m].tint[l];
            if (l == 3)
                t = c->mem[c->to].tint[3];
            c->tint[l] += (l == 3 ? 1.0f : 0.08f) * (t - c->tint[l]);
        }
    }
    c->due -= (float)K_TICK;
    for (l = 0; l < SC_LANES; l++)
        if (c->wait[l] >= 0 && c->wait[l]-- == 0)
            strike(c, l, c->wait_s[l]);
}

#define EACH(i) for (i = 0; i < K_TICK; i++)
static void tick(sk_core *c)
{
    k_env e = { c->dry, c->wet, 1.0f, 0.0f, 0 };
    float *const l = c->l, *const r = c->r, *const a = c->a, *const b = c->b;
    float g, dl, x, y, push, room, slow = 0.01f * V(T_SWELLS);
    uint32_t i;
    int j;
    clock(c);
    if (!c->stopped && !c->keep && !c->waiting)
        k_rest_run(&c->rest, (float)K_TICK / (16.0f * c->len));
    if (!(c->tick++ & 63u))
        walls(c, 0.25f * slow * wave(c, 29.0f, 0.7f));
    for (j = 0; j < 6; j++) {
        x = c->v[T_LKICK + j] <= SK_PAR[T_LKICK + j].lo || (j < SC_LANES && c->mute >> j & 1u) ? 0.0f : k_gain(0.1f * V(T_LKICK + j));
        x *= c->rest.g[j];
        c->g[j] += 0.03f * (x - c->g[j]);
    }
    c->ducked += 0.25f * (c->duck - c->ducked);
    c->duck *= 0.9945f;
    push = PC(T_DUCK) * c->ducked;
    /* the kick, and its rumble */
    EACH(i) c->dry[i] = l[i] = r[i] = c->il[i] = c->ir[i] = 0.0f;
    kx_run(&c->k, &c->kv, c->dry, K_TICK, 0u);
    g = 0.19f * c->g[0];
    EACH(i) c->dry[i] *= g;
    k_lowroom_run(&c->low, c->dry, c->wet);
    if (kv_rumble_run(&c->rum, c->rv, &e, l, r, K_TICK)) {
        g = 0.62f * PC(T_RUMBLE);
        EACH(i) l[i] *= g;
    }
    EACH(i) l[i] += c->dry[i], r[i] = l[i];
    /* the bass, in two parts */
    EACH(i) a[i] = b[i] = 0.0f;
    j = kv_bass_run(&c->bass, c->bv, &e, a, b, K_TICK);
    EACH(i) b[i] = 0.0f, a[i] *= 0.17f;
    if (kv_murk_run(&c->murk, c->mv, &e, b, c->tl, K_TICK))
        j = 1;
    if (j) {
        g = c->g[1] * (1.0f - 0.55f * push);
        x = 0.15f * PC(T_BBODY);
        EACH(i) {
            y = g * (a[i] + x * b[i]);
            l[i] += y; r[i] += y;
            c->il[i] += 0.05f * y; c->ir[i] += 0.05f * y;
        }
    }
    /* the hum */
    EACH(i) a[i] = b[i] = 0.0f;
    if (kv_hum_run(&c->hum, c->uv, &e, a, b, K_TICK)) {
        g = 0.045f * c->g[5] * (1.0f - 0.8f * push) * (1.0f + 0.6f * slow * wave(c, 17.0f, 0.0f));
        EACH(i) l[i] += g * a[i], r[i] += g * b[i];
    }
    /* the backbeat and the hats: a little of each here, the rest off the tiles */
    dl = 1.0f - 0.45f * push;
    for (j = 0; j < 4; j++) {
        EACH(i) a[i] = 0.0f;
        if (!kh_run(&c->h[j], a, K_TICK))
            continue;
        g = (j < 2 ? 1.6f : 1.75f) * c->g[j < 2 ? 2 : 3];
        EACH(i) {
            x = g * a[i];
            l[i] += dl * c->hd[j][0] * x; r[i] += dl * c->hd[j][1] * x;
            c->il[i] += c->hs[j][0] * x; c->ir[i] += c->hs[j][1] * x;
        }
    }
    /* the bell, and its echo at half the rate */
    EACH(i) a[i] = b[i] = 0.0f;
    kv_ping_run(&c->bell, c->cv, &e, a, b, K_TICK);
    g = 0.11f * c->g[4];
    room = 0.01f * (V(T_ROOM) - 50.0f) + 0.006f * c->tint[1];
    x = p_clamp(0.25f + 0.5f * room, 0.0f, 0.8f);
    EACH(i) {
        a[i] *= g; b[i] *= g;
        l[i] += dl * a[i]; r[i] += dl * b[i];
        c->il[i] += x * a[i]; c->ir[i] += x * b[i];
    }
    for (i = 0; i < K_TICK; i += 2u) {
        uint32_t at = c->e_w + SC_ECHO - c->e_n;
        at = at >= SC_ECHO ? at - SC_ECHO : at;
        y = c->echo[at];
        c->e_lp = p_tidy(c->e_lp + c->e_c * (y - c->e_lp));
        c->e_hp = p_tidy(c->e_hp + 0.03f * (c->e_lp - c->e_hp));
        y = c->e_lp - c->e_hp;
        c->echo[c->e_w] = p_tidy(0.5f * c->bell_send * (a[i] + b[i] + a[i + 1u] + b[i + 1u]) * 0.5f + c->e_fb * p_soft(y));
        c->e_w = c->e_w + 1u < SC_ECHO ? c->e_w + 1u : 0u;
        x = 0.5f * (c->e_y0 + y) * dl;
        l[i] += 0.8f * x; r[i] += x; c->il[i] += 0.4f * x; c->ir[i] += 0.3f * x;
        x = y * dl;
        l[i + 1u] += 0.8f * x; r[i + 1u] += x; c->il[i + 1u] += 0.4f * x; c->ir[i + 1u] += 0.3f * x;
        c->e_y0 = y;
    }
    k_tile_run(&c->tile, c->il, c->ir, c->tl, c->tr, K_TICK);
    x = c->g[6];
    c->g[6] += 0.35f * ((1.0f - push) * (1.0f - 0.3f * push) - c->g[6]);
    dl = (c->g[6] - x) * (1.0f / (float)K_TICK);
    EACH(i) {
        x += dl;
        l[i] += x * c->tl[i];
        r[i] += x * c->tr[i];
    }
    EACH(i) {
        c->out[2 * i] = 0.95f * p_soft(1.5f * l[i]);
        c->out[2 * i + 1] = 0.95f * p_soft(1.5f * r[i]);
    }
    c->now_n += K_TICK;
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (c->at_n >= K_TICK) {
            tick(c);
            c->at_n = 0;
        }
        lr[2 * i] = c->out[2 * c->at_n];
        lr[2 * i + 1] = c->out[2 * c->at_n + 1];
        c->at_n++;
    }
}

const sc_skin SC_SKIN[SC_SKINS] = {
    { "SCAB", { { 0, 0 } } },
    { "BARE", { { T_MURK, 34 }, { T_ROOM, 14 }, { T_RING, 380 }, { T_SIZE, 60 }, { T_RUMBLE, 25 }, { T_SLENGTH, 60 }, { T_HLENGTH, 28 }, { T_BLENGTH, 60 }, { T_CECHO, 30 }, { T_LHUM, -300 }, { T_KKNOCK, 66 }, { T_LKICK, 20 }, { T_LBASS, 20 }, { 0, 0 } } },
    { "BRUISE", { { T_MURK, 78 }, { T_ROOM, 70 }, { T_RING, 2600 }, { T_SIZE, 150 }, { T_RUMBLE, 85 }, { T_LKICK, -20 }, { T_TEMPO, 108 }, { T_KTUNE, 340 }, { T_STHUD, 70 }, { T_SWELLS, 80 }, { T_KEY, -2 }, { T_LHUM, 40 }, { T_CMETAL, 10 }, { 0, 0 } } },
    { "GRISTLE", { { T_BBODY, 180 }, { T_BTONE, 720 }, { T_BGLIDE, 70 }, { T_CMETAL, 150 }, { T_CLENGTH, 90 }, { T_HVARY, 170 }, { T_HTONE, 3600 }, { T_STHUD, 0 }, { T_ROOM, 36 }, { T_SWING, 60 }, { T_KKNOCK, 72 }, { 0, 0 } } },
    { "FEVER", { { T_ROOM, 82 }, { T_RING, 4200 }, { T_CECHO, 130 }, { T_AGAIN, 72 }, { T_CLENGTH, 900 }, { T_SWET, 100 }, { T_HWET, 92 }, { T_SWELLS, 100 }, { T_BLENGTH, 190 }, { T_BGLIDE, 60 }, { T_TEMPO, 112 }, { T_SORE, 100 }, { 0, 0 } } },
};
void sc_wear(int16_t *v, int k)
{
    int i;
    for (i = T_MURK; i < T_MANY; i++)
        if (!((i >= T_KNOCK && i <= T_FORGETS && i != T_SORE) || i == T_SLIPS || i == T_WANDER))
            v[i] = SK_PAR[i].def;
    for (i = 0; SC_SKIN[k].d[i].p; i++)
        v[SC_SKIN[k].d[i].p] = SC_SKIN[k].d[i].v;
}

/* the slow dials are about what happens over minutes: put them where half a minute shows it */
void sc_sore_start(sk_core *c, int p)
{
    if (p != T_MANY)                     /* all of them there: each dial is heard */
        set_dial(c, T_MANY, 5);
    if (p < 0) {
        c->since_itch = 27;
        c->owed = 1;
    } else if (p == T_KNOCK || p == T_WANDER || p == T_SLIPS || p == T_SORE) {
        set_dial(c, T_HEALS, 0);         /* it stays as knocked */
        set_dial(c, T_WANDER, 60);
        c->mute = p == T_KNOCK || p == T_WANDER ? 1 : 0;
    } else if (p == T_STAYS || p == T_FORGETS || p == T_SCARS) {
        c->owed = p == T_SCARS;
        set_dial(c, T_ITCH, 0), set_dial(c, T_HEALS, 7);
        if (p != T_STAYS)
            set_dial(c, T_STAYS, 3);
        c->tired[0] = p == T_STAYS ? 0.95f : 0.0f;
        c->since_forget = 250;
        c->mute = 1;
    } else if (p >= T_KTUNE && p != T_DUCK && p < T_LKICK) {   /* one voice at a time */
        c->owed = 0;
        c->mute = p < T_BTONE ? 0x1E : p < T_STONE ? 0x1D : p < T_HTONE ? 0x1B : p < T_CTUNE ? 0x17 : p < T_SIZE || p == T_AGAIN ? 0x0F : 0x13;
    }
}
