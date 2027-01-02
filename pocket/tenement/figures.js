/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT's six pictures, one for each sound (pocket/README.md). lf1m: "a different pattern per voice instead of the same squiggly blob".
 * Which of them it is says which sound; its eight values, that preset's, are its form, so a dial that is turned bends it; how loud it is now is
 * its light, and each hit runs through it in its own way.
 *   KICK   an eclipse: a disc, and rays that stand off it      LOW    a throat of wire, a wave going down it
 *   DUST   a cloth of triangles, tiles lighting as they fall    VOICE  a head of seeds, small open rings, a ripple through them
 *   METAL  a hollow ball of wire, the blow going round it      AIR    a field of dots, a wind over it
 * f: { v: the values, in the order tone, push, length, then the rest (0..1), lit, now (ms), n: hits so far, since (ms) the last one, rx, ry: half its
 * room, big: one alone or up close, look: its other dials (look.js), or none }. Everything is lines and squares in a few strokes each: six at once have to run on a phone */
const { sin, cos, min, max, abs, floor, PI } = Math, TAU = 2 * PI;
const clamp = (v, l = 0, h = 1) => min(h, max(l, v)), mix = (a, b, t) => a + t * (b - a);
const hash = (a, b = 0) => { let h = Math.imul(a + 1, 374761393) ^ Math.imul(b + 7, 668265263); h = Math.imul(h ^ h >>> 13, 1274126177); return ((h ^ h >>> 16) >>> 0) / 4294967296; };
let g;
const path = (p, close) => { g.moveTo(p[0], p[1]); for (let k = 2; k < p.length; k += 2) g.lineTo(p[k], p[k + 1]); if (close) g.closePath(); };
const stroke = (a, w, dashed) => {                           // never under a pixel on the glass, and no thicker on a big page than on a phone (that made them all chunky); a dashed one has its whole line faintly under it, so the form stays
  g.globalAlpha = dim * clamp(a); g.lineWidth = max(1.1 / k_.size, w * (wired ? k_.thick ** .3 : k_.thick));
  if (dashed && k_.depth >= .02) { g.globalAlpha *= .4; g.stroke(); g.globalAlpha = dim * clamp(a); k_.dash(g, u_); }
  g.stroke(); if (dashed) k_.solid(g);
};
const fill = (a) => { g.globalAlpha = dim * clamp(a); g.fill(); };
let dim = 1, k_, u_ = 1, other, wired = false;               // this one's look, a pixel of the design, its second color, and whether it is VECTOR's (thin, whatever PUSH says)
const PLAIN = { thick: 1, size: 1, strong: 1, round: 0, depth: 0, dye: (c) => c, dash() {}, solid() {}, wave: () => 1, after: () => null };

function eclipse(f) {
  const [tone, push, length, a, b, c, d, e] = f.v, R = min(f.rx, f.ry), r = R * mix(.3, .52, length) * (1 + .1 * f.lit), n = f.big ? 240 : 132, spin = f.now * .00005 + k_.round, slant = .5 * (b - .5), own = g.fillStyle, m = 2 + floor(5 * a), q = 3 + floor(9 * tone), hit = Math.exp(-f.since / 260);
  for (let part = 0; part < 3; part++) {                    // the rays, the long ones faintest
    g.beginPath();
    for (let k = part; k < n; k += 3) {
      const t = k / n * TAU, w = .5 + .28 * sin(m * t + 5 * b + spin * 9) + .22 * sin(q * t - spin * 21 + 4 * c), h = (.12 + .95 * push + .5 * hit) * w * w * (.45 + .9 * hash(k, floor(f.n)) * mix(.5, 1, d)) * k_.wave(6 * t / TAU) + .03, z = min(R, r * 1.05 + R * .5 * h), x = cos(t + spin), y = sin(t + spin), on = t + spin + slant * (z / r - 1);
      g.moveTo(x * r * 1.05, y * r * 1.05); g.lineTo(cos(on) * z, sin(on) * z);
    }
    stroke(.5 + .2 * part + .4 * f.lit, f.big ? 1.3 : 1.1);
  }
  g.save(); g.rotate(spin); g.beginPath(); g.arc(0, 0, r, 0, TAU); stroke(.75 + .3 * f.lit, 1.6 + 1.5 * f.lit, true); g.restore();
  g.fillStyle = g.strokeStyle = other;
  g.beginPath(); g.arc(0, 0, r * (.16 + .3 * c + (.74 - .3 * c) * hit), 0, TAU); fill(.5 + .5 * f.lit);
  g.rotate(-spin); g.beginPath(); g.arc(0, 0, R, 0, TAU); g.setLineDash([1, R * TAU / (24 + floor(48 * e)) - 1]); g.globalAlpha = dim * .6; g.lineWidth = mix(2, 6, d); g.stroke(); g.setLineDash([]); g.rotate(spin); g.fillStyle = g.strokeStyle = own;
}

