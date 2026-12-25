/* Six hover textures from Textures (https://textures.dev), on the page's own canvas, with a square's dot where their pointer was.
 *
 *   Swell, Cells, Lift   https://textures.dev/s/swell /cells /lift      MIT
 *   Ripple, Rip, Cubo    https://textures.dev/s/ripple /rip /cubo       LicenseRef-Textures-Pro: Textures Pro, licensed to the installing
 *                                                                       account. Not covered by this repository's licences: do not copy on
 *
 * Their geometry, reach and springs are kept, number for number. What is ours: they come as React components, each some hundreds of
 * SVG nodes, and four at once beside a synthesizer is too much for a phone. Here each is a few paths on a canvas that is drawn anyway.
 *
 * make(name) gives { step(x, y, active, dt), paint(g, ink, field, x0, x1) }, in the originals' 732 x 516 units; x0..x1 is what can be seen */
const W = 732, H = 516, TAU = 2 * Math.PI;
const clamp = (v, lo, hi) => Math.min(hi, Math.max(lo, v)), smooth = (u) => u * u * (3 - 2 * u);

function swell() {                                          // dashes that thicken in a diamond, and push the others apart
  const COLS = 18, ROWS = 21, X0 = 16, DX = 39.18, DASH = 34, Y0 = 15.1, SPAN = 485, MIN = 3, MAX = 15, PITCH = (SPAN - MIN) / (ROWS - 1);
  const hs = Array.from({ length: COLS }, () => new Float32Array(ROWS).fill(MIN));
  return {
    step(x, y, active, dt) {
      const bc = (x - X0 - DASH / 2) / DX, br = (y - Y0 - MIN / 2) / PITCH, k = 1 - .65 ** (dt * 60);
      for (let c = 0; c < COLS; c++) for (let r = 0; r < ROWS; r++) {
        const h = clamp(MAX - 2.9 * Math.max(0, Math.abs(c - bc) - .5) - 2.3 * Math.abs(r - br), MIN, MAX);
        hs[c][r] += (MIN + (h - MIN) * active - hs[c][r]) * k;
      }
    },
    paint(g, ink, field, x0, x1) {
      g.beginPath();
      for (let c = 0; c < COLS; c++) {
        const x = X0 + c * DX;
        if (x + DASH < x0 || x > x1) continue;
        const gap = (SPAN - hs[c].reduce((a, b) => a + b, 0)) / (ROWS - 1);
        for (let r = 0, y = Y0; r < ROWS; r++) { g.rect(x, y, DASH, hs[c][r]); y += hs[c][r] + gap; }
      }
      g.fillStyle = ink; g.fill();
    },
  };
}

function ripple() {                                         // a lens opens in ruled lines, and swings after what moves it
  const PITCH = 8, Y0 = 6, LINES = 64, N = 37, STEP = W / (N - 1), AMP = 90, SY = 80, SX = 120, FAR = 14, SXF = 420, SYF = 210, w0 = TAU / .18, w1 = TAU / .5;
  let cx = W / 2, cy = H / 2, vx = 0, vy = 0, fx = cx, fy = cy, ux = 0, uy = 0, lx = 0, ly = 0, seeded = false, travel = 0, phase = 0, on = 0;
  const ys = new Float32Array(N);
  return {
    step(x, y, active, dt) {
      on = active;
      if (!seeded) { cx = fx = lx = x; cy = fy = ly = y; phase = y / H * TAU; seeded = true; }
      travel += Math.hypot(x - lx, y - ly); lx = x; ly = y;
      for (let n = Math.ceil(dt * 120), h = dt / n; n > 0; n--) {   // (their spring, in steps small enough for a slow frame)
        vx += (-w0 * w0 * (cx - x) - 1.1 * w0 * vx) * h; cx += vx * h;
        vy += (-w0 * w0 * (cy - y) - 1.1 * w0 * vy) * h; cy += vy * h;
        ux += (-w1 * w1 * (fx - x) - 1.6 * w1 * ux) * h; fx += ux * h;
        uy += (-w1 * w1 * (fy - y) - 1.6 * w1 * uy) * h; fy += uy * h;
      }
    },
    paint(g, ink, field, x0, x1) {
      const wob = TAU * travel / 900 + phase, dri = TAU * travel / 1100 + phase, a = Math.max(0, Math.floor(x0 / STEP) - 1), b = Math.min(N - 1, Math.ceil(x1 / STEP) + 1);
      g.beginPath();
      for (let l = 0; l < LINES; l++) {
        const y0 = Y0 + l * PITCH, dy = y0 - cy, dyf = y0 - fy;
        const lift = AMP * on * (1 + .18 * Math.sin(wob + l * .37)) * (dy / SY) * Math.exp(-dy * dy / (2 * SY * SY));
        const drift = .22 * SX * Math.sin(dri + l * .23), far = Math.abs(dyf) < 3 * SYF ? FAR * on * (dyf / SYF) * Math.exp(-dyf * dyf / (2 * SYF * SYF)) : 0;
        if (Math.abs(lift) < .05 && Math.abs(far) < .05) { g.moveTo(x0, y0); g.lineTo(x1, y0); continue; }
        for (let i = a; i <= b; i++) {
          const dx = i * STEP - cx - drift, u = dx * dx / (SX * SX), dxf = i * STEP - fx;
          ys[i] = y0 + (Math.abs(dx) < 3.5 * SX ? lift * (1 - .5 * u) * Math.exp(-u / 2) : 0) + far * Math.exp(-dxf * dxf / (2 * SXF * SXF));
        }
        g.moveTo(a * STEP, ys[a]);
        for (let i = a + 1; i < b; i++) g.quadraticCurveTo(i * STEP, ys[i], (i + .5) * STEP, (ys[i] + ys[i + 1]) / 2);
        g.lineTo(b * STEP, ys[b]);
      }
      g.lineWidth = 1.5; g.strokeStyle = ink; g.stroke();
    },
  };
}

