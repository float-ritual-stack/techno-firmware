// SPDX-License-Identifier: MPL-2.0
// THUMBS 3D: what a hand does to the cube. On a tile: drag its row and the row goes with it, flick it and it goes round the corner, tap it, or stay and
// the sound is under the thumb. Beside the cube: it rolls. Each thumb does its own job, also while the other one wrecks.
import { $, KICK, S, buzz, call, cellAt, it, kindOf, later, line, livesAt, isOff, name, now, press, say, still } from "./state.js";

/** @typedef {import("./scene.js").XY} XY */
/** @typedef {{ id: number, x0: number, y0: number, x: number, y: number, at: number, up: number, trail: number[][] }} Touch */
/** @typedef {Touch & { spot: import("./scene.js").Spot, mode: "wait" | "turn" | "lean" | "draw" | "dead", line: number, axis: XY, sent: number, lit: number, sound: number, off: boolean, lx: number, ly: number, dx: number, dy: number, inked: [number, number][], from: number }} Finger */
/** @typedef {{ id: number, x: number, y: number, at: number, up: number, col: number, row: number, went: boolean }} Grip */
const STAY = 340, FAST = .42, SLOP = 12, NEAR = 24;                         // ms, points a ms, points (a point is it.pt)
const fingers = /** @type {Finger[]} */ ([]);
let /** @type {(Touch & { side: number }) | null} */ rolls = null, /** @type {Grip | null} */ grip = null, /** @type {import("./scene.js").Cube} */ cube, /** @type {HTMLElement} */ cv, /** @type {(face: number) => void} */ goes = () => {}, beside = () => {};
/** how long a lift waits to be believed: iOS can lift a resting finger and put it down again 17 ms later @param {{ at: number, up: number }} f */
const again = (f) => f.up - f.at < 200 ? 40 : 80;
const where = (/** @type {PointerEvent} */ e) => { const r = cv.getBoundingClientRect(); return [e.clientX - r.left, e.clientY - r.top]; };
const hold = (/** @type {PointerEvent} */ e) => { try { cv.setPointerCapture(e.pointerId); } catch { /* it is gone already */ } };
export const gripped = () => grip, onCube = () => fingers.length > 0, touched = () => fingers.length > 0 || !!rolls || !!grip, leaner = () => fingers.find((f) => f.mode === "lean");
const along = (/** @type {Finger} */ f) => ((f.x - f.x0) * f.axis.x + (f.y - f.y0) * f.axis.y) / (f.axis.x ** 2 + f.axis.y ** 2);
/** where the rows a hand has hold of want to be: ring, tiles  @returns {Map<number, number>} */
export const heldRows = () => new Map(fingers.filter((f) => f.mode === "turn").map((f) => { const [r, , way] = line[f.spot.face][f.line]; return [r, (along(f) - f.sent) * way]; }));

