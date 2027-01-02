// SPDX-License-Identifier: MPL-2.0
// THUMBS 3D: the page round the cube. What the engine says goes to the picture and the buttons; what the buttons are for goes to the engine.
import { $, HOMING, S, SOLVING, buttons, buzz, call, engine, it, later, name, now, press, proper, say, still, text } from "./state.js";
import { cubeOn } from "./scene.js";
import { allDead, gripped, hands, heldRows, leaner, letGo, loose, staying, touched } from "./hands.js";
import { forget, noCarry, paintSounds, sounds, toShelf } from "./sounds.js";
import { hasKept, silent, transport, words } from "./sound.js";

const cv = /** @type {HTMLCanvasElement} */ ($("c")), WAYS = ["Right", "Left", "Down", "Up", "Snake", "Zigzag", "Spiral", "Slant"], SIDES = ["All six at once", "Two and two", "One after the other", "Round and round, a row each"];
let /** @type {import("./scene.js").Cube} */ cube, /** @type {Float32Array | undefined} */ was, kitWas = -1;
const go = (/** @type {number} */ f) => { if (f === it.face) return; it.face = f; buzz(6); };

/* ---- what the sound says. It has turned a row: the picture is that much behind, and catches up */
function hear(/** @type {Float32Array} */ s) {
  const before = was; it.st = s;
  if (before) {
    it.offs.forEach((o, i) => { for (let r = 0; r < 12; r++) { const at = (i ? S.BEND_TURN : S.TURN) + r, d = s[at] - before[at]; if (d) o[r] = Math.max(-6, Math.min(6, o[r] - d)); } });
    if (!s[S.DOING] && before[S.DOING] === SOLVING) it.flare.fill(1); if (!s[S.DOING] && before[S.DOING] === HOMING) it.flare.fill(.5);
  }
  if (s[S.STEPS] !== before?.[S.STEPS]) for (const c of s.subarray(S.HEADS, S.HEADS + 6)) if (c >= 0) { it.wake[c] = 1; if (s[S.CELL + c] && !(s[S.MUTE] >> s[S.LIVES + c] & 1)) it.flare[c] = .6 + .2 * s[S.CELL + c]; }
  was = s; if (!document.hidden) paint(s);
}
const lit = (/** @type {string} */ id, /** @type {number} */ n) => buttons(id).forEach((b, i) => { const on = i === n; b.classList.toggle("on", on); b.ariaPressed = String(on); });
function paint(/** @type {Float32Array} */ s) {
  const kit = s[S.KIT];
  if (kit !== kitWas) { if (kitWas >= 0 || !hasKept()) go(engine().th_opens(kit)); kitWas = kit; for (const o of it.offs) o.fill(0); $("which").textContent = `${proper(text(engine().th_name(kit)))} ${s[S.BPM]} bpm`; }
  paintSounds(s); lit("ways", s[S.WAY]); lit("sides", s[S.SIDES]); lit("cubes", it.under); lit("by", s[S.BY_SIDE] ? 1 : 0); lit("who", s[S.WHO] ? 1 : 0); lit("when", [2, 1, 0][s[S.WHEN]]);
  $("drift").classList.toggle("on", !!s[S.DRIFT]); $("drift").ariaPressed = String(!!s[S.DRIFT]); $("drifting").classList.toggle("idle", !s[S.DRIFT]); $("solve").classList.toggle("on", s[S.DOING] === SOLVING);
  $("ask").hidden = !s[S.SPARE]; for (const id of ["drift", "new", "solve"]) $(id).hidden = !!s[S.SPARE]; $("acts").classList.toggle("held", !!gripped());
  if (performance.now() > it.quiet && !touched()) { const p = $("says"); p.classList.remove("big"); p.textContent = it.playing ? hint() : ""; }
}
function hint() {                                                           // one thing that has not been done yet
  if (it.under === 2) return "Your pattern stays";
  if (it.under === 1) return "Draw along a row: up is bright, down is dark";
  return ["Drag a row", "Now flick one right off the side", "Drag beside the cube to roll it", "Press a tile and stay", "Hold Wreck and slide up into the cube"][it.hinted] ?? "";
}

