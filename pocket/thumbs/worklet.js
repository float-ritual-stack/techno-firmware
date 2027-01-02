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
    this.wait = 0; this.q = 0;
    this.log = /** @type {[number, unknown[][]][]} */ ([]);   // blocks of sound so far, and what was asked before which of them: a session (pocket/tenement/session.js)
    this.port.onmessage = (/** @type {MessageEvent<import("./orders.js").Order>} */ { data }) => {
      if (data[0] !== "keep") this.log.push([this.q, [data[0] === "recorded" ? data.slice(0, 2) : data]]);
      if (data[0] === "recorded") { new Uint8Array(ex.memory.buffer, ex.th_pcm_at(data[1]), ex.th_pcm_n(data[1])).set(new Uint8Array(data[2])); ex.th_pcm_here(data[1]); return; }
      if (data[0] === "keep") { this.port.postMessage({ kept: new Uint8Array(ex.memory.buffer, ex.th_save_at(), ex.th_save_n()).slice() }); return; }
      const [f, ...a] = data;
      /** @type {(...a: number[]) => void} */ (ex[f])(.../** @type {number[]} */ (a));
    };
  }
  process(/** @type {Float32Array[][]} */ _, /** @type {Float32Array[][]} */ [out]) {
    const ex = this.ex, n = out[0].length;
    ex.th_run(); this.q++;
    out[0].set(new Float32Array(ex.memory.buffer, ex.th_l(), n));
    if (out[1]) out[1].set(new Float32Array(ex.memory.buffer, ex.th_r(), n));
    if (++this.wait >= EVERY) { this.wait = 0; const log = this.log; this.log = []; this.port.postMessage({ q: this.q, log, st: new Float32Array(ex.memory.buffer, ex.th_state(), ex.th_state_n()).slice() }); }
    return true;
  }
}
registerProcessor("thumbs", Thumbs);
