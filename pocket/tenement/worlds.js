/* SPDX-License-Identifier: MPL-2.0 */
/* COFFEE TABLE: each scene is a place, and its four dials are things in it (sketches/tenement/dials.h). The same eight as on the FM-1's screen
 * (sketches/tenement/world.h), with the room a phone has: the water rises, the thumb comes down, the door opens, and what plays lights and
 * shakes its own part of it.
 *   world(g, scene, p): p = { v: the four dials 0..1 as heard, lit: the six sounds' light 0..1 (kick, low, dust, voice, metal, air),
 *     step, now (ms), x, y, w, h: where, u: a pixel of the design, a: the scene's color, clear: how much of it nothing lies over (0..1) }
 *     looks: what the six sounds' other dials do (look.js), and weight: how thick every line is, by the mixer's WEIGHT
 *   whose(l) says whose the next things are: their color, how thick, how large, broken or not. whose(-1): nobody's
 *   bears(v, lit, now, ceil): what the sauna is drawn from, [floats, how many, its ink], and fine: the glass's points to a pixel of the page
 * The ninth, DEPARTURES, is a board (board.js).
 * GRIP says what a finger on the picture itself does: [dial across, its way, dial up, its way] */
export const GRIP = [[2, 1, 0, 1], [3, 1, 1, 1], [3, -1, 0, 1], [3, 1, 0, -1], [2, 1, 0, -1], [0, 1, 2, 1], [0, 1, 3, 1], [1, 1, 3, -1], [1, 1, 0, 1]];
const ALSO = [[60, 150, 190], [255, 70, 120], [255, 206, 120], [150, 110, 240], [110, 130, 150], [255, 90, 160], [255, 120, 80], [230, 150, 90]];
const TAU = 2 * Math.PI, sin = (t) => Math.sin(TAU * t), clamp = (v, a = 0, b = 1) => Math.min(b, Math.max(a, v)), mix = (a, b, w) => a + (b - a) * w;
const chance = (a, b) => { let h = Math.imul(a, 374761393) ^ Math.imul(b, 668265263) + 1013904223; h = Math.imul(h ^ h >>> 13, 1274126177); return ((h ^ h >>> 16) & 4095) / 4096; };
const hue_ = (c, a) => `rgba(${c[0]},${c[1]},${c[2]},${clamp(a).toFixed(3)})`;

const NONE = { thick: 1, size: 1, strong: 1, far: 1, round: 0, depth: 0, push: .5, dye: (c) => c, dash() {}, solid() {}, wave: () => 1 };
const sheet = typeof document === "undefined" ? null : document.createElement("canvas");
const FALL = [6, 3, 7, 6, 4, 4], lamps = Array.from({ length: 6 }, () => new Float32Array(16));   // SINE WALL's sixteen columns, a light for each sound in each
lamps.at = 0;
let inked = 0, inkedFor = 0;                                // the bears as they were drawn last, and when, and for how much room

