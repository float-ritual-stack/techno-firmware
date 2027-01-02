// SPDX-License-Identifier: MPL-2.0
// THUMBS' half of tools/session.mjs: its worklet and wasm again, with every message at the block of sound it came before, and what the hands did, in words.
import { readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";

const PATHS = ["All", "Around", "Snake", "Mine"], WAYS = ["Right", "Left", "Down", "Up", "Snake", "Zigzag", "Spiral", "Slant"], SIDES = ["all six", "two and two", "one by one", "round and round"], BUTTONS = { th_new: "New", th_solve: "Solve", th_next: "Next", th_keep: "Keep", th_undo: "Undo", th_order: "Order on", th_flat: "Bends: New", th_came: "Sounds: New", th_held: "holds Wreck", th_let_go: "lets go of Wreck", th_fresh: "the cube as it came" };
const drifts = (who, when) => `${who ? "in turn" : "all together"}, by the ${["bar", "beat", "hit"][when]}`;
const MANY = new Set(["th_turn", "th_lean", "th_draw", "th_pull", "th_beat", "th_rest", "th_louder", "th_bends"]), NOT_SAID = new Set(["th_hand", "th_lift", "recorded"]);
const clock = (s) => `${Math.floor(s / 60)}:${(s % 60).toFixed(1).padStart(4, "0")}`, soft = (s) => s[0] + s.slice(1).toLowerCase();

export function writeWav(file, rate, out) {                                  // out: Int16Array, left and right in turn
  const h = Buffer.alloc(44), data = Buffer.from(out.buffer);
  h.write("RIFF", 0); h.writeUInt32LE(36 + data.length, 4); h.write("WAVEfmt ", 8); h.writeUInt32LE(16, 16); h.writeUInt16LE(1, 20); h.writeUInt16LE(2, 22); h.writeUInt32LE(rate, 24); h.writeUInt32LE(rate * 4, 28); h.writeUInt16LE(4, 32); h.writeUInt16LE(16, 34); h.write("data", 36); h.writeUInt32LE(data.length, 40);
  writeFileSync(file, Buffer.concat([h, data])); console.log(`Wrote ${file}`);
}
export function worklet(dir, run, wasm) {                                    // a page's worklet, here, as it stood when the run began
  let Made = null;
  globalThis.sampleRate = run.rate;
  globalThis.AudioWorkletProcessor = class { constructor() { this.port = { postMessage: (m) => { if (m?.did) this.came = m; }, onmessage: null }; } };
  globalThis.registerProcessor = (_, k) => { Made = k; };
  (0, eval)(`{${readFileSync(join(dir, "worklet.js"), "utf8")}\n}`);
  return new Made({ processorOptions: { module: new WebAssembly.Module(readFileSync(join(dir, wasm))), ...run.state } });
}
function words(ex) {
  const text = (p) => { const b = new Uint8Array(ex.memory.buffer); let s = ""; for (; b[p]; p++) s += String.fromCharCode(b[p]); return s; };
  const st = () => new Float32Array(ex.memory.buffer, ex.th_state(), ex.th_state_n()), sound = (c) => soft(text(ex.th_sound(c))), at = (p) => `${p === 6 ? "Kick's place" : `side ${p + 1}`} (${sound(st()[454 + p])})`;
  const tile = (c) => `side ${(c >> 4) + 1}, row ${(c >> 2 & 3) + 1}, tile ${(c & 3) + 1}`;
  const say = {
    th_tap: (c) => `tap: ${tile(c)}`, th_flick: (r, n) => `flicks ring ${r + 1} by ${n}`, th_mute: (p, on) => `${at(p)} ${on ? "off" : "on"}`, th_wear: (p, c) => `${sound(c)} into ${at(p)}`, th_swap: (a, b) => `swaps ${at(a)} and ${at(b)}`,
    th_whole: (i) => `kit: ${i < ex.th_wholes() ? text(ex.th_whole_name(i)) : "Mine"}`, th_drift: (on) => `Drift ${on ? "on" : "off"}`, th_by_side: (on) => (on ? "Side" : "Symbol"), th_path: (i) => `path: ${PATHS[i]}`, th_way: (i) => `across a side: ${WAYS[i]}`, th_sides: (i) => `the sides: ${SIDES[i]}`, th_goes: (who, when) => `Drift ${drifts(who, when)}`, th_rest: () => "wrecks",
    th_turn: (r) => `turns ring ${r + 1}`, th_bends: (r, n, flicked) => `${flicked ? "flicks" : "turns"} the bends, ring ${r + 1}`, th_lean: (p) => `bends ${at(p)}`, th_draw: () => "draws bends", th_pull: () => "wrecks", th_beat: () => "wrecks", th_louder: (p) => `how loud: ${at(p)}`,
  };
  const stands = () => {
    const s = st(), hits = Array.from({ length: 6 }, (_, f) => Array.from(s.subarray(52 + f * 16, 68 + f * 16), (h) => ".oxX"[h] ?? "?").join(""));
    return [`${soft(text(ex.th_name(s[1])))}, ${s[2]} bpm, ${s.length > 499 ? `${WAYS[s[499]]}, ${SIDES[s[500]]}` : PATHS[s[246]]}, ${s[245] ? "Side" : "Symbol"}${s[4] ? `, Drift on${s.length > 499 ? ` (${drifts(s[501], s[502])})` : ""}` : ""}`, ...[0, 1, 2, 3, 4, 5, 6].map((p) => `         ${sound(s[454 + p]).padEnd(14)} ${hits[p] ?? ""}${s[3] >> p & 1 ? "  off" : ""}`)].join("\n");
  };
  return { of: (f, a) => BUTTONS[f] ?? say[f]?.(...a) ?? `${f}(${a})`, stands, st };
}

function tape(blocks) {                                                     // what sounded: for a file, and how loud it was
  const L = new Float32Array(128), R = new Float32Array(128), out = blocks ? new Int16Array(blocks * 256) : null, pcm = (v) => Math.max(-1, Math.min(1, v)) * 32767;
  let sum = 0, peak = 0, at = 0;
  return {
    L, R, out,
    roll() { for (let k = 0; k < 128; k++) { sum += L[k] * L[k]; peak = Math.max(peak, Math.abs(L[k]), Math.abs(R[k])); if (out) { out[at++] = pcm(L[k]); out[at++] = pcm(R[k]); } } },
    loud: (n) => `Level ${(10 * Math.log10(sum / Math.max(1, n * 128) + 1e-12)).toFixed(1)} dB, peak ${(20 * Math.log10(peak + 1e-9)).toFixed(1)} dB`,
  };
}
function play(run, title, { dir, wav, every, state }) {
  const e = worklet(dir, run, "thumbs.wasm"), ex = e.ex, w = words(ex), t = tape(wav ? run.end : 0), at = (q) => clock(q * 128 / run.rate), say = (q, s) => console.log(`${at(q).padStart(7)}  ${s}`);
  let j = 0, was = "";
  const order = (q, [f, ...a]) => {
    const s = w.of(f, a), again = MANY.has(f) && s === was; was = s;
    if (every || !(NOT_SAID.has(f) || again)) say(q, s);
    e.port.onmessage({ data: f === "recorded" ? [f, a[0], file(dir, ex, a[0])] : [f, ...a] });
  };
  console.log(`\n${title}from ${run.when}, ${at(run.end)} long${run.thinned ? ", its older bends thinned (so not to the sample)" : ""}`);
  say(0, w.stands());
  for (let q = 0; q < run.end; q++) {
    for (; j < run.log.length && run.log[j][0] <= q; j++) order(q, run.log[j].slice(1));
    e.process([], [[t.L, t.R]]); t.roll();
    if (q + 1 === +state) { process.stdout.write(JSON.stringify(Array.from(w.st()))); process.exit(0); }
  }
  say(run.end, `the end: ${w.stands()}`); console.log(t.loud(run.end));
  return t.out;
}
export function replay({ runs, ...how }) {
  for (const [i, run] of runs.entries()) {
    const many = runs.length > 1, out = play(run, many ? `Run ${i + 1}: ` : "", how);
    if (out) writeWav(many ? how.wav.replace(/(\.wav)?$/i, `-${i + 1}.wav`) : how.wav, run.rate, out);
  }
}
function file(dir, ex, k) { const b = new Uint8Array(ex.memory.buffer); let p = ex.th_pcm_file(k), s = ""; for (; b[p]; p++) s += String.fromCharCode(b[p]); return Uint8Array.from(readFileSync(join(dir, s))).buffer; }