function throat(f) {
  const [tone, push, length, a, b, c, d, e] = f.v, B = min(f.rx, f.ry * 1.25) * .84, H = min(f.ry * .8, f.ry - .3 * B), rows = f.big ? 17 : 12, cols = (f.big ? 20 : 13) + floor(e * (f.big ? 16 : 10)), spin = f.now * .00022 + k_.round, tilt = mix(.08, .62, a), roll = .7 * (b - .5), cr = cos(roll), sr = sin(roll), wave = f.since / 520, grid = [];
  for (let j = 0; j <= rows; j++) {
    const y = j / rows * 2 - 1, waist = mix(.62, .12, push), open = waist + (1 - waist) * Math.pow(abs(y - mix(-.35, .35, tone)), mix(1.2, 2.6, length)) * (y < 0 ? mix(.6, 1, a) : mix(.6, 1, b)), row = [];
    const w = abs(y + 1 - wave * 2.2), swell = 1 + .32 * Math.exp(-w * w * 14) * clamp(1.4 - wave);
    for (let i = 0; i <= cols; i++) {
      const t = i / cols * TAU + spin + y * mix(-.9, .9, c), r = min(1, open * swell) * (1 + .1 * d * sin(3 * t - spin * 5)), z = sin(t) * r;
      const px = B * (cos(t) * r + .07 * sin(y * 3 + spin * 4) * d), py = H * (1.18 - .6 * tilt) * y + z * B * tilt; row.push(px * cr - py * sr, px * sr + py * cr, z);
    }
    grid.push(row);
  }
  for (const front of [0, 1]) {                              // the hoops are whole lines, so what breaks them can run along them; the ribs hold them
    g.beginPath();
    for (const p of grid) { let on = false; for (let i = 0; i < cols; i++) { const k = 3 * i; if ((p[k + 2] + p[k + 5] > 0) !== !!front) { on = false; continue; } if (!on) g.moveTo(p[k], p[k + 1]); on = true; g.lineTo(p[k + 3], p[k + 4]); } }
    stroke(front ? .8 + .4 * f.lit : mix(.08, .6, c) + .3 * f.lit, front ? 1.2 + .8 * f.lit : .9, true);
    g.beginPath();
    for (let j = 0; j < rows; j++) for (let i = 0; i < cols; i++) { const p = grid[j], q = grid[j + 1], k = 3 * i; if ((p[k + 2] + p[k + 5] > 0) === !!front) { g.moveTo(p[k], p[k + 1]); g.lineTo(q[k], q[k + 1]); } }
    stroke((front ? .8 + .4 * f.lit : mix(.08, .6, c) + .3 * f.lit) * (1 - .5 * k_.depth), front ? 1.2 + .8 * f.lit : .9);
  }
}

