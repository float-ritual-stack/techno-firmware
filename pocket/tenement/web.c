/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT under fingers (pocket/README.md): what the page can ask, and what it draws from. Compiled into a browser build of its own
 * (fm1-base's APP_WEB: this file sees all of the app's app.c), so neither the sketch's sources nor its firmware change.
 * The page calls between two quanta, on the thread the app runs on: it may go to the core directly. Which mode it is in, and what every
 * press does to that, is the firmware's own table (modes.h): the page asks for an event and draws the state that comes of it. */
#define PH_EXPORT __attribute__((used, visibility("default")))
#define OUT(n) PH_EXPORT n
#define LOOPS_CORE core
#define LOOPS_BACK (void)0
#define LOOPS_KEPT (void)0
static const char *words_at(int i), *row_says(int preset, int i), *sound_says(const tn_sound *s, int lane, int what, int f, int v), *sound_is(int part, const tn_sound *s);
#include "loops.h"                       /* the looper for the hands (sketches/tenement/hands.h): pg_* */

#define ABOUT (60 + F_N)                 /* numbers about all of it (the last of them: the fields as they are heard), */
#define EACH 58                          /* then these many a sound (the page's L names them; the page and its worklet ask for all three, ph_count), */
#define FIELDS (3 * F_N)                 /* then the picked sound's fields: where each is, its lowest and its highest, */
#define PH_N (ABOUT + KL_N * EACH + FIELDS + 3 * TN_WAS)   /* and the diary, newest first: from, event, to */
static struct { float st[PH_N]; char text[96]; } ph;
static const uint8_t SECTION[5] = { PG_VOICE, PG_ENV, PG_LFO, PG_SEQ, PG_GEN };   /* the page's sections, as the app's pages */

PH_EXPORT void ph_do(int what, int a, int b)          /* core.h's orders */
{
    if (what >= 0 && what < O_N)
        tn_do(&core, what, a, b);
}

/* PRESET (kind 1) and ALGO (0) on a page about one sound, a detent on or back: the app's own wheels */
PH_EXPORT void ph_wheel(int section, int kind, int by)
{
    ui.page = SECTION[within(section, 0, 3)];
    wheel(kind != 0, by < 0 ? -1 : 1);   /* (it only asks: the core does it later) */
}

/* SAVE: on a section, what the sound in hand has there becomes a preset of yours; section 4: the take, in the place of the one it came from */
PH_EXPORT void ph_mine(int section)
{
    ui.page = SECTION[within(section, 0, 4)];
    keep();
}
PH_EXPORT float *ph_why(int f)           /* why a dial of the sound in hand is where it is: core.h's WHY_ */
{
    static sk_core spare;
    static float is[WHY_N];
    tn_why(&core, &spare, within(f, 0, F_N - 1), is);
    return is;
}
PH_EXPORT int ph_keep(void) { return save(); }
PH_EXPORT void ph_begin(int mode) { core.state = (uint8_t)tn_next(core.state, EV_GEN + within(mode, 0, M_N - 1)); }   /* there from the start, as app_init has it: no step to take back */
/* the dials of all of it, as a shared session has them (worklet.js's guest) */
PH_EXPORT int ph_p(int p) { return p >= 0 && p < P_ALL ? core.p[p] | (p == P_ROAM ? TN_FROM_KEPT : 0) : 0; }
PH_EXPORT void ph_p_set(int p, int v) { if ((p >= 0 && p < P_TEMPO) || p == P_JOBS) core.p[p] = (int16_t)within(p == P_ROAM ? tn_from_kept(v) : v, SK_PAR[p].lo, SK_PAR[p].hi); }

/* all of it again from what the store holds, or as it came when that is nothing. The page has stopped it first: nothing clicks */
PH_EXPORT void ph_again(void)
{
    uint32_t i;
    for (i = 0; i < SK_MEM_FLOATS; i++)
        sk_mem[i] = 0.0f;                /* (the echo of what was) */
    order_out = order_in;
    app_init();
    gain_now = 0.0f;
}

/* a clean start, as the FM-1 has at every switching on: what is kept (a person's presets, their takes) stays, what a hand left bent does not */
PH_EXPORT void ph_fresh(void)
{
    int i;
    ph_again();
    sk_init(&core, 1u, sk_mem);
    owns_in();
    for (i = 0; i < set.keeps; i++)
        core.kept[kept[i].name] = &kept[i];
}

