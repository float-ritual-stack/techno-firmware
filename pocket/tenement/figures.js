/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT's six pictures, one for each sound (pocket/README.md). lf1m: "a different pattern per voice instead of the same squiggly blob".
 * Which of them it is says which sound; its eight values, that preset's, are its form, so a dial that is turned bends it; how loud it is now is
 * its light, and each hit runs through it in its own way.
 *   KICK   an eclipse: a disc, and rays that stand off it      LOW    a throat of wire, a wave going down it
 *   DUST   a cloth of triangles, tiles lighting as they fall    VOICE  a line wound round a ring, over and under
 *   METAL  a cage in a cage, its echoes flying off it           AIR    a field of dots, a wind over it
 * f: { v: the values, in the order tone, push, length, then the rest (0..1), lit, now (ms), n: hits so far, since (ms) the last one, rx, ry: half its
 * room, big: one alone or up close, look: its other dials (look.js), or none }. Everything is lines and squares in a few strokes each: six at once have to run on a phone */
const { sin, cos, min, max, abs, floor, PI } = Math, TAU = 2 * PI;
const clamp = (v, l = 0, h = 1) => min(h, max(l, v)), mix = (a, b, t) => a + t * (b - a);
const hash = (a, b = 0) => { let h = Math.imul(a + 1, 374761393) ^ Math.imul(b + 7, 668265263); h = Math.imul(h ^ h >>> 13, 1274126177); return ((h ^ h >>> 16) >>> 0) / 4294967296; };
let g;
const gcd = (a, b) => b ? gcd(b, a % b) : a, apart = (n, m) => { while (gcd(n, m) > 1) n++; return n; };
const path = (p, close) => { g.moveTo(p[0], p[1]); for (let k = 2; k < p.length; k += 2) g.lineTo(p[k], p[k + 1]); if (close) g.closePath(); };
const stroke = (a, w, dashed) => { g.globalAlpha = dim * clamp(a); g.lineWidth = w * k_.thick; if (dashed) k_.dash(g, u_); g.stroke(); if (dashed) k_.solid(g); };
const fill = (a) => { g.globalAlpha = dim * clamp(a); g.fill(); };
let dim = 1, k_, u_ = 1, other;                              // this one's look, a pixel of the design, its second color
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
  g.beginPath(); g.arc(0, 0, r * (.08 + .3 * c + (.82 - .3 * c) * hit), 0, TAU); fill(.25 + .75 * f.lit);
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
  g.beginPath(); out.forEach((t) => path(small(t, t.w ?? 1, 1), true)); stroke(.7 + .3 * f.lit, 1.2);
  const was = g.fillStyle; g.fillStyle = "#f4efe4"; g.beginPath(); lit.forEach((t) => path(t, true)); fill(.35 + .65 * hot); g.fillStyle = was;
}

function winding(f) {
  const [tone, push, length, a, b, c, d, e] = f.v, R = min(f.rx, f.ry), long = 3 + floor(4 * a), round = apart(9 + floor(20 * tone), long), n = min(1100, long * (f.big ? 130 : 90) + 8 * round), spin = f.now * .00016 + k_.round, hole = mix(.62, .34, push), fat = 1 - hole, lean = mix(.25, 1.1, b), run = f.since / 700, pts = [];
  const cl = cos(lean), sl = sin(lean), ct = cos(spin), st = sin(spin);
  for (let k = 0; k <= n; k++) {                            // a line that goes round the ring LONG times while it goes round its body ROUND times
    const t = k / n * TAU, u = long * t, w = round * t + spin * 6, body = fat * (.5 + .14 * sin(3 * u) * c), r = hole + fat * .5 + body * cos(w) * mix(.6, 1, length), x = r * cos(u), y = r * sin(u), z = body * sin(w) * mix(.65, 1.35, e), x1 = x * ct - y * st, y1 = x * st + y * ct;
    pts.push(R * x1, R * (y1 * cl - z * sl) * mix(.92, 1, d), y1 * sl + z * cl);
  }
  for (let q = 0; q < 3; q++) {
    g.beginPath(); let on = false;
    for (let k = 0; k < n; k++) { const z = pts[3 * k + 2]; if ((z < -.25 ? 0 : z < .25 ? 1 : 2) !== q) { on = false; continue; } if (!on) g.moveTo(pts[3 * k], pts[3 * k + 1]); on = true; g.lineTo(pts[3 * k + 3], pts[3 * k + 4]); }
    stroke([mix(.08, .5, d), mix(.35, .65, d), .8][q] + .3 * f.lit, .9 + .25 * q + .6 * f.lit * mix(.4, 1, e), true);
  }
  if (run < 1) {                                            // each hit runs along it
    const from = floor(n * hash(f.n, 5)), many = floor(n * .16), was = g.strokeStyle; g.beginPath();
    for (let k = 0; k < many; k++) { const i = (from + floor(run * n * .5) + k) % n; g.moveTo(pts[3 * i], pts[3 * i + 1]); g.lineTo(pts[3 * i + 3], pts[3 * i + 4]); }
    g.strokeStyle = "#f4efe4"; stroke(1 - run, 2); g.strokeStyle = was;
  }
}

