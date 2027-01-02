// @ts-check
/* SPDX-License-Identifier: MPL-2.0 */
/* VECTOR, TENEMENT's other look: thin neon wire on near-black, after the VECTOR look of lf1m's redesign of QUARTERS ("like inject this into my veins").
 * Each sound keeps one color wherever it appears, and has one wire thing of its own. The six are moved by what moves the pictures in figures.js: the
 * eight values of the preset that is heard, how loud it is now, each hit, and its other dials (look.js). figures.js' `figure` draws them, given ART.
 *   KICK   GATE     a tunnel of gates with a spiked core; a hit throws the spikes out and a gate down the tunnel
 *   LOW    ORBIT    a wire ball in a three-cornered cage, with a toothed orbit; a hit runs round the orbit
 *   DUST   ROTOR    twelve petals in a ring of ticks; a hit lights some of the petals, others each time
 *   VOICE  CRYSTAL  an eight-sided stone in a circuit frame; a hit goes along the frame
 *   METAL  HULL     a ball in a ball, strutted; a hit dents it and goes round it
 *   AIR    LATTICE  a field of cubes on stems, and a wind over it
 * Lines only, and few strokes: one for each color, not one for each line. */
/** @typedef {[number, number]} Dot */
/** @typedef {{ v: ArrayLike<number>, lit: number, now: number, n: number, since: number, rx: number, ry: number, big?: boolean, u?: number }} Figure */
/** What figures.js lends: the canvas, its stroke (which looks after thinness, light and dashes), and what it works out once for everybody.
 * @typedef {{ g: CanvasRenderingContext2D, stroke: (light: number, wide: number, dashed?: boolean) => void, hash: (a: number, b?: number) => number, ballOf: (n: number) => { at: number[][], side: number[][] },
 *   look: { round: number, depth: number, wave: (x: number, y?: number) => number } }} Pen */
const { sin, cos, min, max, abs, floor, round, hypot, exp, sqrt, PI } = Math, TAU = 2 * PI;
const clamp = (/** @type {number} */ v, l = 0, h = 1) => min(h, max(l, v)), mix = (/** @type {number} */ a, /** @type {number} */ b, /** @type {number} */ t) => a + t * (b - a);
const aqua = "#44fbf2", sky = "#4c94ff", blue = "#6a62ff", uv = "#a54aff", pink = "#ff4fb0", hot = "#ff3f6a", fire = "#ff5a30", gold = "#ffb92c", lime = "#c5f657", pale = "#f0effa";
/** each sound's one color: in its picture's brightest part, its name, its dials, its steps. A whole turn of the wheel between the six */
export const ACCENT = ["#ff5fae", "#ff6746", "#c5f657", "#c1a0ff", "#ffc23d", "#59f6eb"];

/** @param {Pen} p @param {number} r @param {string[]} cols */
function across(p, r, ...cols) { const q = p.g.createLinearGradient(-r, -r * .5, r, r * .5); cols.forEach((c, k) => q.addColorStop(k / (cols.length - 1), c)); return q; }
/** @param {Pen} p @param {Dot[]} q */
function chain(p, q, close = true) { q.forEach(([x, y], k) => (k ? p.g.lineTo(x, y) : p.g.moveTo(x, y))); if (close) p.g.closePath(); }
/** @param {number} n @param {number} r @returns {Dot[]} */
const corners = (n, r, turn = 0, flat = 1) => Array.from({ length: n }, (_, k) => [r * cos(turn + k * TAU / n), r * flat * sin(turn + k * TAU / n)]);
/** one path, one color, one stroke. @param {Pen} p @param {string | CanvasGradient} ink @param {number} light @param {number} wide @param {() => void} f */
function wire(p, ink, light, wide, f, dashed = false) { p.g.strokeStyle = ink; p.g.beginPath(); f(); p.stroke(light, wide, dashed); }
/** what lies behind it doesn't show through. @param {Pen} p @param {() => void} f */
function hollow(p, f) { const { g } = p, was = g.globalCompositeOperation; g.globalCompositeOperation = "destination-out"; g.globalAlpha = 1; g.fillStyle = "#000"; g.beginPath(); f(); g.fill(); g.globalCompositeOperation = was; }

