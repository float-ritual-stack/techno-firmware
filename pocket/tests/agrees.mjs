// SPDX-License-Identifier: MPL-2.0
// THE SCREEN SAYS WHAT IS HEARD. The page's own worklet with the firmware in it, no browser: hands at random (seeded), and after every message to
// the page all it has been told so far is held against the engine. Two things, for every number and word of every sound:
//   fresh   what the page still has from an earlier message is what the engine would say now
//   heard   and that is the sound as it is heard, with what loops, the presets in them and hands do to it (loops.h, pg_heard), not another of its versions
//   node pocket/tests/agrees.mjs [build/pocket/site] [seconds of music each run, 60] [runs, 6] [first seed, 1]
import { readFileSync } from "node:fs";
import { join } from "node:path";
const [dir = "build/pocket/site", secs = 60, runs = 6, first = 1] = process.argv.slice(2);
const place = (v, lo, hi) => (hi <= lo ? 0 : hi - lo > 400 ? Math.log1p(Math.max(0, v - lo) / 30) / Math.log1p((hi - lo) / 30) : (v - lo) / (hi - lo));
const Q = { ENV: 8, LFO: 12, TO: 15, LEVEL: 16, TURN: 17, LOOP: 18, HABIT: 24 };   // (core.h's F_)
let bad = 0;

