// SPDX-License-Identifier: MPL-2.0
// THUMBS' sound in an AudioWorklet. The page's messages are calls to page.c's th_* functions, made between two blocks; what it draws from
// goes back some seventy times a second, and what is to be kept when the page has asked for it.
const EVERY = 5;
class Thumbs extends AudioWorkletProcessor {
  constructor(/** @type {{ processorOptions: { module: WebAssembly.Module, kept: Uint8Array | null } }} */ { processorOptions: { module, kept } }) {
    super();
    const ex = this.ex = /** @type {import("./orders.js").Engine} */ (/** @type {unknown} */ (new WebAssembly.Instance(module, {}).exports));
    if (kept && kept.length <= ex.th_save_n()) new Uint8Array(ex.memory.buffer, ex.th_save_at(), kept.length).set(kept);
    ex.th_boot();
    this.wait = 0;
    this.port.onmessage = (/** @type {MessageEvent<import("./orders.js").Order>} */ { data: [f, ...a] }) => {
      if (f !== "keep") /** @type {(...a: number[]) => void} */ (ex[f])(.../** @type {number[]} */ (a));
      else this.port.postMessage({ kept: new Uint8Array(ex.memory.buffer, ex.th_save_at(), ex.th_save_n()).slice() });
    };
  }
  process(/** @type {Float32Array[][]} */ _, /** @type {Float32Array[][]} */ [out]) {
    const ex = this.ex, n = out[0].length;
    ex.th_run();
    out[0].set(new Float32Array(ex.memory.buffer, ex.th_l(), n));
    if (out[1]) out[1].set(new Float32Array(ex.memory.buffer, ex.th_r(), n));
    if (++this.wait >= EVERY) { this.wait = 0; this.port.postMessage({ st: new Float32Array(ex.memory.buffer, ex.th_state(), ex.th_state_n()).slice() }); }
    return true;
  }
}
registerProcessor("thumbs", Thumbs);
