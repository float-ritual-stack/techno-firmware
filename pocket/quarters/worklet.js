// SPDX-License-Identifier: MPL-2.0
// QUARTERS' firmware in an AudioWorklet, for the page beside it. The page's messages are calls to web.c's ph_* functions, made between two
// quanta; what it draws from goes back some thirty times a second, a pane's line only when it has changed, the saved object when there is one.
const EVERY = 11;
class Pocket extends AudioWorkletProcessor {
  constructor({ processorOptions: { module, store } }) {
    super();
    const stub = new Proxy({}, { get: () => () => 0 });
    const ex = this.ex = /** @type {import("./orders.js").Engine} */ (/** @type {unknown} */ (new WebAssembly.Instance(module, { wasi_snapshot_preview1: stub, env: stub }).exports));
    if (ex._initialize) ex._initialize();
    if (store) {
      new Uint8Array(ex.memory.buffer, ex.web_store(0), store.length).set(store);
      ex.web_store_set_len(0, store.length);
    }
    ex.web_master(4096);
    ex.web_boot();
    this.wait = 0;
    this.was = ["", "", "", ""];
    this.keep = false;
    this.turn = null;                                       // another state to go over to, when what plays has faded out
    this.port.onmessage = (/** @type {MessageEvent<import("./orders.js").Order[]>} */ { data }) => {
      for (const [f, ...a] of data) {
        if (f === "keep") this.keep = true;
        else if (f === "dials") this.port.postMessage({ dials: Object.fromEntries(Array.from({ length: 31 }, (_, p) => [p, ex.ph_dial_at(0, p)])) });
        else if (f === "over") { ex.ph_lift(); ex.ph_stop(1); this.turn = { in: 45, store: a[0], keep: a[1] }; }
        else if (f === "ph_lift") this.port.postMessage({ lifted: ex.ph_lift() });
        else ex[f](...a);
      }
    };
  }
  text(...a) {
    const p = this.ex.ph_text(...a), b = new Uint8Array(this.ex.memory.buffer);
    let s = "";
    for (let i = p; b[i]; i++) s += String.fromCharCode(b[i]);
    return s;
  }
  over({ store, keep }) {                                   // what was goes back to the page (if it wants it), what is asked for comes: the store given, or as it came
    const ex = this.ex, bytes = () => new Uint8Array(ex.memory.buffer);
    let before = null;
    if (keep && ex.ph_keep()) { const p = ex.web_store(0); before = bytes().slice(p, p + ex.web_store_len(0)); }
    if (store) bytes().set(store, ex.web_store(0));
    ex.web_store_set_len(0, store ? store.length : 0);
    ex.ph_again();
    this.was = ["", "", "", ""];
    this.port.postMessage({ before, over: true });
  }
  tell() {
    const ex = this.ex, f = (p, n) => new Float32Array(ex.memory.buffer, p, n).slice(), m = { st: f(ex.ph_state(), ex.ph_state_n()), says: [], lines: [] };
    for (let i = 0; i < 4; i++) {
      const q = m.st.subarray(8 + 24 * i, 32 + 24 * i), sig = [q[2], q[7], ...q.subarray(15, 23)].join();
      m.says.push([this.text(0, i), this.text(1, 2 * i), this.text(2, 2 * i), this.text(1, 2 * i + 1), this.text(2, 2 * i + 1)]);
      if (sig !== this.was[i]) { this.was[i] = sig; m.lines.push([i, q[2] ? f(ex.ph_path(i), 2 * ex.ph_points()) : null]); }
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