const small = (t, w, k) => { const s = w * k; if (s > .99) return t; const x = (t[0] + t[2] + t[4]) / 3, y = (t[1] + t[3] + t[5]) / 3; return t.map((v, i) => i & 1 ? y + (v - y) * s : x + (v - x) * s); };
function cloth(f) {
  const [tone, push, length, a, b, c, d, e] = f.v, down = (f.big ? 4 : 3) + Math.round(4 * d), s = 2 * f.ry / down, across = max(3, floor(2 * f.rx / s)), x0 = -across * s / 2, m = s * mix(.04, .2, length), seed = 7, way = min(4, floor(5 * b)), style = min(2, floor(3 * a)), hot = Math.exp(-f.since / 240), out = [], lit = [], full = [];
  const period = 2 + floor(3 * c), slope = floor(4 * d);
  for (let j = 0; j < down; j++) for (let i = 0; i < across; i++) {
    const x = x0 + (i + (j % 2 ? .5 : -.5) * (d - .5) * .9) * s + m / 2, y = -f.ry + j * s + m / 2, z = s - m, p = mix(((i + slope * j) % period + (j % 2) * 2), 4 * hash(seed + i % (2 * period), j % 4), e > .5 ? 1 : 0) & 3;
    const c4 = [x, y, x + z, y, x + z, y + z, x, y + z], t = [0, 1, 2].map((k) => (p + k & 3) * 2), tri = t.flatMap((k) => [c4[k], c4[k + 1]]);
    if (hash(i * 31 + j, f.n) < hot * .5 && f.n) lit.push(tri); else {
      const q = (i + .5) / across, side = way === 1 ? q : way === 2 ? 1 - q : way === 3 ? 2 * min(q, 1 - q) : way === 4 ? 2 * abs(q - .5) : 0, some = hash(i + 97 * j, seed);   // where it fills from: anywhere, left, right, both sides, the middle
      (mix(some, .12 + .8 * side + .16 * (some - .5), way ? .85 : 0) < mix(.12, .85, push) ? full : out).push(tri);
      if (k_.depth) (tri.w = k_.wave(i / across, j / down));
    }
  }
  g.beginPath(); full.forEach((t) => path(small(t, t.w ?? 1, style === 2 ? .62 : 1), true)); if (style === 1) { g.save(); g.clip(); g.beginPath(); const gap = mix(6.5, 3.8, tone) * u_, run = f.now * .004 % gap; for (let q = -f.rx - 2 * f.ry; q < f.rx; q += gap) { g.moveTo(q + run, f.ry); g.lineTo(q + run + 2 * f.ry, -f.ry); } stroke(.8 + .2 * f.lit, 1.7); g.restore(); } else fill(mix(.4, .62, tone) + .3 * f.lit);
  g.beginPath(); out.forEach((t) => path(small(t, t.w ?? 1, 1), true)); stroke(.85 + .15 * f.lit, 1.3);
  const was = g.fillStyle; g.fillStyle = "#f4efe4"; g.beginPath(); lit.forEach((t) => path(t, true)); fill(.35 + .65 * hot); g.fillStyle = was;
}

let rung = 0, rungAt = 0;                                   // how much of the band still rings, eased
function seeds(f) {                                         // lf1m's METATRON 13-NODE LATTICE: rings at the golden angle, none of them quite shut
  const [tone, push, length, a, b, c, d, e] = f.v, ry = f.ry * .96, rx = min(f.rx * .96, ry * 1.4), n = floor(clamp((Math.sqrt(rx * ry) * 1.6 / (12.5 * (f.u ?? 1))) ** 2, 58, 134)), many = n, turn = 2.39996323 + .018 * (a - .4), spin = f.now * .00003 + k_.round, bunch = mix(.4, .66, d), step = Math.sqrt(rx * ry) * 1.6 / Math.sqrt(n), pen = min(1, step / 12) / k_.thick;
  const shut = mix(.42, .9, length), face = TAU * .75 * b + f.now * .00022, twist = TAU * mix(.1, 1.3, c), front = f.since / 900, near = [[], [], []], arms = [], hot = [], band = Array.from({ length: 8 }, () => []), at = mix(.16, .9, tone), lift = push * push * (3 - 2 * push);
  if (f.now !== rungAt) { rung += (Math.exp(-f.since / (250 + 1500 * push)) - rung) * clamp((f.now - rungAt) / 110); rungAt = f.now; }
  for (let k = 1; k <= many; k++) {
    const q = k / n, r = q ** bunch, t = k * turn + spin, w = front < 1.3 ? r - front * 1.15 : 9, run = Math.exp(-w * w * 110) * clamp(1.3 - front), one = k_.wave(r * 2), off = (r - at) / .13, up = lift * Math.exp(-off * off) * (.65 + .35 * rung);
    const x = rx * .93 * r * cos(t), y = ry * .93 * r * sin(t), z = step * .37 * mix(.7, 1, r) * (1 + .5 * up) * (.35 + .65 * one) * (1 + .5 * run) , open = TAU * clamp(shut + .5 * run + .1 * f.lit + up * (1 - shut), 0, 1) / 2, way = face + twist * r;
    (run > .4 ? hot : k % 21 % 3 === 0 ? arms : near[min(2, floor(3 * r))]).push(x, y, z, way - open, way + open);
    if (up > .06) band[min(7, floor(8 * up))].push(x, y, z, way - open, way + open);
  }
  const rings = (l, s = 1) => { g.beginPath(); for (let k = 0; k < l.length; k += 5) { g.moveTo(l[k] + s * l[k + 2] * cos(l[k + 3]), l[k + 1] + s * l[k + 2] * sin(l[k + 3])); g.arc(l[k], l[k + 1], s * l[k + 2], l[k + 3], l[k + 4]); } };
  near.forEach((l, k) => { rings(l); stroke(.7 + .12 * k + .2 * f.lit, (1.6 + .2 * k) * pen); });
  const was = g.strokeStyle; g.strokeStyle = other; rings(arms, mix(1, 1.25, e)); stroke(mix(.75, 1, e), mix(1.6, 2.2, e) * pen);   // every third arm of the twenty-one, as there
  g.strokeStyle = was; band.forEach((l, k) => { if (l.length) { rings(l); stroke((k + 1) / 8, (1.6 + 1.3 * (k + 1) / 8) * pen); } });   // push (a filter's RESO): the rings where TONE is stand out and go on ringing; the others stay as they are
  g.strokeStyle = "#f4efe4"; rings(hot); stroke(.55 + .35 * clamp(1.3 - front), 1.6 * pen); g.strokeStyle = was;   // each hit goes outward, shutting them as it passes
}

