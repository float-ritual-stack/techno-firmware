// SPDX-License-Identifier: MPL-2.0
// Three looks for QUARTERS on a phone, after lf1m's own redesign of the page (2026-12-25, "Three visual studies"): INDEX, cut paper on cream;
// SURFACE, wire meshes on near-black; VECTOR, neon on near-black. The drawings are that file's. What moves them here is the firmware: where
// a square's dot is, its loop's line, and its sound's level. Each square is drawn on a sheet of its own, 360 units wide, as in the redesign.
const { cos, sin, PI, abs, exp, sqrt, round, min, max, floor, hypot } = Math, TAU = 2 * PI;
const clamp = (v, l = 0, h = 1) => min(h, max(l, v)), mix = (a, b, t) => a + t * (b - a), lerp = (a, b, t) => [mix(a[0], b[0], t), mix(a[1], b[1], t)];
const pale = "#f3f2ed", ink = "#101011", coal = "#0e0f11", dark = "#07070d", orange = "#ff481c", lime = "#c7ff59";
const blue = "#5850ff", aqua = "#44fbf2", hot = "#ff315f", gold = "#ffb92c", uv = "#a54aff", fire = "#ff4929";

/* a look's colors. time: a loop's colors from its start to its end, for all four squares or one each */
export const LOOKS = {
  index: { name: "INDEX", bg: pale, fg: ink, lo: "#6b6a63", faint: "#c1c0ba", up: "#e4e2d9", key: "#d3d1c6", ac: orange, light: true, art: ["LOOM", "DIAMOND", "SHUTTER", "PRISM"],
    time: [[214, 20, 74], [255, 72, 28], [255, 164, 0]] },
  surface: { name: "SURFACE", bg: coal, fg: "#f2f1ed", lo: "#b3b4b0", faint: "#494b4d", up: "#1b1d20", key: "#33363a", ac: lime, art: ["SADDLE", "THROAT", "PLEAT", "KNOT"],
    time: [[56, 226, 190], [189, 245, 105], [255, 226, 74]] },
  vector: { name: "VECTOR", bg: dark, fg: "#f0effa", lo: "#a4a2bf", faint: "#353350", up: "#14132a", key: "#2b2950", ac: "#59f6eb", art: ["LATTICE", "ORBIT", "ROTOR", "CRYSTAL"],
    pads: ["#ffa839", "#ff5746", "#c5f657", "#c1a0ff"],
    time: [[[255, 96, 60], [255, 168, 57], [255, 236, 120]], [[165, 74, 255], [255, 87, 70], [255, 185, 44]], [[68, 251, 242], [197, 246, 87], [255, 210, 70]], [[88, 128, 255], [193, 160, 255], [255, 110, 200]]] },
};
const STEPS = 32;
for (const l of Object.values(LOOKS)) {
  const ramp = ([a, b, c]) => Array.from({ length: STEPS }, (_, k) => { const v = 2 * k / (STEPS - 1), [from, to, f] = v < 1 ? [a, b, v] : [b, c, v - 1]; return `rgb(${from.map((x, j) => round(mix(x, to[j], f)))})`; });
  l.ramp = Array.isArray(l.time[0][0]) ? l.time.map(ramp) : Array(4).fill(ramp(l.time));
}
export const hueOf = (look, i) => LOOKS[look].pads?.[i] ?? LOOKS[look].fg;

