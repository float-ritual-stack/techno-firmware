// SPDX-License-Identifier: MPL-2.0
// DEPARTURES, the station: which trains there are, what the flaps say, and what happens when nobody touches it.

const WHEEL = " ABCDEFGHIJKLMNOPQRSTUVWXYZ9876543210:.-!?'&";     // the digits run backwards, so a countdown is one flap a bar
const COLS = 16, SMALL = 22, ROWS = 6;

const PLACES = ['UNDERPASS', 'NOWHERE', 'THE POOL', 'WET CLOTH', 'BOILER ROOM', 'LOST PROPERTY', 'GRAIN SILO', 'LOW BLOW', 'SWEATBOX', 'SINE WALL', 'PLATTER',
  'TENEMENT', 'SMEAR', 'GNOMON', 'NOCTURNAL', 'COAT CHECK', 'THE LONG WAY', 'SMOKING AREA', 'NIGHT BUS', 'DEAD AIR', 'ONE MORE', 'NEEDS A MINUTE', 'AFTERS',
  'SOMEWHERE DAMP', 'BED EVENTUALLY', 'THE SUBURBS', 'PIPE ORGAN', 'THE OTHER ROOM', 'QUARRY', 'OUT OF OFFICE', 'BASEMENT TWO', 'CAR PARK', 'THE SEA', 'KEBAB'];
const EXCUSES = ['PIGEON ON LINE', 'DRIVER DANCING', 'LOST ITS SHOES', 'FOG MACHINE', 'COAT QUEUE', 'ONE LAST SONG', 'TOO MUCH BASS', 'WRONG SHADOWS', 'HAVING A MOMENT', 'STILL IN THE LOO'];

const pad = (s, n) => (s + ' '.repeat(n)).slice(0, n);

class Flaps {                                          // the board itself: every card, and the noise each one makes falling
  constructor(engine) {
    this.e = engine; this.rows = [];
    for (let r = 0; r < ROWS; r++) this.rows.push([COLS, SMALL].map(n => Array.from({ length: n }, () => ({ from: 0, n: 0, t0: 0, tick: 0.04, jolt: -9 }))));
  }
  at(cell, t) {                                        // which card shows, and how far the next has fallen
    if (!cell.n || t < cell.t0) return [cell.from, 0];
    const x = (t - cell.t0) / cell.tick;
    return x >= cell.n ? [(cell.from + cell.n) % WHEEL.length, 0] : [(cell.from + Math.floor(x)) % WHEEL.length, x % 1];
  }
  // Turn a line to `text`. Starts at t, or with `land`, has its last card fall exactly at t.
  set(row, line, text, t, { land = false, quiet = false } = {}) {
    const cells = this.rows[row][line], tick = this.e.step / 3, L = WHEEL.length, plan = [];
    text = pad(text.toUpperCase(), cells.length);
    cells.forEach((cell, i) => {
      const to = Math.max(0, WHEEL.indexOf(text[i])), ends = cell.n ? (cell.from + cell.n) % L : cell.from;
      if (ends === to) return;
      let n = (to - ends + L) % L; const cut = 32; let from = ends;
      if (n > cut) { from = (to - cut + L) % L; n = cut; }
      plan.push({ cell, i, from, n, off: Math.floor(i * (line ? 0.2 : 0.5)) });
    });
    if (!plan.length) return;
    const start = land ? t - Math.max(...plan.map(p => p.off + p.n)) * tick : t, falls = new Map();
    for (const p of plan) {
      Object.assign(p.cell, { from: p.from, n: p.n, t0: start + p.off * tick, tick });
      for (let k = 1; k <= p.n; k++) { const f = falls.get(p.off + k) || [0, 0]; f[0]++; f[1] += p.i; falls.set(p.off + k, f); }
    }
    if (!quiet) for (const [k, [many, sum]] of falls) this.e.clack(start + k * tick, many, (sum / many) / cells.length * 2 - 1, line ? 0.55 : 1);
  }
}

