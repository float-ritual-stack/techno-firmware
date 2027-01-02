// SPDX-License-Identifier: MPL-2.0
// THUMBS without a page: the cube's rules, and what the sound measures.   pocket/thumbs/build.sh && node pocket/thumbs/tests/cube.mjs [--loud] [--wav DIR]
import { readFileSync, writeFileSync } from "node:fs";
const wasm = new WebAssembly.Module(readFileSync(new URL("../../../build/pocket/site/thumbs/thumbs.wasm", import.meta.url)));
const CELL = 10 + 6 + 12 + 12 + 12, LIVES = CELL + 96, TURN = 16, FACES = ["low", "hats", "voice", "tick", "metal", "air"];
export function open(kept) {
  const ex = new WebAssembly.Instance(wasm, {}).exports;
  if (kept) new Uint8Array(ex.memory.buffer, ex.th_save_at(), kept.length).set(kept);
  ex.th_boot();
  const st = () => new Float32Array(ex.memory.buffer, ex.th_state(), ex.th_state_n()).slice();
  const run = (sec) => { const n = Math.ceil(sec * 44100 / 128), o = new Float32Array(n * 128); for (let i = 0; i < n; i++) { ex.th_run(); o.set(new Float32Array(ex.memory.buffer, ex.th_l(), 128), i * 128); } return o; };
  return { ex, st, run, cells: () => Array.from(st().subarray(CELL, CELL + 96)), lives: () => Array.from(st().subarray(LIVES, LIVES + 96)), bar: (k = 1) => k * 240 / st()[2] };
}
const SITE = new URL("../../../build/pocket/site/thumbs/", import.meta.url), nm = (t, p) => { const b = new Uint8Array(t.ex.memory.buffer); let s = ""; for (; b[p]; p++) s += String.fromCharCode(b[p]); return s; }, files = new Map();
export function record(t) { for (let k = 0; k < t.ex.th_pcm_kits(); k++) { const f = nm(t, t.ex.th_pcm_file(k)); if (!files.has(f)) files.set(f, readFileSync(new URL(f, SITE))); new Uint8Array(t.ex.memory.buffer, t.ex.th_pcm_at(k), t.ex.th_pcm_n(k)).set(files.get(f)); t.ex.th_pcm_here(k); } return t; }   // as the page brings the recordings
const wipe = (t) => { const c = t.cells(); for (let i = 0; i < 96; i++) for (let n = 0; n < 4 && t.cells()[i]; n++) t.ex.th_tap(i); return c; };
const db = (x) => 10 * Math.log10(x + 1e-12), args = process.argv.slice(2);
export function bands(x, edges = [[20, 120], [120, 500], [500, 2000], [2000, 6000], [6000, 16000]]) {   // mean power in each, by an FFT of 4096
  const N = 4096, e = new Float64Array(N / 2); let frames = 0;
  for (let at = 0; at + N <= x.length; at += N / 2, frames++) {
    const re = new Float64Array(N), im = new Float64Array(N);
    for (let i = 0, j = 0; i < N; i++) { re[j] = x[at + i] * (.5 - .5 * Math.cos(2 * Math.PI * i / N)); let m = N >> 1; while (j & m) { j ^= m; m >>= 1; } j |= m; }
    for (let s = 2; s <= N; s <<= 1) for (let k = 0; k < s / 2; k++) { const c = Math.cos(-2 * Math.PI * k / s), d = Math.sin(-2 * Math.PI * k / s);
      for (let i = k; i < N; i += s) { const j = i + s / 2, a = re[j] * c - im[j] * d, b = re[j] * d + im[j] * c; re[j] = re[i] - a; im[j] = im[i] - b; re[i] += a; im[i] += b; } }
    for (let i = 0; i < N / 2; i++) e[i] += (re[i] ** 2 + im[i] ** 2) * 16 / 3 / N / N;
  }
  return edges.map(([a, b]) => { let s = 0; for (let i = Math.ceil(a * N / 44100); i < b * N / 44100; i++) s += e[i]; return db(s / frames); });
}
const peak = (x) => x.reduce((a, v) => Math.max(a, Math.abs(v)), 0), rms = (x) => db(x.reduce((a, v) => a + v * v, 0) / x.length);
let bad = 0;
const must = (ok, what) => { console.log(ok ? "ok  " : "FAIL", what); if (!ok) bad++; };