/* how far any place in a square is from its loop's line, and where in the loop that is: worked out once for a line, then only looked up */
const CELLS = 60;
function field(pts) {
  const d = new Float32Array(CELLS * CELLS), u = new Uint8Array(CELLS * CELLS), skip = max(1, floor(pts.length / 48)), a = [];
  for (let k = 0; k < pts.length; k += skip) a.push(pts[k]);
  if (pts.length > 1 && (pts.length - 1) % skip) a.push(pts.at(-1));
  for (let j = 0, at = 0; j < CELLS; j++) for (let i = 0; i < CELLS; i++, at++) {
    const x = (i + .5) / CELLS, y = (j + .5) / CELLS;
    let best = 9, where = 0;
    for (let k = 0; k < max(1, a.length - 1); k++) {
      const p = a[k], q = a[min(k + 1, a.length - 1)], dx = q[0] - p[0], dy = q[1] - p[1], f = clamp(((x - p[0]) * dx + (y - p[1]) * dy) / (dx * dx + dy * dy + 1e-6)), e = (x - p[0] - dx * f) ** 2 + (y - p[1] - dy * f) ** 2;
      if (e < best) { best = e; where = (k + f) / max(1, a.length - 1); }
    }
    d[at] = sqrt(best); u[at] = round(where * (STEPS - 1));
  }
  return { d, u };
}
const cell = (x, y) => clamp(floor(y * CELLS), 0, CELLS - 1) * CELLS + clamp(floor(x * CELLS), 0, CELLS - 1);

/* ---- the pen */
let c;
function chain(p, close) { c.moveTo(p[0][0], p[0][1]); for (let k = 1; k < p.length; k++) c.lineTo(p[k][0], p[k][1]); if (close) c.closePath(); }
function inked(col, w) { c.strokeStyle = col; c.lineWidth = w; c.stroke(); }
function line(x, y, u, v, col, w = 1) { c.beginPath(); c.moveTo(x, y); c.lineTo(u, v); inked(col, w); }
function poly(p, col, w = 0, close = true) { c.beginPath(); chain(p, close); if (w) inked(col, w); else { c.fillStyle = col; c.fill(); } }
const path = (p, col, w = 1) => poly(p, col, w, false);
function circ(x, y, r, col, w = 0) { c.beginPath(); c.arc(x, y, r, 0, TAU); if (w) inked(col, w); else { c.fillStyle = col; c.fill(); } }
function opacity(a, fn) { const was = c.globalAlpha; c.globalAlpha = was * clamp(a); fn(); c.globalAlpha = was; }
function grad(x, y, x1, y1, ...cols) { const g = c.createLinearGradient(x, y, x1, y1); cols.forEach((col, k) => g.addColorStop(k / (cols.length - 1), col)); return g; }
const ring = (x, y, n, r, a = 0) => Array.from({ length: n }, (_, k) => [x + r * cos(a + k * TAU / n), y + r * sin(a + k * TAU / n)]);

/* ---- INDEX: each three-cornered tile is solid, an outline, or cut-paper stripes. Where the loop's line runs, the paper is another color */
function block(u, v, dx, dy, size, style, weight) {
  const at = (x, y) => [u + dx * x * size, v + dy * y * size];
  if (style < 2) {
    c.beginPath(); chain([at(0, 0), at(1, 0), at(0, 1)], true);
    if (style) chain([at(.13, .13), at(.13, .67), at(.67, .13)], true);
    c.fill(style ? "evenodd" : "nonzero");
    return;
  }
  c.beginPath();
  for (let k = 0; k < style; k++) { const a = (k + 1 - weight) / style, b = (k + 1) / style; chain([at(a, 0), at(b, 0), at(0, b), at(0, a)], true); }
  c.fill();
}
function index(i, p, s, compact) {
  const { x, y } = p, n = [6, 8, 8, 4][i], g = compact ? 2.7 : 2.15, step = 338 / n;
  c.fillStyle = ink;
  for (let row = 0; row < n; row++) for (let col = 0; col < n; col++) {
    const a = col - n / 2 + .5, b = row - n / 2 + .5, r = hypot(a, b);
    if (i === 1 && abs(a) + abs(b) > 4.1 || i === 2 && abs(a) + abs(b) > 5.8) continue;
    const near = hypot((col + .5) / n - x, 1 - (row + .5) / n - y), u = 180 + a * step, v = 180 + b * step;
    let sz = step - g, dx = col % 2 ? -1 : 1, dy = row % 2 ? -1 : 1, style = 0;
    if (i === 0) {
      if (col % 2 === row % 2) style = 1;
      if (near < .18) style = y > .46 ? 3 : 0;
      sz *= .92 + .05 * x + .03 * s;
    } else if (i === 1) {
      if (row >= 4) dy *= -1;
      if (col >= 4) dx *= -1;
      if (r < 1.42) { dx *= -1; dy *= -1; }
      if (r > 3.3 && x < .5) style = 1;
      sz *= .93 + .07 * y;
    } else if (i === 2) {
      const flip = (row + col) % 2 ? 1 : -1;
      dx = flip * (b < 0 ? -1 : 1); dy = flip * (a < 0 ? 1 : -1);
      style = (row + col) % 3 === 1 ? 1 : 0;
      sz *= clamp(1.02 - .18 * near + .05 * s, .6, 1);
      if (near < .25) style = round(2 + 3 * y);
    } else {
      const corner = abs(a) === abs(b);
      style = corner ? round(3 + 3 * y) : x < .32 ? 1 : x > .84 ? 3 : 0;
      sz *= 1 - .025 * s;
    }
    block(u - dx * sz / 2, v - dy * sz / 2, dx, dy, sz, style, i === 3 ? .35 + .25 * x + .055 * s : .54);
  }
  c.save(); c.globalCompositeOperation = "source-atop"; c.lineCap = c.lineJoin = "round";
  along(p.pts, p.loop, LOOKS.index.ramp[i], 50);
  c.restore();
}
/* a loop's line in the colors of its time, from the end backwards, so the way back to the start doesn't cover the take */
function along(pts, loop, ramp, w) {
  const n = pts.length, jump = max(1, floor(n / STEPS)), at = (k) => pts[min(n - 1, k)];
  if (n < 2 || !loop) { circ(pts[0][0] * 360, 360 - pts[0][1] * 360, w / 2, ramp[STEPS >> 1]); return; }
  for (let k = floor((n - 2) / jump) * jump; k >= 0; k -= jump) line(at(k)[0] * 360, 360 - at(k)[1] * 360, at(k + jump)[0] * 360, 360 - at(k + jump)[1] * 360, ramp[round(k / max(1, n - 2) * (STEPS - 1))], w);
}