class Station {
  constructor(engine, { rnd = Math.random, clock = () => new Date(), auto = true } = {}) {
    this.e = engine; this.rnd = rnd; this.clock = clock; this.auto = auto;
    this.flaps = new Flaps(engine); this.trains = Array(ROWS).fill(null);
    this.n = 0; this.next = 0; this.bar = -1; this.barTime = 0;
    this.want = 2; this.changed = -9; this.used = []; this.lately = []; this.events = [];
    this.beats = []; this.dir = 1; this.reshape = 16;
  }
  begin(t) { this.next = t; }
  pick(a) { return a[Math.floor(this.rnd() * a.length)]; }
  live() { return this.trains.filter(t => t && t.state !== 'gone'); }
  tell(type, t, x = {}) { this.events.push({ type, t, ...x }); }

  // Work out everything up to `until`, in audio time. Live it is called often; a render calls it once.
  advance(until) {
    while (this.next < until) {
      const s = this.n % 16, t = this.next, e = this.e;
      if (s === 0) { this.bar++; this.barTime = t; this.onBar(t); }
      if (s % 4 === 0) { this.beats.push(t); if (this.beats.length > 8) this.beats.shift(); if (e.kickOn) e.kick(t, s / 4); }
      for (const tr of this.trains) if (tr) this.play(tr, t + (s & 1 ? 0.13 * e.step : 0));
      this.n++; this.next += e.step;
    }
  }

  play(tr, t) {
    const e = this.e, k = KINDS[tr.kind], text = tr.name;
    if (!tr.ch || this.n < tr.from) return;
    if (tr.held) {                                     // stuck on one letter for as long as a finger is on it
      const u = this.n - tr.held.n;
      if (tr.kind === 'hum' ? u % 4 === 0 : u >= 8 || u % 2 === 0) { e.hit(tr.ch, tr.held.v, t, u % 4 === 0 ? 1 : 0.62, 0, u * 0.6); this.jolt(tr, tr.held.i, t); }
      if (u % 4 === 0) e.place(tr.ch, tr.near * Math.max(0.35, 1 - u / 90), Math.min(0.42, u / 60), t, 0.2, 1);
      return;
    }
    const L = k.lock || text.trimEnd().length; if (!L) return;
    if ((this.n - tr.from) % k.div) return;
    const i = Math.floor((this.n - tr.from) / k.div) % L, c = text[i] || ' ', late = tr.late / 12 * e.step, at = t + late;
    tr.pos = i; tr.posAt = at;
    if (tr.heads.length > 12) tr.heads.shift(); tr.heads.push([at, i]);
    if (c in SOUNDING) {
      if (tr.kind === 'low' && this.n % 4 === 0 && !tr.late) { this.jolt(tr, i, at); return e.hit(tr.ch, SOUNDING[c], at + e.step * 0.5, 0.55, tr.goneNow || 0); }
      const first = i === 0 || text[i - 1] === ' ' ? 1 : 0.8;
      e.hit(tr.ch, SOUNDING[c], at, first * (0.86 + 0.14 * this.rnd()), tr.goneNow || 0, tr.late); tr.last = { i, v: SOUNDING[c] };
      this.jolt(tr, i, at);
    } else if (tr.kind === 'hats' && c !== ' ') e.hit(tr.ch, 2, at, 0.16 + 0.1 * this.rnd(), tr.goneNow || 0);
    else if (c === ' ') e.rest(tr.ch, at);
  }
  jolt(tr, i, t) { const c = this.flaps.rows[tr.row][0][i]; if (c) { c.jolts = (c.jolts || []).filter(x => x > t - 0.4); c.jolts.push(t); } }

  onBar(t) {
    const bar = this.e.step * 16;
    for (const tr of this.trains) {
      if (!tr) continue;
      if (tr.state === 'coming') {
        const u = Math.min(1, (this.bar - tr.since) / tr.bars);
        if (this.bar >= tr.since && tr.ch) this.e.place(tr.ch, tr.near * (0.06 + 0.94 * u ** 1.3), 0, t, bar * 0.3);
        if (u >= 1) { tr.state = 'here'; tr.since = this.bar; }
      } else if (tr.state === 'gone') {
        const u = Math.min(1, (this.bar - tr.since + 1) / 4); tr.goneNow = Math.max(tr.goneNow, u * 0.9);
        this.e.place(tr.ch, tr.near, u, t, bar * 0.35, tr.dir);
        if (this.bar - tr.since === 3) { this.flaps.set(tr.row, 0, '', t + bar, { land: true }); this.flaps.set(tr.row, 1, '', t + bar, { land: true }); }
        if (this.bar - tr.since >= 4) { this.e.close(tr.ch, t); this.trains[tr.row] = null; continue; }
      } else if (tr.state === 'here' && tr.leaves != null && !tr.held && !tr.touching) {
        if (--tr.leaves <= 0) {
          if (!tr.excused && !tr.sure && this.rnd() < 0.34) {      // it was about to go, and then it wasn't
            tr.excused = this.pick(EXCUSES); tr.leaves = null; tr.late = 2 + Math.floor(this.rnd() * 4); tr.since = this.bar; tr.stay = 12;
          } else this.leave(tr, t);
        }
      }
      if (!(tr.state === 'gone' && this.bar - tr.since >= 3)) this.say(tr, t);
    }
    if (this.auto) this.direct(t);
  }

