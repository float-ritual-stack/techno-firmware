/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT's six pictures, one for each sound (pocket/README.md). lf1m: "a different pattern per voice instead of the same squiggly blob".
 * Which of them it is says which sound; its eight values, that preset's, are its form, so a dial that is turned bends it; how loud it is now is
 * its light, and each hit runs through it in its own way.
 *   KICK   an eclipse: a disc, and rays that stand off it      LOW    a throat of wire, a wave going down it
 *   DUST   a cloth of triangles, tiles lighting as they fall    VOICE  a line wound round a ring, over and under
 *   METAL  a cage in a cage, its echoes flying off it           AIR    a field of dots, a wind over it
 * f: { v: the values, in the order tone, push, length, then the rest (0..1), lit, now (ms), n: hits so far, since (ms) the last one, rx, ry: half its
 * room, big: one alone or up close }. Everything is lines and squares in a few strokes each: six at once have to run on a phone */
const { sin, cos, min, max, abs, floor, PI } = Math, TAU = 2 * PI;
const clamp = (v, l = 0, h = 1) => min(h, max(l, v)), mix = (a, b, t) => a + t * (b - a);
const hash = (a, b = 0) => { let h = Math.imul(a + 1, 374761393) ^ Math.imul(b + 7, 668265263); h = Math.imul(h ^ h >>> 13, 1274126177); return ((h ^ h >>> 16) >>> 0) / 4294967296; };
let g;
const gcd = (a, b) => b ? gcd(b, a % b) : a, apart = (n, m) => { while (gcd(n, m) > 1) n++; return n; };
const path = (p, close) => { g.moveTo(p[0], p[1]); for (let k = 2; k < p.length; k += 2) g.lineTo(p[k], p[k + 1]); if (close) g.closePath(); };
const stroke = (a, w) => { g.globalAlpha = dim * clamp(a); g.lineWidth = w; g.stroke(); };
const fill = (a) => { g.globalAlpha = dim * clamp(a); g.fill(); };
let dim = 1;

function eclipse(f) {
  const [tone, push, length, a, b, c, d, e] = f.v, R = min(f.rx, f.ry), r = R * mix(.3, .52, length) * (1 + .1 * f.lit), n = f.big ? 240 : 132, spin = f.now * .00005, m = 2 + floor(5 * a), q = 3 + floor(9 * tone), hit = Math.exp(-f.since / 260);
  for (let part = 0; part < 3; part++) {                    // the rays, the long ones faintest
    g.beginPath();
    for (let k = part; k < n; k += 3) {
      const t = k / n * TAU, w = .5 + .28 * sin(m * t + 5 * b + spin * 9) + .22 * sin(q * t - spin * 21 + 4 * c), h = (.12 + .95 * push + .5 * hit) * w * w * (.45 + .9 * hash(k, floor(f.n)) * mix(.5, 1, d)) + .03, z = min(R, r * 1.05 + R * .5 * h), x = cos(t + spin), y = sin(t + spin);
      g.moveTo(x * r * 1.05, y * r * 1.05); g.lineTo(x * z, y * z);
    }
    stroke(.5 + .2 * part + .4 * f.lit, f.big ? 1.3 : 1.1);
  }
  g.beginPath(); g.arc(0, 0, r, 0, TAU); stroke(.75 + .3 * f.lit, 1.6 + 1.5 * f.lit);
  g.beginPath(); g.arc(0, 0, r * (.16 + .74 * hit), 0, TAU); fill(.25 + .75 * f.lit);
  g.beginPath(); g.arc(0, 0, R, 0, TAU); g.setLineDash([1, R * TAU / (24 + floor(48 * e)) - 1]); stroke(.6, 4); g.setLineDash([]);
}

function throat(f) {
  const [tone, push, length, a, b, c, d, e] = f.v, B = min(f.rx, f.ry * 1.25) * .84, H = min(f.ry * .8, f.ry - .3 * B), rows = f.big ? 17 : 12, cols = (f.big ? 20 : 13) + floor(e * (f.big ? 16 : 10)), spin = f.now * .00022, tilt = .3, wave = f.since / 520, grid = [];
  for (let j = 0; j <= rows; j++) {
    const y = j / rows * 2 - 1, waist = mix(.62, .12, push), open = waist + (1 - waist) * Math.pow(abs(y - mix(-.35, .35, tone)), mix(1.2, 2.6, length)) * (y < 0 ? mix(.6, 1, a) : mix(.6, 1, b)), row = [];
    const w = abs(y + 1 - wave * 2.2), swell = 1 + .32 * Math.exp(-w * w * 14) * clamp(1.4 - wave);
    for (let i = 0; i <= cols; i++) {
      const t = i / cols * TAU + spin + y * mix(-.9, .9, c), r = min(1, open * swell) * (1 + .1 * d * sin(3 * t - spin * 5)), z = sin(t) * r;
      row.push(B * (cos(t) * r + .07 * sin(y * 3 + spin * 4) * d), H * y + z * B * tilt, z);
    }
    grid.push(row);
  }
  for (const front of [0, 1]) {
    g.beginPath();
    for (let j = 0; j <= rows; j++) for (let i = 0; i < cols; i++) {
      const p = grid[j], k = 3 * i; if ((p[k + 2] + p[k + 5] > 0) !== !!front) continue;
      g.moveTo(p[k], p[k + 1]); g.lineTo(p[k + 3], p[k + 4]);
      if (j < rows) { const q = grid[j + 1]; g.moveTo(p[k], p[k + 1]); g.lineTo(q[k], q[k + 1]); }
    }
    stroke(front ? .8 + .4 * f.lit : .28 + .3 * f.lit, front ? 1.2 + .8 * f.lit : .9);
  }
}

