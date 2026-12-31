#!/usr/bin/env node
// SPDX-License-Identifier: MPL-2.0
// A session shared from TENEMENT's phone page or HANDS' (pocket/tenement/session.js), played again: what the hands did, in words, and the sound.
//   node tools/session.mjs FILE [--site build/pocket/site] [--wav out.wav] [--all] [--state BLOCK]
// It runs the page's own worklet and wasm, with every message at the block of sound it came before, so the same build plays the same samples.
// Another build plays the same hands on what the sounds are now: it says so. --all: every message, not only what is worth a line.
// --state: only the page's numbers after that block of the last run, as JSON (what the tests compare).
import { readFileSync, writeFileSync } from "node:fs";
import { join, dirname } from "node:path";
import { fileURLToPath } from "node:url";

const args = process.argv.slice(2), opt = (n) => { const i = args.indexOf(n); return i < 0 ? null : args.splice(i, 2)[1]; }, flag = (n) => { const i = args.indexOf(n); return i >= 0 && !!args.splice(i, 1); };
const site = opt("--site") ?? join(dirname(fileURLToPath(import.meta.url)), "../build/pocket/site"), wav = opt("--wav"), every = flag("--all"), state = opt("--state");
if (!args[0]) { console.error("node tools/session.mjs FILE [--site DIR] [--wav OUT] [--all]"); process.exit(2); }