function run(name, seed) {
  const hands = name === "hands";
  let Made; const told = {}, sent = [];
  globalThis.sampleRate = 44100;
  globalThis.AudioWorkletProcessor = class { constructor() { this.port = { postMessage: (m) => { Object.assign(told, m); if (m.st) sent.push(m); } }; } };
  globalThis.registerProcessor = (_, k) => { Made = k; };
  (0, eval)(`{${readFileSync(join(dir, name, "worklet.js"), "utf8")}\n}`);
  const e = new Made({ processorOptions: { module: new WebAssembly.Module(readFileSync(join(dir, name, hands ? "hands.wasm" : "app.wasm"))), ways: 1 } }), { ex } = e, N = e.FIELDS;
  let z = seed * 7919; const rnd = (n) => { z = (Math.imul(z, 1103515245) + 12345) >>> 0; return Math.floor((z >>> 8) / 16777216 * n); };
  const ask = (...list) => e.port.onmessage({ data: list }), order = (...a) => ask([hands ? "pg_do" : "ph_do", ...a]);
  const lp = () => new Float32Array(ex.memory.buffer, ex.pg_state(), e.N), heard = (l) => new Int32Array(ex.memory.buffer, ex.pg_heard(l), N + 2).slice();
  const D = e.HEAD + e.LOOP * e.LOOPS, wrong = new Map(), did = [];
  const no = (what, more) => { const w = wrong.get(what) ?? { n: 0, more: `${more} at ${(e.q * 128 / 44100).toFixed(2)} s after ${did.slice(-3).join("; ")}` }; w.n++; wrong.set(what, w); };
  let finger = null, checks = 0;
  const one = () => {
    const k = rnd(100), l = rnd(6), f = rnd(N - 3) ; let t;
    if (finger) { if (k < 70) { const s = lp().subarray(D + 5 * finger.f); const v = s[1] + (s[2] - s[1]) * rnd(101) / 100; t = `dial ${finger.f} to ${v.toFixed(1)}`; ask(["pg_move", 1, v]); } else { t = "let go"; ask(["pg_off", 1]); finger = null; } }
    else if (k < 40) { const l = lp()[17]; finger = { f }; t = `finger on dial ${f} of ${l}`; ask(["mark"], ["pg_touch", 1, l, f]); }
    else if (k < 47) { t = `picks ${l}`; order(3, l, 0); }
    else if (k < 57) { const on = !lp()[7]; t = on ? "Rec" : "Rec off"; ask(["mark"], ["pg_set", 2, on ? 1 : 0]); }
    else if (k < 62) { const o = [6, 7, 8][rnd(3)], v = rnd(o === 8 ? 8 : 5); if (o === 8) return one(); t = `preset ${o}, ${v}`; ask(["mark"]); order(o, v, 0); }
    else if (k < 66) { const part = rnd(3); t = `wheel ${part}`; ask(["mark"], hands ? ["pg_wheel", [0, 1, 2][part], 1] : ["ph_wheel", part, 1, 1]); }
    else if (k < 69) { const v = rnd(3); t = `loop ${v}`; ask(["pg_pick", v]); }
    else if (k < 72) { const v = rnd(4); t = `speed ${v}`; ask(["pg_set", 0, v]); }
    else if (k < 75) { const v = rnd(2); t = `loop off ${v}`; ask(["pg_set", 9, v]); }
    else if (k < 78) { const v = rnd(101); t = `amount ${v}`; ask(["pg_set", 13, v]); }
    else if (k < 80) { t = "undo"; ask(["undo"]); }
    else if (k < 82) { t = "wait"; ask(["pg_set", 5, rnd(2)]); }
    else if (k < 84) { t = "keep"; ask(["mark"], ["pg_keep"]); }
    else if (k < 86) { t = "emptied"; ask(["mark"], ["pg_wipe", -1, 0, 0]); }
    else if (k < 89) { t = `step`; order(9, rnd(16), 0); }
    else if (k < 91) { const v = rnd(8) * 4 + rnd(4); t = `take ${v}`; order(2, v, 0); }
    else if (k < 93 && !hands) { t = "catch"; ask(["mark"], ["pg_catch", 2]); }
    else if (k < 96 && !hands) { const v = 1 + rnd(4); t = `mode ${v}`; order(0, v, 0); }
    else if (k < 98) { t = `alone ${l}`; order(12, l, 0); }
    else if (!hands) { const p = rnd(4), v = rnd(101); t = `big ${p} ${v}`; order(1, p, v); }
    if (t) did.push(t);
  };
  let since = 0;
  const lines = () => {                                      // the open loop's rows come when it has changed, and not at every message: what is still old after a third of a second stays old
    const n = ex.pg_rows_n(), r = new Int32Array(ex.memory.buffer, ex.pg_rows(), n * e.ROW), is = [];
    for (let i = 0; i < n; i++) { const q = r.subarray(i * e.ROW); if (q[0] === 0) is.push([q[1], q[2], q[3], q[4], q[5], q[6], q[7], q[8], q[9]]); if (q[0] === 2) is.push(["preset", q[1], q[2], q[3], q[4]]); }
    for (const q of is) q.push(typeof q[0] === "string" ? e.text(hands ? 10 : 20, q[1], 0) : e.text(hands ? 6 : 23, q[0], 0));
    const had = (told.rows ?? []).map((q) => [q.id, q.lane, q.f, q.lock, q.smooth, q.rest, q.amount, q.shift, q.asleep, q.name]).concat((told.signs ?? []).map((q) => ["preset", q.id, q.lane, q.part, q.at, q.name]));
    if (JSON.stringify(is) === JSON.stringify(had)) since = 0; else if (++since === 12) { const k = is.findIndex((q, i) => String(q) !== String(had[i])); no("old: a loop's rows", `${k < 0 ? `${had.length} rows, now ${is.length}` : `"${had[k]}", now "${is[k]}"`}`); }
  };
  const look = () => {
    lines();
    const s = hands ? told.st : told.lp, l = s[17], is = heard(l), fields = hands ? Array.from({ length: N }, (_, k) => [e.text(7, k, 0), null, e.text(11, k, 0)]) : Array.from({ length: N }, (_, k) => [e.text(12, k, 0), null, e.text(14, k, 0), e.text(26, k, 0)]);
    if (new Float32Array(ex.memory.buffer, ex.pg_state(), e.N)[17] !== l) return;
    checks++;
    for (let f = 0; f < N; f++) {
      const by = `${fields[f][0].toLowerCase()} (${f})`, lo = s[D + 5 * f + 1], hi = s[D + 5 * f + 2], says = hands ? e.text(8, f, is[f]) : e.text(25, f, is[f]);
      if (told.fields[f][1] !== says) no("a dial's value in words", `${by} says ${told.fields[f][1]}, heard ${says}`);
      fields[f].forEach((t, k) => { if (t !== null && told.fields[f][k] !== t) no(`old: ${["a dial's name", "", "a dial's explanation", "what a dial waits for"][k + (hands && k === 2 ? 1 : 0)]}`, `${by} says "${told.fields[f][k]}", now "${t}"`); });
      const at = place(s[D + 5 * f], lo, hi) + s[D + 5 * f + 4], to = place(is[f], lo, hi), near = Math.max(.02, 1.01 * Math.abs(place(is[f] + 1, lo, hi) - to), 1.01 * Math.abs(to - place(is[f] - 1, lo, hi)));
      if (Math.abs(Math.min(1, Math.max(0, at)) - Math.min(1, Math.max(0, to))) > near) no("a dial's handle", `${by} stands at ${at.toFixed(3)}, heard at ${to.toFixed(3)} (${is[f]}), set ${s[D + 5 * f]}, moved ${s[D + 5 * f + 4].toFixed(3)}, ends ${lo} ${hi}`);
    }
    const names = hands ? [0, 1, 2].map((k) => e.text(9, k, 0)) : [0, 1, 2, 3].map((k) => e.text(15, k, 0)), had = hands ? told.presets : told.names;
    names.forEach((t, k) => { if (t !== had[k]) no("old: a preset's name", `${k}: "${had[k]}", now "${t}"`); });
    if (hands) return;
    const st = told.st, A = e.ABOUT, E = e.EACH;
    for (let k = 0; k < 6; k++) {                            // every sound's picture is drawn from these
      const h = heard(k), o = st.subarray(A + E * k, A + E * (k + 1));
      [["attack", 47, 8], ["hold", 48, 9], ["decay", 49, 10], ["sustain", 50, 11], ["LFO's rate", 51, 12], ["LFO's depth", 52, 13], ["LFO's shape", 53, 14], ["first step", 54, 17]].forEach(([t, at, f]) => { if (o[at] !== h[f]) no(`a sound's picture: ${t}`, `sound ${k}: ${o[at]}, heard ${h[f]}`); });
      if (o[1] !== h[N]) no("a sound's picture: which it is", `sound ${k}: ${o[1]}, heard ${h[N]}`);
    }
    const rows = new Int16Array(ex.memory.buffer, ex.ph_steps(), told.grid.length);
    if (told.grid.some((v, k) => v !== rows[k] && k !== 3)) no("old: the pattern's steps", "");
  };
  for (const end = secs * 44100 / 128, L = [new Float32Array(128), new Float32Array(128)]; e.q < end;) {
    if (e.q % 40 === 7) one();
    sent.length = 0; e.process([], [L]);
    if (sent.length) look();
  }
  const n = [...wrong.values()].reduce((a, w) => a + w.n, 0); bad += n;
  console.log(`${n ? "FAIL" : "ok  "} ${name}, seed ${seed}: ${checks} messages${n ? "" : ", and all of it agrees"}`);
  for (const [t, w] of [...wrong].sort((a, b) => b[1].n - a[1].n)) console.log(`       ${String(w.n).padStart(6)}  ${t}: ${w.more}`);
}
for (const name of ["tenement", "hands"]) for (let k = 0; k < +runs; k++) run(name, +first + k);
if (bad) { console.log("What is on the page is not what is heard"); process.exit(1); }