/** a wire ball in the colors of its way across: a dozen flat ones, because a gradient over so many lines takes three times as long
 * @param {Pen} p @param {{ cut: number, r: number, spin: number, tilt: number, cols: string[], light: number, x?: number, y?: number, far?: number, bend?: (x: number, y: number, z: number) => number }} b */
function globe(p, { cut, r, spin, tilt, cols, light, x: X = 0, y: Y = 0, far = .2, bend }) {
  const { at, side } = p.ballOf(cut), cs = cos(spin), ss = sin(spin), ct = cos(tilt), st = sin(tilt), n = cols.length;
  const q = at.map(([a, b, c]) => { const x = cs * a - ss * c, h = ss * a + cs * c, y = b * ct - h * st, z = b * st + h * ct, k = r * (bend ? bend(x, y, z) : 1); return [X + x * k, Y + y * k, z, x + .3 * y]; });
  /** @type {number[][][]} */ const sorted = Array.from({ length: 2 * n }, () => []);
  for (const [a, b] of side) { const A = q[a], B = q[b]; sorted[(A[2] + B[2] > 0 ? n : 0) + clamp(floor((A[3] + B[3] + 2.1) / 4.2 * n), 0, n - 1)].push(A, B); }
  sorted.forEach((l, k) => { if (l.length) wire(p, cols[k % n], (k < n ? far : 1) * light, k < n ? 1 : 1.15, () => { for (let j = 0; j < l.length; j += 2) { p.g.moveTo(l[j][0], l[j][1]); p.g.lineTo(l[j + 1][0], l[j + 1][1]); } }); });
  return q;
}
/** @param {string[]} stops @param {number} n */
function ramp(stops, n) {
  const rgb = stops.map((c) => [1, 3, 5].map((k) => parseInt(c.slice(k, k + 2), 16)));
  return Array.from({ length: n }, (_, k) => { const v = k / (n - 1) * (stops.length - 1), j = min(stops.length - 2, floor(v)); return `rgb(${rgb[j].map((c, i) => round(mix(c, rgb[j + 1][i], v - j)))})`; });
}
const DUSK = ramp([blue, uv, hot, fire], 12), BRASS = ramp([pink, fire, gold, "#fff0b0"], 10), DEEP = ramp(["#b8fffa", aqua, aqua, sky, blue, uv, pink], 10);
/** a small cube seen from its corner. @param {Pen} p @param {number} x @param {number} y @param {number} r */
function cube(p, x, y, r) {
  const q = /** @type {Dot[]} */ (corners(6, r, PI / 6).map(([a, b]) => [x + a, y + b]));
  chain(p, q); for (const k of [1, 3, 5]) { p.g.moveTo(x, y); p.g.lineTo(q[(k + 5) % 6][0], q[(k + 5) % 6][1]); }
}