function cage(f) {
  const [tone, push, length, a, b, c, d, e] = f.v, R = min(f.rx, f.ry), spin = f.now * .00012 + a * 2 + k_.round, sides = 3 + floor(3.99 * tone), top = mix(.75, 1, length), tilt = mix(.25, .75, b), echo = f.since / 900, wide = mix(.74, 1.02, e);
  const ringOf = (n, r, y, turn) => Array.from({ length: n }, (_, k) => { const t = turn + k * TAU / n; return [R * r * cos(t) * wide, R * (y + r * sin(t) * tilt * .5)]; });
  const solid = (n, r, h, turn) => {                         // two points and a belt
    const belt = ringOf(n, r, .12, turn), up = [0, -R * h], under = [0, R * h];
    g.beginPath(); belt.forEach((p, k) => g[k ? "lineTo" : "moveTo"](...p)); g.closePath(); belt.forEach((p) => { g.moveTo(...up); g.lineTo(...p); g.lineTo(...under); });
  };
  for (let k = 3; k > 0; k--) if (echo < 1) { const s = 1 + echo * k * mix(.06, .22, push); g.save(); g.translate(R * .05 * k * echo, R * .04 * k * echo); g.scale(s, s); solid(sides, .92, top * .94, spin); stroke((1 - echo) * .5 / k, 1); g.restore(); }
  solid(sides, .92, top * .94, spin); stroke(.75 + .35 * f.lit, 1.4 + f.lit, true);
  const own = g.strokeStyle; g.strokeStyle = g.fillStyle = other;
  g.beginPath(); for (let k = 1; k <= min(3, floor(4 * d)); k++) for (const way of [-1, 1]) { const y = way * k * .2 * top; ringOf(sides, .92 * (1 - k * .2), .12 + y, spin).forEach((p, i) => g[i ? "lineTo" : "moveTo"](...p)); g.closePath(); }   // the hands: more belts, up and down it
  stroke(.5 + .3 * f.lit, 1);
  const m = f.big ? 9 : 6; g.beginPath();                    // the hill inside, in slices
  for (let k = 0; k < m; k++) {
    const z = k / (m - 1), r = mix(.6, .06, z) * (1 + .15 * f.lit), y = mix(.34, -.42 * mix(.4, 1, push), z);
    for (let i = 0; i <= 28; i++) { const t = i / 28 * TAU, q = r * (1 + .4 * c * sin(sides * t + z * 6 * d + spin * 4) + .12 * e * sin(7 * t)), x = R * q * cos(t) * wide, w = R * (y + q * sin(t) * tilt * .5); g[i ? "lineTo" : "moveTo"](x, w); }
  }
  stroke(.45 + .55 * f.lit, 1.1, true);
  g.beginPath(); for (const p of ringOf(sides, .92, .12, spin)) { g.moveTo(p[0] + 3, p[1]); g.arc(p[0], p[1], 3, 0, TAU); } fill(.7 + .3 * f.lit); g.strokeStyle = g.fillStyle = own;
}