function cells() {                                          // a small square in every cell, which swells until it fills it
  const { COLS, ROWS, X0, Y0, P, S, PLATE } = CELLS, R = .42 * 516, v = new Float32Array(COLS * ROWS), vel = new Float32Array(COLS * ROWS);
  let seen = 0, upto, plates = null;
  return {
    step(x, y, active, dt) {
      const n = Math.max(1, Math.ceil(dt * 240)), h = dt / n;
      for (let i = 0; i < v.length; i++) {
        const d = Math.hypot(X0 + (i % COLS) * P - x, Y0 + Math.floor(i / COLS) * P - y) / R, goal = d < 1 ? smooth(1 - d) * active : 0;
        if (!goal && Math.abs(v[i]) + Math.abs(vel[i]) < .001) { v[i] = vel[i] = 0; continue; }
        for (let k = 0; k < n; k++) { vel[i] += (-900 * (v[i] - goal) - 60 * vel[i]) * h; v[i] += vel[i] * h; }
      }
    },
    paint(g, ink, field, x0, x1, faint) {
      const each = (path, size) => {
        for (let i = 0; i < v.length; i++) {
          const x = X0 + (i % COLS) * P, y = Y0 + Math.floor(i / COLS) * P, s = size(i);
          if (x + P < x0 || x - P > x1) continue;
          if (s < 9) path.rect(x - s / 2, y - s / 2, s, s); else path.roundRect(x - s / 2, y - s / 2, s, s, .155 * s);
        }
        return path;
      };
      if (seen !== x0 || upto !== x1) { seen = x0; upto = x1; plates = each(new Path2D(), () => PLATE); }   // (these never move)
      g.fillStyle = faint; g.fill(plates);
      g.fillStyle = ink; g.fill(each(new Path2D(), (i) => S * (1 + 5.5 * Math.max(0, v[i]))));
    },
  };
}