/* KICK. Tone: how many corners a gate has. Push: how far the spikes stand off. Length: how deep the tunnel is, and the size of the core */
/** @param {Figure} f @param {Pen} p */
function gate(f, p) {
  const [tone, push, length, a, b, c, d, e] = Array.from(f.v), R = min(f.rx, f.ry), n = 4 + round(4 * tone), t = f.now * .00006 + p.look.round, hit = exp(-f.since / 240), many = f.big ? 9 : 6, go = f.now * .00012 % 1;
  const ink = ramp([hot, pink, uv, blue], many + 1), core = R * mix(.2, .34, length) * (1 + .1 * f.lit);
  for (let k = 0; k <= many; k++) {                         // the gates, coming nearer all the time
    const z = (k + go) / (many + 1), r = core * 1.2 + (R - core * 1.2) * z ** mix(1, 1.8, length), on = t * 2 + (1 - z) * mix(-1.2, 1.2, a);
    wire(p, ink[k], .95 * min(1, 9 * (1 - z), .35 + 3 * z) * (.75 + .25 * f.lit), 1.2, () => chain(p, corners(n, r, on)), true);
  }
  const front = f.since / 420;
  if (front < 1) wire(p, pale, 1 - front, 1.6, () => chain(p, corners(n, core + (R - core) * front, t * 2 + (1 - front) * mix(-1.2, 1.2, a))));
  wire(p, across(p, R, hot, pink, uv), .5 + .5 * f.lit, 1.1, () => { for (let k = 0; k < n; k++) { const on = t * 2 + k * TAU / n, in_ = on + mix(-1.2, 1.2, a); p.g.moveTo(core * 1.3 * cos(in_), core * 1.3 * sin(in_)); p.g.quadraticCurveTo(R * .55 * cos((on + in_) / 2), R * .55 * sin((on + in_) / 2), R * cos(on), R * sin(on)); } });
  hollow(p, () => p.g.arc(0, 0, core * 1.08, 0, TAU));
  const spikes = (f.big ? 48 : 30) + 2 * floor(6 * d);
  wire(p, ACCENT[0], .9 + .1 * f.lit, 1.25, () => {         // the spikes, as long as the kick is hard
    for (let k = 0; k < spikes; k++) { const on = k / spikes * TAU - t * 3, h = (.1 + .55 * push + .7 * hit) * mix(1, p.hash(k, floor(f.n)), .35 + .5 * c) * p.look.wave(3 * k / spikes), to = min(R, core * (1.1 + 1.3 * h)); p.g.moveTo(core * 1.06 * cos(on), core * 1.06 * sin(on)); p.g.lineTo(to * cos(on), to * sin(on)); }
  });
  globe(p, { cut: f.big ? 3 : 2, r: core, spin: t * 4 + b * 3, tilt: .5 + e, cols: ramp([uv, pink, hot], 6), light: .8 + .2 * f.lit });
}

/* LOW. Tone moves two corners of the cage, push swells the ball, length opens the orbit */
/** @param {Figure} f @param {Pen} p */
function orbit(f, p) {
  const [tone, push, length, a, b, c, d, e] = Array.from(f.v), R = min(f.rx, f.ry), W = min(f.rx * .97, R * 1.65), H = W * mix(.34, .56, length), t = f.now * .00022 + p.look.round, n = f.big ? 150 : 84, r = R * mix(.38, .54, push) * (1 + .07 * f.lit), front = f.since / 700;
  const at = (/** @type {number} */ on, /** @type {number} */ k) => /** @type {Dot} */ ([W * k * cos(on), H * k * sin(on)]), ring = across(p, W, uv, blue, uv);
  wire(p, ring, .9, 1.2, () => {                            // the teeth: a wave stands in them, and a hit goes round
    for (let k = 0; k < n; k++) { const on = k / n * TAU, w = abs(sin((on - TAU * front) / 2)), run = front < 1 ? exp(-w * w * 22) * (1 - front) : 0, h = .015 + .05 * (1 + sin((3 + floor(6 * a)) * on + t * 9)) * p.look.wave(on) + .17 * run, x = at(on, 1 - h), y = at(on, 1); p.g.moveTo(...x); p.g.lineTo(...y); }
  });
  wire(p, ring, .75, 1.6, () => { for (const k of [.87, .8]) for (let j = 0; j < n; j++) { const [x, y] = at(j / n * TAU, k); p.g.moveTo(x, y); p.g.lineTo(x + .01, y); } });
  const A = /** @type {Dot} */ ([R * mix(-.2, .2, tone), -R]), B = /** @type {Dot} */ ([-min(f.rx, R * 1.15) * .95, R * mix(.72, .97, b)]), C = /** @type {Dot} */ ([min(f.rx, R * 1.15) * .97, R * mix(.28, .82, tone)]), cage = across(p, R, lime, "#50fa75", "#28ffe1");
  [0, .07, .14].forEach((w, k) => wire(p, cage, .95 - .24 * k, 1.25, () => chain(p, [A, B, C].map(([x, y]) => [x * (1 - w), y * (1 - w)])), !k));
  wire(p, cage, 1, 1.1, () => { for (const [x, y] of [A, B, C]) cube(p, x * .985, y * .97, R * .035); });
  [hot, uv, fire].forEach((ink, k) => wire(p, ink, .8, 1.1, () => p.g.ellipse(0, 0, r * (1.3 + .13 * k * (.5 + d)), r * (.66 + .14 * k), t + k * mix(.6, 2, c), 0, TAU), true));
  hollow(p, () => p.g.arc(0, 0, r * .99, 0, TAU));
  const wave = f.since / 340;
  globe(p, { cut: f.big ? 6 : 4, r, spin: t * 2, tilt: 1.4 * e, cols: DUSK, light: .85 + .15 * f.lit, bend: (_x, y) => { const w = y + 1 - 2.2 * wave; return 1 + .14 * exp(-w * w * 9) * clamp(1.3 - wave); } });
}