/* a ball of triangles, each side of the twenty cut in n: { at: its corners, on the unit ball, side: pairs of them, face: threes } */
const balls = [];
const ballOf = (n) => balls[n] ??= (() => {
  const G = (1 + Math.sqrt(5)) / 2, top = [[-1, G, 0], [1, G, 0], [-1, -G, 0], [1, -G, 0], [0, -1, G], [0, 1, G], [0, -1, -G], [0, 1, -G], [G, 0, -1], [G, 0, 1], [-G, 0, -1], [-G, 0, 1]], at = [], side = [], face = [], had = new Map(), drawn = new Set();
  const corner = (p) => { const z = Math.hypot(...p), q = p.map((v) => v / z), key = q.map((v) => Math.round(v * 1e4)).join(); if (!had.has(key)) { had.set(key, at.length); at.push(q); } return had.get(key); };
  const line = (a, b) => { const key = min(a, b) * 4096 + max(a, b); if (!drawn.has(key)) { drawn.add(key); side.push([a, b]); } };
  for (const t of ["0 11 5", "0 5 1", "0 1 7", "0 7 10", "0 10 11", "1 5 9", "5 11 4", "11 10 2", "10 7 6", "7 1 8", "3 9 4", "3 4 2", "3 2 6", "3 6 8", "3 8 9", "4 9 5", "2 4 11", "6 2 10", "8 6 7", "9 8 1"]) {
    const [A, B, C] = t.split(" ").map((k) => top[k]), p = (i, j) => corner(A.map((v, k) => (v * (n - i - j) + B[k] * i + C[k] * j) / n)), tri = (...q) => { face.push(q); q.forEach((v, k) => line(v, q[(k + 1) % 3])); };
    for (let i = 0; i < n; i++) for (let j = 0; i + j < n; j++) { tri(p(i, j), p(i + 1, j), p(i, j + 1)); if (i + j < n - 1) tri(p(i + 1, j), p(i + 1, j + 1), p(i, j + 1)); }
  }
  return { at, side, face };
})();
const RINGS = [[2, 1], [0, 2], [3, 1], [2, 2], [4, 1], [0, 3], [3, 2], [5, 1], [4, 2], [0, 4], [2, 3], [5, 2], [3, 3], [6, 1], [4, 3], [6, 2]];   // the ways a ball rings, so many bulges round it and so many down it: one for each THING
function ball(f) {                                          // lf1m: "maybe even just like a vectory-sphere": one hollow ball, struck; all that happens, happens to its own skin
  const [tone, push, length, a, b, c, d, e] = f.v, R = min(f.rx, f.ry) * .87, { at, side, face } = ballOf((f.big ? 4 : 3) + min(3, floor(4 * tone))), pen = 1 / k_.thick, far = f.since / 1000;
  const ring = Math.exp(-far / mix(.13, 1.5, length * length)), way = min(14, floor(15 * a)), part = 15 * a - way, [m0, n0] = RINGS[way], [m1, n1] = RINGS[way + 1], bulge = (.1 + .13 * c) * (.75 + .25 * sin(f.now * .0011)) + .15 * ring * cos(f.since * .013);
  const yaw = f.now * .00016 + k_.round, cy = cos(yaw), sy = sin(yaw), lean = mix(-.75, .75, b), cl = cos(lean), sl = sin(lean);
  const t = f.n * 2.4, ix = mix(.1, .8, e) * cos(t), iy = -.15 + mix(.1, .6, e) * sin(t), iz = Math.sqrt(max(.05, 1 - ix * ix - iy * iy)), dent = mix(.14, .5, d) * Math.exp(-far / mix(.1, .3, length)), go = far * 4.2;   // where the blow falls, how deep, and how far round its wave has come
  const X = [], Y = [], Z = [], hit = [];
  for (let k = 0; k < at.length; k++) {
    const [px, py, pz] = at[k], flat = Math.sqrt(1 - py * py), turn = Math.atan2(pz, px), x = px * cy - pz * sy, z0 = px * sy + pz * cy, y = py * cl - z0 * sl, z = py * sl + z0 * cl;
    const swell = (m, n) => (m ? flat * flat * cos(m * turn) : 1) * (n > 1 ? cos(n * Math.acos(py)) : 1), off = Math.acos(clamp(x * ix + y * iy + z * iz, -1, 1)), w = off - go, wave = Math.exp(-w * w * 14) * ring;
    const r = (1 + bulge * mix(swell(m0, n0), swell(m1, n1), part) - dent * Math.exp(-off * off * 5) + .16 * wave) * R * mix(.94, 1, k_.wave(turn / TAU + .5, off / PI));
    X.push(x * r); Y.push(y * r); Z.push(z); hit.push(wave);
  }
  if (far < 1.1) {                                          // its outline goes out from it, three times over, turning
    const out = new Array(28).fill(0); for (let k = 0; k < X.length; k++) { const q = floor((Math.atan2(Y[k], X[k]) / TAU + 1) * 28) % 28; out[q] = max(out[q], Math.hypot(X[k], Y[k])); }
    for (let q = 1; q < 4; q++) { const s = 1 + .13 * q * Math.sqrt(far), on = .1 * q * far; g.beginPath(); path(out.flatMap((r, k) => { const v = (k + .5) / 28 * TAU + on; return [cos(v) * r * s, sin(v) * r * s]; }), true); stroke((1.1 - far) * .75 / q, 1.1 * pen); }
  }
  const back = [], edge = [], front = [], hot = [];
  for (const [p, q] of side) { const z = Z[p] + Z[q]; (z < 0 ? back : hit[p] + hit[q] > .7 ? hot : z < .8 ? edge : front).push(p, q); }
  const lines = (l) => { g.beginPath(); for (let k = 0; k < l.length; k += 2) { g.moveTo(X[l[k]], Y[l[k]]); g.lineTo(X[l[k + 1]], Y[l[k + 1]]); } };
  lines(back); stroke(.16 + .16 * f.lit, pen);
  lines(edge); stroke(.72 + .25 * f.lit, 1.1 * pen, true); lines(front); stroke(.92 + .08 * f.lit, 1.25 * pen, true);
  const own = g.strokeStyle; g.strokeStyle = g.fillStyle = other;
  const loose = push * .42, up = 1.05 + .16 * push + .22 * push * f.lit; g.beginPath();                        // RATTLE: plates of it that have come loose and stand off it
  if (loose > .01) face.forEach((q, k) => { if (hash(k, 5) > loose || Z[q[0]] + Z[q[1]] + Z[q[2]] < .15) return; const s = up + .05 * push * sin(f.now * .009 + k); path(q.flatMap((v) => [X[v] * s, Y[v] * s]), true); });
  fill(.2 + .25 * f.lit); stroke(.95, 1.2 * pen);
  g.strokeStyle = "#f4efe4"; lines(hot); stroke(mix(.9, .45, clamp(far / .6)), 1.3 * pen); g.strokeStyle = g.fillStyle = own;            // the blow, going round it
}