function rip() {                                            // tiles wiped away along a diagonal of their own
  const CELL = 29.28, COLS = 25, ROWS = 18, X0 = (W - COLS * CELL) / 2, Y0 = (H - ROWS * CELL) / 2, HALF = (CELL - 1.2) / 2, N = COLS * ROWS, D = Math.SQRT1_2;
  const rand = (i, salt) => { let h = (i + 1) * 374761393 + salt * 668265263; h = (h ^ (h >>> 13)) * 1274126177; h ^= h >>> 16; return ((h >>> 0) % 10007) / 10007; };
  const DIAG = [[D, D], [D, -D], [-D, D], [-D, -D]], AT = [[-HALF, -HALF], [HALF, -HALF], [HALF, HALF], [-HALF, HALF]];
  const dir = Array.from({ length: N }, (_, i) => DIAG[Math.floor(rand(i, 1) * 4)]), sig = Float32Array.from({ length: N }, (_, i) => 70 * (.65 + .7 * rand(i, 2))), out = new Float32Array(N);
  return {
    step(x, y, active, dt) {
      for (let i = 0; i < N; i++) {
        const dx = X0 + (i % COLS + .5) * CELL - x, dy = Y0 + (Math.floor(i / COLS) + .5) * CELL - y, d2 = dx * dx + dy * dy, q = d2 / (2 * sig[i] * sig[i]);
        out[i] += ((q < 10 ? active * Math.exp(-q) : 0) - out[i]) * (1 - Math.exp(-dt / (.06 + .14 * Math.min(1, Math.sqrt(d2) / 300))));
      }
    },
    paint(g, ink, field, x0, x1) {
      g.beginPath();
      for (let i = 0; i < N; i++) {
        const x = X0 + (i % COLS + .5) * CELL, y = Y0 + (Math.floor(i / COLS) + .5) * CELL, p = out[i];
        if (x + HALF < x0 || x - HALF > x1 || p > .999) continue;
        if (p < .004) { g.rect(x - HALF, y - HALF, 2 * HALF, 2 * HALF); continue; }
        const [nx, ny] = dir[i], c = HALF * Math.SQRT2 * (1 - 2 * p);
        let first = true;
        const to = (a, b) => { if (first) g.moveTo(x + a, y + b); else g.lineTo(x + a, y + b); first = false; };
        for (let k = 0; k < 4; k++) {
          const [ax, ay] = AT[k], [bx, by] = AT[(k + 1) % 4], da = ax * nx + ay * ny - c, db = bx * nx + by * ny - c;
          if (da <= 0) to(ax, ay);
          if (da <= 0 !== db <= 0) to(ax + (bx - ax) * da / (da - db), ay + (by - ay) * da / (da - db));
        }
        if (!first) g.closePath();
      }
      g.fillStyle = ink; g.fill();
    },
  };
}

function cubo() {                                           // blocks pushed out of a wall
  const S = 11, COLS = Math.ceil(W / S) + 2, ROWS = Math.ceil(H / S) + 2, X0 = (W - COLS * S) / 2, Y0 = (H - ROWS * S) / 2, N = COLS * ROWS, PEAK = 30, MIN = 3, JUMP = 4.5;
  const rand = (i, salt) => { const h = Math.sin(i * 127.1 + salt * 311.7) * 43758.5453; return h - Math.floor(h); };
  const share = Float32Array.from({ length: N }, (_, i) => (rand(i, 1) < .35 ? 0 : .2 + .8 * rand(i, 2) ** .7)), o = new Float32Array(N), is = new Uint8Array(N);
  const reach = Float32Array.from({ length: N }, (_, i) => { const x = (i % COLS) * S, y = Math.floor(i / COLS) * S;
    return 210 * (.45 + .85 * rand(i, 3)) * (.65 + .7 * (.5 + .25 * Math.sin(x * .031 + y * .017) + .25 * Math.sin(x * .013 - y * .041 + 1.7))); });
  return {
    step(x, y, active, dt) {
      const kOut = 1 - Math.exp(-dt / .1), kIn = 1 - Math.exp(-dt / .12), kSnap = 1 - Math.exp(-dt / .03);
      for (let i = 0; i < N; i++) {
        const d = Math.hypot(X0 + (i % COLS + .5) * S - x, Y0 + (Math.floor(i / COLS) + .5) * S - y), was = o[i];
        let want = 0;
        if (d < reach[i] && share[i] > 0) {
          const raw = PEAK * active * smooth(1 - d / reach[i]) * share[i];
          if (raw > MIN) is[i] = 1; else if (raw < MIN * .6) is[i] = 0;
          if (is[i]) want = Math.max(JUMP, (raw - MIN) * PEAK / (PEAK - MIN));
        } else is[i] = 0;
        if (was !== want) { o[i] += (want - was) * (want > was ? (was < JUMP ? kSnap : kOut) : want === 0 && was <= JUMP ? kSnap : kIn); if (Math.abs(o[i] - want) < .02) o[i] = want; }
      }
    },
    paint(g, ink, field, x0, x1, faint) {
      const a = Math.max(0, Math.floor((x0 - X0) / S)), b = Math.min(COLS - 1, Math.ceil((x1 + PEAK - X0) / S));
      g.beginPath();
      for (let c = a; c <= b; c++) { g.moveTo(X0 + c * S, 0); g.lineTo(X0 + c * S, H); }
      for (let r = 0; r < ROWS; r++) { g.moveTo(x0, Y0 + r * S); g.lineTo(x1, Y0 + r * S); }
      g.lineWidth = .8; g.strokeStyle = faint; g.stroke(); g.strokeStyle = ink;
      for (let k = a - ROWS + 1; k <= b; k++) {               // a diagonal at a time: what stands in front comes later
        const cells = [];
        for (let c = Math.min(b, k + ROWS - 1); c >= Math.max(a, k); c--) { const i = (c - k) * COLS + c; if (o[i] >= .05) cells.push([X0 + c * S, Y0 + (c - k) * S, o[i]]); }
        if (!cells.length) continue;
        const each = (fill, f) => { g.beginPath(); for (const [x, y, p] of cells) f(x, y, p); g.fillStyle = fill; g.fill(); };
        const quad = (x, y, dx, dy, p) => { g.moveTo(x, y); g.lineTo(x + dx, y + dy); g.lineTo(x + dx - p, y + dy + p); g.lineTo(x - p, y + p); g.closePath(); };
        each(faint, (x, y, p) => quad(x, y, S, 0, p));
        each(ink, (x, y, p) => quad(x + S, y, 0, S, p));
        each(field, (x, y, p) => g.rect(x - p, y + p, S, S)); g.stroke();
      }
    },
  };
}