/* DUST. Tone: how wide a petal is. Push: how many leaves it has. Length: how far the petals reach, and the ticks */
/** @param {Figure} f @param {Pen} p */
function rotor(f, p) {
  const [tone, push, length, a, b, c, d, e] = Array.from(f.v), R = min(f.rx, f.ry), t = f.now * .00009 + p.look.round, hit = exp(-f.since / 220), many = 8 + 2 * round(4 * c), leaves = 2 + round(3 * push), out = R * mix(.24, .44, length), wide = R * mix(.16, .29, tone), ink = ramp([aqua, lime, gold, lime, aqua, sky, aqua], many);
  const ticks = 48 + 16 * floor(3 * d);
  wire(p, across(p, R, aqua, lime, gold), .85 + .15 * f.lit, 1.15, () => { for (let k = 0; k < ticks; k++) { const on = k / ticks * TAU - t, far = k % 4 ? .93 : .87, go = far - .1 * hit * p.hash(k, f.n); p.g.moveTo(R * go * cos(on), R * go * sin(on)); p.g.lineTo(R * .985 * cos(on), R * .985 * sin(on)); } });
  for (let k = 0; k < many; k++) {
    const on = k * TAU / many + 2 * t, lit = f.n && p.hash(k, f.n) < .4 ? hit : 0, q = wide * (1 + (k % 2 ? .1 : -.1) * sin(f.now * .0012) * (1 + b)) * p.look.wave(k / many), cs = cos(on), ss = sin(on);
    wire(p, lit > .3 ? pale : ink[k], .8 + .2 * max(lit, f.lit), 1.15 + .25 * lit, () => {
      for (let j = 0; j < leaves; j++) { const x = out + j * R * .045 + .06 * R * lit, w = max(R * .03, q - j * R * .016); p.g.moveTo(x * cs + w * ss, x * ss - w * cs); p.g.arc(x * cs, x * ss, w, on - PI / 2, on + PI / 2); p.g.closePath(); }
    });
  }
  const r = R * mix(.13, .24, a) * (1 + .15 * f.lit);
  hollow(p, () => p.g.arc(0, 0, r, 0, TAU));
  globe(p, { cut: f.big ? 4 : 2, r, spin: 6 * t, tilt: 2 * e, cols: ramp([aqua, lime, gold], 6), light: .9 });
}

