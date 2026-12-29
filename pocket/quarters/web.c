/* SPDX-License-Identifier: MPL-2.0 */
/* QUARTERS under fingers (pocket/README.md): what the page can ask of it, and what it draws from. Compiled into a browser build of its own
 * (fm1-base's APP_WEB: this file sees all of the app's app.c), so neither the sketch's sources nor its firmware change.
 * The page calls between two quanta, on the thread the app runs on: it may go to the core directly. A finger is a finer hand than a knob
 * (a knob turns by hundredths), so where it is goes into the pane's hand as it is; the takes, the loops and the sound are the firmware's. */
#define PH_EXPORT __attribute__((used, visibility("default")))

#define QUICK 64                         /* places of a finger kept beside the tape: more than a flick too short for it can have */
static struct { uint8_t loops; char text[96]; float path[2 * TRAIL]; float st[8 + QT_PANES * 24 + QT_PANES + QT_PANES * 16 + 1];
    uint8_t n[QT_PANES]; float drawn[QT_PANES][QUICK][2]; } ph;

/* a finger draws in a pane, 0..1 across and up. The first one starts a take, the next ones join it. 0: no take is running any more */
PH_EXPORT int ph_draw(int pane, float x, float y, int first)
{
    qt_pane *q = &core.p[pane & 3];
    int i;
    if (first && core.rec != 2) {
        ph.loops = 0;
        for (i = 0; i < QT_PANES; i++) {
            ph.loops |= (uint8_t)(core.p[i].loop << i);
            ph.n[i] = 0;
        }
        if (!core.rec)
            qt_do(&core, Q_REC, 1, 0);
    }
    if (first) {
        qt_hand(&core, pane);            /* it is heard, if it sat out */
        qt_do(&core, Q_TURN, 2 * (pane & 3), 0);
        ui.at = pane & 3;
    }
    if (core.rec != 2 || !(core.touched >> (pane & 3) & 1u))
        return 0;
    q->hand[0] = p_clamp(x, 0.0f, 1.0f);
    q->hand[1] = p_clamp(y, 0.0f, 1.0f);
    i = ph.n[pane & 3] < QUICK ? ph.n[pane & 3]++ : QUICK - 1;   /* (full: the last one is where the finger is now) */
    ph.drawn[pane & 3][i][0] = q->hand[0];
    ph.drawn[pane & 3][i][1] = q->hand[1];
    return 1;
}

/* a flick is over before the tape has the points of a take (QT_LEAST: with a knob that is a slip, with a finger it is how one plays). The
 * finger was looked at far more often than that: its line is put on the tape as the shortest take there is, and is one like any other */
static void ph_quick(void)
{
    int i, k, j, some = 0;
    for (i = 0; i < QT_PANES; i++)
        some |= (core.touched >> i & 1) && ph.n[i] > 1;
    if (!some)
        return;
    for (i = 0; i < QT_PANES; i++) {
        qt_pt *t = core.tape[i][!core.p[i].side];
        if (!(core.touched >> i & 1) || !ph.n[i])
            continue;
        for (k = 0; k < QT_LEAST; k++) {
            float at = (float)(k * (ph.n[i] - 1)) / (float)(QT_LEAST - 1), f;
            const float (*d)[2] = (const float (*)[2])ph.drawn[i];
            j = (int)at;
            f = at - (float)j;
            t[k].x = (int16_t)((float)QT_FULL * k_mix(d[j][0], d[j + (f > 0.0f)][0], f));
            t[k].y = (int16_t)((float)QT_FULL * k_mix(d[j][1], d[j + (f > 0.0f)][1], f));
        }
    }
    core.rec_n = QT_LEAST;
}

/* the last finger is up: it goes round, however quick it was. 0: the finger went nowhere, and what went round before goes on */
PH_EXPORT int ph_lift(void)
{
    int i, n, t = core.touched;
    if (core.rec != 2)
        return 1;
    if (core.rec_n < QT_LEAST)
        ph_quick();
    n = core.rec_n;
    qt_do(&core, Q_REC, 0, 0);
    for (i = 0; i < QT_PANES && n < QT_LEAST; i++)
        if (t >> i & ph.loops >> i & 1)
            core.p[i].loop = 1;
    return n >= QT_LEAST;
}

