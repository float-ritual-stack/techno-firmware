// SPDX-License-Identifier: MPL-2.0
// SCAB's sound on the page: page.c's wasm, 128 frames at a time. Orders in ({ do: [what, a, b] }, { wear }, { restore }); the picture's numbers out.
registerProcessor("scab", class extends AudioWorkletProcessor {
  constructor({ processorOptions: o }) {
    super();
    this.ex = new WebAssembly.Instance(o.module, {}).exports;
    this.lr = this.ex.pg_init(o.seed);
    for (const [m, b] of o.bars) this.restore(m, b);
    o.dials.forEach((v, p) => this.ex.pg_do(12, p, v));
    this.wait = 0;
    this.gain = 0;
    this.up = 1;
    this.port.onmessage = ({ data: d }) => {
      if (d.do) this.ex.pg_do(...d.do);
      if (d.up !== undefined) this.up = d.up;
      if (d.wear !== undefined) { this.ex.pg_wear(d.wear); this.port.postMessage({ dials: this.dials() }); }
      if (d.teach !== undefined) { this.ex.pg_do(5, d.teach, 0); this.port.postMessage({ taught: d.teach, bar: this.bytes(this.ex.pg_bar(d.teach), 100) }); }
    };
  }
  bytes(p, n) { return new Uint8Array(this.ex.memory.buffer, p, n).slice(); }
  dials() { return Array.from(new Int16Array(this.ex.memory.buffer, this.ex.pg_dials(), 45)); }
  restore(m, b) { new Uint8Array(this.ex.memory.buffer, this.ex.pg_bar(m), 100).set(b); this.ex.pg_restore(m); }
  text(p) { const b = new Uint8Array(this.ex.memory.buffer); let s = ""; while (b[p]) s += String.fromCharCode(b[p++]); return s; }
  process(_, [out]) {
    const n = out[0].length;
    if (this.up || this.gain > 0.0005) {              // stopped: it stands still where it is
      this.ex.pg_render(n);
      const x = new Float32Array(this.ex.memory.buffer, this.lr, 2 * n);
      for (let i = 0; i < n; i++) {
        this.gain += (this.up - this.gain) * 0.0006;
        out[0][i] = x[2 * i] * this.gain;
        if (out[1]) out[1][i] = x[2 * i + 1] * this.gain;
      }
    }
    if (--this.wait < 0) {
      this.wait = 9;                                  // some 34 times a second
      this.port.postMessage({ state: new Int32Array(this.ex.memory.buffer, this.ex.pg_state(), 428).slice(), names: [0, 1, 2, 3].map((m) => this.text(this.ex.pg_name(m))) });
    }
    return true;
  }
});