/* VOICE. Tone turns the stone, push opens it, length is how tall it is. The frame is as wide as there is room */
/** @param {Figure} f @param {Pen} p */
function crystal(f, p) {
  const [tone, push, length, a, b, c, d, e] = Array.from(f.v), R = min(f.rx, f.ry), W = min(f.rx, R * 1.5), cut = R * .16, turn = f.now * .00028 + 1.5 * tone + p.look.round, far = f.since / 800;
  const sides = across(p, W, blue, uv, pink, fire, gold), edge = (/** @type {number} */ k) => /** @type {Dot[]} */ ([[-W + cut, -R], [-W * .3, -R], [-W * .3 + cut * .6, -R + cut * .6 * a], [W * .3 - cut * .6, -R + cut * .6 * a], [W * .3, -R], [W - cut, -R], [W, -R + cut], [W, R - cut], [W - cut, R], [-W + cut, R], [-W, R - cut], [-W, -R + cut]].map(([x, y]) => [x * (1 - k * R / W), y * (1 - k)]));
  [0, .065, .13].forEach((k, j) => wire(p, sides, .95 - .2 * j, 1.2, () => chain(p, edge(k)), !j));
  wire(p, sides, .6, 1, () => { const rows = f.big ? 9 : 5; for (let k = 0; k < rows; k++) { const y = R * mix(-.66, .66, k / (rows - 1)), w = (W - .22 * R) * p.look.wave(k / rows); p.g.moveTo(-w, y); p.g.lineTo(w, y); } });
  if (far < 1) {                                            // the hit, on its way round the frame
    const q = edge(0), on = far * q.length, k = floor(on) % q.length, [x, y] = q[k], [u, v] = q[(k + 1) % q.length], w = on - floor(on), X = mix(x, u, w), Y = mix(y, v, w);
    wire(p, pale, 1 - far, 1.4, () => { for (const r of [.05, .09, .13]) { p.g.moveTo(X + R * r, Y); p.g.arc(X, Y, R * r, 0, TAU); } });
  }
  const r = R * mix(.68, .76, f.lit), tall = r * mix(.72, .97, length), wide = r * mix(.55, .95, push), flat = mix(.12, .42, b);
  hollow(p, () => p.g.arc(0, 0, r, 0, TAU));
  wire(p, gold, .8 + .2 * f.lit, 1.2, () => p.g.arc(0, 0, r, 0, TAU));
  const inks = [pale, ACCENT[3], "#8f7bff"], steps = 2 + round(2 * d);
  for (let k = steps - 1; k >= 0; k--) {
    const s = 1 - .085 * k, q = corners(4 + round(2 * c), wide * s, turn + k * mix(.02, .16, e), flat);
    wire(p, inks[min(2, k || (f.lit > .5 ? 0 : 1))], 1 - .18 * k, 1.3, () => { chain(p, q); for (const [x, y] of q) { p.g.moveTo(0, -tall * s); p.g.lineTo(x, y); p.g.lineTo(0, tall * s); } });
  }
}

/* METAL. Tone: how finely it is cut. Push: how far in the inner ball sits. Length: how long it rings */
/** @param {Figure} f @param {Pen} p */
function hull(f, p) {
  const [tone, push, length, a, b, c, d, e] = Array.from(f.v), R = min(f.rx, f.ry), far = f.since / 1000, ring = exp(-far / mix(.13, 1.3, length * length)), cut = 1 + round(1.5 * tone) + (f.big ? 1 : 0), spin = f.now * .00016 + p.look.round, tilt = mix(-.7, .7, b);
  const on = f.n * 2.4, ix = mix(.2, .8, e) * cos(on), iy = mix(.1, .6, e) * sin(on), iz = sqrt(max(.05, 1 - ix * ix - iy * iy)), go = far * 4.2;
  const bend = (/** @type {number} */ x, /** @type {number} */ y, /** @type {number} */ z) => { const off = Math.acos(clamp(x * ix + y * iy + z * iz, -1, 1)), w = off - go; return p.look.wave(x, y) ** .3 * (1 + .05 * c * sin(3 * y + f.now * .001) - mix(.16, .5, d) * exp(-far / .22) * exp(-off * off * 5) + .2 * ring * exp(-w * w * 14)); };
  if (far < 1) wire(p, across(p, R, pink, fire, gold), .8 * (1 - far), 1.1, () => { for (let k = 1; k < 4; k++) chain(p, corners(24, R * (.84 + .05 * k * sqrt(far) * 1.1), k * far * .2)); });
  const inner = globe(p, { cut, r: R * mix(.66, .3, push) * (1 + .12 * ring), spin, tilt, cols: ramp([uv, pink, fire], 6), light: .75, far: .3 });
  const outer = globe(p, { cut, r: R * .82, spin: spin + .5 * a * ring, tilt, cols: BRASS, light: .9 + .1 * f.lit, far: .28, bend });
  wire(p, across(p, R, pink, fire, gold), .55 + .3 * ring, 1, () => outer.forEach((q, k) => { if (q[2] < -.2 || k >= 42) return; p.g.moveTo(inner[k][0], inner[k][1]); p.g.lineTo(q[0], q[1]); }));
  wire(p, pale, .95, 1.5, () => outer.forEach((q, k) => { if (q[2] > 0 && k < 42) cube(p, q[0], q[1], R * (.022 + .03 * ring)); }));
}

