// SPDX-License-Identifier: MPL-2.0
// THUMBS 3D without a page: how the cube is read, what Drift does, and who owns what (owner.h).   pocket/thumbs3d/build.sh && node pocket/thumbs3d/tests/plan.mjs
import { readFileSync } from "node:fs";
const wasm = new WebAssembly.Module(readFileSync(process.argv[2] ?? new URL("../../../build/pocket/site/thumbs3d/thumbs.wasm", import.meta.url)));
const CELL = 52, TURN = 16, STEPS = 248, BEND_TURN = 441, HEADS = 493, BLOCK = 128 / 44100, FACES = ["low", "hats", "voice", "tick", "metal", "air", "kick"];
let bad = 0;
const must = (ok, what) => { console.log(ok ? "ok  " : "FAIL", what); if (!ok) bad++; };
function open(kit = 0, kept) {
  const ex = new WebAssembly.Instance(wasm, {}).exports;
  if (kept) new Uint8Array(ex.memory.buffer, ex.th_save_at(), kept.length).set(kept);
  ex.th_boot();
  const st = () => new Float32Array(ex.memory.buffer, ex.th_state(), ex.th_state_n()).slice();
  const run = (sec) => { const n = Math.ceil(sec / BLOCK), o = new Float32Array(n * 128); for (let i = 0; i < n; i++) { ex.th_run(); o.set(new Float32Array(ex.memory.buffer, ex.th_l(), 128), i * 128); } return o; };
  const o = { ex, st, run, cells: () => Array.from(st().subarray(CELL, CELL + 96)), bar: (k = 1) => k * 240 / st()[2] };
  if (kit) { ex.th_next(kit); run(.6); }
  return o;
}
const wipe = (t) => { t.cells().forEach((h, i) => { if (h) t.ex.th_tap(i); }); return t; };
/** the next n 16ths: where it reads, and how every row stands */
function steps(t, n) {
  const a = []; let was = t.st()[STEPS];
  for (let i = 0; i < 200 * n && a.length < n; i++) { t.ex.th_run(); const s = t.st(); if (s[STEPS] !== was) { was = s[STEPS]; a.push({ at: s[0], heads: Array.from(s.subarray(HEADS, HEADS + 6)).filter((c) => c >= 0), turn: Array.from(s.subarray(TURN, TURN + 12)) }); } }
  return a;
}
const from = (a, ok) => a.slice(a.findIndex(ok)), WAYS = ["Right", "Left", "Down", "Up", "Snake", "Zigzag", "Spiral", "Slant"], SIDES = ["Together", "Pairs", "One", "Around"];