/* what never changes, for the page to ask once */
PH_EXPORT int ph_count(int what)
{
    static const int16_t N[] = { K_CUTS, KV_N, K_PHRASES, TN_SCENES, TN_TAKES, ST_N, EV_N, M_N, TN_HOLDS, F_N, P_ALL, KL_N, TN_WAS, ABOUT, EACH, 0, TN_STATION };
    return what >= 0 && what < (int)(sizeof N / sizeof N[0]) ? N[what] : 0;
}
PH_EXPORT int ph_engine(int cut) { return K_CUT[cut].voice; }
PH_EXPORT int ph_rgb(int cut) { return K_CUT[cut].r << 16 | K_CUT[cut].g << 8 | K_CUT[cut].b; }
PH_EXPORT int ph_hue(int mode) { return HUE[mode][0] << 16 | HUE[mode][1] << 8 | HUE[mode][2]; }
PH_EXPORT int ph_scene_rgb(int s) { return TN_HUE[s][0] << 16 | TN_HUE[s][1] << 8 | TN_HUE[s][2]; }
PH_EXPORT int ph_state_of(int state, int what) { return what ? TN_STATE[state].moves : TN_STATE[state].mode; }
PH_EXPORT int ph_next(int state, int event) { return tn_next(state, event); }
PH_EXPORT int ph_prop(int engine, int i, int hi) { return hi ? tn_prop_of(engine, i)->hi : tn_prop_of(engine, i)->lo; }
PH_EXPORT int ph_cut_v(int cut, int i) { return K_CUT[cut].v[i & 7]; }
PH_EXPORT int ph_role(int engine, int to) { return tn_role(engine, to); }   /* the prop that is a voice's tone, push, length */
PH_EXPORT int ph_dial_end(int p, int hi) { return hi ? SK_PAR[p].hi : SK_PAR[p].lo; }

/* how many steps of a sound come round, with that LENGTH (0: as many as were written) */
static int seen_lane = -1;               /* whose sound is asked about, when it isn't the one in hand (sound_says) */
static int steps_in(const tn_sound *s, int loop)
{
    const k_phrase *q = &K_PHRASE[s->phrase];
    return loop > 0 && loop < 33 ? loop : (seen_lane < 0 ? core.picked : seen_lane) == KL_LOW && k_is_name(q) ? 16 : k_length(q);
}
/* a dial of the sound in hand, at v: its pattern's in steps, as its grid shows them */
static void field_says(char *t, int f, int v)
{
    const int n = f == F_LOOP ? steps_in(mine(), v) : f == F_TURN ? steps_in(mine(), mine()->loop) : 0;
    if (f == F_LOOP)
        put_s(put_n(t, n, 0), n == 1 ? " STEP" : " STEPS");
    else if (f == F_TURN)
        put_n(put_s(t, "STEP "), (v % n + n) % n + 1, 0);
    else
        put_value(t, D_FIELD + f, v);
}

/* what a dial of the sound in hand does. One that is a list says which of how many this is, and what that means: the name alone doesn't say that a
 * locker is sheet metal (lf1m, 2026-12-31: "i dont get how, ducts, pipes, sheet maps to values of 0-16") */
static const char *field_does(char *t, int f)
{
    static const char *const KIND[3] = { "HOLLOW, LIKE A DUCT: SHORT RING, SOME RATTLE", "A PIPE: LONG RING, HARDLY RATTLES", "SHEET METAL: SHORT RING, RATTLES MOST" };   /* (k_top.h's) */
    const int engine = K_CUT[mine()->cut].voice, v = dial(D_FIELD + f);
    if (f >= K_PROPS || !k_prop_name(engine, f, v))
        return says(D_FIELD + f);
    put_s(put_s(put_n(put_s(put_n(t, v, 0), " OF "), tn_prop(mine(), f)->hi, 0), ", "), engine == KV_METAL ? KIND[KT_THE[(v - 1) & (KT_THINGS - 1)].kind] : says(D_FIELD + f));
    return t;
}
PH_EXPORT int ph_named(int f)            /* is that dial of the sound in hand a list of things, and not an amount */
{
    tn_sound now;
    hd_heard(&core, core.picked, &now);
    return f < K_PROPS ? k_prop_name(K_CUT[now.cut].voice, f, 1) != 0 : f == F_SHAPE || f == F_TO || f == F_HABIT;
}

