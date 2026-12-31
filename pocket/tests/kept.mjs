// SPDX-License-Identifier: MPL-2.0
// Loops kept by an older page still open in a newer one, and sound the same: HANDS' wasm as it was against HANDS' wasm as it is (one from before there were caught loops has three ages to give, a later one only its own).  node pocket/tests/kept.mjs OLD.wasm NEW.wasm
import { readFileSync } from "node:fs";
const [older, newer] = process.argv.slice(2), load = async (f) => { const x = { ...(await WebAssembly.instantiate(readFileSync(f), {})).instance.exports }; x.lr = x.pg_init(1); return x; };
const mem = (x) => new Uint8Array(x.memory.buffer), fit = (x, b) => { mem(x).set(b, x.pg_kept()); x.pg_fit(b.length); }, take = (x) => { const p = x.pg_kept(); return mem(x).slice(p, p + x.pg_kept_n()); };
const run = (x, n) => { let h = 0; while (n--) { x.pg_render(128); for (const v of new Uint32Array(x.memory.buffer, x.lr, 256)) h = Math.imul(h ^ v, 16777619) >>> 0; } return h; };
let bad = 0; const check = (ok, t) => { console.log(`${ok ? "ok    " : "FAILED"} ${t}`); bad += !ok; };
const a = await load(older), full = a.pg_kept_n(), NUDGE = 8 * 36, MIX = 6 * 4;
run(a, 700); a.pg_pick(0); a.pg_bars(2); a.pg_set(2, 1);      // two loops, made as hands make them: a dial, a pad, a key held down
for (const [lane, f] of [[4, 0], [3, 2]]) { a.pg_touch(1, lane, f); for (let k = 0; k < 900; k++) { a.pg_move(1, .5 + .4 * Math.sin(k / 60)); run(a, 1); } a.pg_off(1); }
a.pg_key(1, 1); run(a, 200); a.pg_key(1, 0); run(a, 300); a.pg_pick(1); a.pg_touch(1, 6, 1); for (let k = 0; k < 700; k++) { a.pg_move(1, k / 700); run(a, 1); } a.pg_off(1); a.pg_set(2, 0); a.pg_set(3, 1); run(a, 50);
const now = take(a), bare = now.slice(0, full - NUDGE);
const p0 = a.pg_kept(); mem(a).set(new Uint8Array(full - NUDGE - MIX).fill(255), p0); a.pg_fit(full - NUDGE - MIX); const gaps = mem(a).slice(p0, p0 + bare.length), oldest = bare.filter((_, i) => gaps[i]);   // (where the oldest had nothing yet)
const three = a.pg_fits(bare.length); check(!three || oldest.length === bare.length - MIX, three ? `three ages of kept loops: ${full}, ${bare.length} and ${oldest.length} bytes` : `kept loops of ${full} bytes, ${a.pg_kept_n()} there and ${(await load(newer)).pg_kept_n()} here`);
const heard = new Set();
for (const [b, t] of [[now, "with Amount and Chance"], [bare, "before those"], [oldest, "before a sound's own echo and room"]].slice(0, three ? 3 : 1)) {
  const x = await load(older), y = await load(newer), mute = run(await load(newer), 6000);
  check(x.pg_fits(b.length) && y.pg_fits(b.length), `${t}: still read`);
  for (const q of [x, y]) { fit(q, b); q.pg_back(1); }
  const p = run(x, 6000), q = run(y, 6000); heard.add(q); check(p === q && q !== mute, `${t}: 17 s, the same to the bit`);
}
console.log(bad ? `${bad} FAILED` : "all passed"); process.exit(bad ? 1 : 0);