  // Alone, the station changes one thing at a time and is happiest nearly empty. It never touches the kick.
  direct(t) {
    if (this.typing) return;
    if (this.bar >= this.reshape) { this.reshape = this.bar + 12 + 4 * Math.floor(this.rnd() * 3); this.want = this.pick([1, 2, 2, 3, 3].filter(x => x !== this.want)); }
    const live = this.live(), quiet = this.bar - this.changed;
    if (live.length < this.want && quiet >= 4 && this.trains.some(x => !x)) {
      const have = live.map(x => x.kind);
      let c = KIND_KEYS.filter(k => !have.includes(k) && !this.used.slice(-2).includes(k));
      if (have.includes('bell') || have.includes('voice')) c = c.filter(k => k !== 'bell' && k !== 'voice');
      if (have.includes('hum')) c = c.filter(k => k !== 'voice');
      if (!live.length) c = c.filter(k => k !== 'hum' && k !== 'bell');
      if (c.length) this.call(null, { kind: this.pick(c), bars: this.pick([4, 4, 8]), t: t + this.e.step * 16, land: true });
      return;
    }
    if (quiet < 4) return;
    const idle = live.filter(x => x.state === 'here' && x.leaves == null && !x.touching && !x.held);
    const old = idle.filter(x => this.bar - x.since >= x.stay).sort((a, b) => a.since - b.since)[0]
      || (live.length > this.want && idle.filter(x => !x.mine && this.bar - x.since >= 12)[0]);
    if (old && !live.some(x => x.leaves != null)) { old.leaves = old.excused ? 4 : 8; this.changed = this.bar; this.say(old, t); }
  }

  freeRow() { const free = this.trains.map((x, i) => x ? -1 : i).filter(i => i >= 0); return free.length ? this.pick(free.slice(0, 4)) : -1; }
  name() { const c = PLACES.filter(p => !this.lately.includes(p)); const n = this.pick(c); this.lately.push(n); if (this.lately.length > 20) this.lately.shift(); return n; }

  call(row, { kind, name, bars = 4, t, land = false, mine = false } = {}) {
    if (row == null) row = this.freeRow(); if (row < 0 || this.trains[row]) return null;
    kind = kind || this.pick(KIND_KEYS.filter(k => !this.live().some(x => x.kind === k)).concat(this.live().length > 5 ? KIND_KEYS : []));
    this.used.push(kind);
    let label = name ?? this.name();
    if (KINDS[kind].lock && name == null) label = ' '.repeat(Math.floor(this.rnd() * (COLS - label.length + 1))) + label;     // where the bass falls in the bar is where its name sits on the row
    const first = land ? this.n + 16 : (Math.floor(this.n / 16) + 1) * 16;
    const tr = { row, kind, name: label, state: 'coming', from: mine ? this.n : first, since: this.bar + 1, bars, near: 0.8 + 0.2 * this.rnd(), late: 0, leaves: null, mine, goneNow: 0, heads: [],
      stay: mine ? 48 : 16 + 8 * Math.floor(this.rnd() * 4), dir: 1, time: this.clockText(bars + 40) };
    tr.ch = this.e.open(kind); this.trains[row] = tr; this.changed = this.bar;
    if (mine) this.e.place(tr.ch, tr.near * 0.2, 0, t, 0.05);
    this.flaps.set(row, 0, label, t, { land }); this.say(tr, t, { land });
    this.tell('come', t); this.e.pass(land ? t - this.e.step * 16 : t, false, 1);
    return tr;
  }
  clockText(bars) { const d = new Date(this.clock().getTime() + bars * this.e.step * 16000), z = x => String(x).padStart(2, '0'); return z(d.getHours()) + ':' + z(d.getMinutes()); }