/* words, the firmware's own. The first dozen never change; from 12 on they are about the sound in hand, and that is always the one that is heard:
 * whatever is said of it here goes by hd_heard (a loop may have its dials), and none of these picks for itself. Where a hand set a dial, or takes it on
 * from, is mine(), and only the dials' own three numbers are that (ph_state's last) */
static const char *text_of(int kind, int a, int b);
PH_EXPORT const char *ph_text(int kind, int a, int b)
{
    tn_sound now;
    const char *t;
    hd_heard(&core, core.picked, &now);
    seen = &now;
    t = text_of(kind, a, b);
    seen = 0;
    return t;
}
static const char *text_of(int kind, int a, int b)
{
    char *t = ph.text;
    const char *s = 0;
    t[0] = 0;
    switch (kind) {
    case 0: s = LANE[a]; break;
    case 1: s = K_CUT[a].name; break;
    case 2: s = K_VOICE[a].name; break;
    case 3: s = TN_SCENE[a]; break;
    case 4: s = TN_ABOUT[a]; break;
    case 5: s = tn_take_name(a); break;
    case 24: s = tn_says(&core); break;
    case 6: s = b ? TN_STATE[a].say : TN_STATE[a].name; break;
    case 7: s = TN_EVENT[a]; break;
    case 8: s = TN_MODE[a]; break;
    case 9: s = b ? TN_HOLD_SAY[a] : TN_HOLD[a]; break;
    case 10: s = b ? says(a) : label(a); break;   /* (the first four are the scene's that plays) */
    case 11: s = a > P_BIG4 ? "" : b ? big(a)->hi : big(a)->lo; break;
    case 18: { const tn_big *q = &TN_BIG[within(a >> 2, 0, TN_SCENES - 1)][a & 3]; s = b == 0 ? q->name : b == 1 ? q->lo : b == 2 ? q->hi : q->say; break; }   /* (a: scene * 4 + dial) */
    case 19: s = b ? board_says(t, a) : board_name(a); break;   /* a row of the station's board */
    case 12: s = a == F_LOOP ? "LENGTH" : a == F_TURN ? "STARTS ON" : a == F_TRIM ? "THIN OUT" : label(D_FIELD + a); break;   /* (the FM-1's START, LOOP and THIN, as a step sequencer says them. And here a loop is what a hand records) */
    case 13: field_says(t, a, dial(D_FIELD + a)); break;
    case 14: s = a == F_LOOP ? "HOW MANY STEPS BEFORE IT GOES ROUND" : a == F_TURN ? "THE STEP IT PLAYS FIRST" : needs(D_FIELD + a) ? needs(D_FIELD + a) : field_does(t, a); break;
    case 26: s = needs(D_FIELD + a); break;   /* what it waits for, if it does */
    case 15: s = preset_name(t, SECTION[a]); break;
    case 17: s = voice_name(t, a); break;
    case 21: s = b ? TN_REACT[a].say : TN_REACT[a].name; break;   /* (a: scene) */
    case 16: put_value(t, a, b); break;  /* a dial of all of it, at b */
    case 23: s = loop_layer(a); break;   /* what a layer of a loop moves */
    case 20: s = sign_says(within(a, 0, HD_SIGNS - 1)); break;   /* what a preset in a loop is called */
    case 22: put_unit(t, tn_turn_stays(a), 0, "BARS"); break;   /* how long TWO MINDS stays, with LINGER at a */
    case 25: field_says(t, a, b); break;   /* a dial of the sound in hand, at b */
    default: break;
    }
    if (s && s != t)
        *put_s(t, s) = 0;
    return t;
}

static const char *words_at(int i)       /* loops.h's pg_words: the names of its presets, then four of each dial */
{
    static const uint8_t OF[4] = { 12, 13, 14, 26 };   /* its name, its value, what it does, what it waits for */
    return i < 4 ? ph_text(15, i, 0) : i < 4 + 4 * F_N ? ph_text(OF[i & 3], (i >> 2) - 1, 0) : 0;
}