/* ---- SURFACE: real meshes, seen from a little above, the far side first. Near the loop's line their wire has the loop's colors */
const MESH = [[[16, 34, 33, 32], [16, 15, 15, 14]], [[12, 24, 23, 24], [12, 9, 10, 10]]];
function surface(i, p, s, compact, beats) {
  const { x, y } = p, M = MESH[+compact][0][i], N = MESH[+compact][1][i], ramp = LOOKS.surface.ramp[i];
  const angle = [-.58, .35, -.38, .19][i] + (x - .5) * .76, elev = [.50, .49, .45, .56][i] + .16 * (y - .5), ca = cos(angle), sa = sin(angle), ce = cos(elev), se = sin(elev);
  function vertex(u, v) {
    const a = 2 * u - 1, b = 2 * v - 1, t = TAU * u;
    let X, Y, Z;
    if (i === 0) { X = a; Y = b; Z = (a * a - b * b) * (.48 + .45 * y) + .14 * sin(3.1 * a + beats * .48) * cos(2.9 * b) + .12 * x * a + .08 * s * (1 - a * a); }
    else if (i === 1) { const r = .37 + .32 * b * b + .10 * b + .1 * sin(4.1 * b + beats * .32) + .13 * s * (1 - b * b); X = r * cos(t) + b * .23; Y = r * sin(t) + .24 * b * b; Z = b * (.77 + .42 * y) + .13 * sin(t * 2) * v; }
    else if (i === 2) { const r = .24 + .73 * v + .012 * sin(t * 9); X = r * cos(t); Y = r * sin(t); Z = .18 * sin(t * 7 + v * 4 + x * 4) * v + .38 * (1 - v) ** 2 + .17 * v * sin(t * 3 + beats * .64) + (.19 + .16 * y) * sin(v * 5) + s * .08; }
    else { const e = TAU * v, h = t * 3 + beats * .4, r = .67 + .13 * sin(h) + (.16 + .11 * y) * cos(e); X = r * cos(t); Y = r * sin(t); Z = (.15 + .25 * x) * cos(h) + (.16 + .11 * y) * sin(e); }
    const xx = X * ca - Y * sa, yy = X * sa + Y * ca;
    return [xx, yy * se - Z * ce, yy * ce + Z * se];
  }
  const grid = [], quads = [];
  let left = 1e9, right = -1e9, top = 1e9, bottom = -1e9;
  for (let a = 0; a <= M; a++) {
    const row = [];
    grid.push(row);
    for (let b = 0; b <= N; b++) {
      const q = vertex(a / M, b / N);
      row.push(q); left = min(left, q[0]); right = max(right, q[0]); top = min(top, q[1]); bottom = max(bottom, q[1]);
      if (a && b) { const e = grid[a - 1][b - 1], f = grid[a - 1][b], h = row[b - 1]; quads.push([e, f, q, h, (e[2] + f[2] + q[2] + h[2]) / 4]); }
    }
  }
  const k = min((compact ? 324 : 306) / (right - left), (compact ? 315 : 309) / (bottom - top)), ox = (left + right) / 2, oy = (bottom + top) / 2;
  for (const r of grid) for (const q of r) { q[0] = (q[0] - ox) * k + (compact ? 180 : 192); q[1] = (q[1] - oy) * k + 177; }
  quads.sort((a, b) => a[4] - b[4]);
  c.lineJoin = "bevel"; c.lineWidth = compact ? 1.85 : 1.02; c.fillStyle = coal;
  for (const [a, b, d, e, z] of quads) {
    c.beginPath(); c.moveTo(a[0], a[1]); c.lineTo(b[0], b[1]); c.lineTo(d[0], d[1]); c.lineTo(e[0], e[1]); c.closePath(); c.fill();
    const mx = (a[0] + d[0]) / 720, my = 1 - (a[1] + d[1]) / 720, w = cell(mx, my), l = round(clamp(192 + z * 52, 112, 241));
    c.strokeStyle = p.near.d[w] < .06 ? p.loop ? ramp[p.near.u[w]] : "#bdf569" : `rgb(${l},${l},${l - 2})`;
    c.stroke();
  }
}