/* AIR. Tone: how close together the gusts come. Push: how high they lift. Length: how long a hit's gust takes to cross */
/** @param {Figure} f @param {Pen} p */
function lattice(f, p) {
  const [tone, push, length, a, b, c, d, e] = Array.from(f.v), n = f.big ? 9 : 7, W = min(f.rx * .96, f.ry * 1.9), step = W / n, lean = min(.58, f.ry / W * .74), size = step * mix(.56, .74, d), lift = f.ry * mix(.28, .5, push), t = f.now * .0008, far = f.since / mix(350, 1100, length), down = f.ry * .2;
  const foot = step * .28, floor_ = across(p, W, blue, sky, aqua);
  for (let m = 0; m <= 2 * n - 2; m++) {                    // a row at a time, the far one first: what stands in front hides what is behind, and no two of a row touch
    /** @type {number[][]} */ const row = [];
    for (let j = max(0, m - n + 1); j <= min(m, n - 1); j++) {
      const k = m - j, u = k / (n - 1), v = j / (n - 1), w = .5 + .5 * sin(mix(4, 13, tone) * (u * cos(3 * a) + v * sin(3 * a)) - 2 * t + b * 3 * sin(4 * v + t)), q = (u + v) / 2 - far, gust = far < 1.3 ? exp(-q * q * 40) * (1.3 - far) : 0;
      const up = clamp(w * mix(.5, 1, p.look.wave(u, v)) * (.45 + .3 * f.lit) + .75 * gust - .2 * c * p.hash(k, j)), x = (k - j) * step, y = down + (m - n + 1) * step * lean;
      row.push([x, y, y - size * .6 - lift * up, up, clamp(round((1 - up) * 5 + m / (2 * n) * 4.5), 0, DEEP.length - 1)]);
    }
    wire(p, floor_, .45, 1, () => { for (const [x, y, top] of row) { p.g.moveTo(x, top); p.g.lineTo(x, y); chain(p, [[x, y - foot * .6], [x + foot, y], [x, y + foot * .6], [x - foot, y]]); } });
    hollow(p, () => { for (const [x, , top] of row) chain(p, corners(6, size, PI / 6).map(([h, v]) => [x + h, top + v])); });
    for (const ink of new Set(row.map((q) => q[4]))) wire(p, DEEP[ink], .85 + .15 * f.lit, 1.2, () => { for (const [x, , top, up, its] of row) { if (its !== ink) continue; cube(p, x, top, size); if (up > mix(.75, .4, e)) cube(p, x, top, size * .5); } });
  }
}

/** given to figures.js' `figure`: what it draws in place of its own six */
export const ART = { draw: [gate, orbit, rotor, crystal, hull, lattice], accent: ACCENT };

/** GLOW. What is on the canvas, small and laid under itself: Safari has no blur for a canvas, and this costs two pictures a frame however much is drawn */
const small = typeof document === "undefined" ? [] : [0, 1].map(() => /** @type {CanvasRenderingContext2D} */ (document.createElement("canvas").getContext("2d")));
/** @param {CanvasRenderingContext2D} g */
export function glow(g, light = .6) {
  const { width: w, height: h } = g.canvas; /** @type {CanvasImageSource} */ let from = g.canvas;
  [3, 7].forEach((by, k) => {
    const c = small[k], a = Math.ceil(w / by), b = Math.ceil(h / by);
    if (c.canvas.width !== a || c.canvas.height !== b) { c.canvas.width = a; c.canvas.height = b; } else c.clearRect(0, 0, a, b);
    c.drawImage(from, 0, 0, a, b); from = c.canvas;
  });
  g.save(); g.setTransform(1, 0, 0, 1, 0, 0); g.globalCompositeOperation = "destination-over"; g.globalAlpha = light; g.imageSmoothingEnabled = true; g.drawImage(from, 0, 0, w, h); g.restore();
}

