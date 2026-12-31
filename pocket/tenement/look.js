/* SPDX-License-Identifier: MPL-2.0 */
/* What a sound's dials do to a picture, the same everywhere: in its own (figures.js) and in what it moves in a scene (worlds.js, shapes.js).
 * lf1m, 2026-12-29: "it would be neat if more parameters could also tweak the visuals [...] a bit more dynamic but not so drastic that its flashy".
 *   TONE     its color: low, it leans one way round the wheel, high the other     PUSH    how thick its lines are
 *   LENGTH   how far it reaches                                                  LEVEL   its size
 *   LFO      DEPTH breaks its lines into dashes, RATE is how fast they go along, SHAPE which dashes. At rest: solid
 *   ENVELOPE ATTACK, FADE: its light comes up and goes as slowly; HOLD, FADE: what a hit leaves round it, how thick and how long
 *   START    (a pattern's) turns it, a 16th a sixteenth of the way round
 * None of them may hide it: what is heard is plain to see, however quiet, thin or broken up (dim reads as switched off). LEVEL goes to its size and only a
 * little to its light, the thinnest line is still a line, and a gap is never longer than its dash (tests/visible.mjs)
 * A look is eased, never jumps, and is a neutral one where nothing is given (NONE) */
const clamp = (v, a = 0, b = 1) => Math.min(b, Math.max(a, v)), mix = (a, b, w) => a + (b - a) * w;
const DASH = [[7, 6], [12, 3, 4, 5], [4, 5, 12, 3], [8, 8], [1, 5, 9, 4], [13, 9], [22, 7]];   // SINE, FALLS, RISES, STEPS, WANDERS, SQUARE, FLOODS

/* round the wheel by a few degrees, as bright as it was. A string comes back a string: a color made once is kept */
const turned = new Map();
export function wheel(c, step) {                                   // step: -8..8, four degrees each
  if (!step) return c;
  const id = `${c}/${step}`; let to = turned.get(id); if (to) return to;
  const hex = typeof c === "string", [r, g, b] = hex ? [1, 3, 5].map((k) => parseInt(c.slice(k, k + 2), 16)) : c, q = step * 4 * Math.PI / 180, C = Math.cos(q), S = Math.sin(q);
  to = [r * (.213 + .787 * C - .213 * S) + g * (.715 - .715 * C - .715 * S) + b * (.072 - .072 * C + .928 * S), r * (.213 - .213 * C + .143 * S) + g * (.715 + .285 * C + .14 * S) + b * (.072 - .072 * C - .283 * S), r * (.213 - .213 * C - .787 * S) + g * (.715 - .715 * C + .715 * S) + b * (.072 + .928 * C + .072 * S)].map((v) => Math.round(clamp(v, 0, 255)));
  if (hex) to = "#" + to.map((v) => v.toString(16).padStart(2, "0")).join("");
  if (turned.size > 600) turned.clear();
  turned.set(id, to); return to;
}

const LEAST = { shape: 6, start: 31 };                       // everything else runs 0..1
export class Look {
  tone = .5; push = .5; long = .5; level = .7; depth = 0; rate = .5; shape = 0; attack = 0; hold = 0; fade = 0; left = 1; start = 0; lit = 0;
  went = 0; at = 0;
  ease(to, now) {                                           // to: the same names, 0..1 (rate: 0 the fastest; shape: which; start: 16ths). What isn't a number changes nothing
    const dt = clamp((now - this.at) / 1000, 0, .1), w = this.at ? 1 - Math.exp(-5 * dt) : 1; this.at = now;
    for (const k in to) {
      if (!Number.isFinite(to[k])) continue;
      const v = clamp(to[k], 0, LEAST[k] ?? 1);
      if (k === "shape") this[k] = Math.round(v);
      else if (k === "lit") this[k] += (v - this[k]) * (1 - Math.exp(-dt / (v > this[k] ? .012 + (this.left < .98 ? .3 * this.attack : 0) : .03 + (this.left < .98 ? .5 * this.fade : 0))));   // its light comes up and goes as its envelope does
      else this[k] += w * (v - this[k]);
    }
    this.went = (this.went + dt * mix(34, 3, this.rate ** .6)) % 1e4;
    return this;
  }
  get thick() { return 2 ** ((this.push - .5) * (this.push < .5 ? .7 : 1.8)); }
  get size() { return this.level < .7 ? mix(.72, 1, this.level / .7) : mix(1, 1.06, (this.level - .7) / .3); }
  get strong() { return mix(.85, 1, clamp(this.level / .7)); }
  get far() { return mix(.7, 1.3, this.long); }
  get round() { return this.start / 16 * 2 * Math.PI; }
  dye(c) { return wheel(c, Math.round((this.tone - .5) * 16)); }
  dash(g, u = 1) {                                          // for the strokes that follow, and only along a line that is long and unbroken; solid(g) after them
    if (this.depth < .02) return;
    g.setLineDash(DASH[this.shape].map((n, k) => n * u * (k & 1 ? this.depth : 1.4 - .4 * this.depth))); g.lineDashOffset = -this.went * u;
  }
  solid(g) { if (this.depth >= .02) { g.setLineDash([]); g.lineDashOffset = 0; } }
  wave(x, y = 0) {                                          // the same for a picture made of cells: how much of this one there is, softly
    if (this.depth < .02) return 1;
    const q = x + .35 * y - this.went / 28, f = q - Math.floor(q), s = this.shape;
    return 1 - .6 * this.depth * (s === 1 ? f : s === 2 ? 1 - f : s === 3 ? Math.floor(f * 4) / 3 : s === 5 ? clamp(.5 + 4 * Math.sin(2 * Math.PI * f)) : .5 - .5 * Math.cos(2 * Math.PI * f));
  }
  after(since) { const all = 200 + 2600 * (.5 * this.hold + this.fade), f = since / all; return this.left > .98 || !(f >= 0 && f < 1) ? null : { f, a: (1 - f) ** 1.6 * mix(1, .25, this.left) * clamp(f / (.02 + .3 * this.attack)), wide: 1 + 4 * this.hold }; }
}
export const NONE = new Look();