PH_EXPORT void ph_place(int pane, float x, float y)   /* the dot of a pane without a loop */
{
    qt_pane *q = &core.p[pane & 3];
    if (q->loop)
        return;
    qt_hand(&core, pane);
    q->hand[0] = p_clamp(x, 0.0f, 1.0f);
    q->hand[1] = p_clamp(y, 0.0f, 1.0f);
}

PH_EXPORT void ph_move(int pane, float dx, float dy)  /* the whole loop, as a knob on it does */
{
    qt_pane *q = &core.p[pane & 3];
    int a;
    qt_hand(&core, pane);
    for (a = 0; a < 2 && q->loop; a++) {
        float m = q->mid[q->side & 1][a];
        q->off[a] = p_clamp(q->off[a] + (a ? dy : dx), -m, 1.0f - m);
    }
}

PH_EXPORT void ph_do(int what, int a, int b)          /* core.h's orders; a turn and a take have their own ways in, above */
{
    if (what > Q_REC && what < Q_CMDS)
        qt_do(&core, what, a, b);
}

PH_EXPORT void ph_stop(int on)
{
    ui.stop = on != 0;
    qt_do(&core, Q_STOP, ui.stop, 0);
}

PH_EXPORT void ph_dial(int pane, int id, int v)       /* any of the app's dials, a pane's own among them */
{
    ui.at = pane & 3;
    set_dial(id, v);
}
PH_EXPORT int ph_dial_at(int pane, int id) { ui.at = pane & 3; return dial(id); }
PH_EXPORT int ph_lo(int id) { return lo_of(id); }
PH_EXPORT int ph_hi(int id) { return hi_of(id); }

/* words, the firmware's own: 0 a pane's name; 1 what the pane's value a (2 * pane + axis) is; 2 what it is at now; 3 a value's name;
 * 4 a dial's value; 5 a pair's name; 6 a groove's; 7 what a value does */
PH_EXPORT const char *ph_text(int kind, int a, int b)
{
    char *t = ph.text;
    int id;
    t[0] = 0;
    switch (kind) {
    case 0: put_s(t, thing_of(a & 3)); break;
    case 1: put_s(t, SHORT[core.p[a >> 1 & 3].what[a & 1]]); break;
    case 2: id = core.p[a >> 1 & 3].what[a & 1]; put_value(t, id, core.v[id]); break;
    case 3: put_s(t, WHOLE[a]); break;
    case 4: put_value(t, a, (float)b); break;
    case 5: put_s(t, QT_THING[a].name); break;
    case 6: put_s(t, QT_GROOVE[a].name); break;
    case 7: put_s(t, SK_PAR[a].say); break;
    default: break;
    }
    return t;
}

/* the line a pane goes round, as it stands now: TRAIL points, x then y */
PH_EXPORT int ph_points(void) { return TRAIL; }
PH_EXPORT const float *ph_path(int pane)
{
    int n = core.p[pane & 3].len[core.p[pane & 3].side & 1], k;
    for (k = 0; k < TRAIL; k++)
        qt_point(&core, pane & 3, (uint32_t)((n > 0 ? n - 1 : 0) * k / (TRAIL - 1)) << QT_FRAC, &ph.path[2 * k], &ph.path[2 * k + 1]);
    return ph.path;
}

/* a square whose sound is turned all the way down: whatever a hand does in it, nothing is heard. Not one that moves that level itself */
static int silent(int pane)
{
    int a, lane, some = 0;
    for (a = 0; a < 2; a++) {
        int p = core.p[pane].what[a];
        lane = qt_lane(p);
        if (lane < 0 || p >= T_LKICK || core.want[T_LKICK + lane] > 9.5f)
            return 0;
        some = 1;
    }
    return some;
}

/* the bar that plays now, of the sound a pane is about: 16 places, 0 nothing, 1 soft, 2 a hit, 3 loud. A phrase of another length than a bar
 * stands differently in every one, and START and MANY move it: this is what is played, not what is written */
