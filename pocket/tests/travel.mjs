// SPDX-License-Identifier: MPL-2.0
// Home moves on by itself, and a person's loops come along: through a reload too, and none is lost. No browser: the page's worklet under node, as fast as it goes.
//   node pocket/tests/travel.mjs FOLDER_OF_THE_BUILT_PAGE      (half a minute)
import { readFileSync } from "node:fs";
const dir = process.argv[2];
let bad = 0, Made, made = [];
const check = (ok, t) => { console.log(`${ok ? "ok    " : "FAILED"} ${t}`); bad += !ok; };
globalThis.sampleRate = 44100;
globalThis.AudioWorkletProcessor = class { constructor() { this.port = { postMessage: (m) => made.push(m), onmessage: null }; } };
globalThis.registerProcessor = (_, k) => { Made = k; };
(0, eval)(`{${readFileSync(`${dir}/worklet.js`, "utf8")}\n}`);
const module = new WebAssembly.Module(readFileSync(`${dir}/app.wasm`)), out = [[new Float32Array(128), new Float32Array(128)]];
const page = (o) => new Made({ processorOptions: { module, wait: false, ways: 4, sets: {}, ...o } });
const run = (e, s, until) => { for (let q = 0; q < s * 344.5; q++) { e.process([], out); if (until && q % 40 === 0 && until()) return true; } return !until; };
const at = (e) => new Float32Array(e.ex.memory.buffer, e.ex.ph_state(), e.ex.ph_state_n())[8] >> 2, send = (e, ...m) => e.port.onmessage({ data: m });
const TAKE = 2;
const a = page({});
run(a, 1);
send(a, ["ph_do", TAKE, 9, 0]); run(a, 2);
check(at(a) === 2 && a.scene === 2, `it starts in scene ${at(a)}, with the loops of ${a.scene}`);
send(a, ["ph_p_set", 7, 15], ["ph_p_set", 5, 100], ["pg_here", 2, 90]); run(a, 1);
const loops = a.any() && a.take();
check(!!loops, "a loop of theirs");
check(run(a, 900, () => at(a) !== 2), `left alone it goes elsewhere: scene ${at(a)}`);
run(a, 1);
check(a.scene === 2 && a.any() && a.same(loops), "their loop goes on there, as it was");
made = []; send(a, ["keep"]); run(a, 1);
const m = made.find((d) => d.store);
check(m?.of === 2, `it is kept with whose loops they are: ${m?.of}`);
const b = page({ store: m.store, of: m.of, sets: { 2: a.take() } }), there = at(a);
run(b, 1);
check(at(b) === there && b.scene === 2 && b.any() && b.same(loops), `after a reload: scene ${at(b)}, the loops of ${b.scene}, going on`);
send(b, ["ph_do", TAKE, 20, 0]); run(b, 2);
check(at(b) === 5 && b.scene === 5 && !b.any() && b.sets.has(2), "a scene picked by hand has its own loops (none), and theirs wait where they were made");
send(b, ["ph_do", TAKE, 9, 0]); run(b, 2);
check(at(b) === 2 && b.any() && b.same(loops), "and back there they are");
console.log(bad ? `${bad} FAILED` : "all of it is right");
process.exit(bad ? 1 : 0);