function wind(f) {
  const [tone, push, length, a, b, c, d, e] = f.v, step = (f.big ? 11 : 9) * f.u, across = floor(f.rx / step), down = floor(f.ry / step), t = f.now * .0006, hit = Math.exp(-f.since / mix(300, 1300, length)), kx = mix(.18, .8, tone), ky = mix(.1, .7, a), bent = mix(0, 1.6, b), far = f.since / 700;
  const three = [[], [], []], at = min(3, floor(4 * b));       // squares, diamonds, dots, bars
  const kind = (x, y, s) => { const h = s / 2; if (at === 0) g.rect(x, y, s, s); else if (at === 1) { g.moveTo(x + h, y - .15 * s); g.lineTo(x + 1.15 * s, y + h); g.lineTo(x + h, y + 1.15 * s); g.lineTo(x - .15 * s, y + h); g.closePath(); } else if (at === 2) { g.moveTo(x + s, y + h); g.arc(x + h, y + h, h, 0, TAU); } else g.rect(x - .3 * s, y + .3 * s, 1.6 * s, .4 * s); };
  for (let j = -down; j <= down; j++) for (let i = -across; i <= across; i++) {
    const w = sin(i * kx + t * 2 + bent * sin(j * ky + t)) * .5 + .5, h = sin(j * ky * 1.7 - t * 1.3 + i * .13 * (1 + 4 * c)) * .5 + .5, front = abs((i + across) / (2 * across) - far), v = mix(w, w * h, mix(.3, 1, d)) * mix(.75, 1, push) + .7 * hit * Math.exp(-front * front * 30) + .25 * f.lit - .2 * e * hash(i + 99, j + 99);
    const s = step * .86 * clamp(v * k_.wave((i + across) / (2 * across), (j + down) / (2 * down)), .36, 1) * mix(.9, 1.1, k_.push ?? .67); three[v < .35 ? 0 : v < .7 ? 1 : 2].push(i * step - s / 2, j * step - s / 2, s);
  }
  g.transform(1, 0, .5 * (e - .4), 1, 0, 0);
  three.forEach((l, q) => { g.beginPath(); for (let k = 0; k < l.length; k += 3) kind(l[k], l[k + 1], l[k + 2]); fill([.75, .9, 1][q] + .2 * f.lit); });
}