function lift() {                                           // a round thing in every tile, which leans to where the dot is
  const COLS = 23, ROWS = 16, X0 = 11, Y0 = 12, P = 31, TILE = 27, R = 15.5, CX = 19.5, CY = 24.5, N = COLS * ROWS, at = new Float32Array(2 * N);
  const pull = (d) => (d <= 5.5 ? .09 + .91 * smooth(clamp((5.5 - d) / 4.5, 0, 1)) : .09 * smooth(clamp((15 - d) / 9.5, 0, 1)));
  const M = 20, RX = Float32Array.from({ length: M }, (_, k) => R * Math.cos(k / M * TAU)), RY = Float32Array.from({ length: M }, (_, k) => R * Math.sin(k / M * TAU));
  let was = 0, upto, tiles = null, list = [];
  return {
    step(x, y, active, dt) {
      const pc = (x - X0 - CX) / P, pr = (y - Y0 - CY) / P, k = 1 - Math.exp(-dt / .06);
      for (let i = 0; i < N; i++) {
        const dx = pc - i % COLS, dy = pr - Math.floor(i / COLS), d = Math.max(.001, Math.hypot(dx, dy)), f = 9 * pull(d) * active / d;
        at[2 * i] += (dx * f - at[2 * i]) * k; at[2 * i + 1] += (dy * f - at[2 * i + 1]) * k;
      }
    },
    paint(g, ink, field, x0, x1) {
      if (was !== x0 || upto !== x1) {
        was = x0; upto = x1; tiles = new Path2D(); list = [];
        for (let i = 0; i < N; i++) { const x = X0 + (i % COLS) * P; if (x + TILE > x0 && x < x1) { list.push(i); tiles.rect(x, Y0 + Math.floor(i / COLS) * P, TILE, TILE); } }
      }
      g.fillStyle = ink; g.fill(tiles);
      g.beginPath();
      for (const i of list) {                                 // the round thing, cut off at the edges of its tile
        const x = X0 + (i % COLS) * P, y = Y0 + Math.floor(i / COLS) * P, cx = CX + at[2 * i], cy = CY + at[2 * i + 1];
        let lx = -1, ly = -1;
        for (let k = 0; k < M; k++) {
          const a = cx + RX[k], b = cy + RY[k], u = a < 0 ? 0 : a > TILE ? TILE : a, v = b < 0 ? 0 : b > TILE ? TILE : b;
          if (u === lx && v === ly) continue;
          if (k) g.lineTo(x + u, y + v); else g.moveTo(x + u, y + v);
          lx = u; ly = v;
        }
        g.closePath();
      }
      g.fillStyle = field; g.fill();
    },
  };
}
const CELLS = { COLS: 26, ROWS: 18, X0: 29, Y0: 28.5, P: 26.96, S: 3.95, PLATE: 25.9 };   // (read from the grid it comes packed with)
export const TEXTURES = { ripple, swell, cells, rip, cubo, lift };
