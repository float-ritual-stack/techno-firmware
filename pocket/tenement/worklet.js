// SPDX-License-Identifier: MPL-2.0
// TENEMENT's firmware in an AudioWorklet, for the page beside it. The page's messages are calls to web.c's ph_* functions, made between two
// quanta; what it draws from goes back some thirty times a second, the words and the loops' lines only when they have changed.
const EVERY = 11;
class Pocket extends AudioWorkletProcessor {
  constructor({ processorOptions: { module, store, fresh } }) {
    super();
    const stub = new Proxy({}, { get: () => () => 0 });
    const ex = this.ex = new WebAssembly.Instance(module, { wasi_snapshot_preview1: stub, env: stub }).exports;
    if (ex._initialize) ex._initialize();
    [this.FIELDS, this.ABOUT, this.EACH, this.station] = [9, 13, 14, 16].map((k) => ex.ph_count(k));
    if (store) {
      new Uint8Array(ex.memory.buffer, ex.web_store(0), store.length).set(store);
      ex.web_store_set_len(0, store.length);
    }
    ex.web_master(2800);                                    // as loud as the FM-1 page starts: the two are to sound the same
    ex.web_boot();
    if (fresh) ex.ph_fresh();
    this.wait = 0;
    this.anew();
    this.keep = false;
    this.turn = null;                                       // another state to go over to, when what plays has faded out
    this.port.onmessage = ({ data }) => {
      for (const [f, ...a] of data) {
        if (f === "keep") this.keep = true;
        else if (f === "over") { ex.ph_do(a[2], 0, 1); this.turn = { in: 45, store: a[0], keep: a[1], fresh: a[3] }; }
        else { ex[f](...a); if (f === "ph_mine") this.words = ""; }   // (it has a name now, though none of its values moved)
      }
    };
  }
  anew() { this.words = ""; this.tapes = ""; this.board = ""; }
  text(...a) {
    const p = this.ex.ph_text(...a), b = new Uint8Array(this.ex.memory.buffer);
    let s = "";
    for (let i = p; b[i]; i++) s += String.fromCharCode(b[i]);
    return s;
  }
  over({ store, keep, fresh }) {                                   // what was goes back to the page (if it wants it), what is asked for comes: the store given, or a clean start with what is kept
    const ex = this.ex, bytes = () => new Uint8Array(ex.memory.buffer);
    let before = null;
    if (keep && ex.ph_keep()) { const p = ex.web_store(0); before = bytes().slice(p, p + ex.web_store_len(0)); }
    if (fresh) ex.ph_fresh();
    else {
      if (store) bytes().set(store, ex.web_store(0));
      ex.web_store_set_len(0, store ? store.length : 0);
      ex.ph_again();
    }
    this.anew();
    this.port.postMessage({ before, over: true });
    this.keep = true;                                       // and what is here now is what is kept
  }
  tell() {
    const { ex, FIELDS, ABOUT, EACH } = this, f = (p, n) => new Float32Array(ex.memory.buffer, p, n).slice(), m = { st: f(ex.ph_state(), ex.ph_state_n()) }, s = m.st;
    const fields = s.subarray(s.length - 48 - 3 * FIELDS, s.length - 48), words = [s[2], s[ABOUT + EACH * s[2]], s[37], s[39], s[41], s[43], s[45], ...fields].join();
    if (words !== this.words) {
      this.words = words;
      m.names = [0, 1, 2, 3].map((k) => this.text(15, k, 0));
      m.fields = Array.from({ length: FIELDS }, (_, k) => [this.text(12, k, 0), this.text(13, k, 0), this.text(14, k, 0)]);
    }
    const tapes = `${s[11]},${s[47]},${Array.from({ length: 2 }, (_, p) => f(ex.ph_tape(p), 6))}`;
    if (tapes !== this.tapes) { this.tapes = tapes; m.tapes = [0, 1].map((p) => (s[11] >> 2 * p & 3 ? f(ex.ph_tape(p), 2 * ex.ph_count(15)) : null)); }
    if (s[8] >> 2 === this.station) {                       // what the station's board says
      const board = [0, 1, 2, 3, 4, 5].map((l) => [this.text(19, l, 0), this.text(19, l, 1)]);
      if (board.join() !== this.board) { this.board = board.join(); m.board = board; }
    }
    if (this.keep && ex.ph_keep()) {
      this.keep = false;
      m.store = new Uint8Array(ex.memory.buffer, ex.web_store(0), ex.web_store_len(0)).slice();
    }
    this.port.postMessage(m);
  }
  process(inputs, [out]) {
    const n = out[0].length, ex = this.ex;
    if (this.turn && !--this.turn.in) { const t = this.turn; this.turn = null; this.over(t); }
    ex.web_render(n);
    out[0].set(new Float32Array(ex.memory.buffer, ex.web_out_l(), n));
    if (out[1]) out[1].set(new Float32Array(ex.memory.buffer, ex.web_out_r(), n));
    if (++this.wait >= EVERY) { this.wait = 0; this.tell(); }
    return true;
  }
}
registerProcessor("pocket", Pocket);