function symbols() {                                                       // the tile carries its sound, or takes the side's
  const alone = (f, steps, go) => { const t = open(); t.ex.th_mute(6, 1); wipe(t); for (const i of steps) t.ex.th_tap(f * 16 + i); go(t); t.run(2); return t; };
  const near = (a, b) => Math.max(...bands(a).map((v, i) => Math.abs(Math.max(v, -75) - Math.max(bands(b)[i], -75))));
  const r = (() => { const t = open(), v = t.ex.th_line(0, 0); return { ring: v >> 6, way: v & 1 ? 1 : -1 }; })();
  const stay = alone(0, [0, 1, 2, 3], () => {}).run(8), sym = alone(0, [0, 1, 2, 3], (t) => t.ex.th_turn(r.ring, 4 * r.way)), side = alone(0, [0, 1, 2, 3], (t) => { t.ex.th_by_side(1); t.ex.th_turn(r.ring, 4 * r.way); });
  const a = near(stay, sym.run(8)), b = near(stay, side.run(8));
  must(a < 3 && b > 10, `a Low row on another side is still Low (${a.toFixed(1)} dB off), and with Side it is that side's sound (${b.toFixed(1)} dB off)`);
  const on = (t) => t.cells().map((c, i) => c ? t.lives()[i] : -1).filter((k) => k >= 0), c0 = sym.cells().join();
  must(on(sym).every((k) => k === 0) && !on(side).includes(0), "and both show what they play");
  sym.ex.th_by_side(1); must(sym.cells().join() === c0 && !on(sym).includes(0) && sym.st()[245] === 1, "the switch moves no tile, it only changes who plays them"); sym.ex.th_by_side(0); must(on(sym).every((k) => k === 0), "and back");
  sym.ex.th_mute(0, 1); sym.run(8); must(rms(sym.run(2)) < -80, "Low off: silent, wherever its tiles are");
  sym.ex.th_lean(0, .6, .5); must(rms(sym.run(2)) > -50, "bent while it is off, it is heard"); sym.ex.th_lift(); sym.run(8); must(rms(sym.run(2)) < -80 && sym.st()[3] & 1, "and off again when the thumb lifts");
  const u = open(); u.ex.th_by_side(1); u.ex.th_drift(1); const k = new Uint8Array(u.ex.memory.buffer, u.ex.th_save_at(), u.ex.th_save_n()).slice(), w = open(k); must(w.st()[245] === 1 && w.st()[4] === 1 && open().st()[245] === 0, "the switch is kept, and starts on Symbol");
  const busy = open(); busy.ex.th_mute(6, 1); wipe(busy); for (let f = 0; f < 6; f++) for (let n = 0; n < 3; n++) busy.ex.th_tap(f * 16); let top = 0; for (let i = 0; i < 12; i++) { busy.ex.th_turn(i, 4 + i % 3); top = Math.max(top, peak(busy.run(1))); } must(top < .98, `sounds that meet on a step stay under the ceiling (${top.toFixed(2)})`);
}
function shaken() {                                                         // the floor shakes a loose metal: a little
  const top = (kit, off) => { const t = open(); t.ex.th_next(kit); t.run(.3); for (let f = 0; f < 6; f++) t.ex.th_mute(f, f !== 4 || off === 4); t.ex.th_mute(6, off === 6); if (!t.cells().slice(64, 80).some(Boolean)) for (const i of [0, 6, 12]) { t.ex.th_tap(64 + i); } t.run(2); return 10 ** (bands(t.run(t.bar(4)), [[2000, 16000]])[0] / 10); };
  for (const [kit, what] of [[1, "BIG DUCT"], [4, "LOCKER"]]) { const over = db(top(kit, -1)) - db(top(kit, 4) + top(kit, 6)); must(over < 10, `${what} with its kick: ${over.toFixed(1)} dB more hiss than the two alone`); }
}
function quiet() {                                                          // nothing lit: nothing but the kick, and soon
  for (let k = 0; k < 6; k++) for (const how of ["tap by tap", "New"]) {
    const t = open(), only = open(), above = (x) => bands(x).slice(2);
    for (const o of [t, only]) { o.ex.th_next(k); o.run(1); }
    for (let f = 0; f < 6; f++) { only.ex.th_mute(f, 1); if (f === 4) t.ex.th_lean(f, .5, .8); }
    for (let i = 0; i < 16; i += 3) t.ex.th_tap(64 + i);
    t.run(6); only.run(6); if (how === "New") t.ex.th_new(); else wipe(t); const gap = how === "New" ? .6 : 7; t.run(gap); only.run(gap);
    const a = above(t.run(4)), b = above(only.run(4)), over = Math.max(...a.map((v, i) => v - Math.max(b[i], -75)));
    must(over < 3, `cube ${k}, emptied ${how}: the kick alone, ${over.toFixed(1)} dB over it after ${gap} s`);
  }
  const t = open(); t.ex.th_flick(3, 4); t.ex.th_lean(0, .2, .8); t.ex.th_mute(2, 1); t.run(1); const c = t.cells().join(), m = t.st()[3];
  t.ex.th_mute(6, 1); t.ex.th_new(); must(!t.cells().some(Boolean) && !t.st()[6] && t.st()[3] === 64, "New: empty, home, every side on, the kick as it was"); t.run(1); must(rms(t.run(2)) < -100, "and with the kick off it is silent");
  t.ex.th_new(); must(t.cells().join() === c && t.st()[3] === (m | 64) && t.st()[6], "New again: all of it back"); t.ex.th_new(); t.ex.th_tap(5); t.ex.th_tap(5); t.ex.th_tap(5); t.ex.th_tap(5); wipe(t); t.ex.th_new();
  must(t.cells().join() === open().cells().join(), "after another move, an empty one is dealt as it came");
}
function rules() {
  const t = open(), at = t.cells(), homes = t.lives(), same = (a, b) => a.join() === b.join(), sum = (a) => a.reduce((x, y) => x + y, 0);
  const rings = Array.from({ length: 12 }, (_, r) => Array.from({ length: 16 }, (__, p) => p).map((p) => t.ex.th_ring(r, p)));
  const times = Array(96).fill(0); rings.flat().forEach((c) => times[c]++);
  must(times.every((n) => n === 2), "every tile is on exactly two rings, one across and one down");
  must(rings.every((r) => new Set(r).size === 16 && [0, 4, 8, 12].every((p) => new Set(r.slice(p, p + 4).map((c) => c >> 4)).size === 1)), "a ring goes through four faces, four tiles each");
  let lines = true;
  for (let f = 0; f < 6; f++) for (let l = 0; l < 8; l++) { const v = t.ex.th_line(f, l), w = v & 1 ? 1 : -1; for (let j = 0; j < 4; j++) lines &&= rings[v >> 6][(v >> 1 & 31) + w * j + 16 & 15] === f * 16 + (l < 4 ? l * 4 + j : j * 4 + l - 4); }
  must(lines, "each row and column of a face is where th_line says");
  t.ex.th_turn(3, 4); must(!same(t.cells(), at) && sum(t.cells()) === sum(at), "a side round moves hits and loses none"); t.ex.th_turn(3, -4); must(same(t.cells(), at) && t.st()[6] === 0, "and back is as it was, with nothing to solve");
  let seed = 7; const dice = (n) => (seed = seed * 48271 % 2147483647) % n;
  for (let i = 0; i < 900; i++) t.ex.th_turn(dice(12), dice(9) - 4);
  must(sum(t.cells()) === sum(at), "900 turns: as many hits as before"); must(!same(t.lives(), homes), "and a mess");
  t.ex.th_solve(); t.run(t.bar(2.2)); must(same(t.cells(), at) && same(t.lives(), homes) && t.st()[5] === 0, "SOLVE takes even that home, within two bars");
  wrecks(t, at);
  two(t, at);
  t.ex.th_drift(1); t.ex.th_flick(5, 1); const a = t.st()[TURN + 5]; t.run(t.bar(4)); must(t.st()[TURN + 5] - a >= 3, "with DRIFT a flicked ring goes on, a tile a bar");
  keeps(t, at);
}
function wrecks(t, at) {
  const same = (a, b) => a.join() === b.join(), turns = () => t.st().slice(TURN, TURN + 12).map((v) => v & 15).join(), beat = t.bar(.25), was = turns(), saved = () => new Uint8Array(t.ex.memory.buffer, t.ex.th_save_at(), t.ex.th_save_n()).join(), s0 = saved();
  const mess = () => { t.ex.th_held(); t.ex.th_beat(2); t.ex.th_pull(3, 1); t.ex.th_pull(6, -1); t.ex.th_pull(3, 2); };
  mess(); must(!same(t.cells(), at), "WRECK, held: what the thumb crosses is pulled along");
  const steps = new Set(); for (let i = 0; i < 40; i++) { t.run(beat / 20); steps.add(t.st()[0]); } must([...steps].sort().join() === "10,11,8,9", `and the beat it rests on repeats (${[...steps]})`);
  must(saved() === s0, "a page closed now has kept none of it");
  const ask = () => t.st()[244] === 1, m = t.cells(); t.ex.th_let_go(); must(same(t.cells(), m) && ask() && saved() !== s0, "let go: it stays as it is, and that is saved");
  t.run(beat * 2); const s1 = new Set(); for (let i = 0; i < 40; i++) { t.run(beat / 10); s1.add(t.st()[0]); } must(s1.size > 12, "the beat no longer repeats"); must(same(t.cells(), m) && ask(), "and both buttons wait");
  t.ex.th_undo(); t.run(beat * 1.1); must(same(t.cells(), at) && t.st()[5] === 0 && turns() === was && !ask(), "Undo: as it was before, within a beat, and the picture too");
  mess(); t.ex.th_let_go(); t.ex.th_keep(); must(same(t.cells(), m) && !ask(), "Keep: kept"); t.ex.th_undo(); t.run(beat * 2); must(same(t.cells(), m), "and no Undo then"); t.ex.th_solve(); t.run(t.bar(2.2)); must(same(t.cells(), at), "SOLVE takes that back");
  mess(); t.ex.th_let_go(); t.ex.th_turn(0, 1); must(!ask(), "another move keeps it too"); t.ex.th_turn(0, -1); must(same(t.cells(), m), "with the wreck in it"); mess(); const m2 = t.cells(); t.ex.th_let_go(); t.ex.th_undo(); t.run(beat * 1.1); must(same(t.cells(), m) && !same(m, m2), "a second wreck, undone, is the first one"); t.ex.th_solve(); t.run(t.bar(2.2)); must(same(t.cells(), at), "and SOLVE is home");
  mess(); t.ex.th_let_go(); t.ex.th_undo(); t.ex.th_turn(0, 1); t.ex.th_turn(0, -1); must(same(t.cells(), at) && !t.st()[5], "a hand faster than the beat: undone first");
  t.ex.th_held(); t.run(.1); t.ex.th_let_go(); t.run(t.bar(3)); must(same(t.cells(), at) && !ask() && turns() === was, "pressed and nothing pulled: nothing has moved, and nothing is asked");
}
function two(t, at) {                                                       // the other thumb, meanwhile
  const same = (a, b) => a.join() === b.join(), turns = () => t.st().slice(TURN, TURN + 12).map((v) => v & 15).join(), beat = t.bar(.25), was = turns(), ask = () => t.st()[244] === 1;
  t.ex.th_held(); t.ex.th_beat(2); t.ex.th_pull(3, 1); t.ex.th_pull(6, -1); const d = t.cells(); t.ex.th_tap(20); t.ex.th_turn(1, 1); must(t.st()[5] === 3 && !same(t.cells(), d), "the other thumb taps and turns while it is wrecked"); const both = t.cells(); t.ex.th_let_go(); must(same(t.cells(), both) && ask(), "that stays too");
  t.ex.th_undo(); t.run(beat * 1.1); must(same(t.cells(), at) && turns() === was, "and one Undo takes it all back");
  t.ex.th_lean(1, .2, .5); t.ex.th_lean(3, .8, .5); t.ex.th_mute(1, 1); t.ex.th_mute(3, 1); must(!(t.st()[3] & 10), "two sounds bent at once: both are heard, off or not"); t.ex.th_lift(1); must((t.st()[3] & 10) === 2, "and each goes with its own thumb"); t.ex.th_lift(3); for (const f of [1, 3]) { t.ex.th_mute(f, 0); t.ex.th_lean(f, .5, .5); t.ex.th_lift(f); }
}
const PATH = 246, HEAD = 247, STEPS = 248, ORDER = 249;
function line(t, n) { const a = []; let was = t.st()[STEPS]; for (let i = 0; i < 90 * n && a.length < n; i++) { t.ex.th_run(); const s = t.st(); if (s[STEPS] !== was) { was = s[STEPS]; a.push([s[HEAD], s[0]]); } } return a; }   // where it goes, and on which 16th
function paths() {
  const t = open(), rings = Array.from({ length: 12 }, (_, r) => Array.from({ length: 16 }, (__, p) => t.ex.th_ring(r, p))), beside = (a, b) => rings.some((r) => { const i = r.indexOf(a), j = r.indexOf(b); return i >= 0 && j >= 0 && ((i - j) & 15) % 14 === 1; });
  for (const p of [1, 2]) {
    const u = open(); wipe(u); u.ex.th_path(p); const a = line(u, 100).map(([c]) => c), name = ["", "Around", "Snake"][p], jumps = a.slice(1).filter((c, i) => !beside(a[i], c)).length;
    must(new Set(a.slice(0, 96)).size === 96 && a.slice(96).join() === a.slice(0, 4).join(), `${name}: all 96 tiles once, and round again`); must(p === 1 || !jumps, `and ${jumps} jumps`);
    for (const c of [a[9], a[50]]) u.ex.th_tap(c); u.run(u.bar(1)); const b = line(u, 40), seen = new Set(b.map(([c]) => c)); must(seen.size === 8 && seen.has(a[9]) && seen.has(a[50]) && b.every(([c, s]) => a.indexOf(c) % 4 === s % 4), "two lit: only their two beats, each tile still on its own 16th");
  }
  mine(); gone(); bends();
}
function ordered(t, order) {                                                // Keep, and a tap is a tap. Order, and it isn't, until Keep or Undo
  const on = () => t.st()[453], ask = () => t.st()[244], lit = (c) => !!Number(t.cells()[c]), r0 = lit(14), x0 = lit(50), c0 = t.cells().join(); must(!on() && !ask(), "Keep: the order is made");
  t.ex.th_tap(14); t.ex.th_tap(50); must(order().join() === "1,2,3,4" && !t.st()[ORDER + 50] && lit(14) !== r0 && lit(50) !== x0 && !on(), "a tap lights a tile or puts it out, and the order stays");
  line(t, 5); let q = line(t, 8); while (q[0][0] !== 5) q = q.slice(1); must(q.slice(0, 4).map(([c]) => c).join() === "5,6,14,21", "one that is out keeps its time, as a rest"); t.ex.th_tap(14); t.ex.th_tap(50);
  t.ex.th_path(1); t.ex.th_path(3); must(!on() && order().join() === "1,2,3,4", "back from another path: as it was"); const c1 = t.cells().join();
  t.ex.th_order(); must(on() === 1 && ask() === 1, "Order: and both buttons wait"); t.ex.th_tap(6); t.ex.th_tap(60); t.run(t.bar(3)); must(on() === 1 && order().join() === "1,0,2,3" && t.st()[ORDER + 60] === 4, "taps change it, however long it takes");
  const v = t.ex.th_line(0, 1); t.ex.th_turn(v >> 6, 3); must(on() === 1, "a turn doesn't end it"); t.ex.th_undo(); must(!on() && !ask() && order().join() === "1,2,3,4", "Undo: the order from before"); t.ex.th_turn(v >> 6, -3); must(t.cells().join() === c1, "and the tiles the taps changed, turned meanwhile or not");
  t.ex.th_order(); t.ex.th_tap(6); t.ex.th_keep(); must(order().join() === "1,0,2,3" && !on(), "Keep: the new one"); t.ex.th_order(); t.ex.th_undo(); must(order().join() === "1,0,2,3", "which Undo no longer takes back"); if (c0 !== c1) console.log("    (a note was taken from a neighbour)");
  t.ex.th_order(); t.ex.th_tap(14); t.ex.th_tap(21); t.ex.th_tap(6); t.ex.th_tap(14); t.ex.th_tap(21); t.ex.th_held(); must(!on(), "Wreck keeps it"); t.ex.th_let_go(); must(order().join() === "1,2,3,4", "and it is the one for what follows");
}
function mine() {
  const t = open(), same = (a, b) => a.join() === b.join(); t.ex.th_mute(6, 1); t.ex.th_path(3); t.run(6); must(rms(t.run(2)) < -100, "Mine, before a tap: silent"); wipe(t); wipe(t); t.ex.th_new(); t.ex.th_path(3);
  for (const c of [5, 6, 14, 21]) t.ex.th_tap(c); line(t, 5); let a = line(t, 12); while (a[0][0] !== 5) a = a.slice(1);
  must(a.slice(0, 8).map(([c]) => c).join() === "5,6,14,21,5,6,14,21", `tapped 5, 6, 14, 21: played so (${a.map(([c]) => c)})`);
  const gap = (i) => (a[i + 1][1] - a[i][1]) & 15; must(gap(0) === 1 && gap(1) === 2 && gap(2) === 4 && a[4][1] % 4 === 0, `next to each other a 16th, further apart longer, and again on a beat (${[0, 1, 2, 3].map(gap)})`); must(rms(t.run(4)) > -45, "and heard");
  const order = () => [5, 6, 14, 21].map((c) => t.st()[ORDER + c]), before = t.cells(); must(order().join() === "1,2,3,4", "the page is told the order");
  const v = t.ex.th_line(0, 1); t.ex.th_turn(v >> 6, 3); must(order().join() === "1,2,3,4" && !same(t.cells(), before), "a turn leaves the path where it is, and brings other tiles onto it"); t.ex.th_turn(v >> 6, -3);
  t.ex.th_held(); t.ex.th_tap(6); t.ex.th_tap(40); t.ex.th_let_go(); must(order().join() === "1,2,3,4" && !t.st()[ORDER + 40] && !same(t.cells(), before), "a tap during a wreck is only a tap"); t.ex.th_undo(); t.run(t.bar(.3)); must(order().join() === "1,2,3,4" && same(t.cells(), before), "Undo after a wreck: as it was");
  t.ex.th_keep(); ordered(t, order);
  t.ex.th_new(); must(order().join() === "0,0,0,0" && t.st()[453] === 1, "New: no path, and taps make one"); t.ex.th_new(); must(order().join() === "1,2,3,4", "New again: that one");
  const k = new Uint8Array(t.ex.memory.buffer, t.ex.th_save_at(), t.ex.th_save_n()).slice(), w = open(k); must(w.st()[PATH] === 3 && w.st()[ORDER + 14] === 3, "the path is kept"); t.ex.th_path(0); t.run(.1); must(t.st()[HEAD] === -1 && same(t.cells(), before), "All: as ever, and the tiles have not moved");
}
const BEND = 345, BEND_TURN = 441;
function bends() {                                                          // the second cube: what a place does to the hit on it
  const t = open(), at = () => Array.from(t.st().subarray(BEND, BEND + 96)).map((v) => Math.round(v * 100)).join(), mid = (x) => bands(x)[3] - bands(x)[1], flat = at();
  t.ex.th_mute(6, 1); wipe(t); for (const s of [0, 4, 8, 12]) t.ex.th_tap(2 * 16 + s); t.run(4);
  const plain = mid(t.run(8)), cells = t.cells().join(); for (const s of [0, 4, 8, 12]) t.ex.th_draw(2 * 16 + s, 1); t.run(3); const up = mid(t.run(8)); for (const s of [0, 4, 8, 12]) t.ex.th_draw(2 * 16 + s, -1); t.run(3); const down = mid(t.run(8));
  must(up > plain + 2 && down < plain - 2, `drawn up it is brighter, down darker (${[down, plain, up].map((v) => v.toFixed(1))} dB high over low)`); must(t.cells().join() === cells, "and no tile has moved");
  for (const s of [4, 8, 12]) t.ex.th_draw(2 * 16 + s, 0); t.ex.th_draw(2 * 16, 1); const a = at(), v = t.ex.th_line(2, 0); t.ex.th_bends(v >> 6, 4, 0); must(at() !== a && t.cells().join() === cells && t.st()[BEND_TURN + (v >> 6)] === 4, "it turns by itself: the tiles stay"); t.ex.th_bends(v >> 6, -4, 0); must(at() === a, "and back");
  t.ex.th_bends(v >> 6, 4, 1); const b = at(); t.run(t.bar(3)); must(at() === b, "flicked: it stays, without Drift"); t.ex.th_drift(1); t.ex.th_bends(v >> 6, -4, 1); t.run(t.bar(2.2)); must(at() !== a, "and with Drift it goes on, a place a bar"); t.ex.th_drift(0); const c = at(); t.run(t.bar(3)); must(at() === c && t.cells().join() === cells, "until Drift is off");
  t.ex.th_flat(); must(at() === flat, "New there: every hit as it came, and the tiles stay"); must(t.cells().join() === cells, "as they were"); t.ex.th_flat(); must(at() === c, "New again: as drawn");
  t.ex.th_new(); must(at() === flat, "New on the first cube clears both"); t.ex.th_new(); must(at() === c && t.cells().join() === cells, "and brings both back");
  const w = open(new Uint8Array(t.ex.memory.buffer, t.ex.th_save_at(), t.ex.th_save_n()).slice()); must(Array.from(w.st().subarray(BEND, BEND + 96)).map((q) => Math.round(q * 100)).join() === c, "and it is kept");
}
const SOUND = 454, LEVEL = 468, worn = (t) => Array.from(t.st().subarray(SOUND, SOUND + 7)).join();
function wears() {                                                          // any sound in any place
  const only = (p, go) => { const t = open(); for (let g = 0; g < 7; g++) t.ex.th_mute(g, g !== p); for (let i = 0; i < 96; i++) for (let n = 0; n < 4 && (t.cells()[i] > 0) !== (i >> 4 === p && i % 4 === 2); n++) t.ex.th_tap(i); go(t); t.run(1); return t.run(t.bar(4)); };
  const shelf = (t) => Array.from({ length: 64 }, (_, i) => t.ex.th_shelf(i)).filter((c) => c >= 0), all = shelf(open()), far = (a, b) => Math.max(...bands(a).map((v, i) => Math.abs(Math.max(v, -75) - Math.max(bands(b)[i], -75))));
  must(all.length > 50 && new Set(all).size === all.length, `${all.length} sounds on the shelves, each once`);
  const said = all.map((c, i) => rms(only([1, 3, 6][i % 3], (t) => t.ex.th_wear([1, 3, 6][i % 3], c)))); must(said.every((v) => v > -62 && v < -8), `each is heard where it is put (${Math.min(...said).toFixed(0)} .. ${Math.max(...said).toFixed(0)} dB)`);
  const tom = all[30]; must(far(only(5, (t) => t.ex.th_wear(5, tom)), only(0, (t) => t.ex.th_wear(0, tom))) < 1.5, "and the same in one place as in another");
  const t = open(), w0 = worn(t), cells = t.cells().join(); t.ex.th_lean(0, .9, .3); t.ex.th_lift(0); t.ex.th_louder(0, 3); t.ex.th_swap(0, 6); const s = t.st();
  must(s[SOUND] === Number(w0.split(",")[6]) && s[SOUND + 6] === Number(w0.split(",")[0]) && Math.abs(s[475] - .9) < .01 && s[LEVEL + 6] === 3, "Low and the kick change places, as bent and as loud as they were"); must(t.cells().join() === cells, "and no tile has moved");
  t.ex.th_swap(6, 0); must(worn(t) === w0 && t.st()[LEVEL] === 3, "and back"); t.ex.th_wear(5, tom); const mine = worn(t);
  const back = open(new Uint8Array(t.ex.memory.buffer, t.ex.th_save_at(), t.ex.th_save_n()).slice()); must(worn(back) === mine && back.st()[LEVEL] === 3, "it is kept");
  t.ex.th_came(); must(worn(t) === w0 && !t.st()[LEVEL], "New there: the cube's own sounds"); t.ex.th_came(); must(worn(t) === mine && t.st()[LEVEL] === 3, "New again: mine"); t.ex.th_next(1); t.run(1); t.ex.th_next(-1); t.run(1); must(worn(t) === mine, "another cube and back: still mine");
  for (let i = 0; i < 40; i++) { t.ex.th_wear(i % 7, all[i]); t.ex.th_run(); } const end = worn(t).split(",").map(Number), fast = open(); end.forEach((c, p) => fast.ex.th_wear(p, c)); t.ex.th_louder(0, 0); t.ex.th_lean(0, .5, .5); t.ex.th_lift(0); t.run(3); fast.run(3); must(far(t.run(t.bar(8)), fast.run(fast.bar(8))) < 3, "flipped through fast, each ends up as it should");
  const kick = (x, y) => only(6, (q) => q.ex.th_lean(6, x, y)), a = kick(.5, .5); must(bands(kick(0, .5), [[20, 45], [45, 60]])[0] > bands(a, [[20, 45], [45, 60]])[0] + 3, "the kick goes lower"); must(rms(kick(.5, 0)) < rms(a) - 2 && rms(kick(.5, 1)) > rms(a) + .5, `shorter and longer (${rms(kick(.5, 0)).toFixed(1)}, ${rms(a).toFixed(1)}, ${rms(kick(.5, 1)).toFixed(1)} dB)`); must(Math.abs(rms(only(6, (q) => q.ex.th_louder(6, -12))) - rms(a) + 12) < 1.5, "and softer by what it says");
}
function gone() {                                                           // one from before there were paths
  const t = open(); t.ex.th_tap(7); t.ex.th_flick(2, 5); const all = new Uint8Array(t.ex.memory.buffer, t.ex.th_save_at(), t.ex.th_save_n()).slice(), one = 6 * 97, two_ = 6 * 96;
  const cut = (n) => { const k = all.slice(0, n); new DataView(k.buffer).setUint32(4, n, true); return k; }, before = all.length - 4 * Math.ceil((one + two_ + 96 + 42) / 4);
  must(open(cut(before)).cells().join() === t.cells().join(), "a cube kept before there were paths is still there");
  must(open(cut(before + 4 * Math.ceil(one / 4))).cells().join() === t.cells().join(), "and one from before the second cube");
  const old = open(cut(before + 4 * Math.ceil((one + two_) / 4))); must(old.cells().join() === t.cells().join() && worn(old) === worn(open()), "and one from before sounds could be moved, with the sounds it had");
  t.ex.th_wear(1, 3); const wore = worn(t), last = new Uint8Array(t.ex.memory.buffer, t.ex.th_save_at(), t.ex.th_save_n()).slice(), n = before + 4 * Math.ceil((one + two_ + 96) / 4), k = last.slice(0, n); new DataView(k.buffer).setUint32(4, n, true); must(worn(open(k)) === wore, "and one from before whole kits, as it was put together");
}
function kits() {                                                           // all seven at once, recorded ones too
  const t = record(open()), cells = t.cells().join(), w0 = worn(t), n = t.ex.th_wholes(), WHOLE = 484, saved = (q) => new Uint8Array(q.ex.memory.buffer, q.ex.th_save_at(), q.ex.th_save_n()).slice();
  const all = Array.from({ length: 112 }, (_, i) => t.ex.th_shelf(i)).filter((c) => c >= 0); must(new Set(all).size === all.length && all.filter((c) => t.ex.th_kit_of(c) >= 0).length === 33, "thirty-three recordings on their shelves, each once");
  must(t.ex.th_shelves() === 7 && t.st()[WHOLE] === n - 6, "a cube that nobody touched wears its own kit");
  t.ex.th_lean(0, .9, .3); t.ex.th_lift(0); t.ex.th_louder(1, 4); t.ex.th_wear(5, all[20]); const mine = worn(t); must(t.st()[WHOLE] === -1, "one sound changed: it is a hand's own");
  for (let i = 0; i < n; i++) { t.ex.th_whole(i); t.run(.3); if (t.st()[WHOLE] !== i) must(false, `kit ${i} is on`); }
  const s = t.st(); must(t.cells().join() === cells && Math.abs(s[40] - .9) < .01 && s[LEVEL + 1] === 4, "through all of them: no tile moved, every bend and level as it was");
  t.ex.th_whole(0); const back = record(open(saved(t))); must(worn(back) === worn(t) && back.st()[WHOLE] === 0, "a recorded kit is kept"); back.ex.th_whole(n); must(worn(back) === mine, "and the last one brings mine back");
  t.ex.th_came(); must(worn(t) === w0, "New there: as it came"); t.ex.th_came(); must(worn(t) === worn(record(open(saved(t)))), "and back");
}
function recorded() {                                                       // what the recordings sound like, and the whole kits
  const n = open().ex.th_wholes(); let steep = 0, tall = 0;
  const solo = (i, p, go = () => {}, have = true) => { const q = open(); if (have) record(q); q.ex.th_whole(i); for (let g = 0; g < 7; g++) q.ex.th_mute(g, g !== p); for (let c = 0; c < 96; c++) for (let k = 0; k < 4 && (q.cells()[c] > 0) !== (c >> 4 === p && c % 4 === 2); k++) q.ex.th_tap(c); go(q); q.run(1); return q.run(q.bar(2)); };
  const said = []; for (let i = 0; i < 4; i++) for (let p = 0; p < 7; p++) said.push(rms(solo(i, p))); must(said.every((v) => v > -50 && v < -14), `each recording is heard in its place (${Math.min(...said).toFixed(0)} .. ${Math.max(...said).toFixed(0)} dB)`);
  must(rms(solo(0, 6, () => {}, false)) < -90, "and is silent until it has come, nothing worse");
  const a = rms(solo(0, 6)), low = [[20, 50], [50, 100]], tone = (x) => { const [u, v] = bands(x, low); return u - v; };
  must(tone(solo(0, 6, (q) => q.ex.th_lean(6, .1, .5))) > tone(solo(0, 6)) + 2, "the 808's kick goes lower"); const sh = rms(solo(0, 6, (q) => q.ex.th_lean(6, .5, 0))), lo = rms(solo(0, 6, (q) => q.ex.th_lean(6, .5, 1))); must(sh < a - 1.5 && lo > a + .5, `shorter and longer (${sh.toFixed(1)}, ${a.toFixed(1)}, ${lo.toFixed(1)} dB)`);
  const top = (x) => bands(solo(1, 1, (q) => q.ex.th_lean(1, x, .5)))[3]; must(top(0) < top(.5) - 6 && top(1) > top(.5) + 1, "its hat goes darker and brighter");
  const f = record(open()); f.run(2); for (let i = 0; i < 60; i++) { f.ex.th_whole(i * 5 % n); const x = f.run(.11); for (let k = 1; k < x.length; k++) steep = Math.max(steep, Math.abs(x[k] - x[k - 1])); tall = Math.max(tall, peak(x)); } must(tall < .98, `flipped nine times a second: never at the ceiling (${tall.toFixed(2)}, steepest step ${steep.toFixed(2)})`);
  f.ex.th_whole(0); f.run(4); const g = record(open()); g.ex.th_whole(0); g.run(4); const A = bands(f.run(f.bar(8))), B = bands(g.run(g.bar(8))); must(A.every((v, i) => Math.abs(Math.max(v, -75) - Math.max(B[i], -75)) < 3), "and then it is the kit that it says");
  for (let i = 0; i < n; i++) { const q = record(open()); q.ex.th_whole(i); q.run(1); const x = q.run(q.bar(4)), b = bands(x); must(peak(x) < .98 && rms(x) > -24 && b[0] > b[3] + 8, `${nm(q, q.ex.th_whole_name(i))}: loud enough, the floor over the top (rms ${rms(x).toFixed(0)}, peak ${peak(x).toFixed(2)})`); }
}
function keeps(t, at) {
  const same = (a, b) => a.join() === b.join();
  const k = new Uint8Array(t.ex.memory.buffer, t.ex.th_save_at(), t.ex.th_save_n()).slice(), u = open(k); must(same(u.cells(), t.cells()), "what is kept comes back");
  k[0] ^= 1; must(same(open(k).cells(), at), "and something else is not taken for it");
  const w = open(), b0 = w.cells(); w.run(w.bar(10)); for (let i = 0; i < 30; i++) w.run(w.bar(1)); must(same(w.cells(), b0), "left alone for forty bars: nothing has moved");
}
function sounds() {
  const names = (t, p) => { const b = new Uint8Array(t.ex.memory.buffer); let s = ""; for (; b[p]; p++) s += String.fromCharCode(b[p]); return s; };
  for (let k = 0; k < 6; k++) {
    const to = () => { const t = open(); t.ex.th_next(k); t.run(1); return t; }, t = to(), all = t.run(t.bar(8));
    console.log(`\n${names(t, t.ex.th_name(k))}   rms ${rms(all).toFixed(1)}  peak ${peak(all).toFixed(2)}   ${bands(all).map((v) => v.toFixed(0)).join(" ")}`);
    must(peak(all) < .98 && rms(all) > -24 && bands(all)[0] > bands(all)[3] + 8, "loud enough, not at the ceiling, the floor well over the top");
    if (args.includes("--wav")) wav(`${args[args.indexOf("--wav") + 1]}/${k}.wav`, all);
    if (!args.includes("--loud")) continue;
    for (let f = -1; f < 6; f++) {
      const say = (x, y) => { const s = to(); for (let g = 0; g < 7; g++) s.ex.th_mute(g, g !== (f < 0 ? 6 : f)); if (f >= 0) { const c = s.cells(); for (let i = 0; i < 16; i++) if ((c[f * 16 + i] > 0) !== (i % 4 === 2)) s.ex.th_tap(f * 16 + i); s.ex.th_lean(f, x, y); } s.run(1); return s.run(s.bar(4)); };
      const show = (o) => `${rms(o).toFixed(0)} [${bands(o).map((v) => v.toFixed(0)).join(" ")}]`, o = say(.5, .5);
      console.log(`  ${(FACES[f] ?? "kick").padEnd(6)}${names(t, t.ex.th_sound(t.st()[454 + (f < 0 ? 6 : f)])).padEnd(14)} ${show(o)}` + (f < 0 ? "" : `   dark ${show(say(0, .5))}  bright ${show(say(1, .5))}  short ${rms(say(.5, 0)).toFixed(0)} long ${rms(say(.5, 1)).toFixed(0)}`));
    }
  }
}
function wav(to, x) { const b = Buffer.alloc(44 + 2 * x.length); b.write("RIFF", 0); b.writeUInt32LE(36 + 2 * x.length, 4); b.write("WAVEfmt ", 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20); b.writeUInt16LE(1, 22); b.writeUInt32LE(44100, 24); b.writeUInt32LE(88200, 28); b.writeUInt16LE(2, 32); b.writeUInt16LE(16, 34); b.write("data", 36); b.writeUInt32LE(2 * x.length, 40); x.forEach((v, i) => b.writeInt16LE(Math.round(v * 32767), 44 + 2 * i)); writeFileSync(to, b); }
if (import.meta.main ?? process.argv[1]?.endsWith("thumbs/tests/cube.mjs")) {
  rules(); symbols(); paths(); shaken(); quiet(); wears(); kits(); recorded(); sounds();
  console.log(bad ? `\n${bad} failed` : "\nall good"); process.exitCode = bad ? 1 : 0;
}
