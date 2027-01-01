// SPDX-License-Identifier: MPL-2.0
// TENEMENT's firmware in an AudioWorklet, for the page beside it. The page's messages are calls to web.c's ph_* functions, made between two
// quanta; what it draws from goes back some thirty times a second, the words and the open loop's rows only when they have changed.
// The looper's own (loops.h's pg_* functions): a scene's loops are kept here while another scene plays, and so are the steps UNDO goes back.
const EVERY = 11, STEPS = 16, WAIT = 5, OLD = 16, PLAIN = 17, BURIED = 18, CAUGHT = ["pg_take", "pg_grab", "pg_catch", "pg_aside", "pg_last", "pg_lift", "pg_copy", "pg_home", "pg_here"];
class Pocket extends AudioWorkletProcessor {
  constructor({ processorOptions: { module, store, fresh, sets, wait, trim, ways, of } }) {
    super();
    this.q = 0; this.log = []; this.busy = this.wasBusy = 0;   // blocks of sound so far, and what was asked before which of them: a session (session.js)
    const stub = new Proxy({}, { get: () => () => 0 });
    const ex = this.ex = /** @type {import("./orders.js").Engine} */ (/** @type {unknown} */ (new WebAssembly.Instance(module, { wasi_snapshot_preview1: stub, env: stub }).exports));
    if (ex._initialize) ex._initialize();
    [this.FIELDS, this.ABOUT, this.EACH, this.station] = [9, 13, 14, 16].map((k) => ex.ph_count(k));
    if (store) {
      new Uint8Array(ex.memory.buffer, ex.web_store(0), store.length).set(store);
      ex.web_store_set_len(0, store.length);
    }
    ex.web_master(2800);                                    // as loud as the FM-1 page starts: the two are to sound the same
    ex.web_boot();
    if (fresh) ex.ph_fresh();
    this.old = !ways; this.plain = !(ways >= 3); this.buried = !(ways >= 4); this.asBefore();
    this.trim(trim);
    this.beat = 0;
    [this.N, this.HEAD, this.LOOP, this.LOOPS, , this.FIELDS, , this.ROW, this.PT] = Array.from({ length: 9 }, (_, k) => ex.pg_size(k));
    this.setN = ex.pg_kept_n(); this.OFF = ex.pg_kept_at(2); this.back = []; this.saveIn = 0; this.lines = 0;
    this.shelf(sets);
    this.anew();
    if (of >= 0) ex.pg_scene_is(of);                        // home had moved on by itself, and the loops had come along: they still do
    this.scene = ex.pg_scene();
    this.lay(wait);
    this.keep = false;
    this.dials = ex.ph_count(10);
    this.turn = null;                                       // another state to go over to, when what plays has faded out
    this.why = -1;                                          // the dial a finger is on: the page says why it is where it is
    this.port.onmessage = (/** @type {MessageEvent<import("./orders.js").Order[]>} */ { data }) => {
      if ("why" in data) { this.why = data.why; this.asked = 0; return; }   // (only looks: no part of a session)
      this.log.push([this.q, data]);
      for (const [f, ...a] of data) {
        if (f === "note") continue;                          // (for the session only: where on the page they are)
        if (f === "keep") this.keep = true;
        else if (this.loops(f, a)) { /* (the looper's) */ }
        else if (f === "over") { ex.ph_do(a[2], 0, 1); this.turn = { in: 45, store: a[0], keep: a[1], fresh: a[3], wait: a[4], sets: a[5], guest: a[6], trim: a[7] }; }
        else { ex[f](...a); if (f === "ph_do" && a[0] === 22 && a[1]) this.threw(); }
      }
    };
  }
  trim(t) { for (let l = 0; l < 6; l++) this.ex.ph_do(29, l, Math.round(+t?.[l]) || 0); }   // how loud each of the six places is, whatever sound is in it: the page keeps it
  asBefore() { if (this.old) this.ex.pg_set(OLD, 1); if (this.plain) this.ex.pg_set(PLAIN, 1); if (this.buried) this.ex.pg_set(BURIED, 1); }   // a session from before 2026-12-31 (it says no ways): a dial turned others on then. One from its first half (ways 2): no take had steps drawn (scenes.h, ROWS). Ways 3: an open preset stayed where it was in the mix, and a caught one came back over one that was pressed. They are played as they were
  trims() { const s = new Float32Array(this.ex.memory.buffer, this.ex.ph_state(), this.ex.ph_state_n()); return [0, 1, 2, 3, 4, 5].map((l) => s[this.ABOUT + this.EACH * l + 57]); }
  anew() { this.words = []; this.board = ""; this.rev = -1; }
  /* the loops of every scene, as bytes: the one that plays has its own in the engine, the rest are here */
  shelf(sets) { this.sets = new Map(); for (const [s, b] of Object.entries(sets ?? {})) if (this.ex.pg_fits(b.length)) this.sets.set(+s, b); }
  bytes() { return new Uint8Array(this.ex.memory.buffer); }
  put(b, all) { this.bytes().set(b ?? new Uint8Array(this.setN), this.ex.pg_kept()); if (b) this.ex.pg_fit(b.length); this.ex.pg_back(all ? 1 : 0); this.rev = -1; }
  take() { const p = this.ex.pg_kept(); return this.bytes().slice(p, p + this.setN); }
  lay(wait) { this.put(this.sets.get(this.scene)); this.back = []; this.ex.pg_set(WAIT, wait ? 1 : 0); }
  numbers() { return new Float32Array(this.ex.memory.buffer, this.ex.pg_state(), this.N); }
  any() { const s = this.numbers(); for (let i = 0; i < this.LOOPS; i++) if (s[this.HEAD + this.LOOP * i + 6]) return true; return false; }
  same(a) {                                                 // the loops, not which one is open or how the dials stand
    const b = this.take(), from = this.ex.pg_kept_at(1), at = this.ex.pg_kept_at(0);
    for (let i = at; i < at + 3; i++) if (a[i] !== b[i]) return false;
    for (let i = from; i < b.length; i++) if (a[i] !== b[i]) return false;
    return true;
  }
  mark() { const top = this.back.at(-1); if (!top || !this.same(top) || top[this.OFF] !== this.take()[this.OFF]) { this.back.push(this.take()); if (this.back.length > STEPS) this.back.shift(); } }   // (before a gesture)
  loops(f, a) {                                             // a message about them? true, and it is done
    if (f === "mark") this.mark();
    else if (f === "undo") {
      const woke = this.ex.pg_woke();                       // sounds that were off, and a hand on their dials has brought back: a step too
      while (this.back.length && !this.back.at(-1).one && this.same(this.back.at(-1)) && !(this.back.at(-1)[this.OFF] & woke)) this.back.pop();
      const b = this.back.pop(), wait = this.numbers()[11];
      if (b) { this.put(b); this.ex.pg_set(WAIT, b.outs ? b.outs[2] : wait); if (b.outs) this.ex.pg_outs(b.outs[0], b.outs[1], b.outs[3]); }
      if (b?.one) { this.bytes().set(b.one, this.ex.pg_one(-1)); this.ex.pg_one_was(); }
      this.ex.pg_doze(b ? b[this.OFF] : 255);
      this.port.postMessage({ undone: !!b || !!woke });
    } else if (f === "pg_reset") {                          // one sound as its preset made it. The step back has that sound too, not only the loops
      const b = this.take(), p = this.ex.pg_one(a[0]); b.one = this.bytes().slice(p, p + this.ex.pg_one_n());
      const got = this.ex.pg_reset(a[0]);
      if (got >= 0) { this.back.push(b); if (this.back.length > STEPS) this.back.shift(); }
      this.port.postMessage({ reset: got, lane: a[0] });
    } else if (f === "sets") { this.shelf(a[0]); this.lay(a[1]); }   // (all of them at once: none, or the ones from before)
    else if (CAUGHT.includes(f)) {
      const s = this.numbers(), was = [s[18], s[46], s[11], this.ex.pg_goes()], got = this.ex[f](...a), heard = got >= 0 && !!(this.numbers()[47] >> got & 1);
      if (["pg_take", "pg_catch", "pg_aside"].includes(f) && heard && this.back.length) this.back.at(-1).outs = was;   // (who was off or alone is in the loop now: UNDO puts them off again)
      this.port.postMessage({ did: f, got, heard, waits: this.numbers()[48] });   // (waits: there was no loop for it, and it is kept until one makes way)
    }
    else if (f.startsWith("pg_")) this.ex[f](...a);
    else return false;
    this.saveIn = 25;
    return true;
  }
  moved() {                                                 // another scene has landed: its own loops come, the others stay where they were made
    const to = this.ex.pg_scene();
    if (to === this.scene) return;
    const wait = this.numbers()[11], b = this.any() ? this.take() : null;
    if (b) this.sets.set(this.scene, b); else this.sets.delete(this.scene);
    this.port.postMessage({ set: b, scene: this.scene, wait });
    this.scene = to; this.lay(wait);
  }
  opened() {                                                // the preset that is open in the loop, and what it is made of (loops.h's pg_block); null: none is
    const { ex } = this, r = new Int32Array(ex.memory.buffer, ex.pg_block(), 12).slice(), [id, lane, part, at, len, bent, , many, bits, written, round, front] = r;
    if (id < 0) return null;
    const says = (...a) => this.read(ex.pg_block_says(...a)), all = new Int32Array(ex.memory.buffer, ex.pg_block(), 12 + 6 * many).slice(12), dials = [], list = [];
    for (let i = 0; i < many; i++) {
      const [f, lo, hi, v, pick, lined] = all.slice(6 * i, 6 * i + 6);
      dials.push({ f, lo, hi, v, pick, lined: !!lined, name: says(0, f, 0), says: says(1, f, 0), line: pick ? null : new Uint8Array(ex.memory.buffer, ex.pg_block_line(f), len).slice() });
    }
    for (let k = 0, w; (w = ex.pg_block_what(k)) >= 0; k++) list.push([w, says(3, k, 0)]);
    return { id, lane, part, at, len, bent: !!bent, bits, written, round, front: !!front, name: says(4, 0, 0), dials, list };
  }
  told(m) {                                                 // what the page draws the looper from
    const { ex } = this;
    const lp = m.lp = this.numbers().slice(), rev = `${ex.pg_rev()},${lp[5]},${lp[2]}`, is = `${rev},${ex.pg_rows_is()}`;
    m.steps = this.back.length || (ex.pg_woke() ? 1 : 0);
    if (is !== this.rows && ++this.lines >= 3) {            // the rows of the loop that is open
      this.lines = 0; this.rows = is; if (rev !== this.rev) { this.rev = rev; this.saveIn ||= 40; }
      const n = ex.pg_rows_n(), r = new Int32Array(ex.memory.buffer, ex.pg_rows(), n * this.ROW), rows = [], taps = [], signs = [], holes = [], points = this.PT * lp[this.HEAD + this.LOOP * lp[5] + 1];
      for (let i = 0; i < n; i++) [rows, taps, signs, holes][r[i * this.ROW]].push(r.slice(i * this.ROW, (i + 1) * this.ROW));
      m.rows = rows.map((q) => ({ id: q[1], lane: q[2], f: q[3], lock: q[4], smooth: q[5], rest: q[6], amount: q[7], shift: q[8], asleep: q[9], part: q[11], now: q[10], name: this.text(23, q[1], 0),
        line: q[2] === 7 ? null : new Int8Array(ex.memory.buffer, ex.pg_line(q[1]), points).slice(),
        taps: taps.filter((t) => t[2] === q[1]).map((t) => ({ id: t[1], a: t[3], n: t[4], v: t[5] })) }));
      m.signs = signs.map((q) => ({ id: q[1], lane: q[2], part: q[3], at: q[4], on: q[5], bent: !!q[6], name: this.text(20, q[1], 0) }));   // the presets put in
      m.block = this.opened();
      m.holes = Array.from({ length: 16 }, (_, b) => holes[0][1 + (b >> 1)] >>> (b & 1 ? 16 : 0) & 0xffff);   // the 16ths left out, bit by bit, a number a bar
    }
    if (this.saveIn && !--this.saveIn) { m.set = this.any() ? this.take() : null; m.scene = this.scene; m.wait = lp[11]; }
  }
  threw() {                                                 // what a throw did, for the page's quiet line: numbers, and of an envelope or an LFO the dial that went furthest, as it was and as it is
    const d = Array.from(new Int16Array(this.ex.memory.buffer, this.ex.ph_threw(), 8));
    this.port.postMessage({ threw: d, of: d[0] < 3 ? [this.text(12, d[3], 0), this.text(25, d[3], d[4]), this.text(25, d[3], d[5])] : null });
  }
  text(...a) { return this.read(this.ex.ph_text(...a)); }
  read(p) {
    const b = new Uint8Array(this.ex.memory.buffer);
    let s = "";
    for (let i = p; b[i]; i++) s += String.fromCharCode(b[i]);
    return s;
  }
  /* a session shared from here or from HANDS, on a clean start: its loops, and the take, the dials and what was off as they stood */
  guest({ sets, scene, still, mode, p }) {
    const { ex } = this, STAY = 23, OUT = 28;
    ex.ph_begin(mode ?? 0);
    this.shelf(sets); this.back = [];
    this.put(this.sets.get(scene), 1);
    if (Array.isArray(p)) p.forEach((v, k) => ex.ph_p_set(k, v));
    const off = this.sets.get(scene)?.[this.OFF];
    for (let l = 0; l < 6; l++) if (off >> l & 1) ex.ph_do(OUT, l, 2);
    ex.ph_do(STAY, still ? 1 : 0, 0);
  }
  over({ store, keep, fresh, wait, sets, guest, trim }) {                                   // what was goes back to the page (if it wants it), what is asked for comes: the store given, or a clean start with what is kept
    const ex = this.ex, bytes = () => new Uint8Array(ex.memory.buffer);
    let before = null; const trims = this.trims();
    this.moved(); if (this.any()) this.sets.set(this.scene, this.take()); else this.sets.delete(this.scene);   // the loops stay, whatever comes
    if (keep && ex.ph_keep()) { const p = ex.web_store(0); before = bytes().slice(p, p + ex.web_store_len(0)); }
    if (fresh) ex.ph_fresh();
    else {
      if (store) bytes().set(store, ex.web_store(0));
      ex.web_store_set_len(0, store ? store.length : 0);
      ex.ph_again();
    }
    this.asBefore();
    const mine = sets || guest ? Object.fromEntries(this.sets) : null;   // (the loops go too: the page has them now, and what was still to be told of them is in there)
    if (mine) { this.saveIn = 0; if (sets) this.shelf(sets); }
    this.anew();
    if (guest) { this.guest(guest); this.scene = ex.pg_scene(); } else { this.scene = ex.pg_scene(); this.lay(wait); }
    this.trim(trim);
    this.port.postMessage({ before, mine, trims, over: true });
    this.keep = true;                                       // and what is here now is what is kept
  }
  /* the words about the sound in hand, all of them, when any is another one than the page was told (loops.h's pg_words); else null */
  about() {
    const b = this.bytes(), p = this.ex.pg_words(), was = this.words;
    let i = 0, t = "";
    while (b[p + i] && b[p + i] === was[i]) i++;
    if (!b[p + i] && i === was.length) return null;
    while (b[p + i]) i++;
    this.words = b.slice(p, p + i);
    for (const c of this.words) t += String.fromCharCode(c);
    return t.split("\n");
  }
  tell() {
    this.moved();                                            // (first: all of a message is about one moment)
    const { ex, FIELDS } = this, f = (p, n) => new Float32Array(ex.memory.buffer, p, n).slice(), m = { st: f(ex.ph_state(), ex.ph_state_n()) }, s = m.st;
    const words = this.about();
    if (words) { m.names = words.slice(0, 4); m.fields = Array.from({ length: FIELDS }, (_, k) => words.slice(4 + 4 * k, 8 + 4 * k)); }
    if (s[8] >> 2 === this.station) {                       // what the station's board says
      const board = [0, 1, 2, 3, 4, 5].map((l) => [this.text(19, l, 0), this.text(19, l, 1)]);
      if (board.join() !== this.board) { this.board = board.join(); m.board = board; }
    }
    const quiet = Array.from({ length: ex.pg_quiet(-1) }, (_, p) => ex.pg_quiet(p)); if (quiet.join() !== this.quiet) { this.quiet = quiet.join(); m.quiet = quiet; }
    const says = this.text(24, 0, 0); if (says !== this.says) m.now = this.says = says;   // what the state does just now, with what FROM has in it
    if (this.why >= 0 && this.asked++ % 5 === 0) {           // some six times a second
      const is = f(ex.ph_why(this.why), 8);
      m.why = { f: this.why, named: this.ex.ph_named(this.why), is, set: this.text(25, this.why, Math.round(is[0])), plays: this.text(25, this.why, Math.round(is[7])) };
    }
    const grid = new Int16Array(ex.memory.buffer, ex.ph_steps(), 6 + 6 * 32); if (!this.grid || grid.some((v, k) => v !== this.grid[k])) this.grid = m.grid = grid.slice();   // (the rows of the steps in hand)
    this.told(m);
    m.q = this.q; if (this.log.length) { m.log = this.log; this.log = []; }
    if (this.keep && ex.ph_keep()) {
      this.keep = false;
      m.of = ex.pg_scene();
      m.store = new Uint8Array(ex.memory.buffer, ex.web_store(0), ex.web_store_len(0)).slice();
    }
    if (m.store || "scene" in m) m.stands = { set: this.take(), scene: this.scene, still: m.lp[12] ? 1 : 0, trim: this.trims(), mode: ex.ph_state_of(s[0], 0), p: Array.from({ length: this.dials }, (_, k) => ex.ph_p(k)) };   // (for whoever opens this session again: session.js)
    this.port.postMessage(m);
  }
  process(inputs, [out]) {
    const n = out[0].length, ex = this.ex, from = Date.now();
    if (this.turn && !--this.turn.in) { const t = this.turn; this.turn = null; this.over(t); }
    ex.web_render(n);
    out[0].set(new Float32Array(ex.memory.buffer, ex.web_out_l(), n));
    if (out[1]) out[1].set(new Float32Array(ex.memory.buffer, ex.web_out_r(), n));
    if (++this.beat >= EVERY) { this.beat = 0; this.tell(); }
    this.q++; this.busy += Date.now() - from;                // (a clock of whole ms: true enough over ten seconds)
    if (this.q % 3445 === 0) { const b = Math.round(this.busy * sampleRate / (10 * n * 3445)); if (Math.abs(b - this.wasBusy) > 4) this.log.push([this.q, [["load", this.wasBusy = b]]]); this.busy = 0; }
    return true;
  }
}
registerProcessor("pocket", Pocket);