/** the corners of a picture's room. @param {CanvasRenderingContext2D} g @param {number} x @param {number} y @param {number} w @param {number} h @param {number} s */
export function brackets(g, x, y, w, h, s) {
  g.globalAlpha = 1; g.strokeStyle = "#5850ff"; g.lineWidth = 1.5; g.lineCap = "butt"; g.beginPath();
  for (const a of [0, 1]) for (const b of [0, 1]) { const X = x + a * w, Y = y + b * h, i = a ? -s : s, j = b ? -s : s; g.moveTo(X + i, Y); g.lineTo(X, Y); g.lineTo(X, Y + j); }
  g.stroke();
}

/** where a dot has been lately, as dots that shrink; was: [when, x, y], the oldest first. @param {CanvasRenderingContext2D} g @param {number[][]} was @param {(v: number) => number} X @param {(v: number) => number} Y @param {{ now: number, lately: number, ink: string, u: number }} how */
function tail(g, was, X, Y, { now, lately, ink, u }) {
  g.fillStyle = ink; let [lx, ly] = [-1e3, -1e3];
  for (let k = was.length - 1; k >= 0; k--) {
    const x = X(was[k][1]), y = Y(was[k][2]), f = clamp(1 - (now - was[k][0]) / lately);
    if (hypot(x - lx, y - ly) < 6 * u) continue;
    lx = x; ly = y; g.globalAlpha = .75 * f; g.beginPath(); g.arc(x, y, (1 + 4 * f) * u, 0, TAU); g.fill();
  }
  g.globalAlpha = 1;
}
/** the dot a finger holds, in its sound's color. @param {CanvasRenderingContext2D} g @param {number} x @param {number} y @param {string} ink @param {number} u */
export function knob(g, x, y, ink, u) { /** @type {[number, string][]} */ ([[13, "#07070d"], [11.6, pale], [9.6, "#07070d"], [8.6, ink], [2.6, "#07070d"]]).forEach(([r, c]) => { g.fillStyle = c; g.beginPath(); g.arc(x, y, r * u, 0, TAU); g.fill(); }); }
/** the bar that plays, small, its right end at x: 0 nothing, 1 soft, 2 a hit, 3 loud. @param {CanvasRenderingContext2D} g @param {{ x: number, y: number, bar: number[], here: number, ink: string, u: number }} o */
export function strip(g, { x, y, bar, here, ink, u }) {
  const inks = ["#353350", ink, ink, ink], high = [2, 5, 8, 10];
  bar.forEach((b, k) => { const on = k === here, h = on ? 11 : high[b]; g.fillStyle = on ? pale : inks[b]; g.fillRect(x - (16 - k) * 7.5 * u, y - h / 2 * u, 5 * u, h * u); });
}
/** Noodle's room round its picture: the corners, where the dot has been since this sound was opened (key), and the dot.
    @param {number} lately for how long its way is kept @returns {(g: CanvasRenderingContext2D, o: { f: { x: number, y: number, w: number, h: number }, X: (v: number) => number, Y: (v: number) => number, x: number, y: number, now: number, key: string, ink: string, u: number }) => void} */
export function holder(lately) {
  /** @type {number[][]} */ let was = []; let of = "";
  return (g, { f, X, Y, x, y, now, key, ink, u }) => {
    if (key !== of) { was = []; of = key; }
    const last = was.at(-1); if (!last || last[1] !== x || last[2] !== y) was.push([now, x, y]);
    while (was.length > 1 && now - was[0][0] > lately) was.shift();
    brackets(g, f.x + 8 * u, f.y + 3 * u, f.w - 16 * u, f.h - 22 * u, 11 * u); tail(g, was, X, Y, { now, lately, ink, u }); knob(g, X(x), Y(y), ink, u);
  };
}
/** how much of a room that is h high a picture takes, up and down: all of a low one; a high one has the bar and the switch at its top */
export const reach = (/** @type {number} */ h, /** @type {number} */ u) => (h < 200 * u ? .52 : .43);