/* ---- VECTOR: a ball of triangles, orbits, and the marks of a circuit */
function ico(level) {
  const f = (1 + sqrt(5)) / 2, norm = (q) => { const r = hypot(...q); return q.map((t) => t / r); }, id = (a, b) => min(a, b) * 8192 + max(a, b), map = new Map(), edges = new Map();
  const v = [[-1, f, 0], [1, f, 0], [-1, -f, 0], [1, -f, 0], [0, -1, f], [0, 1, f], [0, -1, -f], [0, 1, -f], [f, 0, -1], [f, 0, 1], [-f, 0, -1], [-f, 0, 1]].map(norm);
  let faces = [[0, 11, 5], [0, 5, 1], [0, 1, 7], [0, 7, 10], [0, 10, 11], [1, 5, 9], [5, 11, 4], [11, 10, 2], [10, 7, 6], [7, 1, 8], [3, 9, 4], [3, 4, 2], [3, 2, 6], [3, 6, 8], [3, 8, 9], [4, 9, 5], [2, 4, 11], [6, 2, 10], [8, 6, 7], [9, 8, 1]];
  const middle = (a, b) => { const key = id(a, b); if (!map.has(key)) map.set(key, v.push(norm(v[a].map((x, k) => x + v[b][k]))) - 1); return map.get(key); };
  for (let l = 0; l < level; l++) faces = faces.flatMap(([a, b, e]) => { const d = middle(a, b), g = middle(b, e), h = middle(e, a); return [[a, d, h], [b, g, d], [e, h, g], [d, g, h]]; });
  for (const t of faces) for (let j = 0; j < 3; j++) edges.set(id(t[j], t[(j + 1) % 3]), [t[j], t[(j + 1) % 3]]);
  return [v, [...edges.values()]];
}
const balls = [null, null], BALL = Array.from({ length: 24 }, (_, k) => { const s = [[88, 80, 255], [190, 66, 255], [255, 57, 122], [255, 73, 41]], v = k / 23 * 3, j = min(2, floor(v)); return `rgb(${s[j].map((x, m) => round(mix(x, s[j + 1][m], v - j)))})`; });
function globe(cx, cy, r, spin, tilt, compact) {
  const [points, edges] = balls[+compact] ??= ico(compact ? 2 : 3), st = sin(tilt), ct = cos(tilt), ss = sin(spin), cs = cos(spin);
  const at = points.map(([a, b, z]) => { const x = cs * a - ss * z, h = ss * a + cs * z; return [cx + x * r, cy + (b * ct - h * st) * r, b * st + h * ct]; });
  c.lineCap = "butt"; c.lineWidth = compact ? 1.7 : 1.03;
  const paths = Array.from({ length: 2 * BALL.length }, () => []);   // by color, the far side first: one gradient over all of them takes three times as long
  for (const [a, b] of edges) { const A = at[a], B = at[b], f = clamp((((A[0] + B[0]) / 2 - cx) / r + 1 + .18 * ((A[1] + B[1]) / 2 - cy) / r) / 2.03); paths[(A[2] + B[2] > 0 ? BALL.length : 0) + round(f * (BALL.length - 1))].push(A, B); }
  const was = c.globalAlpha;
  paths.forEach((e, k) => {
    if (!e.length) return;
    c.globalAlpha = was * (k < BALL.length ? .19 : .89); c.strokeStyle = BALL[k % BALL.length]; c.beginPath();
    for (let j = 0; j < e.length; j += 2) { c.moveTo(e[j][0], e[j][1]); c.lineTo(e[j + 1][0], e[j + 1][1]); }
    c.stroke();
  });
  c.globalAlpha = was;
  c.lineCap = "round";
}
function cube(x, y, r, col, w) {
  const q = ring(x, y, 6, r, PI / 6);
  c.beginPath(); chain(q, true); for (let i = 0; i < 6; i += 2) { c.moveTo(x, y); c.lineTo(q[i][0], q[i][1]); } inked(col, w);
}
function cage(x, y, s, t, compact) {
  const cx = 174, cy = 182, r = 68 + 13 * y + 10 * s, w = compact ? 2 : 1, orbit = grad(5, 180, 353, 170, "#913dff", blue, "#a23afe"), n = compact ? 86 : 160;
  for (let j = 0; j < 3; j++) {
    c.beginPath();
    for (let k = 0; k < n; k++) {
      const a = TAU * k / n, u = 180 + (170 - 11 * j) * cos(a), v = 181 + (94 - 7 * j) * sin(a);
      if (!j) { const h = 2 + 7 * (1 + sin(9 * a + t * 3) + .2 * sin(32 * a)) / 2; c.moveTo(u, v); c.lineTo(u + h * .55 * cos(a), v + h * sin(a)); }
      else c.rect(u - w * .8, v - w * .8, w * 1.6, w * 1.6);
    }
    opacity(j ? .7 - j * .13 : .8, () => { if (j) { c.fillStyle = orbit; c.fill(); } else inked(orbit, w * 1.25); });
  }
  const col = grad(74, 16, 274, 309, "#c4ff3c", "#50fa75", "#28ffe1"), A = [158 + 28 * x, 16], B = [33 + 7 * y, 326], C = [335, 230 + 39 * x], D = [112 + 64 * y, 139 + 14 * sin(t)];
  for (const q of [A, B, C]) line(...q, ...D, "#277350", w);
  for (let j = 0; j < 3; j++) opacity(.98 - .24 * j, () => poly([A, B, C].map((q) => lerp(q, [cx, cy], j * .07)), col, w * 1.25));
  for (const a of [A, B, C]) cube(...a, 3.4, col, w);
  for (let a = 0; a < 3; a++) opacity(.74, () => { c.beginPath(); c.ellipse(cx, cy, 94 + 6 * a, 48 + 9 * a, t * .29 + a * 1.7, 0, TAU); inked([hot, uv, fire][a], w); });
  circ(cx, cy, r, dark);
  globe(cx, cy, r, t * .55 + x * 3, y * 1.4, compact);
  path([lerp(B, C, .36), lerp(B, A, .51), lerp(A, C, .58), lerp(B, C, .36)], "#75ffc2", w * .83);
}
const CROSS = [[-1, -3], [1, -3], [1, -1], [3, -1], [3, 1], [1, 1], [1, 3], [-1, 3], [-1, 1], [-3, 1], [-3, -1], [-1, -1]];
function crystal(x, y, s, t, compact) {
  const w = compact ? 2.3 : 1.15, g = grad(32, 58, 331, 260, blue, "#a033ff", hot, fire, gold);
  for (let k = 0; k < 3; k++) { const a = 7 * k; path([[55 + a, 285 - a], [55 + a, 68 + a], [81 + a, 42 + a], [129, 42 + a], [148, 23 + a], [238, 23 + a], [257, 42 + a], [303 - a, 42 + a], [328 - a, 67 + a], [328 - a, 271 - a], [301 - a, 298 - a], [301 - a, 314 - a], [94 + a, 314 - a], [55 + a, 285 - a]], g, w); }
  for (let k = 0; k < 9; k++) {
    const py = 83 + 24 * k;
    opacity(.72, () => line(83, py, 299, py, [blue, uv, hot, fire, gold, fire, hot, uv, blue][k], w * .72));
    if (k < 6) { poly(CROSS.map(([u, v]) => [24 + u * 2.1, py + v * 2.1]), gold, w); for (const f of [-1, 1]) path([[24 + 6 * f, py + 10 * f], [24 + 11 * f, py + 10 * f], [24 + 11 * f, py + 6 * f]], blue, w); }
    else for (let h = 0; h < 2; h++) { c.beginPath(); c.arc(27 + h * 5, py, 9, PI / 2, PI * 1.5); c.closePath(); inked(k === 6 ? gold : fire, w); }
  }
  for (let k = 0; k < 9; k++) cube(54 + (k % 3) * 11, 13 + floor(k / 3) * 10, 3.9, fire, w);
  for (let k = 0; k < 5; k++) { const v = 72 + 46 * k; cube(328, v, 5, g, w); cube(340, v + 9, 5, g, w); }
  for (let k = 0; k < 10; k++) { const u = 95 + k * 16; poly([[u, 318], [u + 13, 318], [u + 9, 329], [u + 4, 329]], fire, w); }
  for (let k = 0; k < 3; k++) circ(270, 304, 12 + k * 4, fire, w);
  globe(270, 304, 8, t, 0, true);
  const u = 191, v = 178, r = 94 + s * 4, col = grad(0, v - r, 0, v + r, "#6fffee", aqua, "#3689ff", blue), ang = t * .42 + .1 + 1.5 * x;
  circ(u, v, r, dark); circ(u, v, r, gold, w);
  for (let k = 0; k < 3; k++) {
    const a = [u, v - 85 + k * 7], b = [u, v + 85 - k * 7], q = ring(0, 0, 4, 1, ang + k * .035).map(([dx, dy]) => [u + dx * (85 - k * 7), v + dy * (12 + 32 * y)]);
    opacity(1 - k * .23, () => { poly(q, col, w * 1.23); for (const e of q) path([a, e, b], col, w); });
  }
}
function lattice(p, i, s, t, compact) {
  const w = compact ? 2.1 : 1.08, n = 8, cols = [aqua, "#4c94ff", "#6351ff", "#a452ff", "#fa34b4", hot, fire], ramp = LOOKS.vector.ramp[i];
  for (let j = 0; j < n; j++) for (let k = 0; k < n; k++) {
    const u = k / (n - 1), v = j / (n - 1), d = hypot(u - p.x, v - p.y), at = cell(u, v), px = 180 + (k - j) * 21.5, base = 130 + (k + j) * 12.4, py = base - 16 - exp(-d * d * 7) * (56 + 20 * s) - 12 * sin(t * 1.4 + d * 10);
    const col = p.near.d[at] < .11 ? p.loop ? ramp[p.near.u[at]] : gold : cols[floor((k + j) * .46)];
    c.beginPath(); c.moveTo(px, py); c.lineTo(px, base); chain([[px, base - 5], [px + 8, base], [px, base + 5], [px - 8, base]], true);
    opacity(.47, () => inked(col, w));
    poly(ring(px, py, 6, 15, PI / 6), dark); cube(px, py, 15, col, w);
    if (d < .26) cube(px, py, 8, col, w);
  }
}
function rotor(x, y, s, t, compact) {
  const w = compact ? 2.2 : 1.23, cols = [aqua, "#64aaff", blue, uv, "#ff3aaf", hot, fire, gold, fire, hot, uv, blue];
  c.beginPath();
  for (let j = 0; j < 64; j++) { const a = j / 64 * TAU + PI / 64, h = j % 4 ? 5 : 13; c.moveTo(180 + 145 * cos(a), 180 + 145 * sin(a)); c.lineTo(180 + (145 + h) * cos(a), 180 + (145 + h) * sin(a)); }
  inked(grad(20, 49, 338, 310, aqua, blue, "#fd3fc3", fire, gold), w);
  for (let k = 0; k < 12; k++) {
    const r = 35 + 8 * x + (1 + cos(k * PI + 3 * t)) * 4;
    c.save(); c.translate(180, 180); c.rotate(k * TAU / 12 + .21 * t); c.beginPath();
    for (let j = 0; j < 4; j++) { const u = 42 + j * 10 + s * 5, q = r - j * 3; c.moveTo(u, -q); c.arc(u, 0, q, -PI / 2, PI / 2); c.closePath(); }
    inked(cols[k], w); c.restore();
  }
  globe(180, 180, 25 + 10 * y, t, t * .45, compact);
}
function vector(i, p, s, compact, beats) {
  const t = beats * .22 + .38;
  c.lineJoin = c.lineCap = "round";
  [() => lattice(p, i, s, t, compact), () => cage(p.x, p.y, s, t, compact), () => rotor(p.x, p.y, s, t, compact), () => crystal(p.x, p.y, s, t, compact)][i]();
}