export function world(g, scene, p) {
  const { v, lit, step, x: X, y: Y, w, h, u } = p, A = p.a, B = ALSO[scene], t = p.now / 1000, [kick, low, dust, voice, metal, air] = lit;
  let k_ = NONE; const whose = (l) => { k_ = p.looks?.[l] ?? NONE; }, heavy = p.weight ?? 1;
  const hue = (c, a) => hue_(k_.dye(c), a);
  const line = (c, a, wide, f, dashed) => { g.strokeStyle = hue(c, a * k_.strong); g.lineWidth = wide * u * k_.thick * heavy; g.beginPath(); f(); if (dashed) k_.dash(g, u); g.stroke(); if (dashed) k_.solid(g); };
  const fill = (c, a, x, y, ww, hh) => { g.fillStyle = hue(c, a); g.fillRect(x, y, ww, hh); };
  const round = (c, a, x, y, r) => { g.fillStyle = hue(c, a); g.beginPath(); g.arc(x, y, Math.max(0, r), 0, TAU); g.fill(); };
  const fall = (c0, a0, c1, a1, y0, y1) => { const q = g.createLinearGradient(0, y0, 0, y1); q.addColorStop(0, hue(c0, a0)); q.addColorStop(1, hue(c1, a1)); return q; };
  const glow = (c, a, x, y, r) => { const q = g.createRadialGradient(x, y, 0, x, y, Math.max(1, r)); q.addColorStop(0, hue(c, a)); q.addColorStop(1, hue(c, 0)); g.fillStyle = q; g.fillRect(x - r, y - r, 2 * r, 2 * r); };
  g.save(); g.beginPath(); g.rect(X, Y, w, h); g.clip(); g.translate(X, Y); g.lineCap = g.lineJoin = "round";
  [tide, wall, sauna, platter, bunker, heap, night, cellar][scene](p.clear ?? 1);
  g.restore();

  function tide(clear) {                                    // TIDE, DRIPS, PULL, FOG
    const sea = h * mix(.93, .1, v[0]) * clear, mx = w * .66, my = h * .24 * clear + 14 * u, r = 46 * u * (1 + .06 * air) * (p.looks?.[3].size ?? 1) * (p.looks?.[3].far ?? 1); whose(3);
    glow(A, .22 * (1 - .6 * v[3]) + .2 * voice, mx, my, r * 3.2);
    round(A, (1 - .72 * v[3]) * (.72 + .28 * voice), mx, my, r);
    whose(1); const lap = k_; g.fillStyle = fall([6, 10, 14], .92, B, .3 + .15 * low, sea, h); g.fillRect(0, sea, w, h - sea);
    for (let k = 0, y = sea; y < h; k++, y += (6 + .75 * k) * u) {
      const shift = 60 * u * v[2] * sin(.06 * k - t * .09), n = 11;
      for (let i = -1; i <= n; i++) {
        const a = sin(.13 * k + .19 * i + t * (.05 + .2 * v[2])), x = w * (i + .5 * (k & 1)) / n + shift + 40 * u * v[2] * kick * sin(.08 * k), len = (7 + 13 * (a + 1)) * u * lap.far * lap.wave(i / 4, k / 6), on = Math.abs(x + len / 2 - mx) < r * (.75 + .05 * k); whose(on ? 3 : 1);
        line(on ? A : B, .22 + .4 * a * a + .38 * (on ? voice : low), 1.6, () => { g.moveTo(x, y + 3 * u * a); g.lineTo(x + len, y + 3 * u * a); });
      }
    }
    whose(2);
    for (let i = 0; i < 1 + 13 * v[1]; i++) {
      const f = t * (.35 + .25 * chance(i, 3)) + chance(i, 1), k = Math.floor(f), a = f - k, x = w * (.05 + .9 * chance(i, k)), into = sea + (h - sea) * .5 * chance(i, k + 7);
      if (a < .55) line(A, .9, 1.8, () => { const y = into * (a / .55) ** 2; g.moveTo(x, y); g.lineTo(x, y + 13 * u); });
      else for (const q of [1, .6]) line(A, (1 - (a - .55) / .45) * q, 1.4, () => { const rr = 60 * u * k_.far * (a - .55) / .45 * q; g.ellipse(x, into, rr, rr * .28, 0, 0, TAU); }, true);
    }
    whose(5);
    for (let k = 0; k < 12 * v[3]; k++) { const y = h * clear * (.06 + .075 * k) + 6 * u * sin(t * .04 + k * .3); g.fillStyle = fall(A, 0, A, .1 + .07 * v[3], y, y + 20 * u); g.fillRect(0, y, w, 20 * u); line(A, .13 + .17 * v[3], 1.2, () => { for (let i = 0; i <= 12; i++) g[i ? "lineTo" : "moveTo"](w * i / 12, y + 20 * u + 5 * u * sin(.11 * i + .21 * k + t * .05)); }, true); }
  }
  function wall() {                                         // BARS, BEND, EDGE, GAP: SINE WALL's own screen, as in world.h (bars_of)
    const dt = clamp((p.now - lamps.at) / 1000, 0, .2), each = w / 16, mid = h / 2, col = step & 15; lamps.at = p.now;
    lamps.forEach((row, l) => { for (let i = 0; i < 16; i++) row[i] *= Math.exp(-FALL[l] * dt); row[col] = Math.max(row[col], lit[l]); });
    const hole = .46 * h * v[3] * v[3] * (.12 + .88 * kick), hard = .6 + 5 * v[2] * v[2], bent = clamp(2 * v[1] - 1), wide = each * (.92 - .42 * v[2]), row = Math.max(2, Math.round(3 * u));
    fill(A, .13 * kick, 0, 0, w, h);
    for (let i = 0; i < 16; i++) {
      const x = each * i, noise = lamps[5][i]; whose(5); fill(A, .07 + .13 * kick, x, 0, Math.max(1, .8 * u), h);
      if (noise > .03) {                                    // the noise: grains, a band a column
        g.fillStyle = hue(A, .35 + .65 * noise); g.beginPath(); const s = 2.2 * u;
        for (let k = Math.round(330 * clamp(noise)); k > 0; k--) { const y = h * (i + Math.random()) / 16; if (Math.abs(y - mid) > hole) g.rect(Math.random() * w, y, 2.4 * s, .8 * s); }
        g.fill();
      }
      whose(4); const on = k_.wave(i / 8) * clamp(Math.max(lamps[4][i], 1.2 * v[0] * Math.max(lamps[0][i], lamps[2][i], lamps[3][i])));
      if (on > .03) {
        if (on > .4) { const q = g.createLinearGradient(x - each, 0, x + 2 * each, 0); q.addColorStop(0, hue(A, 0)); q.addColorStop(.5, hue(A, .22 * on * (1 - .6 * v[2]))); q.addColorStop(1, hue(A, 0)); g.fillStyle = q; g.fillRect(x - each, 0, 3 * each, h); }
        for (let y = 0, k; y < h; y += row) {
          if (Math.abs(y - mid) < hole) continue;
          k = y / h * 200; const s = clamp(.5 + hard * .5 * sin(.043 * k) * sin(.0159 * k));
          fill(A, on * (s + (1 - s) * on * on), x + 1 + .9 * each * bent * sin(.011 * k + .4 * t), y, wide, row);
        }
      }
      whose(2); if (lamps[2][i] > .05) fill(A, .3 + lamps[2][i], x + .25 * each, .05 * h, .5 * each, 8 * u * k_.thick);
      whose(3); if (lamps[3][i] > .05) line(B, .2 + lamps[3][i], 1.6, () => { const y = h * (.14 + .011 * i); g.moveTo(0, y); g.lineTo(w, y); }, true);
      whose(0); if (lamps[0][i] > .2) fill(A, lamps[0][i], x, h - 18 * u * k_.far, each - 1, 10 * u * k_.far);
    }
    whose(1); for (const thick of [8, 1.8 + low]) line(B, thick > 5 ? .2 * low : .45 + .5 * low, thick, () => { for (let i = 0; i <= 90; i++) { const q = i / 90; g[i ? "lineTo" : "moveTo"](q * w, mid + h * (.05 + .3 * v[1]) * sin(q * (1 + bent + v[1]) + .05 * t)); } }, thick < 5);
  }
  function sauna(clear) {                                   // HEAT, SWEAT, PIPES, DOOR: SWEATBOX's bears (parts/k_bears.h by way of web.c)
    if (!p.bears) return;
    const k = Math.min(w / 240, h * clear / 130), rows = h * clear / k, top = clear < .99 ? Math.min(44, 236 - rows) : Math.min(44, 262 - rows), x0 = (w - 240 * k) / 2, s = sheet;   // the room is as wide as the glass; their heads are always in it, and with more height the pipes go on up
    if (s.width !== Math.round(w * p.fine) || s.height !== Math.round(h * p.fine)) { s.width = Math.round(w * p.fine); s.height = Math.round(h * p.fine); inked = 0; }
    if (Math.abs(p.now - inked) > 36 || clear !== inkedFor) { inked = p.now; inkedFor = clear; draw(s.getContext("2d"), k * p.fine, x0 * p.fine, -top * k * p.fine, Math.min(0, top)); }   // 25 times a second, as the FM-1 does
    g.drawImage(s, 0, 0, w, h);
  }
  function draw(q, k, x0, y0, ceil) {
    const [f, n, ink] = p.bears(v, lit, p.now, ceil); whose(0); const fat = k_.thick * heavy;
    q.setTransform(1, 0, 0, 1, 0, 0); q.fillStyle = "#060507"; q.fillRect(0, 0, q.canvas.width, q.canvas.height); q.setTransform(k, 0, 0, k, x0, y0);
    let open = "";
    const brush = (a, hot) => {                             // lines of one brightness are one shape: a third of the work
      const c = a < 0 ? "#060507" : hue(ink.map((e) => Math.round(e + (255 - e) * hot)), Math.round(a * 24) / 24);
      if (c !== open) { if (open) q.fill(); q.fillStyle = open = c; q.beginPath(); }
    };
    for (let i = 0; i < n;) {
      brush(f[i + 1], f[i + 2]);
      if (f[i] === 1) {
        const ax = f[i + 3], ay = f[i + 4], bx = f[i + 5], by = f[i + 6], l = Math.hypot(bx - ax, by - ay) || 1, dx = (bx - ax) / l, dy = (by - ay) / l, r0 = Math.max(.3, f[i + 7] * .56 * fat), r1 = Math.max(.3, f[i + 8] * .56 * fat), e = .3;
        q.moveTo(ax - dx * e - dy * r0, ay - dy * e + dx * r0); q.lineTo(bx + dx * e - dy * r1, by + dy * e + dx * r1); q.lineTo(bx + dx * e + dy * r1, by + dy * e - dx * r1); q.lineTo(ax - dx * e + dy * r0, ay - dy * e - dx * r0); q.closePath();
        i += 9;
      } else {
        const m = f[i + 3]; q.fill(); open = ""; brush(f[i + 1], f[i + 2]);
        for (let j = 0; j < m; j++) q[j ? "lineTo" : "moveTo"](f[i + 4 + 2 * j], f[i + 5 + 2 * j]);
        q.closePath(); q.fill("evenodd"); open = ""; i += 4 + 2 * m;
      }
    }
    if (open) q.fill();
  }
  function platter(clear) {                                 // THUMB, FLUFF, WARP, GROOVE
    const cx = w * .47, cy = h * .5 * mix(1, .92, 1 - clear), R = w * .56, turn = t * mix(.5, .1, v[0]), px = cx + R * mix(.98, .56, v[0]), py = cy - R * mix(.62, .1, v[0]) + 34 * u * v[2] * sin(turn), way = Math.atan2(py - cy, px - cx) / TAU;
    const at = (r, q) => { let near = Math.abs(((q - way) % 1 + 1.5) % 1 - .5); const a = r * (1 - (.05 + .3 * v[0]) * Math.exp(-70 * near * near) * (r / R)); return [cx + a * Math.cos(TAU * q), cy + a * .58 * Math.sin(TAU * q) + 52 * u * v[2] * (r / R) * sin(q + turn)]; };
    for (let k = 0; k < 20; k++) {
      whose(k > 15 ? 0 : k & 1 ? 1 : 3); const r = R * (1 - .043 * k), sung = k === (step & 15), slip = .06 * v[3] * (k & 1 ? 1 : -1);
      line(k > 15 ? B : A, .16 + .1 * (k % 4 === 0) + (sung ? .3 + .5 * voice : .2 * kick), sung && low > .2 ? 2.8 : 1.2, () => { for (let i = 0; i <= 72; i++) { const q = i / 72, [x, y] = at(r * (1 + slip * sin(5 * q + turn + .13 * k)), q); g[i ? "lineTo" : "moveTo"](x, y); } }, true);
    }
    whose(2);
    for (let i = 0; i < 190 * v[1]; i++) { const [x, y] = at(R * (.2 + .8 * chance(i, 2)), chance(i, 1) + turn), s = (1 + 1.6 * chance(i, 3) + 2.4 * dust) * u * k_.far; fill([235, 225, 215], .3 + .6 * dust, x, y, s * (1 + 2 * chance(i, 4)), s); }
    const [mx, my] = at(0, 0); whose(0); round(A, .9, mx, my, (5 + 9 * kick) * u * k_.far); round([8, 7, 12], 1, mx, my, 2.5 * u);
    const r = (26 + 24 * v[0]) * u, ex = px + 150 * u, ey = py - 120 * u;   // the thumb, from over your shoulder
    whose(-1); line([44, 14, 22], 1, 2.3 * r / u, () => { g.moveTo(px, py); g.lineTo(ex, ey); }); line(A, .4 + .3 * kick, 2.1 * r / u, () => { g.moveTo(px, py); g.lineTo(ex, ey); });
    line([20, 8, 14], .5, 1.5, () => { for (let k = 0; k < 4; k++) g.ellipse(px + 3 * u, py - 3 * u, r * (.2 + .2 * k), r * (.28 + .2 * k), .7, 0, TAU); }); glow(A, .3 * v[0] + .3 * kick, px, py, r * 2);
  }
  function bunker(clear) {                                  // WEIGHT, SLABS, HATCH, HALL
    const n = 2 + Math.round(14 * v[1]), end = mix(.36, .05, v[3]), cx = w * (.5 + .02 * sin(t * .05)), cy = h * mix(.5, .56, v[0]) * mix(1, .55, 1 - clear), press = mix(1, .3, v[0]) * (1 - .1 * kick);
    const box = (r) => [cx - .56 * w * r, cy - .56 * h * r * press, cx + .56 * w * r, cy + .62 * h * r], [ax, ay, bx, by] = box(end);
    whose(3); glow(A, .1 + .5 * v[2] + .2 * voice, cx, cy, w * (.2 + .4 * v[2]));
    fill(A, .1, ax, ay, bx - ax, by - ay); const half = (bx - ax) / 2 * (.04 + .96 * v[2]); fill([255, 236, 200], (.35 + .6 * v[2]) * (.75 + .25 * voice), cx - half, ay, 2 * half, by - ay);
    for (let k = n - 1; k >= 0; k--) {
      whose(k & 1 ? 1 : 4); const a = k / n, r = end + (1 - end) * (1 - a) ** 2, [x0, y0, x1, y1] = box(r), hit = k === (step >> 1) % n ? metal : 0, shade = (.85 - .6 * a + .3 * hit) * (.62 + .38 * kick), c = k & 1 ? B : A, side = (3 + 26 * r) * u * k_.far, beam = (3 + 34 * r) * u * k_.far * (1 + 1.3 * v[0]);
      g.fillStyle = "#0a090c"; g.fillRect(x0, y0, x1 - x0, beam); g.fillRect(x0, y0, side, y1 - y0); g.fillRect(x1 - side, y0, side, y1 - y0);
      fill(c, .5 * shade, x0, y0, side, y1 - y0); fill(c, .62 * shade, x1 - side, y0, side, y1 - y0); fill(c, .8 * shade, x0, y0, x1 - x0, beam);
      line(c, shade, 1.2, () => { g.moveTo(x0 + side, y1); g.lineTo(x0 + side, y0 + beam); g.lineTo(x1 - side, y0 + beam); g.lineTo(x1 - side, y1); }, true);
      if (v[2] > .03) fill([255, 236, 200], .3 * v[2] * (1 - a), x0 + side, y1 - 3 * u * r, x1 - x0 - 2 * side, 3 * u * r + 1);
    }
    whose(2); if (v[0] > .3) for (let i = 0; i < 40 * (v[0] - .3); i++) { const f = t * (.2 + .3 * chance(i, 1)) + chance(i, 2), k = Math.floor(f), a = f - k; fill(A, .5 * (1 - a), w * chance(i, k), h * a * .9, 2 * u, 2 * u); }   // it comes off the ceiling
  }
  function heap(clear) {                                    // LIMP, BLOCKS, RUBBER, SULK
    const foot = h * mix(.9, .97, clear) * clear, n = 2 + Math.round(19 * v[1]), rows = [6, 5, 4, 3, 2, 1], size = Math.min(w / 7.2, foot / 5.4), limp = step & 4 ? 1 : -1;
    line(A, .25, 1.4, () => { g.moveTo(0, foot); g.lineTo(w, foot); });
    let k = 0;
    for (let row = 0; row < 6 && k < n; row++) for (let col = 0; col < rows[row] && k < n; col++, k++) {
      const many = n < 6 ? n : rows[row], s = [1, 3, 2, 4, 5][(col + 2 * row) % 5], hit = lit[s]; whose(s); const tall = size * .9 * k_.size * mix(.9, 1.1, k_.long ?? .5) * (1 + (.08 + 1.1 * v[2]) * hit) * (1 - .35 * v[3]), broad = size * .96 * k_.size * (1 - .3 * v[2] * hit + .2 * v[3]);
      const lean = (v[0] * (.4 + .6 * kick) * limp * (row % 2 ? 1 : .7) + .15 * v[3]) * size * .3 * (row + 1), before = lean * row / (row + 1), x = w / 2 + (col - (many - 1) / 2) * size * 1.12, y = foot - row * size * .93 * (1 - .35 * v[3]), sag = v[3] * tall * .3, c = (k * 7) % 3 ? A : B, bright = (.2 + .7 * hit) * (1 - .4 * v[3]);
      g.beginPath(); g.moveTo(x - broad / 2 + before, y); g.lineTo(x + broad / 2 + before, y); g.quadraticCurveTo(x + broad * (.5 + .16 * v[3] + .2 * v[2] * hit) + before, y - tall / 2, x + broad / 2 + lean, y - tall); g.quadraticCurveTo(x + lean, y - tall + sag, x - broad / 2 + lean, y - tall); g.quadraticCurveTo(x - broad * (.5 + .16 * v[3] + .2 * v[2] * hit) + before, y - tall / 2, x - broad / 2 + before, y); g.closePath();
      g.fillStyle = "#0b0a0d"; g.fill(); g.fillStyle = hue(c, bright); g.fill(); g.strokeStyle = hue(c, .6 + .4 * hit); g.lineWidth = 1.6 * u * k_.thick * heavy; k_.dash(g, u); g.stroke(); k_.solid(g); whose(-1);
      const ey = y - tall * .62, ex = x + mix(before, lean, .62);     // they look at you
      for (const d of [-1, 1]) line([244, 239, 228], .75 - .3 * v[3] + .25 * hit, 2.2, () => { const q = ex + d * broad * .17, open = (1 - v[3]) * 3.4 * u * (1 + hit); g.moveTo(q - (v[3] > .5 ? 3 * u : 0), ey - open); g.lineTo(q + (v[3] > .5 ? 3 * u : 0), ey + open); });
    }
    whose(5); for (let i = 0; i < 46 * v[3]; i++) { const f = t * (.8 + .5 * chance(i, 3)) + chance(i, 2), y = foot * (f - Math.floor(f)), x = w * chance(i, 1); line(B, .4, 1.2, () => { g.moveTo(x, y); g.lineTo(x - 2 * u, y + 13 * u); }); }
  }
  function night(clear) {                                   // SWARM, DUSK, SKIN, AWAY
    const near = mix(1, .3, v[3]), land = h * clear * mix(.62, .76, v[3]), red = 1 - v[1];
    g.fillStyle = fall(A, .12 * red, B, .62 * red, 0, land); g.fillRect(0, 0, w, land);
    whose(5); for (let i = 0; i < 70; i++) if (chance(i, 8) < v[1]) fill(A, .3 + .6 * chance(i, Math.floor(t * 2 + chance(i, 9))), w * chance(i, 1), land * chance(i, 2), (1 + chance(i, 3)) * u, (1 + chance(i, 3)) * u);
    whose(1); g.fillStyle = "#0a090f"; g.beginPath(); g.moveTo(0, h); for (let i = 0; i <= 40; i++) g.lineTo(w * i / 40, land - 90 * u * near * (.15 + .85 * chance(i >> 1, 5)) * (i % 2 ? 1 : .55)); g.lineTo(w, h); g.fill(); line(A, .3, 1, () => { g.moveTo(0, land); g.lineTo(w, land); });
    const sx = w * .4, sy = land + (h * clear - land) * .5 + (1 - clear) * 40 * u;
    whose(3); for (let k = 7; k >= 0; k--) line(k & 1 ? B : A, .22 + .3 * v[2] + .48 * voice * (1 - k / 9), 1.6, () => { for (let i = 0; i <= 48; i++) { const q = i / 48, r = w * .46 * near * (k + 1) / 8; g[i ? "lineTo" : "moveTo"](sx + r * Math.cos(TAU * q), sy + .3 * r * Math.sin(TAU * q) + (2 + 15 * v[2]) * u * (.2 + voice) * sin(.24 * k - t * 1.7 + .1 * v[2] * sin(3 * q)) * near); } }, true);
    whose(0); const mx = w * .7, my = land * .42, r = (30 * u * near + 5 * u) * k_.size * k_.far; glow(B, .35 + .4 * kick, mx, my, r * 4.5); round(B, .95, mx, my, r * (1 + .1 * kick));
    whose(2);
    for (let i = 0; i < 2 + 210 * v[0]; i++) {
      const s = .1 + .35 * chance(i, 3), q = h * .55 * near * (.12 + .6 * chance(i, 4)) * (1 + .5 * dust * chance(i, 6)), x = mx + 1.2 * q * sin(t * s + chance(i, 1)), y = my + .75 * q * sin(t * s * 1.37 + chance(i, 2)), z = (1.2 + 2.6 * near * (.3 + dust)) * u * k_.far;
      line(A, .5 + .5 * dust, 1.2, () => { const f = z * sin(t * 7 + chance(i, 5)); g.moveTo(x - z, y - f); g.lineTo(x, y); g.lineTo(x + z, y - f); });
    }
  }
  function cellar(clear) {                                  // STEAM, LEAK, DROP, BURY
    const cx = w / 2, cy = h * mix(.42, .53, clear) + 20 * u * v[3], n = 3 + Math.round(13 * v[2]), deep = .8 - .14 * v[2], ring_ = (k) => { const r = deep ** k * 1.08, q = .1 * v[2] * k * sin(t * .06), c = Math.cos(q), s = Math.sin(q); return [[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([a, b]) => [cx + r * (a * w / 2 * c - b * h / 2 * s), cy + r * (a * w / 2 * s + b * h / 2 * c)]); };
    whose(1); glow(B, .15 + .5 * low, cx, cy, w * (.12 + .25 * low));
    for (let k = 0; k < n; k++) {
      whose(k % 6); const a = .75 - .6 * k / n + .4 * (k === step % n ? kick : 0), o = ring_(k), i_ = ring_(k + 1);
      line(k & 1 ? B : A, a, 1.6, () => { o.forEach((q, i) => g[i ? "lineTo" : "moveTo"](...q)); g.closePath(); }, true);
      whose(4); if (k < 7) line(A, .4 * a + .35 * metal, 1, () => { for (let i = 0; i < 4; i++) for (let j = 0; j < 6; j++) { const f = j / 6, [p0, p1, q0, q1] = [o[i], o[(i + 1) & 3], i_[i], i_[(i + 1) & 3]]; g.moveTo(mix(p0[0], p1[0], f), mix(p0[1], p1[1], f)); g.lineTo(mix(q0[0], q1[0], f), mix(q0[1], q1[1], f)); } });
    }
    whose(3); for (let i = 0; i < 1 + 26 * v[1]; i++) { const f = t * (.4 + .3 * chance(i, 3)) + chance(i, 4), k = Math.floor(f), r = 1 - (f - k), x = cx + w * (chance(i, k) - .5) * r * r, y = cy - h * .5 * r * r; line(A, .5 + .5 * voice, .8 + 2.4 * r, () => { g.moveTo(x, y); g.lineTo(x, y + (3 + 22 * r) * u * k_.far); }); }
    whose(5); for (let i = 0; i < 34 * v[0]; i++) { const f = t * (.05 + .08 * chance(i, 7)) + chance(i, 8), k = Math.floor(f), a = f - k; glow(A, (.13 + .12 * air) * (1 - a) * Math.min(1, 6 * a), w * chance(i, k) + 30 * u * sin(a + chance(i, 9)), h * (1.05 - a), (22 + 80 * a) * u); }
    const down = h * clear * .62 * v[3] ** 1.3, beds = Math.round(3 + 11 * v[3]);   // the earth over it, cut through: its beds are lines too, sagging where the shaft is hollow, and the shaft shows through them
    whose(1); if (down > 6 * u) {
      const bed = (k, x) => { const q = k / beds, d = (x - cx) / w; return down * q ** .85 + (3 + 13 * q) * u * (sin(.9 * d + .37 * k) + .45 * sin(2.3 * d - .21 * k)) + down * .16 * q * q * Math.exp(-14 * d * d) * (1 + .5 * kick); };
      const trace = (k) => { for (let i = 0; i <= 48; i++) g[i ? "lineTo" : "moveTo"](w * i / 48, bed(k, w * i / 48)); };
      g.beginPath(); trace(beds); g.lineTo(w, 0); g.lineTo(0, 0); g.closePath(); g.fillStyle = fall([10, 8, 9], .92, [16, 11, 9], .5, 0, down); g.fill();
      for (let k = 1; k <= beds; k++) {
        const q = k / beds, last = k === beds; g.setLineDash([[], [14 * u, 7 * u], [], [2 * u, 7 * u]][last ? 0 : k & 3]);
        line(last || k % 4 === 2 ? B : A, last ? .8 + .2 * kick : .14 + .3 * q * q + .3 * low * (k % 4 === 2), last ? 1.8 : 1.1, () => trace(k)); g.setLineDash([]);
        if (k % 3 === 1) line(B, .16 + .3 * q, 1, () => { const n = Math.ceil(w / (15 * u)); for (let i = 0; i < n; i++) if (chance(i, k) < .7) { const x = w * (i + chance(k, i)) / n, y = bed(k, x), y0 = bed(k - 1, x), m = (y - y0) * (.35 + .4 * chance(i, k + 5)); g.moveTo(x, y - 2 * u); g.lineTo(x - m * .5, y - 2 * u - m); } });   // hatched, as a section is
        if (k % 3 === 2) line(A, .2 + .3 * q, 1, () => { const n = Math.ceil(w / (46 * u)); for (let i = 0; i < n; i++) { const x = w * (i + chance(k, i + 3)) / n, r = Math.max(0, Math.min(5 * u, .3 * (bed(k, x) - bed(k - 1, x)))) * (.6 + .6 * chance(i, k)), y = (bed(k, x) + bed(k - 1, x)) / 2; g.moveTo(x + 1.6 * r, y); g.ellipse(x, y, 1.6 * r, r, 0, 0, TAU); } });   // and its stones
      }
    }
  }
}
