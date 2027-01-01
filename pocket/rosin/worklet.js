// SPDX-License-Identifier: MPL-2.0
// ROSIN's firmware in an AudioWorklet, for the page beside it. The page's messages are calls to web.c's ph_* functions, made between two
// quanta; what it draws from goes back some thirty times a second, and the saved object when the page has asked for it.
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
    this.port.onmessage = (/** @type {MessageEvent<import("./orders.js").Order[]>} */ { data }) => {
      for (const [f, ...a] of data) {
        if (f !== "keep") ex[f](...a);
        else if (ex.ph_keep()) this.port.postMessage({ store: new Uint8Array(ex.memory.buffer, ex.web_store(0), ex.web_store_len(0)).slice() });
      }
    };
  }
  process(inputs, [out]) {
    const n = out[0].length, ex = this.ex;
    ex.web_render(n);
    out[0].set(new Float32Array(ex.memory.buffer, ex.web_out_l(), n));
    if (out[1]) out[1].set(new Float32Array(ex.memory.buffer, ex.web_out_r(), n));
    if (++this.wait >= EVERY) { this.wait = 0; this.port.postMessage({ st: new Float32Array(ex.memory.buffer, ex.ph_state(), ex.ph_state_n()).slice() }); }
    return true;
  }
}
registerProcessor("pocket", Pocket);