/* ---- a square, on its own sheet; VECTOR's glow is the same sheet made small and laid under it large, which costs far less than a blur */
const DRAW = { index, surface, vector }, sheets = [0, 1, 2, 3].map(() => ({}));
const fresh = () => document.createElement("canvas").getContext("2d");
function sized(ctx, n) { if (ctx.canvas.width !== n) ctx.canvas.width = ctx.canvas.height = n; else { ctx.setTransform(1, 0, 0, 1, 0, 0); ctx.clearRect(0, 0, n, n); } }
/* p: x, y, loop (it has one), pts (its line, or the dot alone), key (another one when the line is) */
export function paint(look, i, p, s, compact, beats, n) {
  const z = sheets[i];
  if (z.key !== p.key) { z.key = p.key; z.near = field(p.pts); }
  c = z.art ??= fresh();
  sized(c, n); c.setTransform(n / 360, 0, 0, n / 360, 0, 0);
  DRAW[look](i, { ...p, near: z.near }, s, compact, beats);
  if (look === "vector") {
    const half = z.half ??= fresh(), small = z.small ??= fresh(), a = Math.ceil(n / 2), b = Math.ceil(n / 5);
    sized(half, a); half.drawImage(c.canvas, 0, 0, a, a);
    sized(small, b); small.drawImage(half.canvas, 0, 0, b, b);
    c.setTransform(1, 0, 0, 1, 0, 0); c.globalCompositeOperation = "destination-over"; c.globalAlpha = .6;
    c.drawImage(small.canvas, 0, 0, n, n);
    c.globalCompositeOperation = "source-over"; c.globalAlpha = 1;
  }
}
export function lay(g, i, x, y, size) {
  if (sheets[i].art) g.drawImage(sheets[i].art.canvas, x, y, size, size);
}