function wind(f) {
  const [tone, push, length, a, b, c, d, e] = f.v, step = (f.big ? 11 : 9) * f.u, across = floor(f.rx / step), down = floor(f.ry / step), t = f.now * .0006, hit = Math.exp(-f.since / mix(300, 1300, length)), kx = mix(.18, .8, tone), ky = mix(.1, .7, a), bent = mix(0, 1.6, b), far = f.since / 700;
  const three = [[], [], []], at = min(3, floor(4 * b));       // squares, diamonds, dots, bars
  const kind = (x, y, s) => { const h = s / 2; if (at === 0) g.rect(x, y, s, s); else if (at === 1) { g.moveTo(x + h, y - .15 * s); g.lineTo(x + 1.15 * s, y + h); g.lineTo(x + h, y + 1.15 * s); g.lineTo(x - .15 * s, y + h); g.closePath(); } else if (at === 2) { g.moveTo(x + s, y + h); g.arc(x + h, y + h, h, 0, TAU); } else g.rect(x - .3 * s, y + .3 * s, 1.6 * s, .4 * s); };
  for (let j = -down; j <= down; j++) for (let i = -across; i <= across; i++) {
    const w = sin(i * kx + t * 2 + bent * sin(j * ky + t)) * .5 + .5, h = sin(j * ky * 1.7 - t * 1.3 + i * .13 * (1 + 4 * c)) * .5 + .5, front = abs((i + across) / (2 * across) - far), v = mix(w, w * h, mix(.3, 1, d)) * mix(.45, 1, push) + .7 * hit * Math.exp(-front * front * 30) + .25 * f.lit - .2 * e * hash(i + 99, j + 99);
    const s = step * .86 * clamp(v * k_.wave((i + across) / (2 * across), (j + down) / (2 * down)), .1, 1) * mix(.8, 1.1, k_.push ?? .67); three[v < .35 ? 0 : v < .7 ? 1 : 2].push(i * step - s / 2, j * step - s / 2, s);
  }
  g.transform(1, 0, .5 * (e - .4), 1, 0, 0);
  three.forEach((l, q) => { g.beginPath(); for (let k = 0; k < l.length; k += 3) kind(l[k], l[k + 1], l[k + 2]); fill([.6, .8, 1][q] + .2 * f.lit); });
}

const DRAW = [eclipse, throat, cloth, winding, cage, wind];
/* the second color of each, that its own (the preset's) runs into: with it, no two of them look alike in a scene of one color */
const ELSE = [[255, 62, 110], [138, 98, 255], [255, 205, 112], [80, 226, 208], [190, 244, 92], [140, 184, 255]];

const mix3 = (a, b, w) => a.map((v, k) => mix(v, b[k], w));
export function figure(ctx, l, f, x, y, rgb, light) {
  const k = f.look ?? PLAIN; g = ctx; g.save(); g.translate(x, y); g.lineJoin = g.lineCap = "round";
  const up = (c) => { const b = 235 / max(120, ...c); return `rgb(${c.map((v) => floor(min(255, v * b)))})`; }, w = min(f.rx, f.ry * 1.4), ink = g.createLinearGradient(-w, -f.ry, w, f.ry);
  ink.addColorStop(.1, up(k.dye(rgb))); ink.addColorStop(.95, up(k.dye(mix3(rgb, ELSE[l], .8)))); g.strokeStyle = g.fillStyle = ink;
  other = up(k.dye(mix3(ELSE[l], rgb, .25))); k_ = k; u_ = f.u ?? 1; dim = light * k.strong; g.scale(k.size, k.size);
  DRAW[l](f);
  const gone = k.after(f.since);                             // what a hit leaves when it has an envelope: its outline, going outward as long as that takes
  if (gone) for (let q = 0; q < 3; q++) { const w = gone.f * 1.25 - q * .16; if (w <= 0) continue; thrown(g, l, 0, 0, min(f.rx, f.ry) * (.72 + .5 * w)); stroke(.6 * gone.a / (1 + q), gone.wide); }
  g.restore(); g.globalAlpha = 1;
}

/* what a hit throws outward when there is nothing but the picture: each its own outline */
const SIDES = [48, 40, 4, 48, 3, 6];
export function thrown(ctx, l, x, y, r) {
  ctx.beginPath();
  for (let k = 0; k <= SIDES[l]; k++) { const t = k / SIDES[l] * TAU - PI / 2 + (l === 2 ? PI / 4 : 0), q = l === 3 ? r * (1 + .08 * sin(6 * t)) : r; ctx[k ? "lineTo" : "moveTo"](x + q * cos(t) * (l === 1 ? .8 : 1), y + q * sin(t)); }
}