/* ---- the names of the sides in view, and the lines of the sound under a thumb */
const tags = [0, 1, 2].map(() => { const e = document.createElement("span"); $("tags").append(e); return e; });
function labels() {
  const all = cube.sides(); tags.forEach((e, i) => { const o = all[i]; e.hidden = !o; if (!o) return; const main = o.f === it.face; e.className = main ? "main" : ""; e.textContent = main ? `${o.f + 1} ${name(o.f)}` : String(o.f + 1); e.style.transform = `translate(${o.x.toFixed(1)}px, ${o.y.toFixed(1)}px) translate(-50%, -50%)`; });
  const f = leaner(), r = $("reticle"); r.hidden = !f; if (f) { r.style.setProperty("--x", `${f.x}px`); r.style.setProperty("--y", `${f.y}px`); }
}

/* ---- the buttons */
function under(/** @type {number} */ n) {                                   // what is under the thumbs
  if (n === it.under) return;
  allDead(); it.under = n; it.onKick = false; $("sheet").hidden = n !== 2; if (n === 2 && it.st) toShelf(); it.quiet = 0; if (it.st) paint(it.st);
}
const own = (/** @type {Float32Array} */ s) => [0, 1, 2, 3, 4, 5, 6].some((k) => s[S.LEVEL + k] || s[S.CAME + k]) || s[S.KICK_DIAL] !== .5 || s[S.KICK_DIAL + 1] !== .5;   // has a hand been at its sounds
function anew() {                                                           // empty. On an empty one: the old one back, or this cube as it came
  const s = now(), some = (/** @type {number} */ at) => s.subarray(at, at + 96).some(Boolean), did = [() => some(S.CELL), () => some(S.BEND), () => own(s)][it.under]();
  call(/** @type {"th_new"} */ (["th_new", "th_flat", "th_came"][it.under])); it.flare.fill(.4); buzz(14); later(); say(did ? ["Light a tile. New again brings the old one back", "All as they came. New again brings it back", "The sounds this cube came with. New again brings yours back"][it.under] : "Here it is again");
}
/** @param {string} id  @param {(i: number) => void} what */
const each = (id, what) => buttons(id).forEach((b, i) => press(b, () => { if (!it.st) return; what(i); buzz(6); later(); }));
function wired() {
  each("ways", (i) => { call("th_way", i); say(WAYS[i]); }); each("sides", (i) => { call("th_sides", i); say(SIDES[i]); }); each("by", (i) => { call("th_by_side", i); say(i ? "A tile plays the side it lands on" : "A Low tile stays Low, wherever it lands"); });
  const goes = (/** @type {number} */ who, /** @type {number} */ when) => { call("th_goes", who, when); if (!now()[S.DRIFT]) call("th_drift", 1); };
  each("who", (i) => { goes(i, now()[S.WHEN]); say(i ? "One row, then the next" : "All of them together"); }); each("when", (i) => { goes(now()[S.WHO], 2 - i); say(["A row goes on when one of its hits is heard", "On every beat", "On every bar"][i]); });
  buttons("cubes").forEach((b, i) => press(b, () => under(i)));
  press($("drift"), () => { const to = now()[S.DRIFT] ? 0 : 1; call("th_drift", to); if (to) loose(); say(to ? "What you flick keeps turning" : "It holds still"); later(); });
  press($("new"), () => { if (it.st) anew(); }); press($("next"), () => { call("th_next", 1); later(); });
  press($("solve"), () => { if (!it.st) return; under(0); if (it.st[S.TURNED] || it.st[S.DOING]) call("th_solve"); else it.flare.fill(.3); later(); });
  press($("hand"), () => { hand(!it.left); say(it.left ? "For a left thumb" : "For a right thumb"); });
}
function hand(/** @type {boolean} */ to) {                                  // the buttons a thumb wants most are on its own side, and the cube stands the other way
  it.left = to; document.body.classList.toggle("left", to); $("hand").ariaLabel = to ? "Left thumb. Change to right" : "Right thumb. Change to left";
  try { localStorage.setItem("thumbs-hand", to ? "left" : "right"); } catch { /* a page that may not keep anything */ }
  cube.size();
}
function glyphs() {                                                         // each way as the line it draws over sixteen dots
  buttons("ways").forEach((b, w) => {
    const at = Array.from({ length: 16 }, (_, i) => { const p = engine().th_reads(w, i); return [3 + (p & 3) * 6, 3 + (p >> 2) * 6]; }), far = (/** @type {number} */ i) => Math.hypot(at[i][0] - at[i - 1][0], at[i][1] - at[i - 1][1]) > 9;
    b.innerHTML = `<svg viewBox="0 0 24 24" aria-hidden="true"><path d="${at.map(([x, y], i) => `${i && !far(i) ? "L" : "M"}${x} ${y}`).join("")}"/><circle cx="${at[0][0]}" cy="${at[0][1]}" r="2.4"/></svg>`; b.ariaLabel = WAYS[w];
  });
  buttons("sides").forEach((b, i) => { b.ariaLabel = SIDES[i]; });
}
function fit() {                                                            // Safari zoomed out to 50% says this phone is 880 wide: as big for the thumb all the same
  const w = document.body.clientWidth, h = document.body.clientHeight, touch = matchMedia("(pointer: coarse)").matches, wide = w > h && (touch || h <= 560 || w > 900);
  it.pt = touch ? Math.max(1, wide ? Math.min(w / 850, h / 400) : Math.min(w / 440, h / 700)) : 1; document.documentElement.style.fontSize = `${16 * it.pt}px`; document.body.classList.toggle("wide", wide);
}

