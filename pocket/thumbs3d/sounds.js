// SPDX-License-Identifier: MPL-2.0
// THUMBS 3D: the seven sounds below (tap: to its side, again: off and on. Dragged onto another: they swap. Up and down: louder, softer), and the shelves
// with what can go in their places: whole kits, four shelves of ours, the recorded ones.
import { $, BUILD, COLOR, KICK, KINDS, MARK, S, buttons, buzz, call, engine, it, isOff, kindOf, later, mod, name, now, place, press, proper, say, text } from "./state.js";

const SAMPLES = 4, KITS = 7;
let shelf = KITS, asked = /** @type {Map<number, number>} */ (new Map());
const svg = (/** @type {number} */ kind) => `<svg viewBox="0 0 24 24" aria-hidden="true"><path d="${MARK[kind]}"/></svg>`;
const sound = (/** @type {number} */ c) => proper(text(engine().th_sound(c)));

/* ---- below */
/** @typedef {{ id: number, k: number, b: HTMLElement, x: number, y: number, way: "" | "across" | "up", level: number, to: number }} Carry */
let /** @type {Carry | null} */ carry = null, carried = false, /** @type {(face: number) => void} */ goes = () => {};
const placeAt = (/** @type {number} */ i) => (i + 6) % 7;                    // the kick is first
function chosen(/** @type {number} */ k) {                                  // its side; or, when that is the one here, off and on
  const here = it.under === 2 && shelf !== KITS ? k === place() : k === KICK || k === it.face;
  if (here && !(it.under === 2 && shelf === KITS)) { call("th_mute", k, isOff(k) ? 0 : 1); later(); return; }
  it.onKick = k === KICK; if (!it.onKick) goes(k); if (it.under === 2) toShelf();
}
function carrying(/** @type {PointerEvent} */ e) {
  const o = carry; if (!o || o.id !== e.pointerId || !it.playing) return;
  const dx = e.clientX - o.x, dy = e.clientY - o.y;
  if (!o.way && Math.hypot(dx, dy) > 12 * it.pt) { o.way = Math.abs(dx) > Math.abs(dy) ? "across" : "up"; carried = true; }
  if (o.way === "across") across(o, e, dx); else if (o.way === "up") louder(o, dy);
}
function louder(/** @type {Carry} */ o, /** @type {number} */ dy) {
  const db = Math.max(-24, Math.min(9, o.level - dy / (6 * it.pt))), v = Math.abs(db) < 1 ? 0 : Math.round(db), how = v > 0 ? "louder, +" : "softer, ";
  call("th_louder", o.k, v); later(); say(`${name(o.k)} ${v ? `${how}${v} dB` : "as loud as it came"}`, true);
}
function across(/** @type {Carry} */ o, /** @type {PointerEvent} */ e, /** @type {number} */ dx) {
  o.b.classList.remove("moved"); const all = buttons("sounds"), i = all.findIndex((b) => { const q = b.getBoundingClientRect(); return e.clientX >= q.left && e.clientX < q.right && e.clientY > q.top - 30 * it.pt && e.clientY < q.bottom + 20 * it.pt; }), to = i < 0 ? -1 : placeAt(i);
  o.b.classList.add("moved"); o.b.style.setProperty("--dx", `${dx}px`); if (to !== o.to && to >= 0) buzz(6);
  o.to = to; all.forEach((b, n) => b.classList.toggle("takes", to !== o.k && placeAt(n) === to));
}
function dropped(/** @type {PointerEvent} */ e) {
  const o = carry; if (!o || o.id !== e.pointerId) return;
  carry = null; o.b.classList.remove("moved"); for (const b of buttons("sounds")) b.classList.remove("takes");
  if (o.way !== "across" || o.to < 0 || o.to === o.k || e.type === "pointercancel") return;
  const a = name(o.k), b = name(o.to); call("th_swap", o.k, o.to); buzz(18); later(); say(a === b ? "Swapped" : `${a} and ${b}, swapped`);
}
function below(/** @type {number} */ i) {
  const k = placeAt(i), b = document.createElement("button"), dot = document.createElement("i"); dot.style.setProperty("--c", COLOR[k]); b.append(dot, document.createElement("span")); $("sounds").append(b);
  press(b, () => { if (it.st && !carried) chosen(k); });
  b.addEventListener("pointerdown", (e) => { if (e.button || carry) return; carried = false; carry = { id: e.pointerId, k, b, x: e.clientX, y: e.clientY, way: "", level: it.st?.[S.LEVEL + k] ?? 0, to: k }; try { b.setPointerCapture(e.pointerId); } catch { /* it is gone already */ } });
}
export const noCarry = () => { carry?.b.classList.remove("moved"); carry = null; };
function paintBelow(/** @type {Float32Array} */ s) {
  buttons("sounds").forEach((b, i) => {
    const k = placeAt(i), out = isOff(k), here = k === place(), kind = kindOf(k), lit = k === KICK ? s[S.KICK] : s[S.LIT + k];
    b.style.setProperty("--lit", lit.toFixed(2)); b.style.setProperty("--big", (1 + s[S.LEVEL + k] * .022).toFixed(2));
    b.classList.toggle("out", out); b.classList.toggle("here", here); b.ariaLabel = `${name(k)}${out ? ", off" : ""}${here ? ", this side" : ""}`;
    if (b.dataset.kind === String(kind)) return;
    b.dataset.kind = String(kind); /** @type {HTMLElement} */ (b.firstChild).innerHTML = kind === KICK ? "" : svg(kind); /** @type {HTMLElement} */ (b.lastChild).textContent = KINDS[kind];
  });
}

