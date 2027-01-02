// SPDX-License-Identifier: MPL-2.0
// THUMBS 3D: what every part of the page knows. The engine's state as it last said it (page.c's th_state_t), and how to ask it for something.
/** @typedef {import("./engine.js").Engine} Engine */
/** @typedef {import("./orders.js").Order} Order */
export const BUILD = "{{BUILD}}", COMMIT = "{{COMMIT}}";
export const S = { STEP: 0, KIT: 1, BPM: 2, MUTE: 3, DRIFT: 4, DOING: 5, TURNED: 6, KICK: 7, LIT: 10, TURN: 16, SPIN: 28, DIAL: 40, CELL: 52, LIVES: 148, SPARE: 244, BY_SIDE: 245, STEPS: 248, BEND: 345, BEND_TURN: 441, SOUND: 454, KIND: 461, LEVEL: 468, KICK_DIAL: 475, CAME: 477, WHOLE: 484, MINE: 485, HAVE: 492, HEADS: 493, WAY: 499, SIDES: 500, WHO: 501, WHEN: 502 };
export const MARK = ["M4 8.5h16M4 15.5h16", "M6 19l5-14M13 19l5-14", "M12 5.5a6.5 6.5 0 1 0 .01 0z", "M12 5v14M5 12h14", "M12 3.5l8.5 8.5-8.5 8.5-8.5-8.5z", "M3 9q4.5-6 9 0t9 0M3 16.5q4.5-6 9 0t9 0", "M12 9.5a2.5 2.5 0 1 0 .01 0z", "M4.5 6.5v5a7.5 7.5 0 0 0 15 0v-5", "M5.5 5.5l13 13M18.5 5.5l-13 13"];   // 24 by 24, a line drawn: THUMBS' own
export const KICK = 6, SOLVING = 2, HOMING = 4, KINDS = ["Low", "Hats", "Voice", "Tick", "Metal", "Air", "Kick", "Tom", "Snare"], COLOR = ["#ff9a3d", "#ffe08a", "#9a8cff", "#ff7d92", "#c8d0dc", "#62b8ff", "#ff4a1c"];
/** under: what is under the thumbs, 0 the hits, 1 the bends, 2 the sounds. offs: how far each row still is behind what it sounds like (hits, bends) */
export const it = {
  /** @type {Float32Array | undefined} */ st: undefined,
  /** @type {Engine | undefined} */ own: undefined,
  /** @type {AudioWorkletNode | undefined} */ node: undefined,
  /** @type {import("./scene.js").Cube | undefined} */ cube: undefined,
  /** how sharp the cube is drawn: less on a phone that can't keep up */ sharp: 1,
  playing: false, left: false, face: 0, onKick: false, under: 0, pt: 1, hinted: 0, quiet: 0,
  offs: [new Float32Array(12), new Float32Array(12)], flare: new Float32Array(96), wake: new Float32Array(96),
  /** the light a hit leaves behind it: how much is left, and where it lies (ring * 2, + 1 when it was read backwards) */ trail: new Float32Array(96), tail: new Int8Array(96),
  /** a row that just turned: how much of its light is left, and which way it went */ spun: new Float32Array(12), went: new Float32Array(12),
  /** the screensaver: no controls, and the cube turns in front of the hand */ saver: false,
};
export const $ = (/** @type {string} */ id) => /** @type {HTMLElement} */ (document.getElementById(id));
export const buttons = (/** @type {string} */ id) => /** @type {HTMLElement[]} */ ([...$(id).children]);
export const engine = () => /** @type {Engine} */ (it.own), now = () => /** @type {Float32Array} */ (it.st);
/** @type {(...m: Order) => void} */ export const call = (...m) => { if (it.node) it.node.port.postMessage(m); };
let keep = 0;
export const later = () => { clearTimeout(keep); keep = setTimeout(() => call("keep"), 900); };
export const buzz = (/** @type {number} */ ms) => { try { navigator.vibrate?.(ms); } catch { /* an iPhone has none for a page */ } };
export const proper = (/** @type {string} */ s) => s[0] + s.slice(1).toLowerCase();
export const text = (/** @type {number} */ p) => { const b = new Uint8Array(engine().memory.buffer); let s = ""; for (; b[p]; p++) s += String.fromCharCode(b[p]); return s; };
export const mod = (/** @type {number} */ n, /** @type {number} */ m) => ((n % m) + m) % m;
export const still = matchMedia("(prefers-reduced-motion: reduce)");
export const kindOf = (/** @type {number} */ k) => it.st ? it.st[S.KIND + k] : k, name = (/** @type {number} */ k) => KINDS[kindOf(k)];   // a place is called and marked by the sound that is in it; its colour is its own
export const isOff = (/** @type {number} */ k) => !!(now()[S.MUTE] >> k & 1), livesAt = (/** @type {number} */ c) => it.st ? it.st[S.LIVES + c] : c >> 4;
export const place = () => it.under === 2 && it.onKick ? KICK : it.face;     // whose sound is picked
export function say(/** @type {string} */ words, big = false) { const p = $("says"); p.textContent = words; p.classList.toggle("big", big); it.quiet = performance.now() + (big ? 900 : 2200); }
/** A button a second thumb can use: a phone makes no click of it while another finger is down, or right after one is lifted.
 * @param {HTMLElement} b  @param {() => void} go */
export function press(b, go) {
  let down = -1;
  b.addEventListener("pointerdown", (e) => { down = e.button ? -1 : e.pointerId; });
  b.addEventListener("pointerup", (e) => {
    if (down !== e.pointerId) return;
    down = -1; const q = b.getBoundingClientRect(); if (e.clientX >= q.left && e.clientX <= q.right && e.clientY >= q.top && e.clientY <= q.bottom) go();
  });
  b.addEventListener("click", (e) => { if (!e.detail) go(); });              // from a keyboard
}
/* the cube's shape, as the engine has it. ring[r]: the cells round it; line[f][l]: the row or column l of a side as [ring, place of its first tile, way]; on[c]: where a cell is on its two rings */
export const /** @type {number[][]} */ ring = [], /** @type {number[][][]} */ line = [], /** @type {number[][]} */ on = [];
export function shape(/** @type {Engine} */ ex) {
  for (let r = 0; r < 12; r++) { ring.push([]); for (let p = 0; p < 16; p++) { const c = ex.th_ring(r, p); ring[r].push(c); (on[c] ??= []).push(r * 16 + p); } }
  for (let f = 0; f < 6; f++) { line.push([]); for (let l = 0; l < 8; l++) { const v = ex.th_line(f, l); line[f].push([v >> 6, v >> 1 & 31, v & 1 ? 1 : -1]); } }
}
export const cellAt = (/** @type {number[]} */ [r, from, way], /** @type {number} */ j) => ring[r][mod(from + way * j, 16)];