static const char *row_says(int preset, int i) { return ph_text(preset ? 20 : 23, i, 0); }   /* and what a row of a loop is called */
static const char *sound_says(const tn_sound *s, int lane, int what, int f, int v)   /* a dial of any sound: its name, or its value at v */
{
    const char *t;
    seen = s; seen_lane = lane;
    t = text_of(what ? 25 : 12, f, v);
    seen = 0; seen_lane = -1;
    return t;
}
static const char *sound_is(int part, const tn_sound *s) { static char t[32]; return preset_of(t, SECTION[part], s); }

/* the bar that plays now, as it is played and not as it is written: 16 places, 0 nothing, 1 soft, 2 a hit, 3 loud */
static void bar_of(int lane, float *s)
{
    const k_lane *l = &core.b.lane[lane];
    uint32_t from = ((core.b.step ? core.b.step - 1u : 0u) + core.b.ahead) & ~15u;   /* (a caught loop reads where it was caught) */
    k_read_t r;
    int k;
    for (k = 0; k < 16; k++) {
        s[k] = 0.0f;
        if (l->cut < 0)
            continue;
        k_lane_read(l, lane, from + (uint32_t)k, &r);
        s[k] = r.c == '.' ? 0.0f : r.c == 'o' ? 1.0f : r.c == 'X' ? 3.0f : 2.0f;
    }
}

/* the picked sound's own 32 steps, as its grid has them */
static uint32_t steps_of(const tn_sound *s)
{
    const k_phrase *q = &K_PHRASE[s->phrase];
    uint32_t bits = 0;
    int k, len = k_length(q);
    for (k = 0; k < 32; k++)
        bits |= (uint32_t)(((k < len && k_is_hit(q->grid[k])) || s->add >> k & 1u) && !(s->off >> k & 1u)) << k;
    return bits;
}

PH_EXPORT const int16_t *ph_threw(void) { return core.threw; }   /* what the last throw of a pattern, an envelope or an LFO did (core.h) */
/* what its preset has on the steps, before a hand is on them: which play, and what is drawn on them. The page's marks, its line and its square all go by this and by nothing else */
static uint32_t preset_has(const tn_sound *s, k_line *drawn)
{
    const k_phrase *q = &K_PHRASE[s->phrase];
    uint32_t bits = 0;
    int k, len = k_length(q);
    tn_line_came(&core, s, core.picked, drawn);   /* (most have nothing: as hard and as high as it is written, and no slide) */
    for (k = 0; k < 32; k++)
        bits |= (uint32_t)(k < len && k_is_hit(q->grid[k])) << k;
    return bits;
}
/* what the steps of the sound in hand hold, for its rows. 6 numbers of all of them: it has a pitch to draw 1, and can slide 2; how long the pitch row is and the hit row, 0 the
 * pattern's; which 16th since the start it is; how long the preset has the two rows. Then 6 of each step: how hard it is written, as it would be drawn (0: a rest), how hard and how high it is drawn, 
 * bits: it is slid into 1, it plays 2, the preset slides into it 4, the preset has it play 8; and how hard and how high the preset has it drawn */
PH_EXPORT const int16_t *ph_steps(void)
{
    static int16_t o[6 + 6 * 32];
    tn_sound now;
    const tn_sound *s = heard(&now);
    const k_phrase *q = &K_PHRASE[s->phrase];
    const uint32_t bits = steps_of(s);
    k_line had;
    const uint32_t own = preset_has(s, &had);
    int i;
    o[0] = (int16_t)tn_line_can(s->cut);
    o[1] = s->line.pitch_n; o[2] = s->line.hit_n;
    o[3] = (int16_t)(((core.b.step ? core.b.step - 1u : 0u) + core.b.ahead) & 0x7FFFu);
    o[4] = had.pitch_n; o[5] = had.hit_n;
    for (i = 0; i < 32; i++) {
        const uint32_t plays = bits >> i & 1u;
        int16_t *p = o + 6 + 6 * i;
        p[0] = (int16_t)(!plays ? 0 : i < k_length(q) && k_is_hit(q->grid[i]) ? k_hit_of(q->grid[i]) : k_hit_of('x'));
        p[1] = s->line.hit[i]; p[2] = s->line.pitch[i]; p[3] = (int16_t)((s->line.slide >> i & 1u) | plays << 1 | (had.slide >> i & 1u) << 2 | (own >> i & 1u) << 3);
        p[4] = had.hit[i]; p[5] = had.pitch[i];
    }
    return o;
}