const near = (a, b) => a >> 4 !== b >> 4 || Math.abs((a & 3) - (b & 3)) + Math.abs((a >> 2 & 3) - (b >> 2 & 3)) === 1;
function reads() {
  for (let s = 0; s < 4; s++) for (let w = 0; w < 8; w++) {
    const t = open(), all = [96 / 6, 48, 96, 96][s]; wipe(t); t.ex.th_way(w); t.ex.th_sides(s); steps(t, 4);
    const a = steps(t, all), seen = a.flatMap((q) => q.heads);
    if (a.length !== all || new Set(seen).size !== 96 || seen.length !== 96) must(false, `${SIDES[s]}, ${WAYS[w]}: every tile once (${new Set(seen).size} of 96 in ${a.length})`);
    if (w === 4 && s !== 3) must(a.every((q, i) => !i || q.at % 16 === 0 || near(a[i - 1].heads[0], q.heads[0])), `${SIDES[s]}, Snake: never a jump on a side`);
  }
  must(!bad, "four ways to take turns, by eight ways across a side: every tile is read once, and then again");
}
function turns() {
  const p = wipe(open()); p.ex.th_sides(1); steps(p, 4); const b = from(steps(p, 96), (q) => q.heads[0] === 0).slice(0, 48).map((q) => q.heads.map((c) => c >> 4).join("")); must(new Set(b.slice(0, 16)).size === 1 && b[0] === "01" && b[16] === "23" && b[32] === "45", "Pairs: 1 and 2, then 3 and 4, then 5 and 6");
  const t = wipe(open()); t.ex.th_sides(2); t.ex.th_tap(9); t.ex.th_tap(50); t.run(t.bar()); const c = new Set(steps(t, 40).flatMap((q) => q.heads)); must(c.size === 8 && c.has(9) && c.has(50), "with two tiles lit only their two beats are read");
  for (const s of [0, 1, 2, 3]) for (const w of [0, 3, 6]) { const u = open(); u.ex.th_sides(s); u.ex.th_way(w); u.ex.th_held(); u.ex.th_rest(22); u.run(u.bar(.5)); const d = new Set(steps(u, 16).map((q) => q.heads.join())); if (d.size !== 4 || ![...d].some((h) => h.split(",").includes("22"))) must(false, `Wreck holds the beat under the thumb: ${SIDES[s]}, ${WAYS[w]} ${d.size}`); }
  must(!bad, "Wreck: the beat under the thumb goes round, whatever the way");
}
const MOVES = (a, r) => a.slice(1).flatMap((q, i) => q.turn[r] !== a[i].turn[r] ? [q.at] : []);
function drifting() {
  const go = (who, when, rows = [0, 1, 2]) => { const t = open(); t.ex.th_drift(1); t.ex.th_goes(who, when); for (const r of rows) { t.ex.th_flick(r, 1); steps(t, 1); } return t; };
  let t = go(0, 0), a = steps(t, 65); must([0, 1, 2].every((r) => MOVES(a, r).length === 4 && MOVES(a, r).every((s) => s === 0)) && !MOVES(a, 5).length, "Drift, all by the bar: as in THUMBS, and a row nobody flicked stays");
  t = go(0, 1); a = steps(t, 33); must([0, 1, 2].every((r) => MOVES(a, r).length === 8 && MOVES(a, r).every((s) => s % 4 === 0)), "all by the beat");
  const order = (b) => b.slice(1).flatMap((q, i) => q.turn.flatMap((v, r) => v !== b[i].turn[r] ? [r] : []));
  t = go(1, 0, [2, 0, 1]); a = steps(t, 97); const o = order(a).join(""); must(o.length === 6 && "201201201".includes(o), `in turn, by the bar: one row a bar, as they were flicked (${o})`);
  t = go(1, 1, [2, 0, 1]); a = steps(t, 49); const q = order(a).join(""); must(q.length === 12 && "201201201201201".includes(q), `in turn, by the beat (${q})`);
  t = wipe(open()); t.ex.th_mute(6, 1); t.ex.th_drift(1); t.ex.th_goes(0, 2); t.ex.th_tap(0); t.ex.th_tap(21); t.ex.th_flick(0, 1); t.ex.th_flick(3, 1); a = steps(t, 65); const m = MOVES(a, 0); must(m.length >= 3 && m.length <= 5 && !MOVES(a, 3).length, `on the hit: a row goes when one of its own is heard, and a dark one stays (${m})`);
  t.ex.th_mute(0, 1); a = steps(t, 33); must(!MOVES(a, 0).length, "a sound that is off pushes nothing"); t.ex.th_mute(0, 0);
  t.ex.th_flick(1, 1); t.ex.th_goes(1, 2); a = steps(t, 65); const h = order(a); must(new Set(h).size === 2 && !h.includes(3) && h.every((r, i) => !i || r !== h[i - 1]), `in turn, on the hit: they take turns, and nobody waits for the dark one (${h.join("")})`);
  t.ex.th_hand(0); t.ex.th_goes(0, 1); a = steps(t, 17); must(!MOVES(a, 0).length && MOVES(a, 1).length === 4, "a row under a finger doesn't drift, the others do"); t.ex.th_hand(-1);
  t.ex.th_held(); a = steps(t, 17); must(!order(a).length, "while it is wrecked nothing drifts"); t.ex.th_let_go(); t.ex.th_undo();
  const u = open(); u.ex.th_drift(1); u.ex.th_goes(1, 1); u.ex.th_bends(4, 1, 1); u.run(u.bar()); must(u.st()[BEND_TURN + 4] >= 4, "the bends drift by the same rule"); u.ex.th_drift(0); const e = u.st()[BEND_TURN + 4]; u.run(u.bar()); must(u.st()[BEND_TURN + 4] === e, "Drift off: it holds still");
  const n = open(); n.ex.th_way(5); n.ex.th_sides(1); n.ex.th_goes(1, 2); const k = new Uint8Array(n.ex.memory.buffer, n.ex.th_save_at(), n.ex.th_save_n()).slice(), v = open(0, k).st(); must(v.slice(HEADS + 6, HEADS + 10).join() === "5,1,1,2", "the choices are kept");
}
const db = (x) => 10 * Math.log10(x.reduce((a, v) => a + v * v, 0) / x.length + 1e-12), sub = (a, b) => a.map((v, i) => v - b[i]);
function owners() {                                                         // one sound alone, while a hand is at each of the others
  const play = (kit, on, touch) => { const t = open(kit); wipe(t); for (let f = 0; f < 6; f++) for (const i of [1 + f % 3, 6, 11]) t.ex.th_tap(f * 16 + i); for (let p = 0; p < 7; p++) t.ex.th_mute(p, on.includes(p) ? 0 : 1); touch?.(t.ex); t.run(.5); return t.run(t.bar()); };
  let worst = -200, who = "";
  for (let b = 0; b < 7; b++) { const alone = play(4, [b]), x = play(4, [b], (ex) => { for (let a = 0; a < 7; a++) if (a !== b) { ex.th_louder(a, 6); ex.th_lean(a, .9, .9); ex.th_lift(a); if (a < 6) ex.th_draw(a * 16 + 6, 1); } }), d = db(sub(x, alone)) - db(alone); if (d > worst) { worst = d; who = FACES[b]; } }
  must(worst < -35, `a hand on six sounds changes nothing to hear in the seventh (at most ${worst.toFixed(0)} dB, in ${who})`);
  const metal = (kit) => { const k = play(kit, [6]), m = play(kit, [4]); return db(sub(play(kit, [4, 6]), k)) - db(m); };
  for (const [kit, name] of [[1, "BIG DUCT"], [4, "LOCKER"]]) { const d = metal(kit); must(d < 2 && d > -3, `the kick shakes ${name} by ${d.toFixed(1)} dB`); }
}
reads(); turns(); drifting(); owners();
console.log(bad ? `${bad} failed` : "all fine"); process.exit(bad ? 1 : 0);
