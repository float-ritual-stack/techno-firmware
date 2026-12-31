// SPDX-License-Identifier: MPL-2.0
// A DIAL THAT IS A LIST SAYS WHAT IT PICKS. No browser: in every take and every sound a voice preset can bring, a dial whose places are things and not
// an amount (METAL's THING, STRINGS' CHORD) has a name at each of them, another one each time, on both pages; and on TENEMENT's the line about it says which of how many.
//   node pocket/tests/named.mjs [build/pocket/site]
import { readFileSync } from "node:fs";
import { join } from "node:path";
const dir = process.argv[2] ?? "build/pocket/site", LISTS = { THING: 16, CHORD: 7 };
let bad = 0;
const check = (ok, t) => { console.log(`${ok ? "ok    " : "FAILED"} ${t}`); bad += !ok; };
for (const name of ["tenement", "hands"]) {
  const hands = name === "hands"; let Made;
  globalThis.sampleRate = 44100;
  globalThis.AudioWorkletProcessor = class { constructor() { this.port = { postMessage() {} }; } };
  globalThis.registerProcessor = (_, k) => { Made = k; };
  (0, eval)(`{${readFileSync(join(dir, name, "worklet.js"), "utf8")}\n}`);
  const e = new Made({ processorOptions: { module: new WebAssembly.Module(readFileSync(join(dir, name, hands ? "hands.wasm" : "app.wasm"))), ways: 3 } }), { ex } = e;
  const order = (...a) => e.port.onmessage({ data: [[hands ? "pg_do" : "ph_do", ...a]] }), L = [new Float32Array(128), new Float32Array(128)];
  const ends = (f) => new Float32Array(ex.memory.buffer, ex.pg_state(), e.N).slice(e.HEAD + e.LOOP * e.LOOPS + 5 * f, e.HEAD + e.LOOP * e.LOOPS + 5 * f + 3);
  const says = (f, v) => hands ? e.text(8, f, v) : e.text(25, f, v), seen = {}, wrong = [];
  for (let take = 0; take < 32; take++) {
    order(2, take, 0); for (let k = 0; k < 800; k++) e.process([], [L]);
    for (let l = 0; l < 6; l++) {
      order(3, l, 0); for (let k = 0; k < 12; k++) e.process([], [L]);
      for (let f = 0; f < 8; f++) {
        const label = e.text(hands ? 7 : 12, f, 0); if (!LISTS[label]) continue;
        const [, lo, hi] = ends(f), all = []; for (let v = lo; v <= hi; v++) all.push(says(f, v));
        if (all.length !== LISTS[label] || new Set(all).size !== all.length || all.some((t) => !/[A-Z]{2}/.test(t))) wrong.push(`${label}, take ${take}: ${all}`);
        const line = hands ? "" : e.text(14, f, 0); if (!hands && !(line.match(/^(\d+) OF (\d+), \S/)?.[2] == hi) && !e.text(26, f, 0)) wrong.push(`${label}'s line: ${line}`);
        seen[label] ??= `${all.join(", ")}${line && `; "${line}"`}`;
      }
    }
  }
  for (const k of Object.keys(LISTS)) check(seen[k], `${name}, ${k}: ${seen[k] ?? "never came by"}`);
  check(!wrong.length, `${name}, a name at every place ${wrong.slice(0, 3).join(" | ")}`);
}
console.log(bad ? `${bad} FAILED` : "all well"); process.exit(bad ? 1 : 0);