const DRAW = [eclipse, throat, cloth, seeds, ball, wind];
/* the second color of each, that its own (the preset's) runs into: with it, no two of them look alike in a scene of one color */
const ELSE = [[255, 62, 110], [138, 98, 255], [255, 205, 112], [80, 226, 208], [190, 244, 92], [140, 184, 255]];

const mix3 = (a, b, w) => a.map((v, k) => mix(v, b[k], w));
/* art: another look's six, drawn with this one's pen (vector.js' ART), or none */
export function figure(ctx, l, f, x, y, rgb, light, art) {
  const k = f.look ?? PLAIN; g = ctx; g.save(); g.translate(x, y); g.lineJoin = g.lineCap = "round";
  const up = (c) => { const b = 235 / max(120, ...c); return `rgb(${c.map((v) => floor(min(255, v * b)))})`; }, w = min(f.rx, f.ry * 1.4), ink = g.createLinearGradient(-w, -f.ry, w, f.ry);
  ink.addColorStop(.1, up(k.dye(rgb))); ink.addColorStop(.95, up(k.dye(mix3(rgb, ELSE[l], .8)))); g.strokeStyle = g.fillStyle = ink;
  other = up(k.dye(mix3(ELSE[l], rgb, .25))); k_ = k; u_ = f.u ?? 1; dim = light * k.strong; g.scale(k.size, k.size);
  wired = !!art; if (art) { art.draw[l](f, { g, stroke, hash, ballOf, look: k }); g.strokeStyle = art.accent[l]; } else DRAW[l](f);
  const gone = k.after(f.since);                             // what a hit leaves when it has an envelope: its outline, going outward as long as that takes
  if (gone) for (let q = 0; q < 3; q++) { const w = gone.f * 1.25 - q * .16; if (w <= 0) continue; thrown(g, l, 0, 0, min(f.rx, f.ry) * (.72 + .5 * w)); stroke(.6 * gone.a / (1 + q), gone.wide); }
  g.restore(); g.globalAlpha = 1;
}

/* what a hit throws outward when there is nothing but the picture: each its own outline */
const SIDES = [48, 40, 4, 48, 28, 6];
export function thrown(ctx, l, x, y, r) {
  ctx.beginPath();
  for (let k = 0; k <= SIDES[l]; k++) { const t = k / SIDES[l] * TAU - PI / 2 + (l === 2 ? PI / 4 : 0), q = l === 3 ? r * (1 + .08 * sin(6 * t)) : r; ctx[k ? "lineTo" : "moveTo"](x + q * cos(t) * (l === 1 ? .8 : 1), y + q * sin(t)); }
}