const open = (v) => {                                        // as session.js packed it
  if (!v || typeof v !== "object") return v;
  if (typeof v.z === "string") { const b = Buffer.from(v.z, "base64"), o = []; for (let i = 0; i < b.length; i++) if (b[i]) o.push(b[i]); else for (let n = b[++i]; n; n--) o.push(0); return Uint8Array.from(o); }
  return Array.isArray(v) ? v.map(open) : Object.fromEntries(Object.entries(v).map(([k, q]) => [k, open(q)]));
};
const arg = (s) => (s[0] === "j" ? open(JSON.parse(decodeURIComponent(s.slice(1)))) : Number(s));
const lines = readFileSync(args[0], "utf8").replace(/\r/g, "").split("\n").map((s) => s.trim()).filter(Boolean);
const head = lines.find((l) => /^# \S+ session/.test(l)) ?? "", name = /^# (\S+) session/.exec(head)?.[1] ?? "TENEMENT", build = /build (\w+)/.exec(head)?.[1];
const hands = name === "HANDS", dir = join(site, name.toLowerCase());
const runs = [];
for (const l of lines) {
  if (l[0] === "#") continue;
  if (l.startsWith("start ")) { runs.push({ when: l.split(" ")[1], rate: +/rate=(\d+)/.exec(l)[1], thinned: l.includes(" thinned"), state: arg(l.split(" ").at(-1)), log: [], end: 0 }); continue; }
  const r = runs.at(-1); if (!r) continue;
  for (const w of l.split(" ")) {
    const m = /^(\d+)([:~])(.*)$/.exec(w); if (!m) throw new Error(`not a session's line: ${l.slice(0, 80)}`);
    r.end += +m[1];
    const [f, ...a] = m[2] === "~" ? ["pg_move", ...m[3].split(",")] : m[3].split(",");
    if (f !== "end") r.log.push([r.end, f, ...a.map(arg)]);
  }
}
if (!runs.length) throw new Error("no session in it");
const now = JSON.parse(readFileSync(join(dir, "build.json"), "utf8")).id;
if (state) { runs.splice(0, runs.length - 1); console.log = () => {}; }
console.log(head.slice(2));
if (build !== now) console.log(`NOTE: made on build ${build}; this is build ${now}. The hands are the same, the sound may not be.`);

const LANE = ["Kick", "Low", "Dust", "Voice", "Metal", "Air", "Room", "Keys"], MODE = ["Generative", "Coffee table", "Noodle", "Performance"], SPEED = ["1/4", "1/2", "1x", "2x"];
const DO = hands ? null : { 0: "event", 1: "dial", 2: "take", 3: "pick", 4: "field", 5: "sound", 6: "envelope", 7: "LFO", 8: "pattern", 9: "step", 10: "note", 11: "mute", 12: "solo", 13: "everything back", 14: "hold", 15: "undo", 16: "stop", 17: "dial to the middle", 18: "as the take", 19: "change now", 22: "throw it", 23: "stay", 24: "back", 25: "again", 28: "out", 29: "volume of a place", 30: "hold or live", 31: "a step's pitch", 32: "a step's hit", 33: "a step's slide", 34: "a row of steps" };
const soft = (s) => s.toLowerCase().replace(/^./, (c) => c.toUpperCase()), clock = (s) => `${Math.floor(s / 60)}:${(s % 60).toFixed(1).padStart(4, "0")}`;

for (const [i, run] of runs.entries()) {
  let Made = null;
  globalThis.sampleRate = run.rate;
  globalThis.AudioWorkletProcessor = class { constructor() { this.port = { postMessage: (m) => { if (m?.did) this.came = m; }, onmessage: null }; } };
  globalThis.registerProcessor = (_, k) => { Made = k; };
  (0, eval)(`{${readFileSync(join(dir, "worklet.js"), "utf8")}\n}`);
  const module = new WebAssembly.Module(readFileSync(join(dir, hands ? "hands.wasm" : "app.wasm")));
  const e = new Made({ processorOptions: { module, ...run.state } }), ex = e.ex;
  const at = (q) => clock(q * 128 / run.rate), say = (q, t) => console.log(`${at(q).padStart(7)}  ${t}`);
  console.log(`\n${runs.length > 1 ? `Run ${i + 1}: ` : ""}from ${run.when}, ${clock(run.end * 128 / run.rate)} long${run.thinned ? ", its older moves thinned (so not to the sample)" : ""}`);

  /* what is there, read from the numbers the page draws from */
  const nums = () => (hands ? null : new Float32Array(ex.memory.buffer, ex.ph_state(), ex.ph_state_n())), lp = () => new Float32Array(ex.memory.buffer, ex.pg_state(), ex.pg_size(0));
  const picked = () => lp()[17], cur = () => lp()[5] + 1, take = () => { const n = lp()[2]; return hands ? `${e.text(1, n >> 2, 0)} / ${e.text(2, n, 0)}` : `${e.text(3, n >> 2, 0)} / ${e.text(5, n, 0)}`; };
  const HEAD = ex.pg_size(1), LOOP = ex.pg_size(2), LOOPS = ex.pg_size(3), DIAL = ex.pg_size(4), KP = hands ? ex.pg_count(11) : 8;
  const dialName = (l, f) => { if (l === 6) return soft(hands ? e.text(5, f, 0) : e.text(10, f, 0)); const n = hands ? e.text(7, f, 0) : e.text(12, f, 0); return `${LANE[l] ?? l} ${n}`; };
  const heard = (l, f) => {                                  // where it is, with a hand or a loop on it, in its own words
    if (l === 6) { const v = Math.round(lp()[25 + f]); return hands ? String(v) : e.text(16, f, v); }
    if (l !== picked()) return "?";
    if (!hands) return e.text(13, f, 0);
    const s = lp(), p = HEAD + LOOP * LOOPS + DIAL * f, lo = s[p + 1], hi = s[p + 2]; return e.text(8, f, Math.round(Math.min(hi, Math.max(lo, s[p] + s[p + 4] * (hi - lo)))));
  };
  const loopIs = () => { const s = lp(), p = HEAD + LOOP * s[5]; return `loop ${cur()}, ${s[p + 1]} bars at ${SPEED[s[p + 2]]}`; };
  const tally = new Map(), touch = new Map(), key = new Map(); let sheet = false, mode = hands ? -1 : nums()[0], was = take(), sum = 0, peak = 0, quiet = 0;
  say(0, `${take()}${hands ? "" : `, ${MODE[mode] ?? mode}`}${Object.keys(run.state.sets ?? {}).length ? `, with loops kept from before in ${Object.keys(run.state.sets).length} scenes` : ""}`);
  const put = (t) => tally.set(t, (tally.get(t) ?? 0) + 1);

  function before(q, f, a) {                                 // words for what is about to be done; some of it is said when it is over
    if (f === "pg_touch") { touch.set(a[0], { q, l: a[1], f: a[2], from: heard(a[1], a[2]), least: 0, most: 0, n: 0, rec: lp()[7] }); return; }
    if (f === "pg_move") { const t = touch.get(a[0]); if (t) { t.n++; t.least = Math.min(t.least, a[1]); t.most = Math.max(t.most, a[1]); if (t.l === 6) { const v = lp()[25 + t.f]; t.lo = Math.min(t.lo ?? v, v); t.hi = Math.max(t.hi ?? v, v); } } return; }
    if (f === "pg_off") {
      const t = touch.get(a[0]); touch.delete(a[0]); if (!t || !t.n) return;
      put(dialName(t.l, t.f)); say(t.q, `${dialName(t.l, t.f)}: ${t.from} to ${heard(t.l, t.f)}${t.hi - t.lo > 3 ? ` (between ${Math.round(t.lo)} and ${Math.round(t.hi)})` : ""}, over ${((q - t.q) * 128 / run.rate).toFixed(1)} s${t.rec ? `, into loop ${cur()}` : ""}`); return;
    }
    if (f === "pg_key") { const n = hands ? e.text(3, a[0], 0) : e.text(9, a[0], 0); if (a[1]) key.set(a[0], q); else if (key.has(a[0])) { put(soft(n)); say(key.get(a[0]), `${soft(n)} held ${((q - key.get(a[0])) * 128 / run.rate).toFixed(1)} s`); key.delete(a[0]); } return; }
    const w = { load: () => `sound took ${a[0]}% of the time it had`, note: () => (a[0] === "tab" ? `(looks at ${a[1]})` : a[0] === "loops" ? (a[1] === "open" ? "opens the loop" : "closes the loop") : a[1] ? (sheet = true, `(opens the ${a[1]} sheet)`) : sheet ? (sheet = false, "(closes the sheet)") : null),
      undo: () => "undo, a loop's step", sets: () => "every loop of every scene: emptied, or put back", empty: () => "every loop emptied", over: () => (a[5] || a[6] ? "a shared session opened, or their own again" : a[3] ? "FRESH: a clean start" : "another state is put back"),
      pg_pick: () => `loop ${a[0] + 1} opened`, pg_fire: () => `loop ${a[0] + 1} played once`, pg_bars: () => `loop ${cur()}: ${a[0]} bars`, pg_wipe: () => (a[1] ? `loop ${cur()}: a stretch rubbed out` : `loop ${cur()}: ${a[0] < 0 ? "emptied" : "a row deleted"}`), pg_draw: () => null,
      pg_tap_add: () => `loop ${cur()}: a press drawn in`, pg_tap_off: () => `loop ${cur()}: a press taken out`, pg_copy: () => `loop ${cur()} copied`, pg_lift: () => `loop ${cur()}: a row lifted into a loop of its own`, pg_keep: () => `loop ${cur()} kept into the sounds`, pg_last: () => "Catch last", pg_catch: () => `Catch, the last ${a[0]} bars`, pg_take: () => `Catch the last ${a[0]} bars`, pg_grab: () => `Catch hands, the last ${a[0]} bars`,
      pg_edit: () => `loop ${cur()}: a row's ${["amount", "shift", "smoothing", "lock", "switch"][a[1]]}: ${a[2]}`,
      pg_set: () => ({ 0: `loop ${cur()}: ${SPEED[a[1]]}`, 1: `loop ${cur()}: mutate ${a[1]}%`, 2: a[1] ? `REC on, ${loopIs()}` : "REC off", 3: `all loops: ${["stay", "in order", "wander"][a[1]]}`, 5: a[1] ? "loops wait" : "loops on", 6: a[1] ? "erasing" : "erasing over", 7: `loop ${cur()}: ${["next", "under", "once"][a[1]]}`, 9: `loop ${cur()}: ${a[1] ? "off" : "on"}`, 10: "", 11: `all loops: ${SPEED[a[1]]}`, 13: `loop ${cur()}: amount ${a[1]}%`, 14: `loop ${cur()}: chance ${a[1]}%`, 15: `loop ${cur()}: a new chance each ${["bar", "beat", "round"][a[1]]}`, 12: `loop ${cur()}: presets ${["cut", "glide over a beat", "glide over a bar", "glide all the way"][a[1]]}` }[a[0]] ?? `loops: ${a}`),
      pg_aside: () => `what waited for a loop goes into ${a[0] < 0 ? "an empty one" : `loop ${a[0] + 1}`}`, pg_aside_off: () => "what waited for a loop is let go", pg_empty: () => `loop ${a[0] + 1} emptied`,
      pg_hole: () => `loop ${cur()}: ${a[2] ? "steps skipped" : "steps back in"}${a[1] - a[0] >= 256 ? ", all of them" : `, 16ths ${a[0] + 1} to ${a[1]}`}`,
      pg_home: () => (a[0] < 0 ? "both dots" : `the dot of ${dialName(6, a[0])}`) + " back on the preset", pg_here: () => `${dialName(6, a[0])}: ${Math.round(a[1])} for all of loop ${cur()}`,
      ph_do: () => ({ 0: () => (a[1] >= 1 && a[1] <= 4 ? "" : "REC"), 1: () => `${soft(e.text(10, a[1], 0))}: ${e.text(16, a[1], a[2])}`, 3: () => `picks ${LANE[a[1]]}`, 4: () => `${LANE[picked()]} ${e.text(12, a[1], 0)}: ${a[2]}`, 11: () => `${LANE[a[1]]} off or on`, 28: () => `${LANE[a[1]]} ${a[2] === 2 ? "off" : "out for now"}`, 12: () => `${LANE[a[1]]} ${a[2] === 1 ? "solo" : "solo over"}`, 16: () => (a[2] ? "stop" : "play"), 31: () => `${LANE[picked()]} step ${a[1] + 1}: pitch ${a[2]}`, 32: () => `${LANE[picked()]} step ${a[1] + 1}: hit ${a[2] || "as written"}`, 33: () => `${LANE[picked()]} step ${a[1] + 1}: ${a[2] ? "slides" : "no slide"}`, 34: () => `${LANE[picked()]} ${["pitch", "hit", "slide"][a[1]]} row: ${a[2] < 0 ? "cleared" : a[2] ? `${a[2]} steps long` : "as long as the pattern"}` }[a[0]]?.() ?? `${DO[a[0]] ?? `ph_do ${a[0]}`}${[2, 9, 10, 24].includes(a[0]) ? ` ${a[1]}` : ""}`),
      pg_block_open: () => "", pg_block_edge: () => `loop ${cur()}: a preset starts ${Math.abs(a[1] / 8)} beats ${a[1] < 0 ? "sooner" : "later"}`, pg_block_order: () => `loop ${cur()}: a preset moved to place ${a[1] + 1}`, pg_block_split: () => `loop ${cur()}: a preset split in two`, pg_block_off: () => `loop ${cur()}: a preset taken out`,
      pg_block_swap: () => `loop ${cur()}: another preset in its place`, pg_block_plain: () => `loop ${cur()}: a bent preset as it was`, pg_block_step: () => `loop ${cur()}: step ${a[1] + 1} of a pattern in it`, pg_block_set: () => `loop ${cur()}: a dial of a preset in it set`, pg_block_draw: () => `loop ${cur()}: a dial of a preset in it drawn`,
      pg_reset: () => `${LANE[a[0]]}: all of it as its preset made it`, pg_sign_off: () => `loop ${cur()}: a preset taken out`, pg_wheel: () => null, ph_wheel: () => null }[f];
    if (!w) { if (every) say(q, `${f}(${a.map((v) => (v instanceof Uint8Array ? `${v.length} bytes` : typeof v === "object" ? "…" : v))})`); return; }
    if (f === "pg_set" && (a[0] === 1 || a[0] === 13 || a[0] === 14)) { const next = run.log[j]; if (next && next[1] === f && next[2] === a[0] && next[0] - q < run.rate / 128) return; }   // a dial says every step it passes: the last will do
    const t = w(); if (t) { if (!["note", "load"].includes(f)) put(t.replace(/^loop \d+: /, "").replace(/[-\d.]+/g, "n")); if (every || f !== "load" || a[0] > 60) say(q, t); }
  }
  const out = wav ? new Int16Array(run.end * 256) : null, L = new Float32Array(128), R = new Float32Array(128), KIND = ["voice", "envelope", "LFO", "pattern"], names = () => (hands ? [0, 1, 2].map((k) => e.text(9, k, 0)) : [0, 1, 2, 3].map((k) => e.text(15, k, 0))); let j = 0, flips = null;
  for (let q = 0; q < run.end; q++) {
    for (; j < run.log.length && run.log[j][0] <= q;) {
      const [, f, ...a] = run.log[j++], wheel = f === "ph_wheel" || f === "pg_wheel"; if (wheel) flips ??= { n: names(), q };
      before(q, f, a);
      if (f !== "note" && f !== "load") e.port.onmessage({ data: [[f, ...a]] });
      if (["pg_take", "pg_catch", "pg_grab", "pg_aside"].includes(f)) { const d = e.came; if (d?.did === f) say(q, d.got >= 0 ? `caught: loop ${d.got + 1}` : d.waits ? "caught, and it waits for a loop to make way" : "nothing caught"); }
      if (f === "ph_do" && a[0] === 0 && a[1] >= 1 && a[1] <= 4 && a[1] - 1 !== mode) say(q, MODE[mode = a[1] - 1]);
    }
    e.log.length = 0;
    e.process([], [[L, R]]);
    if (flips && q >= flips.q + 90) { const n = names(), k = n.findIndex((t, z) => t !== flips.n[z]); if (k >= 0) { put(`${KIND[k]} presets`); say(flips.q, `${LANE[picked()]} ${KIND[k]}: ${flips.n[k]} to ${n[k]}${lp()[7] ? `, into loop ${cur()}` : ""}`); } flips = null; }
    for (let k = 0; k < 128; k++) { sum += L[k] * L[k]; peak = Math.max(peak, Math.abs(L[k]), Math.abs(R[k])); if (out) { out[(q * 128 + k) * 2] = Math.max(-1, Math.min(1, L[k])) * 32767; out[(q * 128 + k) * 2 + 1] = Math.max(-1, Math.min(1, R[k])) * 32767; } }
    if (state && q === +state) { process.stdout.write(JSON.stringify(Array.from(hands ? lp() : nums()))); process.exit(0); }
    if (q % 64 === 0) { const t = take(); if (t !== was) say(q, `now ${was = t}`); }
  }
  say(run.end, `the end, at ${take()}. Level ${(10 * Math.log10(sum / Math.max(1, run.end * 128) + 1e-12)).toFixed(1)} dB, peak ${(20 * Math.log10(peak + 1e-9)).toFixed(1)} dB`);
  const most = [...tally].sort((a, b) => b[1] - a[1]).slice(0, 8); if (most.length) console.log(`\nMost used: ${most.map(([t, n]) => `${t} (${n})`).join(", ")}`);
  if (out) {
    const h = Buffer.alloc(44), data = Buffer.from(out.buffer), file = runs.length > 1 ? wav.replace(/(\.wav)?$/i, `-${i + 1}.wav`) : wav;
    h.write("RIFF", 0); h.writeUInt32LE(36 + data.length, 4); h.write("WAVEfmt ", 8); h.writeUInt32LE(16, 16); h.writeUInt16LE(1, 20); h.writeUInt16LE(2, 22); h.writeUInt32LE(run.rate, 24); h.writeUInt32LE(run.rate * 4, 28); h.writeUInt16LE(4, 32); h.writeUInt16LE(16, 34); h.write("data", 36); h.writeUInt32LE(data.length, 40);
    writeFileSync(file, Buffer.concat([h, data])); console.log(`Wrote ${file}`);
  }
}
