// SPDX-License-Identifier: MPL-2.0
// TENEMENT with the looper for the hands, in an AudioWorklet. The page's messages are lists of calls to page.c's pg_* functions, made between two
// quanta; what it draws from goes back some thirty times a second, the rows and their lines only when they have changed.
// Kept here: a scene's loops while another scene plays, and the steps UNDO goes back.
const EVERY = 11, STEPS = 16;
class Hands extends AudioWorkletProcessor {
  constructor({ processorOptions: { module, sets, scene, still, ways } }) {
    super();
    this.q = 0; this.log = [];                               // blocks of sound so far, and what was asked before which of them: a session (session.js)
    const ex = this.ex = /** @type {import("./orders.js").Engine} */ (/** @type {unknown} */ (new WebAssembly.Instance(module, {}).exports));
    this.lr = ex.pg_init(1);
    if (!ways) ex.pg_set(16, 1);                             // (a session from before 2026-12-31: a dial turned others on then)
    if (!(ways >= 3)) ex.pg_set(17, 1);                      // (and before ways 3 no take had anything drawn on its steps)
    if (!(ways >= 4)) ex.pg_set(18, 1);                      // (and before ways 4 an open preset stayed where it was in the mix, and a caught one came back over one that was pressed)
    [this.N, this.HEAD, this.LOOP, this.LOOPS, this.DIAL, this.FIELDS, this.LAYERS, this.ROW] = Array.from({ length: 8 }, (_, k) => ex.pg_count(k));
    [this.STAY, this.PT] = [17, 20].map((k) => ex.pg_count(k));
    this.setN = ex.pg_kept_n(); this.OFF = ex.pg_kept_at(2);
    this.sets = new Map();                                   // a scene's loops, as they were when it was left
    for (const [s, b] of Object.entries(sets ?? {})) if (ex.pg_fits(b.length)) this.sets.set(+s, b);
    this.scene = ex.pg_scene();
    if (this.sets.has(scene)) { this.put(this.sets.get(scene)); ex.pg_back(1); this.scene = ex.pg_scene(); }
    if (still !== false) ex.pg_do(this.STAY, still ? 1 : 0, 0);
    this.back = [];
    this.wait = 0; this.lines = 0; this.rev = -1; this.words = []; this.bigs = -1; this.saveIn = 0; this.saved = -1; this.gain = 0; this.want = 1;
    this.port.onmessage = (/** @type {MessageEvent<import("./orders.js").Order[]>} */ { data }) => { this.log.push([this.q, data]); for (const m of data) if (m[0] !== "note") this.call(m); };
  }
  bytes() { return new Uint8Array(this.ex.memory.buffer); }
  put(b) { this.bytes().set(b, this.ex.pg_kept()); this.ex.pg_fit(b.length); }
  take() { const p = this.ex.pg_kept(); return this.bytes().slice(p, p + this.setN); }
  same(a) {                                                  // the loops, not which one is open or how the dials stand
    const b = this.take(), from = this.ex.pg_kept_at(1), at = this.ex.pg_kept_at(0);
    for (let i = at; i < at + 3; i++) if (a[i] !== b[i]) return false;
    for (let i = from; i < b.length; i++) if (a[i] !== b[i]) return false;
    return true;
  }
  call([f, ...a]) {
    const ex = this.ex;
    if (f === "mark") { const top = this.back.at(-1); if (!top || !this.same(top) || top[this.OFF] !== this.take()[this.OFF]) { this.back.push(this.take()); if (this.back.length > STEPS) this.back.shift(); } }   // (before a gesture)
    else if (f === "undo") {
      const woke = ex.pg_woke();                             // sounds that were off, and a hand on their dials has brought back: a step too
      while (this.back.length && this.same(this.back.at(-1)) && !(this.back.at(-1)[this.OFF] & woke)) this.back.pop();
      const b = this.back.pop();
      if (b) { this.put(b); ex.pg_back(0); if (b.outs) { ex.pg_set(5, b.outs[2]); ex.pg_outs(b.outs[0], b.outs[1], b.outs[3]); } }
      ex.pg_doze(b ? b[this.OFF] : 255);
      this.port.postMessage({ undone: !!b || !!woke });
    } else if (f === "empty") { this.sets.clear(); this.back = []; this.put(new Uint8Array(this.setN)); ex.pg_back(0); this.port.postMessage({ emptied: true }); }
    else if (f === "save") this.saveIn ||= 1;
    else {
      const state = () => new Float32Array(ex.memory.buffer, ex.pg_state(), this.N), s = state(), was = [s[18], s[46], s[11], ex.pg_goes()], got = ex[f](...a), heard = got >= 0 && !!(state()[47] >> got & 1);
      if ((f === "pg_take" || f === "pg_aside") && heard && this.back.length) this.back.at(-1).outs = was;   // (who was off or alone is in the loop now: Undo puts them off again)
      if (["pg_take", "pg_grab", "pg_aside", "pg_last", "pg_lift", "pg_copy", "pg_home", "pg_here"].includes(f)) this.port.postMessage({ did: f, got, heard, waits: state()[48] });
    }
    if (f !== "save") this.saveIn = 25;
  }
  text(...a) { return this.read(this.ex.pg_text(...a)); }
  read(p) {
    const b = new Uint8Array(this.ex.memory.buffer);
    let s = "";
    for (let i = p; b[i]; i++) s += String.fromCharCode(b[i]);
    return s;
  }
  moved() {                                                  // another scene has landed: its own loops come, the others stay where they were made
    const to = this.ex.pg_scene();
    if (to === this.scene) return;
    this.sets.set(this.scene, this.take());
    this.port.postMessage({ store: this.sets.get(this.scene), scene: this.scene, aside: true });
    this.scene = to; this.back = [];
    this.put(this.sets.get(to) ?? new Uint8Array(this.setN));
    this.ex.pg_back(0);
    this.saveIn = 5;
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
  tell() {
    const { ex } = this;
    this.moved();
    const st = new Float32Array(ex.memory.buffer, ex.pg_state(), this.N).slice(), m = { st, undo: this.back.length || (ex.pg_woke() ? 1 : 0) };
    const words = this.about();
    if (words) { m.presets = words.slice(0, 3); m.fields = Array.from({ length: this.FIELDS }, (_, k) => words.slice(3 + 3 * k, 6 + 3 * k)); }
    if (st[2] >> 2 !== this.bigs) { this.bigs = st[2] >> 2; m.bigs = [0, 1, 2, 3].map((k) => [0, 1, 2, 3].map((q) => this.text(5, k, q))); }   // (a scene's own, and they never change)
    const rev = `${ex.pg_rev()},${st[5]},${st[2]}`, is = `${rev},${ex.pg_rows_is()}`;
    if (is !== this.rows && ++this.lines >= 3) {              // the rows of the loop that is open
      this.lines = 0; this.rows = is; if (rev !== this.rev) { this.rev = rev; this.saveIn ||= 40; }
      const n = ex.pg_rows_n(), r = new Int32Array(ex.memory.buffer, ex.pg_rows(), n * this.ROW), rows = [], taps = [], signs = [], holes = [], points = this.PT * st[this.HEAD + this.LOOP * st[5] + 1];
      for (let i = 0; i < n; i++) [rows, taps, signs, holes][r[i * this.ROW]].push(r.slice(i * this.ROW, (i + 1) * this.ROW));
      m.rows = rows.map((q) => ({ id: q[1], lane: q[2], f: q[3], lock: q[4], smooth: q[5], rest: q[6], amount: q[7], shift: q[8], asleep: q[9], part: q[11], now: q[10], name: this.text(6, q[1], 0),
        line: q[2] === 7 ? null : (() => { const p = ex.pg_line(q[1]); return new Int8Array(ex.memory.buffer, p, points).slice(); })(),
        taps: taps.filter((t) => t[2] === q[1]).map((t) => ({ id: t[1], a: t[3], n: t[4], v: t[5] })) }));
      m.signs = signs.map((q) => ({ id: q[1], lane: q[2], part: q[3], at: q[4], on: q[5], bent: !!q[6], name: this.text(10, q[1], 0) }));   // the presets put in
      m.block = this.opened();
      m.holes = Array.from({ length: 16 }, (_, b) => holes[0][1 + (b >> 1)] >>> (b & 1 ? 16 : 0) & 0xffff);   // the 16ths left out, bit by bit, a number a bar
      m.open = st[5];
    }
    if (this.saveIn && !--this.saveIn) { m.store = this.take(); m.scene = this.scene; m.still = !!st[12]; }
    m.q = this.q; if (this.log.length) { m.log = this.log; this.log = []; }
    this.port.postMessage(m);
  }
  process(_, [out]) {
    const n = out[0].length, ex = this.ex;
    ex.pg_render(n);
    const a = new Float32Array(ex.memory.buffer, this.lr, 2 * n), r = out[1] ?? out[0];
    for (let i = 0; i < n; i++) {
      if (this.gain < .676) this.gain = Math.min(.676, this.gain + .676 / 2205);   // as loud as TENEMENT's own page; it comes in over 50 ms
      out[0][i] = a[2 * i] * this.gain; r[i] = a[2 * i + 1] * this.gain;
    }
    if (++this.wait >= EVERY) { this.wait = 0; this.tell(); }
    this.q++;
    return true;
  }
}
registerProcessor("hands", Hands);
