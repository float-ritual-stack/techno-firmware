// SPDX-License-Identifier: MPL-2.0
// THUMBS 3D: its sound, started and stopped and started again the way a phone wants it, what is kept in this browser, and the session to share.
import { $, BUILD, COMMIT, S, call, it, shape } from "./state.js";
/** @typedef {{ text: () => string, any: () => boolean, before: () => string | null, give: (t: string, says: (s: string) => void) => void, copy: (t: string, says: (s: string) => void) => void, begins: (from: object, rate: number) => void, add: (d: object) => void }} Session */
const KEY = "thumbs3d";
let /** @type {AudioContext | undefined} */ ac, starting = false, told = 0, shown = 0, /** @type {Session | undefined} */ log, /** @type {(s: Float32Array) => void} */ hear = () => {}, left = () => {};
const b64 = (/** @type {Uint8Array} */ u) => { let s = ""; for (let i = 0; i < u.length; i += 4096) s += String.fromCharCode(...u.subarray(i, i + 4096)); return btoa(s); };
function keptBefore() { try { const s = localStorage.getItem(KEY); return s ? Uint8Array.from(atob(s), (c) => c.charCodeAt(0)) : null; } catch { return null; } }
let kept = keptBefore();
export const hasKept = () => !!kept;
const part = (/** @type {string} */ tag) => /** @type {HTMLElement} */ ($("start").querySelector(tag));
export const words = (/** @type {string} */ s) => { part("span").textContent = s; };
const wasm = fetch(`thumbs.wasm?b=${BUILD}`).then((r) => { if (!r.ok) throw new Error(`thumbs.wasm ${r.status}`); return r.arrayBuffer(); }).then((b) => WebAssembly.compile(b));

/** the page's own copy, silent: the shape, the words, and the picture before it plays */
export async function silent(/** @type {(s: Float32Array) => void} */ hear_, /** @type {() => void} */ left_) {
  hear = hear_; left = left_;
  const ex = it.own = /** @type {import("./orders.js").Engine} */ (/** @type {unknown} */ (new WebAssembly.Instance(await wasm, {}).exports));
  if (kept && kept.length === ex.th_save_n()) new Uint8Array(ex.memory.buffer, ex.th_save_at(), kept.length).set(kept); else kept = null;
  ex.th_boot(); shape(ex); const state = () => new Float32Array(ex.memory.buffer, ex.th_state(), ex.th_state_n()).slice(); it.face = ex.th_opens(state()[S.KIT]);
  let last = 0;
  (function early(/** @type {number} */ t) { if (it.playing) return; if (t - last > 30) { const n = Math.min(12, Math.round((t - last) * 44.1 / 128)); last = t; for (let k = 0; k < n; k++) ex.th_run(); if (!it.node) hear(state()); } requestAnimationFrame(early); })(0);
}

/* ---- a session: everything the hands sent, and from where. It is shared, or copied, while the cube stands still; before the first start, that is the last one */
const logs = import("./session.js").then((m) => { log = m.session({ name: "THUMBS3D", key: KEY, build: `${BUILD}, commit ${COMMIT}`, move: "th_lean", off: "th_lift" }); sharing(); return /** @type {Session} */ (log); });
logs.catch((e) => console.error(e));
const played = () => log?.any() ? log.text() : log?.before() ?? "";
function sharing() { const last = !!log?.before(), any = !!log?.any(); $("share").hidden = $("copy").hidden = !last && !any; $("before").hidden = !(last && any); }
function onTold(/** @type {{ st?: Float32Array, kept?: Uint8Array<ArrayBuffer> }} */ d) {
  told = performance.now(); if (d.st) { log?.add(d); hear(d.st); }
  if (d.kept) { kept = d.kept; try { localStorage.setItem(KEY, b64(d.kept)); } catch { /* a page that may not keep anything */ } }
}

export const awake = async () => { try { await navigator.wakeLock?.request("screen"); } catch { /* the phone would rather sleep */ } };
function quit() { const a = ac; ac = undefined; if (it.node) it.node.port.onmessage = it.node.onprocessorerror = null; it.node = undefined; if (a) { a.onstatechange = null; a.close().catch(() => {}); } }
async function start() { if (starting) return; starting = true; try { await begins(); } finally { starting = false; } }
async function goesOn() {                                                   // it stood still: on it goes. Or, when the phone won't have that, another one from what was kept
  if (!ac) return false;
  const from = performance.now(); ac.resume().catch(() => {});
  while (performance.now() - from < 1000) { await new Promise((r) => setTimeout(r, 50)); if (told > from) return true; }
  quit(); return false;
}
async function begins() {
  if (await goesOn()) { up(); return; }
  if (navigator.audioSession) try { navigator.audioSession.type = "playback"; } catch { /* an older Safari */ }   // heard with the ringer off
  part("em").textContent = "Starting";
  const a = ac = new AudioContext({ sampleRate: 44100, latencyHint: "interactive" }), woke = a.resume();   // within the tap
  try {
    const late = new Promise((_, no) => setTimeout(no, 15000, new Error("it didn't load"))); late.catch(() => {});
    const module = await Promise.race([wasm, late]); await Promise.race([a.audioWorklet.addModule(`worklet.js?b=${BUILD}`), late]);
    const from = { kept }, session = /** @type {Session} */ (await Promise.race([logs, late])), n = it.node = new AudioWorkletNode(a, "thumbs", { numberOfInputs: 0, outputChannelCount: [2], processorOptions: { module, ...from } });
    session.begins(from, a.sampleRate); left();
    const heard = new Promise((yes) => { n.port.onmessage = ({ data }) => { onTold(data); yes(0); }; });
    n.onprocessorerror = () => { quit(); halt("The sound broke. Tap to go on"); }; n.connect(a.destination);
    await Promise.race([Promise.all([woke, heard]), late]); a.onstatechange = () => { if (ac?.state !== "running") halt("Go on"); };   // a call, or the phone stopped it
    up();
  } catch (e) { console.error(e); quit(); part("em").textContent = "It didn't start. Tap to try again"; }
}
let lets = () => {};
function halt(/** @type {string} */ s) { if (!it.playing) return; lets(); call("keep"); it.playing = false; sharing(); $("start").hidden = false; part("em").textContent = s; words("It's all as you left it."); }
function up() { it.playing = true; $("start").hidden = true; awake(); }
export function transport(/** @type {() => void} */ letGo) {
  lets = letGo; $("start").onclick = start; $("stop").onclick = () => { if (it.playing) { halt("Go on"); setTimeout(() => { if (!it.playing) ac?.suspend().catch(() => {}); }, 60); } else start(); };
  $("share").onclick = () => log?.give(played(), words); $("copy").onclick = () => log?.copy(played(), words); $("before").onclick = () => log?.give(log.before() ?? "", words);
  setInterval(() => { const t = performance.now(); if (it.playing && !document.hidden && t - told > 2500 && t - shown > 2500) halt("The sound stopped. Tap to go on"); }, 500);
  document.addEventListener("visibilitychange", () => { shown = performance.now(); if (document.hidden) { letGo(); if (it.playing) call("keep"); } else if (it.playing) awake(); });
}