function down(/** @type {PointerEvent} */ e) {
  if (!it.playing || !it.st || e.button) return;
  const [x, y] = where(e), t = performance.now(), back = fingers.find((f) => f.up && t - f.up < again(f) && Math.hypot(x - f.x, y - f.y) < NEAR * it.pt);
  hold(e);
  if (back) { back.id = e.pointerId; back.up = 0; back.x0 += x - back.x; back.y0 += y - back.y; back.x = x; back.y = y; return; }
  const spot = cube.pick(x, y), touch = { id: e.pointerId, x0: x, y0: y, x, y, at: t, up: 0, trail: [[e.timeStamp, x, y]] };
  if (!spot) { rolls ??= { ...touch, side: it.face }; return; }
  const f = /** @type {Finger} */ ({ ...touch, spot, mode: "wait", line: 0, axis: { x: 1, y: 0 }, sent: 0, lit: 0, sound: 0, off: false, lx: 0, ly: 0, dx: 0, dy: 0, inked: [], from: spot.u });
  fingers.push(f); if (it.under === 1) { f.mode = "draw"; if (spot.face === it.face) ink(f); }
}
const trace = (/** @type {Touch} */ o, /** @type {PointerEvent} */ e) => { [o.x, o.y] = where(e); o.trail.push([e.timeStamp, o.x, o.y]); while (o.trail.length > 2 && e.timeStamp - o.trail[0][0] > 90) o.trail.shift(); };   // (when it moved, not when a busy phone says so)
function move(/** @type {PointerEvent} */ e) {
  if (rolls?.id === e.pointerId) { const { x, y } = rolls; trace(rolls, e); if (far(rolls) > SLOP * it.pt / 2) goes(cube.roll(rolls.x - x, rolls.y - y)); return; }
  const f = fingers.find((o) => o.id === e.pointerId && !o.up); if (!f) return;
  trace(f, e);
  if (f.mode === "wait" && far(f) > SLOP * it.pt) grab(f);
  if (f.mode === "turn") drag(f); else if (f.mode === "lean") bend(f); else if (f.mode === "draw" && f.spot.face === it.face) ink(f);
}
const far = (/** @type {Touch} */ o) => Math.hypot(o.x - o.x0, o.y - o.y0);
/** points a ms along a way  @param {Touch} o  @param {XY} a  @param {number} t */
function speed(o, a, t) { const p = o.trail[0], q = o.trail[o.trail.length - 1], dt = q[0] - p[0], n = Math.hypot(a.x, a.y) || 1; return dt < 4 || t - q[0] > 60 ? 0 : ((q[1] - p[1]) * a.x + (q[2] - p[2]) * a.y) / n / dt; }
function towards(/** @type {Finger} */ f) {                                 // which of the side's two ways the thumb is going, on the screen
  const { face, u, v } = f.spot, two = cube.axes(face, u, v), part = two.map((a) => Math.abs((f.x - f.x0) * a.x + (f.y - f.y0) * a.y) / Math.hypot(a.x, a.y)), i = part[0] >= part[1] ? 0 : 1;
  const short = Math.max(1, 24 * it.pt / Math.hypot(two[i].x, two[i].y)); f.axis = { x: two[i].x * short, y: two[i].y * short }; f.line = i ? 4 + (f.spot.cell & 3) : f.spot.cell >> 2 & 3;
}
function grab(/** @type {Finger} */ f) {
  towards(f); f.mode = "turn";
  const n = Math.hypot(f.axis.x, f.axis.y), sign = Math.sign((f.x - f.x0) * f.axis.x + (f.y - f.y0) * f.axis.y) * SLOP * it.pt / n; f.x0 += f.axis.x * sign; f.y0 += f.axis.y * sign;   // (so that the row starts from where it is)
  const l = line[f.spot.face][f.line];
  if (fingers.some((o) => o !== f && o.mode === "turn" && line[o.spot.face][o.line][0] === l[0])) { f.mode = "dead"; return; }   // the other thumb has that one
  f.lit = [0, 1, 2, 3].filter((j) => now()[S.CELL + cellAt(l, j)]).length;
  if (it.under === 1) call("th_bends", l[0], 0, 0); else call("th_hand", l[0]);
}
function drag(/** @type {Finger} */ f) {
  const n = Math.round(along(f)), [r, , way] = line[f.spot.face][f.line]; if (n === f.sent) return;
  if (it.under === 1) call("th_bends", r, way * (n - f.sent), 0); else call("th_turn", r, way * (n - f.sent));
  f.sent = n; buzz(4); later(); it.hinted = Math.max(it.hinted, 1);
}
function up(/** @type {PointerEvent} */ e) {
  if (rolls?.id === e.pointerId) { const o = rolls; rolls = null; rolled(o, e); return; }
  const f = fingers.find((o) => o.id === e.pointerId && !o.up); if (!f) return;
  f.up = performance.now();
  if (f.mode === "draw" && threw(f, e)) return;
  const len = Math.hypot(f.axis.x, f.axis.y), v = f.mode === "turn" ? speed(f, f.axis, e.timeStamp) : 0;
  if (Math.abs(v) > FAST * it.pt * Math.max(.5, Math.min(1, len / (66 * it.pt)))) { fling(f, Math.sign(v)); gone(f); return; }
  setTimeout(() => { if (fingers.includes(f) && f.up && performance.now() - f.up >= again(f) - 4) settle(f); }, again(f));
}
function rolled(/** @type {Touch & { side: number }} */ o, /** @type {PointerEvent} */ e) {   // let go: it rests on the nearest side; flicked, on the next
  const vx = speed(o, { x: 1, y: 0 }, e.timeStamp), vy = speed(o, { x: 0, y: 1 }, e.timeStamp);
  if (it.saver) { cube.pushed(vx, vy); if (far(o) < SLOP * it.pt && performance.now() - o.at < STAY) beside(); return; }
  if (it.face === o.side && Math.hypot(vx, vy) > FAST * it.pt * .6) goes(Math.abs(vx) > Math.abs(vy) ? cube.thrown(Math.sign(vx), 0) : cube.thrown(0, Math.sign(vy)));
  cube.rested(); it.hinted = Math.max(it.hinted, 3);
}
function gone(/** @type {Finger} */ f) {
  fingers.splice(fingers.indexOf(f), 1); if (f.mode !== "turn") return;
  const o = fingers.find((q) => q.mode === "turn"); call("th_hand", o ? line[o.spot.face][o.line][0] : -1);
}
function settle(/** @type {Finger} */ f) {                                  // it is really gone
  gone(f);
  if (f.mode === "lean") { if (!fingers.some((o) => o.mode === "lean" && o.sound === f.sound)) call("th_lift", f.sound); later(); if (f.off) say(`${name(f.sound)} is off again. Tap it below`); return; }
  if (f.mode === "draw" && f.spot.face !== it.face && f.up - f.at < STAY) { goes(f.spot.face); return; }
  if (f.mode === "wait" && f.up - f.at < STAY) tapped(f.spot);
}
function tapped(/** @type {import("./scene.js").Spot} */ { face, cell }) {  // a tile of the side that is played on: lit, or not. Of another: that one comes round
  if (face !== it.face && !it.saver) { goes(face); return; }   // (but in the screensaver what you hit, you hit)
  call("th_tap", cell); if (!now()[S.CELL + cell]) it.flare[cell] = .6; buzz(8); later();
  const k = livesAt(cell); if (isOff(k)) say(`${name(k)} is off. Tap it below`);   // a silent control says why
}
function fling(/** @type {Finger} */ f, /** @type {number} */ dir) {        // on to the corner: a side is four tiles. With Symbol one more, or nothing would be heard of it
  const l = line[f.spot.face][f.line], [r, , way] = l, n = f.sent * dir, bends = it.under === 1, more = now()[S.BY_SIDE] || bends ? 0 : 1, total = more + (n < 6 ? 4 : 4 * Math.ceil((n - 1) / 4));
  if (bends) call("th_bends", r, way * dir * (total - n), 1); else call("th_flick", r, way * dir * (total - n)); buzz(14); later();
  if (bends) return;
  it.hinted = Math.max(it.hinted, 2); landed(f.lit, cellAt(l, dir * (total - more)) >> 4);
}
function landed(/** @type {number} */ hits, /** @type {number} */ to) {
  const n = `${hits} ${hits > 1 ? "hits" : "hit"}`;
  if (!hits) say("Nothing was lit there"); else if (!now()[S.BY_SIDE]) say(`${n}, round the corner`); else say(isOff(to) ? `To ${name(to)}, which is off` : `${n} to ${name(to)}`);
}