/* ---- the shelves */
const kitAt = (/** @type {number} */ i) => { const n = engine().th_wholes(), s = now(); if (i < n) return i; return i === 15 && (s[S.WHOLE] < 0 || s[S.MINE] >= 0) ? n : -1; };   // the last one: what a hand put together
const kitName = (/** @type {number} */ n) => n < engine().th_wholes() ? text(engine().th_whole_name(n)).split(" ").map(proper).join(" ") : "Mine";
export function toShelf() { if (shelf === KITS && !it.onKick) return; for (let i = 0; i < 16 * KITS; i++) if (engine().th_shelf(i) === now()[S.SOUND + place()]) shelf = i >> 4; drawn = ""; }
function pick(/** @type {number} */ i) {
  const c = engine().th_shelf(shelf * 16 + i), k = place(); if (c < 0) return;
  call("th_wear", k, c); now()[S.SOUND + k] = c; buzz(10); later(); say(isOff(k) ? `${sound(c)}, but this one is off. Tap it below` : sound(c));
}
function wear(/** @type {number} */ i) { const n = kitAt(i); if (n < 0) return; if (n < engine().th_wholes() || now()[S.WHOLE] >= 0) call("th_whole", n); buzz(14); later(); say(kitName(n)); }
const tabOf = (/** @type {number} */ n) => n === KITS ? 0 : Math.min(n, SAMPLES) + 1;
function tabbed(/** @type {number} */ i) {                                  // Samples again: the next page of them
  if (!i) shelf = KITS; else if (i <= SAMPLES) shelf = i - 1; else shelf = shelf >= SAMPLES && shelf < KITS - 1 ? shelf + 1 : SAMPLES;
  if (shelf >= SAMPLES && shelf < KITS) say(["808", "909", "Dirt and hats"][shelf - SAMPLES]);
}
function leaf(/** @type {HTMLButtonElement} */ b, /** @type {number} */ i) {      // one of the sixteen, as it is now
  const s = now(), ex = engine(), words = /** @type {HTMLElement} */ (b.lastChild), pic = /** @type {HTMLElement} */ (b.firstChild);
  if (shelf === KITS) { const n = kitAt(i), whole = ex.th_wholes(); b.disabled = n < 0; b.classList.toggle("on", n >= 0 && s[S.WHOLE] === (n < whole ? n : -1)); words.textContent = n < 0 ? "" : kitName(n); pic.innerHTML = n < 0 ? "" : [0, 1, 2, 3, 4, 5].map((p) => svg(ex.th_kind(n < whole ? ex.th_whole_at(n, p) : s[S.SOUND + p])).replace("<svg", `<svg style="color:${COLOR[p]}"`)).join(""); return; }
  const c = ex.th_shelf(shelf * 16 + i), k = [KICK, 0, 1, 2, 3, 4, 5].find((p) => s[S.SOUND + p] === c);
  b.disabled = c < 0; b.classList.toggle("on", s[S.SOUND + place()] === c); b.style.setProperty("--c", k === undefined ? "#59607a" : COLOR[k]); words.textContent = c < 0 ? "" : sound(c); pic.innerHTML = c < 0 ? "" : svg(ex.th_kind(c));
}
let drawn = "";
function paintShelf(/** @type {Float32Array} */ s) {
  const is = [shelf, place(), s[S.WHOLE], s[S.MINE], ...s.subarray(S.SOUND, S.SOUND + 7)].join(); if (is === drawn) return;
  drawn = is; buttons("leaves").forEach((b, i) => leaf(/** @type {HTMLButtonElement} */ (b), i)); buttons("shelves").forEach((b, i) => { b.classList.toggle("on", i === tabOf(shelf)); b.ariaPressed = String(i === tabOf(shelf)); });
}