/* what is drawn over it: the line while a finger is there, where it has just been, and the dot; all in units of the sheet, on the page's canvas */
export function over(g, look, i, p, compact) {
  c = g;
  const L = LOOKS[look], a = hueOf(look, i) === L.fg ? L.ac : hueOf(look, i), z = compact ? 1.65 : 1, ramp = L.ramp[i], u = p.x * 360, v = 360 - p.y * 360;
  c.lineJoin = c.lineCap = "round";
  if (p.loop && p.pts.length > 1) {
    const flat = p.pts.map((q) => [q[0] * 360, 360 - q[1] * 360]);
    if (look === "vector") {                                  // the redesign keeps a dotted line there
      const n = flat.length, part = max(2, floor(n / 8));
      c.setLineDash([.1, 6 * z]);
      for (let k = 0; k < n - 1; k += part) opacity(.8, () => path(flat.slice(k, k + part + 1), ramp[round(k / n * (STEPS - 1))], 2.1 * z));
      c.setLineDash([]);
    }
    if (p.line > .004) opacity(p.line, () => { path(flat, L.bg, 6.2 * z); along(p.pts, true, ramp, 3 * z); });
  }
  if (p.dot < .004) return;
  opacity(p.dot, () => {
    if (!p.held) for (const [x, y, f] of p.tail) opacity(.7 * f, () => circ(x * 360, 360 - y * 360, (1 + 5 * f) * z, a));
    const r = (13 + 3 * p.s) * z;
    circ(u, v, r + 2.8 * z, L.bg); circ(u, v, r + z, L.fg); circ(u, v, r - 1.5 * z, L.bg);
    if (p.held) { circ(u, v, r - 3 * z, a, 3.4 * z); circ(u, v, 2 * z, a); }
    else { circ(u, v, r - 2 * z, a); circ(u, v, 3.5 * z, look === "index" ? ink : dark); }
    if (p.caught) circ(u, v, r + 12 * z, a, 2.5 * z);
  });
}
/* the marks round one square up close */
export function marks(g, look, i, u, x, y, size) {
  c = g;
  const L = LOOKS[look];
  if (look !== "surface") {
    for (const a of [0, 1]) for (const b of [0, 1]) {
      const tx = x + size / 2 + (a ? 180 : -180) * u, ty = y + b * size;
      if (look === "vector") path([[tx + 9 * u * (a ? -1 : 1), ty], [tx, ty], [tx, ty + (b ? -9 : 9) * u]], blue, 2 * u);
      else { line(tx - 4 * u, ty, tx + 4 * u, ty, ink, 1.1 * u); line(tx, ty - 4 * u, tx, ty + 4 * u, ink, 1.1 * u); }
    }
    return;
  }
  const k = size / 360;
  c.save(); c.translate(x, y); c.scale(k, k);
  c.setLineDash([4, 4]); line(11, 0, 11, 356, "#969896"); line(24, 355, 290, 355, "#969896"); c.setLineDash([]);
  for (let j = 0; j < 6; j++) opacity(.15 + .17 * j, () => { c.fillStyle = pale; c.fillRect(300 + j * 10, 350, 9, 10); });
  c.translate(0, 349); c.rotate(-PI / 2); c.fillStyle = pale; c.textBaseline = "alphabetic";
  c.font = "700 18px Grotesk, sans-serif"; c.textAlign = "left"; c.fillText(L.art[i], 0, 1);
  c.font = "10px Draft, monospace"; c.textAlign = "right"; c.fillText(`${MESH[0][0][i]} × ${MESH[0][1][i]}  GRID`, 333, 1);
  c.restore();
}
/* the bar that plays, as the firmware reads it: 0 nothing, 1 soft, 2 a hit, 3 loud */
export function strip(g, look, u, right, y, steps, now) {
  const L = LOOKS[look];
  steps.forEach((s, k) => { const on = k === now, h = (on ? 14 : [3, 6, 10, 12][s]) * u; g.fillStyle = on ? L.ac : s > 1 ? L.fg : L.faint; g.fillRect(right - (16 - k) * 10 * u, y - h / 2, 7 * u, h); });
}
export function clock(g, look, r, step, kick, waits) {
  c = g;
  const L = LOOKS[look];
  circ(0, 0, r, L.bg); circ(0, 0, r - .5, L.fg, 1);
  ring(0, 0, 16, r * .76, -PI / 2).forEach(([u, w], k) => circ(u, w, k === step ? 3.3 : k % 4 ? 1.4 : 2.1, k === step ? L.ac : k % 4 ? L.lo : L.fg));
  if (waits) circ(0, 0, 10, L.ac, 1.5);
  circ(0, 0, 4 + 4 * clamp(kick), waits ? L.ac : L.fg);
}
