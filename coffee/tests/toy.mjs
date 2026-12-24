// SPDX-License-Identifier: MPL-2.0
// A coffee toy's wasm run under node, faster than it plays: open(wasm) gives its exports and run(seconds), which returns the samples.
import { readFileSync } from "node:fs";
export async function open(file, { seed = 7, mood = 2, dial = 0.5 } = {}) {
  let mem;
  let ns = 0n;
  const wasi = { clock_time_get: (id, prec, out) => { new DataView(mem.buffer).setBigUint64(out, ns, true); return 0; },
                 fd_write: (fd, iov, n, out) => { new DataView(mem.buffer).setUint32(out, 0, true); return 0; }, proc_exit: () => {} };
  const stub = new Proxy(wasi, { get: (t, k) => (k in t ? t[k] : () => 0) });
  const { instance } = await WebAssembly.instantiate(readFileSync(file), { wasi_snapshot_preview1: stub, env: stub });
  const ex = instance.exports;
  mem = ex.memory;
  if (ex._initialize) ex._initialize();
  ex.web_master(2800);
  ex.web_boot();
  ex.coffee_open(seed, mood, dial);
  const run = (s, each) => {
    const q = Math.round(s * 44100 / 128), l = new Float32Array(q * 128), r = new Float32Array(q * 128);
    for (let i = 0; i < q; i++) {
      ex.coffee_run(128);
      ex.web_render(128);
      ns += 2902494n;
      l.set(new Float32Array(mem.buffer, ex.web_out_l(), 128), i * 128);
      r.set(new Float32Array(mem.buffer, ex.web_out_r(), 128), i * 128);
      if (each) each(i * 128 / 44100);
    }
    return { l, r };
  };
  return { ex, run };
}
// K-weighted loudness, near enough to compare two stretches (no gate), and the energy in ten octaves from 20 Hz, dB
export function measure({ l, r }) {
  const bq = (x, b0, b1, b2, a1, a2) => { let p = 0, q = 0, u = 0, v = 0; const y = new Float32Array(x.length);
    for (let i = 0; i < x.length; i++) { const o = b0 * x[i] + b1 * p + b2 * q - a1 * u - a2 * v; q = p; p = x[i]; v = u; u = o; y[i] = o; } return y; };
  const k = (x) => bq(bq(x, 1.53084, -2.65098, 1.16907, -1.66365, 0.71259), 1, -2, 1, -1.98917, 0.98920);
  let e = 0, peak = 0;
  for (const c of [l, r]) { const y = k(c); for (let i = 0; i < y.length; i++) { e += y[i] * y[i]; peak = Math.max(peak, Math.abs(c[i])); } }
  const oct = [];
  for (let o = 0; o < 10; o++) {
    const f = 28.3 * 2 ** o, w = 2 * Math.PI * Math.min(f, 15000) / 44100, al = Math.sin(w) / 2.83, a0 = 1 + al;
    let s = 0;
    for (const c of [l, r]) { let y = c; for (let i = 0; i < 4; i++) y = bq(y, al / a0, 0, -al / a0, -2 * Math.cos(w) / a0, (1 - al) / a0);   // four times: the bass does not leak up
      for (const v of y) s += v * v; }
    oct.push(10 * Math.log10(s / l.length + 1e-12));
  }
  return { lufs: -0.691 + 10 * Math.log10(e / l.length + 1e-12), peak, oct };
}