/* and how it is read: how many of them come round, and which one plays now (-1: none). LENGTH, START and what loops do to them are in it, a name goes
 * a letter at a time, and one that is announced has none till it is said again */
static int read_of(const tn_sound *s, float *here)
{
    const k_lane *n = &core.b.lane[core.picked];
    const uint32_t now = core.b.step - 1u + core.b.ahead;
    k_lane as = *n;
    k_read_t r;
    if (n->cut < 0 || n->phrase != s->phrase)   /* (not in, or on its way from another pattern: where it would be) */
        as.every = as.stuck = 0u;
    as.phrase = s->phrase;
    as.how.turn = s->turn;
    as.how.loop = s->loop;
    *here = core.stopped || !core.b.step || !k_lane_read(&as, core.picked, now, &r) || r.at > 31 ? -1.0f : (float)r.at;
    return steps_in(s, s->loop);
}

PH_EXPORT int ph_state_n(void) { return PH_N; }
PH_EXPORT const float *ph_state(void)
{
    float *s = ph.st;
    tn_sound own;
    const tn_sound *m = heard(&own), *nm = named(1);
    uint8_t all[TN_MANY];
    uint32_t bits = steps_of(m);
    int i, k, n;
    s[0] = core.state;
    s[1] = core.stopped;
    s[2] = core.picked;
    s[3] = TN_HELD(&core);
    s[4] = core.mute;
    s[5] = core.alone;
    s[6] = (float)shown_step;
    s[7] = core.land < 0 ? -1.0f : (float)(core.land & 63);
    s[8] = core.hand.name;
    s[9] = core.had;
    s[10] = (float)core.was_n;
    s[11] = (float)(core.alone && tn_who_is(&core, WHO_SOLO) ? 2 : core.alone != 0);   /* a solo: 2 it holds still, 1 it all goes on (who.h) */
    s[13] = core.b.bpm;
    s[14] = (float)(bits & 0xFFFFu);
    s[15] = (float)(bits >> 16);
    s[16] = (float)out_bad;
    s[17] = (float)read_of(m, &s[12]);
    for (i = 0; i < 4; i++) {
        s[18 + i] = core.dial[i];
        s[26 + i] = core.p[P_LEAN + i];
    }
    for (i = 0; i < 7; i++)
        s[30 + i] = (float)tn_dial(&core, P_TEMPO + i);
    n = tn_presets(&core, engine_of(m), all);
    k = tn_preset_is(&core, nm);
    for (i = 0; i < n - 1 && all[i] != k; i++) { }
    s[37] = k < 0 ? 0.0f : (float)(i + 1);
    s[38] = (float)n;
    s[39] = (float)(tn_env_is(nm) + 1);
    s[40] = (float)(TN_ENVS + core.owns_env);
    s[41] = (float)(tn_lfo_is(nm) + 1);
    s[42] = (float)(TN_LFOS + core.owns_lfo);
    for (i = k = n = 0; i < K_PHRASES; i++)
        if (K_PHRASE[i].lane == K_PHRASE[m->phrase].lane) {
            n++;
            k += i <= m->phrase;
        }
    s[43] = (float)k;
    s[44] = (float)n;
    s[45] = K_PHRASE[m->phrase].lane;
    s[46] = core.soon;
    s[47] = core.p[P_JOBS];
    for (i = 0; i < 4; i++)              /* where the four big dials were set, and where the rest of them are now with what moves them */
        s[48 + i] = (float)tn_dial(&core, i);   /* (with what has drifted, as a finger finds it) */
    for (i = 0; i < 7; i++)
        s[52 + i] = tn_live(&core, P_TEMPO + i);
    for (i = 0; i < F_N; i++)
        s[60 + i] = tn_field_live(&core, i);
    for (i = 0; i < KL_N; i++) {
        const tn_sound *h = tn_heard(&core, i);
        const tn_drift *d = &core.d[i];
        float *o = s + ABOUT + EACH * i;
        tn_sound is;
        hd_heard(&core, i, &is);         /* (h: with its presets, where its mixer dial stands; is: with what loops and hands do to its dials) */
        o[0] = core.hands.wears[i] ? h->cut : core.hand.s[i].cut;
        o[1] = h->cut;
        o[2] = d->kin;
        o[3] = d->lean;
        o[4] = core.alone == i + 1 ? 1.0f : d->in;
        o[5] = core.b.lane[i].lit;
        o[6] = core.lfo[i];
        o[7] = (float)tn_preset_is(&core, h);
        for (k = 0; k < K_PROPS; k++)
            o[8 + k] = core.b.lane[i].v[k];
        bar_of(i, o + 16);
        o[32] = h->level;
        o[33] = core.b.lane[i].level;
        o[34] = d->has ? (float)d->from : -1.0f;
        o[35] = (float)(is_away(i) ? d->rests ? 2 : 1 : 0);   /* 2: a hand put it out for now */
        o[36] = is.lfo.to;
        o[37] = tn_live(&core, P_LEVEL + i);
        o[38] = core.lead == i + 1 ? 2.0f : 1.0f;   /* the mixer: this one is in front */
        n = 0;                           /* the station's board: which letter it is at, does that one sound, how much of the row stands, how near it is */
        o[40] = (float)board_letter(i, &n);
        o[41] = (float)n;
        o[42] = board_here(i);
        o[43] = core.near[i];
        o[39] = (float)core.p[P_SPACE + i];   /* SPACE, WEIGHT, DEPTH, REACT, WANDER, LINGER */
        o[44] = (float)tn_astray(&core, i);
        o[46] = (float)hd_loops_on(&core, i);
        o[47] = (float)is.env.attack;    /* what its picture is drawn from, besides (look.js) */
        o[48] = (float)is.env.hold;
        o[49] = (float)is.env.fade;
        o[50] = (float)is.env.floor;
        o[51] = (float)is.lfo.rate;
        o[52] = (float)is.lfo.depth;
        o[53] = (float)is.lfo.shape;
        o[54] = (float)is.turn;
        o[45] = (float)(i == 0 ? core.still : i == 1 ? core.again : i == 2 ? core.went : i == 3 ? tn_can_back(&core) : i == 4 ? core.p[P_MINDS] : tn_turned(&core));   /* (nobody's own: STAY, AGAIN, how far BACK, is there more; TWO MINDS, and where it is) */
    }
    for (i = 0; i < KL_N; i++) {
        s[ABOUT + EACH * i + 55] = (float)tn_small(&core, i);   /* the small loop that passes there by itself: 1 .. 8 one of theirs, 9 its own */
        s[ABOUT + EACH * i + 56] = (float)(i == 0 ? tn_small(&core, KL_N) : i == 1 ? tn_moves(&core) : 0);   /* (nobody's own: on the big dials; what moves by itself) */
        s[ABOUT + EACH * i + 57] = (float)core.trim[i];   /* that place's own volume, in dB: whatever sound is in it */
    }
    s += ABOUT + KL_N * EACH;
    for (i = 0; i < F_N; i++) {
        int lo, hi;
        ends(D_FIELD + i, &lo, &hi);
        s[3 * i] = (float)dial(D_FIELD + i);
        s[3 * i + 1] = (float)lo;
        s[3 * i + 2] = (float)hi;
    }
    s += FIELDS;
    for (i = 0; i < TN_WAS; i++) {
        const tn_was *w = &core.was[(core.was_n - 1u - (uint32_t)i) % TN_WAS];
        int there = (uint32_t)i < core.was_n;
        s[3 * i] = there ? (float)w->from : -1.0f;
        s[3 * i + 1] = there ? (float)w->event : 0.0f;
        s[3 * i + 2] = there ? (float)w->to : 0.0f;
    }
    return ph.st;
}

/* SWEATBOX's place: the bears as the FM-1 draws them (parts/k_bears.h), but as lines and shapes, which the page then draws in points as fine as
 * the phone has (worlds.js). The page asks its silent copy of the firmware, so that the one that sounds has nothing to do with it.
 * It writes the dials and the six sounds' light into ph_bears_in first: ceil is how far the picture goes up over the room. */
static float bears_in[10];
PH_EXPORT float *ph_bears_in(void) { return bears_in; }
PH_EXPORT const float *ph_bears_list(void) { return br_list; }
PH_EXPORT int ph_bears(int out, int ms, float ceil)
{
    br_see s;
    bears_see(&s, bears_in, bears_in + 4, out, (uint32_t)ms);
    br_listen(&s, (uint32_t)ms);
    return br_tell(&s, (uint32_t)ms, ceil);
}
PH_EXPORT int ph_bears_ink(void) { return bears_ink; }
