// SPDX-License-Identifier: MPL-2.0
// What the dial does to the sound, a row a place: loudness, peak, ten octaves from 28 Hz, and how far (dB, mean of the octaves that can
// be heard) from the place before.   node coffee/tests/table.mjs SITE TOY MOOD [seconds]
import { open, measure } from "./toy.mjs";
const [site, toy, mood, secs = 24] = process.argv.slice(2);
let was;
for (const d of [0, 0.125, 0.25, 0.375, 0.5, 0.625, 0.75, 0.875, 1]) {
  const t = await open(`${site}/toys/${toy}.wasm`, { mood: +mood, dial: d });
  t.run(6);
  const m = measure(t.run(+secs)), top = Math.max(...m.oct) - 55, o = m.oct.map((x) => Math.max(x, top));
  const far = was ? o.reduce((s, x, i) => s + Math.abs(x - was[i]), 0) / 10 : 0;
  was = o;
  console.log(toy, mood, d.toFixed(3), m.lufs.toFixed(1).padStart(6), m.peak.toFixed(2), "|", m.oct.map((x) => x.toFixed(0).padStart(4)).join(""), "|", far.toFixed(1));
}