static void bar_of(int lane, float *s)
{
    const k_lane *l = &core.b.lane[lane];
    uint32_t from = (core.b.step ? core.b.step - 1u : 0u) & ~15u;
    k_read_t r;
    int k;
    for (k = 0; k < 16; k++) {
        s[k] = 0.0f;
        if (l->cut < 0)
            continue;
        k_read(&K_PHRASE[l->phrase], &l->how, from + (uint32_t)k, &r);
        s[k] = r.c == '.' ? 0.0f : r.c == 'o' ? 1.0f : r.c == 'X' ? 3.0f : 2.0f;
    }
}

/* what the page draws from: 8 about all of it, then 24 a pane (the page's Q names them), then for each pane whether it is silent (1: turned down, 2: it sits out a while), its bar
 * (bar_of), and at the end whether the four wait for the next one to start over */
PH_EXPORT int ph_state_n(void) { return (int)(sizeof ph.st / sizeof ph.st[0]); }
PH_EXPORT const float *ph_state(void)
{
    float *s = ph.st;
    int i, a;
    s[0] = core.rec;
    s[1] = (float)core.rec_n * (float)QT_POINT / P_SR;
    s[2] = (float)shown_step;
    s[3] = core.stopped;
    s[4] = core.fit;
    s[5] = core.groove;
    s[6] = core.v[T_TEMPO];
    s[7] = core.b.lane[KL_FLOOR].lit;
    for (i = 0; i < QT_PANES; i++) {
        const qt_pane *q = &core.p[i];
        int n = q->len[q->side & 1], lane = qt_lane(q->what[0]);
        s = ph.st + 8 + 24 * i;
        s[0] = q->now[0];
        s[1] = q->now[1];
        s[2] = q->loop;
        s[3] = q->held;
        s[4] = q->at;
        s[5] = q->speed;
        s[6] = q->way;
        s[7] = q->size;
        s[8] = q->smooth;
        s[9] = q->what[0];
        s[10] = q->what[1];
        s[11] = n ? (float)(q->pos >> 10) / (float)((uint32_t)n << (QT_FRAC - 10)) : 0.0f;
        s[12] = core.b.lane[lane < 0 ? KL_FLOOR : lane].lit;
        s[13] = qt_lasts(&core, i);
        s[14] = q->had;
        s[15] = q->side;                 /* from here: what the line depends on */
        s[16] = (float)n;
        for (a = 0; a < 2; a++) {
            s[17 + a] = q->off[a];
            s[19 + a] = q->mid[q->side & 1][a];
        }
        s[21] = n ? (float)core.tape[i][q->side & 1][n / 3].x : 0.0f;
        s[22] = n ? (float)core.tape[i][q->side & 1][n / 2].y : 0.0f;
        s[23] = (float)(core.touched >> i & 1u && core.rec == 2);
        ph.st[8 + 24 * QT_PANES + i] = silent(i) ? 1.0f : rests(i) ? 2.0f : 0.0f;
        bar_of(lane < 0 ? KL_FLOOR : lane, ph.st + 8 + 25 * QT_PANES + 16 * i);
    }
    ph.st[8 + 41 * QT_PANES] = core.top;
    return ph.st;
}

/* SAVE, as its button does it; the page keeps the object. 0: not now, a take is running */
PH_EXPORT int ph_keep(void)
{
    if (core.rec)
        return 0;
    keep_all();
    return plat_store_save(OBJ_SETTINGS, &set, sizeof set) >= 0;
}

/* all of it again from what the store holds, or as it came when that is nothing. The page has stopped it first: nothing clicks */
PH_EXPORT void ph_again(void)
{
    uint32_t i;
    for (i = 0; i < SK_MEM_FLOATS; i++)
        sk_mem[i] = 0.0f;                /* (the echo of what was) */
    order_out = order_in;
    ui.stop = 0;
    ui.at = 0;
    app_init();
    gain_now = 0.0f;
}

/* for the test */
PH_EXPORT uint32_t ph_bad(void) { return out_bad; }
PH_EXPORT float ph_value(int id) { return core.v[id]; }