/* ---- the bends: a thumb draws along the row it came down on. How high it is in the tile, is how bright and long that hit will be */
function ink(/** @type {Finger} */ f) {
  const s = now(), row = f.spot.cell >> 2 & 3, { u, v } = cube.onSide(f.spot.face, f.x, f.y), rough = (row + .5 - v) / .42, to = Math.abs(rough) < .2 ? 0 : Math.max(-1, Math.min(1, rough)), [a, b] = [f.from, u].map((q) => Math.max(0, Math.min(3, Math.floor(q))));
  for (let c = Math.min(a, b); c <= Math.max(a, b); c++) { const at = f.spot.face * 16 + row * 4 + c; if (!f.inked.some(([q]) => q === at)) f.inked.push([at, s[S.BEND + at]]); call("th_draw", at, to); s[S.BEND + at] = to; }
  f.from = u; later(); say(to ? `${Math.abs(to) > .6 ? "Much " : ""}${to > 0 ? "brighter, longer" : "darker, shorter"}`.replace(/^./, (q) => q.toUpperCase()) : "As it came", true);
}
function threw(/** @type {Finger} */ f, /** @type {PointerEvent} */ e) {    // it was a flick and no stroke: then what it crossed is as it was
  if (f.up - f.at > 220 || far(f) < 30 * it.pt) return false;
  towards(f); const v = speed(f, f.axis, e.timeStamp); if (Math.abs(v) < FAST * it.pt) return false;
  for (const [c, was] of f.inked) { call("th_draw", c, was); now()[S.BEND + c] = was; }
  fling(f, Math.sign(v)); gone(f); return true;
}

/* ---- a thumb that rests has the sound under it */
const dial = (/** @type {number} */ k) => { const at = k === KICK ? S.KICK_DIAL : S.DIAL + 2 * k; return [now()[at], now()[at + 1]]; }, short = (/** @type {number} */ v) => Math.round(v * 1000) / 1000;   // (a session says every one of them)
export function staying(/** @type {number} */ t) {
  const f = fingers.find((o) => o.mode === "wait" && !o.up && t - o.at >= STAY); if (!f || !it.st || it.under) return;
  const k = livesAt(f.spot.cell); f.mode = "lean"; f.sound = k; f.off = isOff(k); f.lx = f.x; f.ly = f.y; [f.dx, f.dy] = dial(k); it.hinted = Math.max(it.hinted, 4); buzz(20); bend(f);
}
function bend(/** @type {Finger} */ f) {
  const wide = 190 * it.pt, snap = (/** @type {number} */ v) => Math.abs(v - .5) < .05 ? .5 : Math.max(0, Math.min(1, v)), x = snap(f.dx + (f.x - f.lx) / wide), y = snap(f.dy - (f.y - f.ly) / wide), kick = kindOf(f.sound) === KICK;
  call("th_lean", f.sound, short(x), short(y)); later();
  const both = (/** @type {number} */ v, /** @type {string} */ low, /** @type {string} */ high) => v < .5 ? low : high, much = Math.abs(x - .5) > .27 ? "much " : "";
  const how = [x !== .5 && much + both(x, kick ? "lower" : "darker", kick ? "higher" : "brighter"), y !== .5 && both(y, "short and close", "long and far off")].filter(Boolean).join(", ");
  say(`${name(f.sound)} ${how || "as it came"}`, true);
}