function cloth(f) {
  const [tone, push, length, a, b, c, d, e] = f.v, down = f.big ? 6 : 5, s = 2 * f.ry / down, across = max(3, floor(2 * f.rx / s)), x0 = -across * s / 2, m = s * mix(.04, .2, length), seed = floor(1 + 60 * a) + 64 * floor(3 * b), hot = Math.exp(-f.since / 240), out = [], lit = [], full = [];
  const period = 2 + floor(3 * c), slope = floor(4 * d);
  for (let j = 0; j < down; j++) for (let i = 0; i < across; i++) {
    const x = x0 + (i + (j % 2 ? .5 : -.5) * (d - .5) * .9) * s + m / 2, y = -f.ry + j * s + m / 2, z = s - m, p = mix(((i + slope * j) % period + (j % 2) * 2), 4 * hash(seed + i % (2 * period), j % 4), e > .5 ? 1 : 0) & 3;
    const c4 = [x, y, x + z, y, x + z, y + z, x, y + z], t = [0, 1, 2].map((k) => (p + k & 3) * 2), tri = t.flatMap((k) => [c4[k], c4[k + 1]]);
    if (hash(i * 31 + j, f.n) < hot * .5 && f.n) lit.push(tri); else (hash(i + 97 * j, seed) < mix(.12, .85, push) ? full : out).push(tri);
  }
  g.beginPath(); full.forEach((t) => path(t, true)); fill(mix(.34, .62, tone) + .3 * f.lit);
  g.beginPath(); out.forEach((t) => path(t, true)); stroke(.7 + .3 * f.lit, 1.2);
  const was = g.fillStyle; g.fillStyle = "#f4efe4"; g.beginPath(); lit.forEach((t) => path(t, true)); fill(.35 + .65 * hot); g.fillStyle = was;
}

function winding(f) {
  const [tone, push, length, a, b, c, d, e] = f.v, R = min(f.rx, f.ry), long = 3 + floor(4 * a), round = apart(9 + floor(20 * tone), long), n = min(1100, long * (f.big ? 130 : 90) + 8 * round), spin = f.now * .00016, hole = mix(.62, .34, push), fat = 1 - hole, lean = mix(.25, 1.1, b), run = f.since / 700, pts = [];
  const cl = cos(lean), sl = sin(lean), ct = cos(spin), st = sin(spin);
  for (let k = 0; k <= n; k++) {                            // a line that goes round the ring LONG times while it goes round its body ROUND times
    const t = k / n * TAU, u = long * t, w = round * t + spin * 6, body = fat * (.5 + .14 * sin(3 * u) * c), r = hole + fat * .5 + body * cos(w) * mix(.6, 1, length), x = r * cos(u), y = r * sin(u), z = body * sin(w) * mix(.65, 1.35, e), x1 = x * ct - y * st, y1 = x * st + y * ct;
    pts.push(R * x1, R * (y1 * cl - z * sl) * mix(.92, 1, d), y1 * sl + z * cl);
  }
  for (let q = 0; q < 3; q++) {
    g.beginPath();
    for (let k = 0; k < n; k++) { const z = pts[3 * k + 2]; if ((z < -.25 ? 0 : z < .25 ? 1 : 2) !== q) continue; g.moveTo(pts[3 * k], pts[3 * k + 1]); g.lineTo(pts[3 * k + 3], pts[3 * k + 4]); }
    stroke([.26, .5, .8][q] + .3 * f.lit, .9 + .25 * q + .6 * f.lit * mix(.4, 1, e));
  }
  if (run < 1) {                                            // each hit runs along it
    const from = floor(n * hash(f.n, 5)), many = floor(n * .16), was = g.strokeStyle; g.beginPath();
    for (let k = 0; k < many; k++) { const i = (from + floor(run * n * .5) + k) % n; g.moveTo(pts[3 * i], pts[3 * i + 1]); g.lineTo(pts[3 * i + 3], pts[3 * i + 4]); }
    g.strokeStyle = "#f4efe4"; stroke(1 - run, 2); g.strokeStyle = was;
  }
}