/* ---- the recordings: each kit's come once, when it is worn or the shelves are open. Without them all the rest plays */
const brought = /** @type {Map<number, ArrayBuffer>} */ (new Map());
export const forget = () => { asked = new Map(); };
function bring(/** @type {Float32Array} */ s) {
  if (!it.node || !it.playing) return;
  const t = performance.now(), worn = Array.from(s.subarray(S.SOUND, S.SOUND + 7), (c) => engine().th_kit_of(c));
  for (let k = 0; k < engine().th_pcm_kits(); k++) if (!(s[S.HAVE] >> k & 1) && (it.under === 2 || worn.includes(k)) && t > (asked.get(k) ?? 0)) { asked.set(k, t + 6000); fetched(k); }
}
async function fetched(/** @type {number} */ k) {
  try {
    let b = brought.get(k); if (!b) { const r = await fetch(`${text(engine().th_pcm_file(k))}?b=${BUILD}`); b = await r.arrayBuffer(); }
    if (b.byteLength !== engine().th_pcm_n(k)) throw new Error(`recordings ${k}: ${b.byteLength} bytes`);
    brought.set(k, b); call("recorded", k, b);
  } catch (e) { console.warn(e); say("The samples didn't come. Check the connection"); }
}
export function paintSounds(/** @type {Float32Array} */ s) { paintBelow(s); if (it.under === 2) paintShelf(s); bring(s); }
export function sounds(/** @type {(face: number) => void} */ go) {
  goes = go; for (let i = 0; i < 7; i++) below(i);
  addEventListener("pointermove", carrying); addEventListener("pointerup", dropped); addEventListener("pointercancel", dropped);
  for (let i = 0; i < 16; i++) { const b = document.createElement("button"); b.append(document.createElement("i"), document.createElement("span")); $("leaves").append(b); press(b, () => { if (b.disabled || !it.st) return; (shelf === KITS ? wear : pick)(i); }); }
  buttons("shelves").forEach((b, i) => press(b, () => tabbed(i)));
  let x = 0; $("leaves").addEventListener("pointerdown", (e) => { x = e.clientX; }); $("leaves").addEventListener("pointerup", (e) => { const d = e.clientX - x; if (Math.abs(d) > 60 * it.pt) shelf = mod(shelf - Math.sign(d), KITS + 1); });   // flicked: the next one
}