let slow = 0, counted = 0, then = 0, strain = 0, pulls = 0;
function wring(/** @type {number} */ dt) {                                  // held, it is wrung like a cloth; let go, it springs back
  const to = gripped() ? 1 : 0, d = Math.min(dt, .033); pulls += ((to - strain) * (to ? 160 : 420) - pulls * (to ? 22 : 7)) * d; strain += pulls * d; if (!to && Math.abs(strain) + Math.abs(pulls) < .01) strain = pulls = 0;
}
function keepsUp(/** @type {number} */ dt) {                               // under 45 pictures a second for a while: fewer points, the thumb comes first
  slow += dt; if (++counted < 60) return;
  if (slow / counted > .022 && it.sharp > .5) { it.sharp = Math.max(.5, it.sharp * .8); cube.size(); } slow = counted = 0;
}
function draw(/** @type {number} */ t) {
  requestAnimationFrame(draw); const dt = Math.min(.1, (t - then) / 1000); then = t; if (!it.st || document.hidden) return;
  keepsUp(dt); staying(performance.now()); const held = heldRows(), mine = it.offs[it.under === 1 ? 1 : 0];
  for (const o of it.offs) for (let r = 0; r < 12; r++) { const want = o === mine ? held.get(r) : undefined; if (want !== undefined) o[r] += (want - o[r]) * Math.min(1, dt * 38); else { o[r] *= still.matches ? 0 : Math.exp(-dt / .07); if (Math.abs(o[r]) < .003) o[r] = 0; } }
  const cools = Math.exp(-dt / .13), fades = Math.exp(-dt / .2); for (let c = 0; c < 96; c++) { it.flare[c] *= cools; it.wake[c] *= fades; }
  wring(dt); cube.frame(t, dt, strain); labels();
}
async function opens() {
  it.cube = cube = cubeOn(cv); new ResizeObserver(() => cube.size()).observe(cv); new ResizeObserver(fit).observe(document.body); fit();
  sounds(go); hands(cv, cube, go, under); wired(); transport(() => { letGo(); noCarry(); });
  let left = false; try { left = localStorage.getItem("thumbs-hand") === "left"; } catch { /* as above */ } hand(left);
  await silent(hear, () => { was = undefined; forget(); }); glyphs(); requestAnimationFrame(draw);
}
opens().catch((e) => { console.error(e); words("It didn't load. This one needs WebGL; the flat THUMBS does without."); });