  status(tr) {
    if (tr.show && tr.touching) return tr.show;
    if (tr.held) return 'HELD';
    if (tr.state === 'coming') return this.bar < tr.since ? 'DUE ' + tr.bars : 'DUE ' + Math.max(1, tr.bars - (this.bar - tr.since));
    if (tr.state === 'gone') return 'DEPARTED';
    if (tr.excused && tr.leaves == null && (this.bar - tr.since) % 6 < 3) return tr.excused;
    if (tr.leaves != null) return 'LEAVES ' + tr.leaves;
    return tr.late >= 1 ? Math.round(tr.late) + ' MIN LATE' : 'ON TIME';
  }
  say(tr, t, o = {}) {
    const s = this.status(tr), l = KINDS[tr.kind].label;
    this.flaps.set(tr.row, 1, s.length > 10 ? tr.time + ' ' + s : pad(tr.time + ' ' + s, SMALL - 5) + l.padStart(5), t, o);
  }

  // ---- hands
  leave(tr, t) {
    if (tr.state === 'gone') return;
    Object.assign(tr, { state: 'gone', since: this.bar, leaves: null, held: null, goneNow: 0.12, touching: false });
    this.changed = this.bar; this.e.place(tr.ch, tr.near, 0.3, t, this.e.step * 5, tr.dir);
    this.say(tr, t); this.tell('go', t); this.e.pass(t, true, 1);
  }
  back(tr, t) {                                        // caught it on the platform
    Object.assign(tr, { state: 'here', since: this.bar, goneNow: 0, sure: false, mine: true, stay: 48 });
    this.flaps.set(tr.row, 0, tr.name, t); this.e.place(tr.ch, tr.near, 0, t, 0.12); this.say(tr, t); this.tell('come', t);
  }
  tap(row, t) {
    const tr = this.trains[row];
    if (!tr) return this.call(row, { t, mine: true, bars: 2 });
    if (tr.state === 'gone') return this.back(tr, t);
    this.leave(tr, t); return tr;
  }
  hold(tr, t) { if (tr.state === 'gone') return; const f = tr.last || { i: 0, v: 0 }; tr.held = { ...f, n: this.n }; tr.mine = true; this.say(tr, t); }
  drop(tr, t) { tr.held = null; tr.leaves = null; if (tr.state !== 'gone') { this.e.place(tr.ch, tr.near, 0, t, 0.08); tr.state = 'here'; this.say(tr, t); } }
  delay(tr, min, t) { tr.late = Math.max(0, Math.min(12, min)); tr.excused = null; tr.mine = true; tr.show = tr.late < 1 ? 'ON TIME' : Math.round(tr.late) + ' MIN LATE'; this.say(tr, t); }
  move(tr, near, t) { tr.near = Math.max(0.05, Math.min(1, near)); tr.mine = true; tr.show = 'NEAR ' + Math.round(tr.near * 9); this.e.place(tr.ch, tr.near, 0, t, 0.03); this.say(tr, t); }
  settle(tr, t) { tr.touching = false; tr.show = null; if (tr.state !== 'gone') { tr.state = 'here'; tr.since = this.bar; tr.leaves = null; tr.stay = 48; this.say(tr, t); } }
  revoice(tr, kind, t) {
    this.e.close(tr.ch, t); tr.kind = kind; tr.ch = this.e.open(kind); tr.mine = true; if (tr.state === 'coming') tr.state = 'here';
    this.e.place(tr.ch, tr.near, 0, t, 0.02); this.say(tr, t);
  }
  rename(tr, name, t) { tr.name = name; this.flaps.set(tr.row, 0, name, t); }
  lastTrain(t) {                                       // everyone out, one after another, top to bottom
    const all = this.live(); all.forEach((tr, i) => { tr.leaves = null; if (!i) this.leave(tr, t); else { tr.state = 'here'; tr.sure = true; tr.leaves = i + 1; this.say(tr, t); } });
    this.want = 1; this.changed = this.bar + all.length + 4; this.reshape = this.bar + 24; return all.length;
  }
}