function cage(f) {
  const [tone, push, length, a, b, c, d, e] = f.v, R = min(f.rx, f.ry), spin = f.now * .00012 + a * 2, sides = 3 + floor(3.99 * tone), top = mix(.75, 1, length), tilt = mix(.25, .75, b), echo = f.since / 900;
  const ringOf = (n, r, y, turn) => Array.from({ length: n }, (_, k) => { const t = turn + k * TAU / n; return [R * r * cos(t), R * (y + r * sin(t) * tilt * .5)]; });
  const solid = (n, r, h, turn) => {                         // two points and a belt
    const belt = ringOf(n, r, .12, turn), up = [0, -R * h], under = [0, R * h];
    g.beginPath(); belt.forEach((p, k) => { const q = belt[(k + 1) % n]; g.moveTo(...p); g.lineTo(...q); g.moveTo(...up); g.lineTo(...p); g.lineTo(...under); });
  };
  for (let k = 3; k > 0; k--) if (echo < 1) { const s = 1 + echo * k * mix(.06, .22, push); g.save(); g.translate(R * .05 * k * echo, R * .04 * k * echo); g.scale(s, s); solid(sides, .92, top * .94, spin); stroke((1 - echo) * .5 / k, 1); g.restore(); }
  solid(sides, .92, top * .94, spin); stroke(.75 + .35 * f.lit, 1.4 + f.lit);
  const m = f.big ? 9 : 6; g.beginPath();                    // the hill inside, in slices
  for (let k = 0; k < m; k++) {
    const z = k / (m - 1), r = mix(.6, .06, z) * (1 + .15 * f.lit), y = mix(.34, -.42 * mix(.4, 1, push), z);
    for (let i = 0; i <= 28; i++) { const t = i / 28 * TAU, q = r * (1 + .28 * c * sin(sides * t + z * 6 * d + spin * 4) + .12 * e * sin(7 * t)), x = R * q * cos(t), w = R * (y + q * sin(t) * tilt * .5); g[i ? "lineTo" : "moveTo"](x, w); }
  }
  stroke(.45 + .55 * f.lit, 1.1);
  g.beginPath(); for (const p of ringOf(sides, .92, .12, spin)) { g.moveTo(p[0] + 3, p[1]); g.arc(p[0], p[1], 3, 0, TAU); } fill(.7 + .3 * f.lit);
}

function wind(f) {
  const [tone, push, length, a, b, c, d, e] = f.v, step = (f.big ? 11 : 9) * f.u, across = floor(f.rx / step), down = floor(f.ry / step), t = f.now * .0006, hit = Math.exp(-f.since / mix(300, 1300, length)), kx = mix(.18, .8, tone), ky = mix(.1, .7, a), bent = mix(0, 1.6, b), far = f.since / 700;
  const three = [[], [], []];
  for (let j = -down; j <= down; j++) for (let i = -across; i <= across; i++) {
    const w = sin(i * kx + t * 2 + bent * sin(j * ky + t)) * .5 + .5, h = sin(j * ky * 1.7 - t * 1.3 + i * .13 * (1 + 4 * c)) * .5 + .5, front = abs((i + across) / (2 * across) - far), v = mix(w, w * h, mix(.3, 1, d)) * mix(.45, 1, push) + .7 * hit * Math.exp(-front * front * 30) + .25 * f.lit - .2 * e * hash(i + 99, j + 99);
    const s = step * .86 * clamp(v, .1, 1); three[v < .35 ? 0 : v < .7 ? 1 : 2].push(i * step - s / 2, j * step - s / 2, s);
  }
  three.forEach((l, q) => { g.beginPath(); for (let k = 0; k < l.length; k += 3) g.rect(l[k], l[k + 1], l[k + 2], l[k + 2]); fill([.6, .8, 1][q] + .2 * f.lit); });
}

const DRAW = [eclipse, throat, cloth, winding, cage, wind];
/* the second color of each, that its own (the preset's) runs into: with it, no two of them look alike in a scene of one color */
const ELSE = [[255, 62, 110], [138, 98, 255], [255, 205, 112], [80, 226, 208], [190, 244, 92], [140, 184, 255]];

export function figure(ctx, l, f, x, y, rgb, light) {
  g = ctx; dim = light; g.save(); g.translate(x, y); g.lineJoin = g.lineCap = "round";
  const up = (c) => { const k = 235 / max(120, ...c); return `rgb(${c.map((v) => floor(min(255, v * k)))})`; }, w = min(f.rx, f.ry * 1.4), ink = g.createLinearGradient(-w, -f.ry, w, f.ry);
  ink.addColorStop(.1, up(rgb)); ink.addColorStop(.95, up(ELSE[l].map((v, k) => mix(rgb[k], v, .8)))); g.strokeStyle = g.fillStyle = ink;
  DRAW[l](f); g.restore(); g.globalAlpha = 1;
}

/* what a hit throws outward when there is nothing but the picture: each its own outline */
const SIDES = [48, 40, 4, 48, 3, 6];
export function thrown(ctx, l, x, y, r) {
  ctx.beginPath();
  for (let k = 0; k <= SIDES[l]; k++) { const t = k / SIDES[l] * TAU - PI / 2 + (l === 2 ? PI / 4 : 0), q = l === 3 ? r * (1 + .08 * sin(6 * t)) : r; ctx[k ? "lineTo" : "moveTo"](x + q * cos(t) * (l === 1 ? .8 : 1), y + q * sin(t)); }
}
