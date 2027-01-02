/* SPDX-License-Identifier: MPL-2.0 */
/* pocket/thumbs3d/drift.h - included by thumbs/page.c: DRIFT, and which tiles are read on a 16th. What plan.h says, done to the cube that plays.
 * DRIFT as THUMBS has it is DW_ALL and DN_BAR: every flicked row a tile on, as the bar begins. */
static uint32_t at_row(int ring)         /* who is at a row now (owner.h) */
{
    return (t.hand == ring ? 1u << OW_FINGER : 0u) | (wrecked() ? 1u << OW_WRECK : 0u) | (t.doing == TH_SOLVE ? 1u << OW_SOLVE : 0u) | (t.doing == TH_HOMING ? 1u << OW_UNDO : 0u);
}
static int heard(int cell) { return now()->at[cell].hit && !(muted() >> plays(now(), cell) & 1u); }
static int row_heard(int ring) { int p, n = 0; for (p = 0; p < 16; p++) n += heard(cb_ring[ring][p]); return n; }
static uint32_t flicked(pl_queue *q, const int8_t *spin)   /* the rows that go on by themselves and may. One that wasn't among them is now the last */
{
    uint32_t rows = 0;
    int r;
    for (r = 0; r < CB_RINGS; r++) {
        q->flicked[r] = !spin[r] ? 0 : q->flicked[r] ? q->flicked[r] : ++t.flicks;
        if (q->rest[r]) q->rest[r]--;
        if (spin[r] && ow_wins(at_row(r), OW_DRIFT)) rows |= 1u << r;
    }
    return rows;
}
static uint32_t due(const pl_queue *q, uint32_t rows, uint32_t at)   /* and which of them do so now */
{
    const pl_choice *p = &t.s.plan;
    uint32_t ready = 0;
    int r;
    switch ((pl_when)p->when) {
    case DN_BAR: ready = at & 15u ? 0 : rows; break;
    case DN_BEAT: ready = at & 3u ? 0 : rows; break;
    case DN_HIT:
        for (r = 0; r < CB_RINGS; r++) { if (t.pushed >> r & 1 && !q->rest[r]) ready |= rows & 1u << r; if (!row_heard(r)) rows &= ~(1u << r); }   /* (one that is silent has no hit to push it, and the others don't wait for it) */
        break;
    case DN_N: break;
    }
    if (p->who == DW_ALL || !rows) return ready;
    r = pl_turn_of(q, rows);
    return ready & 1u << r;
}
static void drifts(uint32_t at)
{
    static const int BENDS = 1;
    int k, r;
    t.shoved = 0;
    for (k = 0; k <= BENDS; k++) {
        pl_queue *q = &t.queue[k];
        const int8_t *spin = k == BENDS ? t.bend_spin : t.spin;
        const uint32_t go = due(q, flicked(q, spin), at);
        for (r = 0; r < CB_RINGS; r++) {
            if (!(go >> r & 1)) continue;
            if (k == BENDS) turn_bends(r, spin[r]); else turn(r, spin[r]);
            q->last = q->flicked[r]; q->rest[r] = 4;
            if (t.s.plan.when == DN_HIT && k != BENDS) t.shoved = 1;
        }
    }
    t.pushed = 0;
}
static int reading(uint32_t at, int *cell)   /* the tiles of this 16th, and for the page where they are */
{
    const pl_choice *p = &t.s.plan;
    const int held = t.doing == TH_HELD && t.beat >= 0;
    int n;
    if (held) t.beat_at = t.beat;
    else if (p->sides == SD_TOGETHER) t.beat_at = (int)(at >> 2 & 3u);
    else if (!(at & 3u) || t.beat_at < 0) t.beat_at = pl_next(p, now(), t.beat_at < 0 ? PL_BEATS[p->sides] - 1 : t.beat_at);
    for (n = 0; n < CF_N; n++) t.heads[n] = n < PL_TILES[p->sides] ? (cell[n] = pl_cell(p, t.beat_at, (int)(at & 3u), n)) : -1;
    t.steps = (t.steps + 1) & 1023;
    return PL_TILES[p->sides];
}
static void noted(const int *cell, int n)   /* what was struck: its rows are pushed, and a row that gives way doesn't bring the same hit round again */
{
    int i, r, p;
    memset(t.just, 0, sizeof t.just);
    for (i = 0; i < n; i++) {
        if (!heard(cell[i])) continue;
        t.just[now()->at[cell[i]].id] = 1;
        for (r = 0; r < CB_RINGS; r++) for (p = 0; p < 16; p++) if (cb_ring[r][p] == cell[i]) t.pushed |= 1u << r;
    }
}
static int again(int cell) { return t.shoved && t.just[now()->at[cell].id]; }