/* ---- wrecking it. Held, the button goes with the thumb into the cube: what it crosses it pulls along, and the beat it is on repeats. Lift, and it
   stays: Keep or Undo. Nothing moves that a thumb does not move */
function seize(/** @type {PointerEvent} */ e) {
  if (!it.playing || !it.st || grip || e.button) return;
  const [x, y] = where(e); under(0); grip = { id: e.pointerId, x, y, at: performance.now(), up: 0, col: 0, row: -1, went: false }; call("th_held"); buzz(8);
}
let /** @type {(n: number) => void} */ under = () => {};
function pull(/** @type {Grip} */ o, /** @type {PointerEvent} */ e) {
  [o.x, o.y] = where(e); const { u, v } = cube.onSide(it.face, o.x, o.y), in_ = u > -.4 && u < 4.4 && v > -.4 && v < 4.4, four = (/** @type {number} */ n) => Math.max(0, Math.min(3, Math.floor(n))), col = four(u), row = in_ ? four(v) : -1;
  if (row >= 0 && o.row >= 0) { const a = line[it.face][row], d = line[it.face][4 + col]; if (col !== o.col) call("th_pull", a[0], a[2] * (col - o.col)); if (row !== o.row) call("th_pull", d[0], d[2] * (row - o.row)); }
  if (row !== o.row || (row >= 0 && col !== o.col)) { call("th_rest", row < 0 ? -1 : it.face * 16 + row * 4 + col); buzz(4); }
  if (row >= 0 && !o.went) { o.went = true; it.hinted = 5; say(""); }
  o.row = row; o.col = col;
}
function freeing(/** @type {PointerEvent} */ e) {
  const o = grip; if (!o || o.id !== e.pointerId || o.up) return;
  o.up = performance.now(); setTimeout(() => { if (grip === o && o.up && performance.now() - o.up >= again(o) - 4) free(o); }, again(o));
}
function free(/** @type {Grip} */ o) { grip = null; if (!o.went && o.up - o.at < STAY) say("Hold it and slide up into the cube"); call("th_let_go"); }
function regain(/** @type {PointerEvent} */ e) {                            // the phone lost it and gives it back: the same thumb
  const o = grip, [x, y] = where(e); if (!o?.up || performance.now() - o.up > again(o) || Math.hypot(x - o.x, y - o.y) > NEAR * it.pt) return;
  o.id = e.pointerId; o.up = 0; e.stopPropagation();
}
export const letGo = () => { rolls = null; cube?.rested(); if (grip) { grip = null; call("th_let_go"); } for (const f of fingers.slice()) { f.up = performance.now(); if (f.mode === "wait") f.mode = "dead"; settle(f); } };
export const allDead = () => { for (const f of fingers.slice()) { f.up = performance.now(); if (f.mode !== "lean") f.mode = "dead"; settle(f); } };
/** the four rows of the side give a little: they are loose, and wait for a push */
export const loose = () => { if (!still.matches) for (let i = 0; i < 4; i++) { const [r, , way] = line[it.face][i]; it.offs[it.under === 1 ? 1 : 0][r] += (i & 1 ? .4 : -.4) * way; } };

/** @param {HTMLElement} canvas  @param {import("./scene.js").Cube} cube_  @param {(face: number) => void} go  @param {(n: number) => void} put  @param {() => void} missed  a tap beside the cube, in the screensaver */
export function hands(canvas, cube_, go, put, missed) {
  cv = canvas; cube = cube_; goes = go; under = put; beside = missed;
  cv.addEventListener("pointerdown", down); cv.addEventListener("pointermove", move); cv.addEventListener("contextmenu", (e) => e.preventDefault());
  addEventListener("pointerup", up); addEventListener("pointercancel", up); addEventListener("blur", letGo);
  $("wreck").addEventListener("pointerdown", seize); addEventListener("pointerdown", regain, true);
  addEventListener("pointermove", (e) => { if (grip && grip.id === e.pointerId && !grip.up) pull(grip, e); }); addEventListener("pointerup", freeing); addEventListener("pointercancel", freeing);
  press($("keep"), () => { call("th_keep"); buzz(20); later(); }); press($("undo"), () => { call("th_undo"); buzz(20); later(); });
}
