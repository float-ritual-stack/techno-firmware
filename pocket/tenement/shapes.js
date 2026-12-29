/* SPDX-License-Identifier: MPL-2.0 */
/* Pictures from lf1m's own SVG generator, EP0CH (svg-generation-of-fun: generators/ansiTerminal.ts, families/classicMoire.ts, synthScope.ts and
 * opArtExtras.ts). Its geometry, its cells and its palettes, drawn on the page's canvas so that the four dials bend it and the six sounds move it
 * while it runs; the generator itself writes a finished SVG, whose motion knows nothing of either. The same p as world() in worlds.js.
 *   LOW TIDE   36 / AMBER TIDE       TIDE: where the horizon is   DRIPS: its rain   PULL: how far the swells drag   FOG: the shade glyphs roll in
 *   SINE WALL  08 / MOIRE            BARS: how many lines         BEND: how far the two sets are turned and pulled apart
 *                                    EDGE: soft and broad, or thin and hard         GAP: the void, which the kick opens
 *   PLATTER    47 / SIDE A           THUMB: the arm comes in and leans on it, and it slows   FLUFF: dust   WARP: how it lies   GROOVE: how far the groove swings
 *   BUNKER     43 / THE CANOPY       PRESS: the roof comes down   SLABS: how many rings   HATCH: the light at the end opens   HALL: how far off it is
 *   WOE        45 / VEGA             LIMP: every other row lurches   BLOCKS: how many cubes   RUBBER: the bulge, which the hits push   SULK: it sinks and greys
 *   NOCTURNAL  35 / VIOLET SKYLINE   SWARM: windows lit, and what flies   DUSK: the last light, or the stars   SKIN: the water the town stands in   AWAY: how far
 *   BASEMENT   46 / PHOSPHOR TUNNEL  STEAM: the glow, and what the beam leaves behind   LEAK: sparks run off it   DROP: how many turns, how deep   BURY: it sinks and dims
 * Every piece is drawn in seven colors at most, and each belongs to a sound (HUES): the dials of that sound turn it, thicken its lines and break them
 * (look.js, by way of p.looks; p.weight: every line, by the mixer's WEIGHT).
 * OPENS: the scenes that open on theirs. The others open on world()'s, and this one is a tap away */
export const SHAPED = { 0: "36 / AMBER TIDE", 1: "08 / MOIRÉ", 3: "47 / SIDE A", 4: "43 / THE CANOPY", 5: "45 / VEGA", 6: "35 / VIOLET SKYLINE", 7: "46 / PHOSPHOR TUNNEL" };
export const OPENS = [0, 1];
const { sin, cos, min, max, abs, floor, round, ceil, sqrt, exp, hypot, atan2, PI } = Math, TAU = 2 * PI;
const clamp = (v, a = 0, b = 1) => min(b, max(a, v)), mix = (a, b, w) => a + (b - a) * w;
const chance = (a, b) => { let h = Math.imul(a, 374761393) ^ Math.imul(b, 668265263) + 1013904223; h = Math.imul(h ^ h >>> 13, 1274126177); return ((h ^ h >>> 16) & 4095) / 4096; };
const AMBER = { bg: "#04060e", stop1: "#ffff55", stop2: "#ff5555", stop3: "#aa5500", accent: "#ffffff", ink: "#aaaaaa", grid: "#555555", bloom: "#1f1309" };
const MOIRE = { bg: "#0d1020", stop1: "#ff4fa3", stop2: "#8a6cff", stop3: "#39d5d0", ink: "#e9e4da" };
let g, was = 0, L = [], heavy = 1;
const PLAIN = { thick: 1, size: 1, strong: 1, far: 1, depth: 0, dye: (c) => c, dash() {}, solid() {}, wave: () => 1 }, KICK = 0, LOW = 1, DUST = 2, VOICE = 3, METAL = 4, AIR = 5;
const HUES = [{ stop1: LOW, stop2: VOICE, stop3: METAL, grid: AIR }, { stop1: METAL, stop2: DUST, stop3: AIR }, null, { label: KICK, wave: [LOW, VOICE, KICK] }, { stops: [LOW, VOICE, METAL] }, { stops: [LOW, DUST, METAL], lens: VOICE }, { pink: VOICE, blue: DUST, deep: LOW, edge: [METAL, METAL, METAL] }, { green: VOICE, deep: LOW, cyan: DUST, grid: METAL, hot: KICK }];
const dyed = (C, scene) => { const to = { ...C }, of = HUES[scene]; for (const k in of) to[k] = Array.isArray(of[k]) ? of[k].map((l, i) => L[l].dye(C[k][i])) : L[of[k]].dye(C[k]); return to; };
const run = { sway: 0, fall: 0, fog: 0, turn: 0, out: 0, wave: 0, spin: 0, flow: 0, flip: 0, fly: 0, beam: 0, leak: 0 };   // what goes on by itself: added up, so that a dial changes its speed and never its place
const lamps = Array.from({ length: 6 }, () => new Float32Array(16)), FALL = [6, 3, 7, 5, 3.5, 4];   // the wall's sixteen columns

export function shaped(ctx, scene, p) {
  g = ctx; L = p.looks ?? Array(6).fill(PLAIN); heavy = p.weight ?? 1; const dt = clamp((p.now - was) / 1000, 0, .1); was = p.now;
  g.save(); g.beginPath(); g.rect(p.x, p.y, p.w, p.h); g.clip(); g.translate(p.x, p.y); g.imageSmoothingEnabled = false;
  ({ 0: tide, 1: moire, 3: record, 4: canopy, 5: vega, 6: skyline, 7: scope })[scene](p, dt); g.globalAlpha = 1; g.restore();
}

/* ---- the door's cells: 18 by 32, half blocks, and the shades of CP437 as dithers */
const tiles = new Map();
function shade(level, color, px) {                          // light, medium, dark
  const q = max(1, round(px)), id = level + color + q;
  if (!tiles.has(id)) {
    if (tiles.size > 40) tiles.clear();
    const t = document.createElement("canvas"), ph = level === 2 ? 4 : 8; t.width = 4 * q; t.height = ph * q; const c = t.getContext("2d"); c.fillStyle = color;
    for (const [a, b, w, h] of [[[0, 0, 2, 2], [2, 4, 2, 2]], [[0, 0, 2, 2], [2, 2, 2, 2]], [[2, 0, 2, 4], [0, 2, 2, 2], [0, 4, 2, 4], [2, 6, 2, 2]]][level - 1]) c.fillRect(a * q, b * q, w * q, h * q);
    tiles.set(id, g.createPattern(t, "repeat"));
  }
  return tiles.get(id);
}
const boxes = new Map();                                    // rectangles of one paint and one brightness are one shape
const box = (paint, a, x, y, w, h) => { const k = round(20 * clamp(a)); if (!k || w <= 0 || h <= 0) return; let m = boxes.get(paint); if (!m) boxes.set(paint, m = []); (m[k] ??= []).push(x, y, w, h); };
function flush() {
  for (const [paint, m] of boxes) { g.fillStyle = paint; m.forEach((l, k) => { g.globalAlpha = k / 20; g.beginPath(); for (let i = 0; i < l.length; i += 4) g.rect(l[i], l[i + 1], l[i + 2], l[i + 3]); g.fill(); }); }
  boxes.clear(); g.globalAlpha = 1;
}
function disc(cx, cy, r, cw, hh, paint, a, floor_) {        // a disc in half blocks
  for (let k = floor((cy - r) / hh); k * hh < cy + r; k++) {
    const d = (k + .5) * hh - cy; if (abs(d) >= r || k * hh >= floor_) continue;
    const half = sqrt(r * r - d * d), c0 = round((cx - half) / cw), c1 = round((cx + half) / cw); box(paint, a, c0 * cw, k * hh, (c1 - c0) * cw, hh);
  }
}

function tide({ v, lit, now, w, h, u, clear = 1 }, dt) {
  const [kick, low, dust, voice, metal, air] = lit, C = dyed(AMBER, 0), t = now / 1000, room = h * clear;
  const px = max(1, round(1.15 * max(u, h / 900) * 2) / 2), cw = 9 * px, ch = 16 * px, hh = ch / 2, cols = ceil(w / cw), rows = ceil(h / ch);
  run.sway += dt * mix(.12, 1.5, v[2]); run.fall += dt * (5 + 5 * v[2]); run.fog += dt * (.5 + 1.2 * air);
  const light = g.createRadialGradient(.62 * w, .28 * room, 0, .62 * w, .28 * room, .8 * max(w, room)); light.addColorStop(0, C.bloom); light.addColorStop(1, C.bg); g.fillStyle = light; g.fillRect(0, 0, w, h);
  const fc = round(.62 * cols), level = mix(.93, .1, v[0]) * room / ch, horizon = floor(2 * level) / 2, sea = horizon * ch, mr = min(.17 * w, .15 * room) * (1 + .07 * air + .1 * kick) * L[VOICE].size * L[VOICE].far, mx = fc * cw, my = .3 * room;
  for (let i = 0; i < cols * .9; i++) {                     // the stars, which the dust sets off
    const y = floor(chance(i, 2) * (rows * .5)) * ch + hh, on = chance(i, 5) < .3, blink = chance(i, floor(t * 5)) < dust ? 1 : 0;
    if (y < sea - ch) box(on ? C.ink : C.grid, (on ? .7 : .8) * (1 - .8 * v[3]) + blink, floor(chance(i, 1) * cols) * cw + 3.5 * px, y - px, 2 * px, 2 * px);
  }
  disc(mx, my, mr * (1.35 + .5 * voice), cw, hh, shade(1, C.stop3, px), .75 + .25 * voice, h);
  disc(mx, my, mr, cw, hh, C.stop2, 1 - .35 * v[3], h);
  flush();
  g.fillStyle = C.bg; g.globalAlpha = .82; g.fillRect(0, sea, w, h - sea); g.globalAlpha = 1;   // what the water closes over is still down there
  box(C.stop3, 1, 0, sea, w, px * (1 + 2 * metal)); if (metal > .1) box(C.stop1, metal, 0, sea, w, px);
  const lines = max(1, rows - horizon), ys = new Float32Array(cols + 2);
  for (let l = 0; l < lines; l++) {                         // the swells: each its own wave, a line of half blocks without a break
    const a = mix(.12, .85, v[2]) * (1 + .04 * min(l, 12)) + .4 * low * (l % 2 ? .4 : 1), fq = .18 + .05 * (l % 9), way = l % 2 ? 1 : -1, drag = way * (2 * sin(TAU * t / (3 + .7 * (l % 8))) + 9 * v[2] * kick), base = horizon + .8 + l;
    for (let c = 0; c < cols + 2; c++) ys[c] = base + a * sin((c - 1 - drag) * fq + 6 * chance(l, 11) + way * run.sway * (1 + .1 * (l % 5)));
    const by = l % 2 ? C.stop1 : C.stop3, own = L[l % 2 ? LOW : METAL], lamp = own.strong * (l % 2 ? .5 + .2 * low + .4 * kick : .75 + .5 * low) * mix(1, .72, l / rows);
    for (let c = 0, from = 0, k0 = 0, k1 = -1, ink = ""; c <= cols; c++) {
      let a0 = 0, a1 = -1, i = "";
      if (c < cols) { const k = floor(2 * ys[c + 1]), m0 = (k + floor(2 * ys[c])) / 2, m1 = (k + floor(2 * ys[c + 2])) / 2; a0 = min(k, ceil(min(m0, m1))); a1 = max(k, floor(max(m0, m1))); a0 = max(a0, 2 * horizon); i = abs(c - fc) < mr / cw * .75 + .3 * l ? C.accent : by; }
      if (a0 !== k0 || a1 !== k1 || i !== ink || (own.depth > .02 && c % 3 === 0)) { if (k1 >= k0) box(ink, ink === C.accent ? .42 + .36 * voice : lamp * own.wave(from / 24, l / 8), from * cw, k0 * hh, (c - from) * cw, (k1 - k0 + 1) * hh); from = c; k0 = a0; k1 = a1; ink = i; }
    }
    for (let k = 0; k < 2 + l / 2; k++) if (chance(l * 31 + k, floor(t * 3 + chance(k, l))) < .45 + .5 * voice) box(C.stop2, .9, (fc - 1 - floor(l / 2) + floor(chance(l, k + 40) * (3 + l))) * cw, (base + .4) * ch, 2 * cw, px * (1 + voice));
  }
  flush();
  const many = 1 + round((cols * .75 - 1) * v[1] ** 1.4);   // the rain, a column each: a bright head, and a tail of shade
  for (let i = 0; i < many; i++) {
    const speed = .6 + .8 * chance(i, 3), long = 2 * (rows + 6), at = run.fall * speed * 2 + chance(i, 1) * long, n = floor(at / long), head = floor(at % long), c = floor(chance(i, n) * cols), into = 2 * horizon + floor(chance(i, n + 7) * (2 * rows - 2 * horizon) * .6), len = 3 + floor(5 * chance(i, 4) * L[DUST].far ** 2);
    for (let k = 0; k < len; k++) { const y = head - k; if (y >= 0 && y < into) box(k ? k < 3 ? C.stop2 : shade(2, C.stop3, px) : C.accent, 1, c * cw + 3.5 * px, y * hh, 2 * px, hh); }
    const gone = head - into; if (gone >= 0 && gone < 6) for (const s of [-1, 1]) box(gone < 3 ? C.accent : C.stop2, 1 - gone / 7, (c + s * (gone + 1)) * cw, into * hh, cw, max(px, hh / 3));
  }
  if (v[3] > .02) for (let r = 0; r < rows; r++) for (let c = 0; c < cols; c += 2) {   // the fog, thickest at the water
    const near = exp(-(((r - horizon) / (2 + 15 * v[3])) ** 2)), q = .5 + .28 * sin(c * .11 + r * .5 + run.fog) + .22 * sin(c * .047 - r * .31 - .6 * run.fog), f = near * v[3] * 1.5 * (q + .35 * air) - .18;
    if (f > .06) box(shade(f > .62 ? 3 : f > .34 ? 2 : 1, f > .62 ? C.grid : C.stop3, px), .55 + .35 * v[3], c * cw, r * ch, 2 * cw, ch);
  }
  flush();
  g.fillStyle = "#000"; g.globalAlpha = .3; g.beginPath(); for (let y = 2 * px; y < h; y += 3 * px) g.rect(0, y, w, px); g.fill(); g.globalAlpha = 1;   // one line in three is dark
}

/* ---- two sets of lines that disagree */
function moire({ v, lit, now, step, w, h, u, clear = 1 }, dt) {
  const [kick, low, dust, voice, metal, air] = lit, C = dyed(MOIRE, 1), room = h * clear, big = max(w, room), unit = max(u, min(w, room) / 620), col = step & 15;
  run.turn += dt * mix(.05, .22, v[1]); run.out += dt * (.12 + .5 * voice); run.wave += dt * (.25 + .9 * low);
  lamps.forEach((row, l) => { for (let i = 0; i < 16; i++) row[i] *= exp(-FALL[l] * dt); row[col] = max(row[col], lit[l]); });
  const bend = v[1], gap = mix(58, 8.5, v[0] ** .4) * unit, thin = mix(6.5, 1, v[2] ** .5) * unit * heavy, hard = mix(.55, 1.25, v[2]), curl = clamp(2.2 * bend), rot = mix(0, 26, bend) + mix(.6, 5, bend) * sin(run.turn);
  const x1 = w * mix(.5, .62, bend), y1 = room * .5, apart = mix(.02, .34, bend) * w, x2 = x1 - apart * (1 + .25 * sin(.7 * run.turn)), y2 = y1 + room * mix(0, .2, bend) * sin(.43 * run.turn + 1);
  g.fillStyle = C.bg; g.fillRect(0, 0, w, h);
  const aura = g.createRadialGradient(x2, y2, 0, x2, y2, .75 * big); aura.addColorStop(0, C.stop1 + "66"); aura.addColorStop(.45, C.stop2 + "44"); aura.addColorStop(1, C.bg + "00"); g.globalAlpha = .45 + .4 * air; g.fillStyle = aura; g.fillRect(0, 0, w, h); g.globalAlpha = 1;
  const line = (c, a, wide, f, l, whole) => { const k = L[l] ?? PLAIN; a = clamp(a * k.strong); if (a < .02) return; g.strokeStyle = c; g.globalAlpha = a; g.lineWidth = wide * k.thick; if (!whole) k.dash(g, 2 * unit); g.beginPath(); f(); g.stroke(); if (!whole) k.solid(g); }, next = () => { g.stroke(); g.beginPath(); };   // (a stroke a line, as in the SVG: they add up where they cross, and it is quicker than one shape of all)
  const far = hypot(w, h) / 2 + gap, grating = (deg, c, a, pitch, l) => {
    const q = deg * PI / 180, cs = cos(q), sn = sin(q); line(c, a, thin, () => { for (let d = -ceil(far / pitch) * pitch; d <= far; d += pitch) { const x = w / 2 + d * cs, y = h / 2 + d * sn; g.moveTo(x + far * sn, y - far * cs); g.lineTo(x - far * sn, y + far * cs); next(); } }, l, true);   // (never broken: the moiré is in the two of them being whole)
  };
  grating(rot * .5, C.stop1, (.5 + .5 * metal) * hard, gap, METAL);
  grating(-rot * .425 - 3.5 * bend, C.stop3, (.44 + .5 * air) * hard, gap * mix(1.03, .94, bend), AIR);
  const n = round(mix(5, 30, v[0])), amp = (8 + 90 * bend + 60 * low) * unit;   // the waves across it
  for (let part = 0; part < 3; part++) line([C.stop1, C.stop3, C.stop2][part], (.34 + .5 * low) * hard * curl, thin * .8, () => {
    for (let i = part; i < n; i += 3) { const y = h * (.02 + .96 * i / (n - 1)), f = i / n * PI * 3 + run.wave; g.moveTo(-20, y); g.bezierCurveTo(.5 * x1, y + amp * sin(f), x1 + .45 * (w - x1), y - amp * cos(f), w + 20, y); next(); }
  }, LOW);
  const reach = hypot(w, h) * .72, wide = gap * 1.45, off = run.out % 1 * wide;   // rings round two poles, going outward
  line(C.stop1, (.46 + .54 * voice) * hard * curl, thin * .85, () => { for (let r = off + .01; r < reach; r += wide) { g.moveTo(x1 + r, y1); g.arc(x1, y1, r, 0, TAU); next(); } }, VOICE);
  line(C.stop3, (.42 + .4 * voice) * hard * curl, thin * .85, () => { for (let r = off * .94 + .01; r < reach; r += wide * .94) { g.moveTo(x2 + r, y2); g.arc(x2, y2, r, 0, TAU); next(); } }, VOICE);
  g.globalAlpha = 1; const dim = g.createRadialGradient(x1, y1, 0, x1, y1, .85 * big); dim.addColorStop(0, C.bg + "00"); dim.addColorStop(.5, C.bg + "33"); dim.addColorStop(1, C.bg + "dd"); g.fillStyle = dim; g.fillRect(0, 0, w, h);
  g.globalCompositeOperation = "color-dodge";               // its read head: the sixteen columns burn where something plays in them
  for (let i = 0; i < 16; i++) { const a = clamp(.75 * max(lamps[4][i], lamps[2][i], .8 * lamps[0][i], .8 * lamps[3][i]) * (.6 + .5 * v[0])); if (a < .04) continue; const e = round(100 * a); g.fillStyle = `rgb(${e},${e},${e})`; g.fillRect(w * i / 16, 0, w / 16 + .5, h); }
  g.globalCompositeOperation = "source-over";
  const hole = (r, x, y, c, a) => { g.globalAlpha = 1; g.fillStyle = C.bg; g.beginPath(); g.arc(x, y, r, 0, TAU); g.fill(); line(c, a, 1.3 * unit * heavy, () => g.arc(x, y, r, 0, TAU)); };
  for (let i = 0; i < 5; i++) { const q = run.turn * (.3 + .4 * chance(i, 5)) + TAU * chance(i, 1), r = min(w, room) * mix(.22, .5, chance(i, 2)); hole((5 + 14 * chance(i, 3)) * unit * (1 + .9 * dust), x1 + r * cos(q), y1 + r * sin(q), C.stop2, .8); }
  const open = min(w, room) * .56 * v[3] ** 1.6 * mix(.8, 1.12, kick) + min(w, room) * .02 * kick;
  if (open > 2) { hole(open, x1, y1, C.ink, .9); g.setLineDash([4 * unit, 6 * unit]); g.lineDashOffset = -40 * run.turn * unit; line(C.stop3, .68, unit, () => g.arc(x1, y1, open * (1.24 + .2 * kick), 0, TAU)); g.setLineDash([]); }
  g.globalAlpha = 1;
}

/* ---- a record, and the arm on it */
const VINYL = { bg: "#0b0a0d", disc: "#151318", groove: "#4a434c", sheen: "#cfc6b8", label: "#d7301f", print: "#f6d9d4", wave: ["#1d4e9e", "#f2b705", "#d7301f"], arm: "#c9c4bb", dark: "#6d6862", ink: "#ece6d9" };
const loudness = (q) => { const f = (q * 4.6) % 1; return clamp(min(f / .07, (1 - f) / .1)) * (.7 + .3 * sin(37 * q * 4.6) * sin(11.3 * q * 4.6)) * (1 - .55 * exp(-(((f - .55) / .05) ** 2))); };
function record({ v, lit, step, w, h, u, clear = 1 }, dt) {
  const [kick, low, dust, voice, metal, air] = lit, C = dyed(VINYL, 3), room = h * clear, R = min(w * .47, room * .5), cx = w * .46, cy = room * .53, lean = v[0], slow = mix(1, .12, lean) * (1 - .5 * lean * kick);
  run.spin += dt * 2.6 * slow; run.wave += dt * .5;
  g.fillStyle = C.bg; g.fillRect(0, 0, w, h);
  g.fillStyle = C.ink; g.globalAlpha = .1; g.beginPath(); for (let y = 8 * u; y < h; y += 15 * u) for (let x = 8 * u; x < w; x += 15 * u) g.rect(x, y, 1.4 * u, 1.4 * u); g.fill();   // the dots under it
  const n = 90, amp = R * mix(.75, .55, clear);                // the side's own wave, behind it: the sounds that play are what is loud
  C.wave.forEach((c, k) => { const own = L[[LOW, VOICE, KICK][k]]; g.fillStyle = c; g.globalAlpha = .5 + .4 * [low, voice, kick][k]; g.beginPath(); for (let i = 0; i < n; i++) { const a = amp * [1, .66, .36][k] * (.12 + .88 * [low, voice, kick][k]) * loudness((i / n + run.spin * .01) % 1) * (.62 + .38 * chance(i, 5)) * own.wave(i / 15) * own.size + 1; g.rect(w * i / n, cy - a, w / n * .6, 2 * a); } g.fill(); });
  const flat = 1 - .5 * v[2], wob = v[2] ** 2.2 * .085, tip = v[2] * .5, cs = cos(tip), sn = sin(tip);   // warped: it lies at an angle, and its edge goes up and down as it turns
  const at = (r, q) => { const z = r * wob * sin(2 * (q - run.spin)) + r * .5 * wob * sin(3 * (q - run.spin) + 1), x = r * cos(q), y = r * sin(q) * flat - z * 2.2; return [cx + x * cs - y * sn, cy + x * sn + y * cs]; };
  const ring = (r, wave) => { for (let i = 0; i <= 72; i++) { const q = TAU * i / 72, [x, y] = at(wave ? wave(r, q) : r, q); g[i ? "lineTo" : "moveTo"](x, y); } };
  const pen = (c, a, wide) => { g.strokeStyle = c; g.globalAlpha = clamp(a); g.lineWidth = wide * heavy; };
  g.globalAlpha = .5; g.fillStyle = "#000"; g.save(); g.translate(R * .03, R * .06); g.beginPath(); ring(R * 1.01); g.fill(); g.restore();
  g.globalAlpha = 1; g.fillStyle = C.disc; g.beginPath(); ring(R); g.fill(); pen(C.sheen, .35, 1.3 * u); g.stroke();
  const turns = 26, pitch = R * .58 / turns, swing = v[3] ** 1.5 * pitch * 2.4 * (1 + .8 * voice);
  const glint = g.createConicGradient ? g.createConicGradient(-2.45 + tip, cx, cy) : null;   // the light stays where it is while the record turns under it
  if (glint) for (const [o, a] of [[0, 1], [.05, .25], [.1, 0], [.4, 0], [.45, .25], [.5, 1], [.55, .25], [.6, 0], [.9, 0], [.95, .25], [1, 1]]) glint.addColorStop(o, `rgba(207,198,184,${a})`);
  for (let k = 0; k < turns; k++) {
    const r = R * .96 - pitch * k, l = loudness(k / turns), sung = k === (step & 15) + 5, wave = (r, q) => r + swing * (.3 + l) * (.62 * sin(9 * (q - run.spin) + k) + .38 * sin(17 * (q - run.spin) + 1.3 * k)) + pitch * .2 * l * sin(23 * (q - run.spin));
    if (k % 6 === 5) continue;                              // between the tracks
    g.beginPath(); ring(r, wave); pen(C.groove, .55 + .4 * l, 1.1 * u * L[LOW].thick); L[LOW].dash(g, u); g.stroke();
    if (glint && k & 1) { pen(glint, .85 + .15 * air, 1.3 * u * L[LOW].thick); g.stroke(); }
    L[LOW].solid(g);
    if (sung && voice + low > .15) { pen(C.wave[1], .35 + .65 * max(voice, .7 * low), 2 * u * L[VOICE].thick); L[VOICE].dash(g, u); g.stroke(); L[VOICE].solid(g); }
  }
  const RL = R * .33; g.globalAlpha = 1; g.fillStyle = C.label; g.beginPath(); ring(RL * (1 + .05 * kick) * mix(.94, 1.06, L[KICK].long ?? .5)); g.fill(); pen(C.print, .5, u); g.beginPath(); ring(RL * .92); ring(RL * .36); g.stroke();
  for (const [rf, wf, a0, a1] of [[.7, .09, 0, 3.4], [.58, .06, .2, 2.7], [.48, .06, .4, 2.1]]) { pen(C.print, .85, RL * wf); g.beginPath(); for (let q = a0, i = 0; q < a1; i++) { const e = q + .08 + .22 * chance(i, a1 * 10 | 0); for (let j = 0; j <= 3; j++) g[j ? "lineTo" : "moveTo"](...at(RL * rf, run.spin + mix(q, e, j / 3))); q = e + .07; } g.stroke(); }
  { const [ax, ay] = at(RL * .62, run.spin - 1.4), q = run.spin; g.save(); g.translate(ax, ay); g.rotate(q + tip); g.scale(1, flat); g.globalAlpha = 1; g.fillStyle = C.print; g.font = `bold ${RL * .5}px sans-serif`; g.textAlign = "center"; g.textBaseline = "middle"; g.fillText("A", 0, 0); g.restore(); }
  g.fillStyle = C.bg; g.globalAlpha = 1; g.beginPath(); g.arc(cx, cy, RL * .09, 0, TAU); g.fill();
  g.fillStyle = "#efe8dc"; for (const big of [0, 1]) { g.globalAlpha = big ? .85 : .5 + .5 * dust; g.beginPath(); for (let i = big; i < 300 * v[1]; i += 2) { const [x, y] = at(R * sqrt(chance(i, 2)) * .97, TAU * chance(i, 1) + run.spin), s = (big ? 1.5 + 2.2 * dust : 1 + chance(i, 3)) * u; g.rect(x, y, s * (1 + 3 * chance(i, 4)), s); } g.fill(); }
  if (v[1] > .3) { pen("#efe8dc", .55 * v[1], u); g.beginPath(); for (let i = 0; i < 26 * v[1]; i++) { const [x, y] = at(R * (.4 + .55 * chance(i, 12)), TAU * chance(i, 11) + run.spin), l = (6 + 12 * chance(i, 13)) * u, q = TAU * chance(i, 14); g.moveTo(x, y); g.quadraticCurveTo(x + l * cos(q), y + l * sin(q), x + l * cos(q + 1.6 + dust), y + l * sin(q + 1.6)); } g.stroke(); }   // hairs
  const px = min(w - R * .1, cx + R * 1.02), py = cy - R * .82, [sx, sy] = at(R * mix(.93, .42, lean), -.05 + .5 * lean), hop = (1 - lean) * 5 * u * metal, ex = sx, ey = sy - hop, mx = (px + ex) / 2 + R * .13, my = (py + ey) / 2 + R * .02, thick = R * mix(.022, .06, lean);
  const arm = (dx, dy) => { g.beginPath(); g.moveTo(px + (px - mx) * .28 + dx, py + (py - my) * .28 + dy); g.lineTo(px + dx, py + dy); g.quadraticCurveTo(mx + dx, my + dy, ex + dx, ey + dy); g.stroke(); }; g.lineCap = "round";
  pen("#000", .45, thick * 1.5); arm(R * .03, R * .05); pen("#1c1a1f", 1, thick * 1.4 + 1.5 * u); arm(0, 0); pen(C.arm, 1, thick); arm(0, 0); pen("#fff", .4, thick * .28); arm(-thick * .18, -thick * .18);
  g.globalAlpha = 1; g.fillStyle = "#1c1a1f"; g.beginPath(); g.arc(px, py, R * .1, 0, TAU); g.fill(); g.fillStyle = C.dark; g.beginPath(); g.arc(px, py, R * .055, 0, TAU); g.fill();
  g.save(); g.translate(ex, ey); g.rotate(atan2(ey - my, ex - mx) - PI / 2 + .42); const q = 1 + 1.1 * lean; g.fillStyle = C.dark; g.fillRect(-R * .035 * q, -R * .06 * q, R * .07 * q, R * .12 * q); g.restore();
  const press = g.createRadialGradient(ex, ey, 0, ex, ey, R * (.15 + .35 * lean)); press.addColorStop(0, `rgba(215,48,31,${(.15 + .5 * lean) * (.4 + .6 * kick)})`); press.addColorStop(1, "rgba(215,48,31,0)"); g.fillStyle = press; g.fillRect(0, 0, w, h);
}

/* ---- square rings with teeth, going into a small lit square */
const CANOPY = { bg: "#0b0b0f", stops: ["#7a5bff", "#ff3fb4", "#ff3b4a"], cloth: "#efe8dc" };
function canopy({ v, lit, step, w, h, u, clear = 1 }, dt) {
  const [kick, low, dust, voice, metal, air] = lit, C = dyed(CANOPY, 4), room = h * clear, cx = w * .5, cy = room * mix(.47, .62, v[0]), big = hypot(w, h) * .62;
  run.flow = (run.flow + dt * (.22 + .5 * low)) % 2; run.turn += dt * .08;
  g.fillStyle = C.bg; g.fillRect(0, 0, w, h);
  const paint = g.createLinearGradient(0, 0, w, h); C.stops.forEach((c, i) => paint.addColorStop(i / 2, c));
  const rot = .07 + .05 * sin(run.turn) + .02 * kick, cs = cos(rot), sn = sin(rot), flat = mix(1, .2, v[0]) * (1 - .12 * kick);   // the roof: all that is over the light is pressed flat
  const rings = mix(5, 25, v[1]), deep = mix(1, 2.9, v[3]), end = big * mix(.3, .035, v[3]), pr = end * mix(.75, 1, v[2]);
  const size = (k) => end + (big * 1.25 - end) * (k / rings) ** deep;
  const teeth = 9, put = (r, side, q, out) => { let x = q * r, y = -(r + out); for (let s = 0; s < side; s++) [x, y] = [-y, x]; const X = x * cs - y * sn, Y = x * sn + y * cs; return [cx + X, cy + (Y < 0 ? Y * flat : Y)]; };
  const edge = (r, tooth, back) => { for (let s = 0; s < 4; s++) { const side = back ? 3 - s : s; for (let i = 0; i <= 2 * teeth; i++) { const j = back ? 2 * teeth - i : i, a = put(r, side, j / teeth - 1, j & 1 ? tooth : 0); g[s + i ? "lineTo" : "moveTo"](...a); } } g.closePath(); };
  const bite = mix(.12, .5, .35 + .4 * metal + .5 * ((L[METAL].long ?? .5) - .5));
  for (let k = ceil(rings / 2) * 2 + 2; k >= -2; k -= 2) {     // from the outside in: a ring of cloth, and the dark after it
    const at = k - run.flow, r1 = size(max(0, at + 1)), r0 = size(max(0, at)); if (r1 - r0 < .4 || r0 > big * 1.3) continue;
    const near = clamp(at / rings), hit = (k >> 1) % 8 === (step >> 1 & 7) ? 1 : 0;
    g.fillStyle = paint; g.globalAlpha = clamp(mix(.95, .42, near) * (.62 + .25 * kick + .3 * hit * max(metal, voice))); g.beginPath(); edge(r1, (r1 - r0) * bite); edge(r0, (r1 - r0) * bite, true); g.fill();
    g.strokeStyle = C.cloth; g.globalAlpha = clamp(.14 + .7 * hit * metal + .2 * air); g.lineWidth = u * L[METAL].thick * heavy; L[METAL].dash(g, u); g.beginPath(); edge(r1, (r1 - r0) * bite); g.stroke(); L[METAL].solid(g);
  }
  g.fillStyle = "#000"; g.globalAlpha = .28; g.beginPath(); for (let y = 0; y < h; y += 5 * u) g.rect(0, y, w, 1.6 * u); g.fill();   // its knit
  const sq = (r, f) => { g.beginPath(); for (let s = 0; s < 4; s++) g[s ? "lineTo" : "moveTo"](...put(r, s, -1, 0)); g.closePath(); g[f](); };
  g.globalAlpha = 1; g.fillStyle = C.bg; sq(end * 1.02, "fill"); g.strokeStyle = C.cloth; g.lineWidth = u * L[VOICE].thick * heavy; for (let k = 0; k < 5; k++) { g.globalAlpha = .5; sq(pr * .76 ** (k + run.flow / 2 % 1), "stroke"); }
  const open = pr * mix(.06, .92, v[2]), glow = g.createRadialGradient(cx, cy, 0, cx, cy, open * 2 + big * .55 * v[2] + 20 * u); glow.addColorStop(0, `rgba(255,226,214,${.35 + .4 * v[2] + .25 * voice})`); glow.addColorStop(.4, `rgba(255,120,150,${.22 * v[2] + .12 * voice})`); glow.addColorStop(1, "rgba(255,63,180,0)");
  g.globalAlpha = 1; g.fillStyle = "#ffe3da"; g.globalAlpha = .75 + .25 * voice; sq(open, "fill"); g.globalAlpha = 1; g.fillStyle = glow; g.fillRect(0, 0, w, h);
  g.fillStyle = C.cloth; g.beginPath(); for (let i = 0; i < 40; i++) if (chance(i, floor(run.flow * 6)) < dust) { const r = size(rings * chance(i, 3)), [x, y] = put(r, i & 3, 2 * chance(i, 4) - 1, 0); g.rect(x, y, 3 * u, 3 * u); } g.globalAlpha = .9; g.fill();   // teeth that catch the light
  const over = g.createLinearGradient(0, 0, 0, cy); over.addColorStop(0, `rgba(6,5,9,${.9 * v[0]})`); over.addColorStop(1, "rgba(6,5,9,0)"); g.globalAlpha = 1; g.fillStyle = over; g.fillRect(0, 0, w, cy);
}

/* ---- cubes that are only three faces each, over a bulge */
const VEGA = { bg: [11, 11, 15], stops: [[215, 48, 31], [226, 160, 8], [29, 78, 158]], lens: [226, 44, 30] };
function vega({ v, lit, step, w, h, u, clear = 1 }, dt) {
  const [kick, low, dust, voice, metal, air] = lit, C = dyed(VEGA, 5), room = h * clear, short = min(w, room), R = short * mix(.17, .05, v[1] ** .7), fx = w * .5, fy = room * mix(.48, .66, v[3]), S3 = sqrt(3);
  run.flip += dt * (.35 + .5 * low);
  g.fillStyle = "#0b0b0f"; g.fillRect(0, 0, w, h);
  const reach = short * .55, force = (.1 + 1.25 * v[2]) * (1 + .1 * sin(run.flip)) * mix(1, 1 + .6 * max(kick, .7 * voice), .3 + .7 * v[2]), limp = step & 4 ? 1 : -1, sulk = v[3] ** 1.6, lurch = v[0] * R * 1.5 * (.45 + .55 * kick) * limp;
  const put = (x, y, r) => { const lx = x + (r & 1 ? lurch : -lurch * .35), d2 = lx * lx + y * y, k = 1 + force * exp(-d2 / (reach * reach)), sag = sulk * short * .3 * (lx / short) ** 2 * 1.6; return [fx + lx * k * (1 + .18 * sulk), fy + y * k * (1 - .42 * sulk) + sag]; };
  const many = mix(.34, 1.5, v[1]) * short, rows = ceil((room * .75 + fy) / (1.5 * R)) + 1, cols = ceil(w / (S3 * R)) + 2;   // few: a heap in the dark. Many: all of the wall
  const cube = Array.from({ length: 6 }, (_, i) => [cos(-PI / 2 + i * PI / 3) * R, sin(-PI / 2 + i * PI / 3) * R]);
  const lens = short * (.2 + .05 * kick), rgb = (c, l) => { const m = l < 1 ? c.map((e, i) => mix(C.bg[i], e, l)) : c.map((e) => mix(e, 255, l - 1)), y = .3 * m[0] + .5 * m[1] + .2 * m[2]; return `rgb(${m.map((e) => round(mix(e, y * .8, .75 * sulk))).join()})`; };
  g.lineWidth = 1; g.lineJoin = "round";
  for (let r = -rows; r <= rows; r++) for (let q = -cols; q <= cols; q++) {
    const x = S3 * R * (q + (r & 1) / 2), y = 1.5 * R * r, d = hypot(x, y); if (d > many * (.9 + .2 * chance(q, r))) continue;
    const c = put(x, y, r); if (c[0] < -3 * R || c[0] > w + 3 * R || c[1] < -3 * R || c[1] > h + 3 * R) continue;
    const s = [1, 3, 2, 4, 5][((q + 2 * r) % 5 + 5) % 5], own = L[s], small = min(1, own.size * own.far), e = cube.map(([a, b]) => put(x + a * small, y + b * small, r)), inside = d < lens * (1 + .25 * sin(3 * atan2(y, x) + .4 * run.flip)), hit = lit[s] * (chance(q, r + 9 * (step >> 2)) < .5 ? 1 : .25);
    const f = clamp((c[0] / w + c[1] / room) / 2) * 2, i = min(1, floor(f)), base = own.dye(inside ? C.lens : C.stops[i].map((a, k) => mix(a, C.stops[i + 1][k], f - i))), dim = mix(1.12, .62, clamp(d / (short * .9))) * (1 - .35 * sulk);
    const wave = .5 + .5 * sin(run.flip * 1.7 - d / short * 7), turn = inside ? 1 - wave : wave;   // which of its faces has the light: that is what turns it over
    const tone = [mix(.42, 1.45, turn), .8, mix(1.05, .26, turn)];
    [[5, 0, 1], [3, 4, 5], [1, 2, 3]].forEach((n, k) => { g.fillStyle = g.strokeStyle = rgb(base, min(1.75, tone[k] * dim * own.strong * (.8 + .2 * kick) * mix(1, own.wave(x / short, y / short), .7) + .75 * hit)); g.beginPath(); g.moveTo(...c); for (const j of n) g.lineTo(...e[j]); g.closePath(); g.fill(); g.stroke(); });
  }
  const pall = g.createLinearGradient(0, 0, 0, room); pall.addColorStop(0, `rgba(11,11,15,${.95 * sulk})`); pall.addColorStop(1, "rgba(11,11,15,0)"); g.fillStyle = pall; g.fillRect(0, 0, w, room);
}

/* ---- a town at night, in the door's cells */
const VIOLET = { bg: "#04060e", pink: "#ff55ff", blue: "#5555ff", deep: "#aa00aa", accent: "#ffffff", ink: "#aaaaaa", grid: "#555555", body: ["#150415", "#26052c", "#390438"], edge: ["#3b0a3f", "#5a0a5e", "#780279"] };
function skyline({ v, lit, step, now, w, h, u, clear = 1 }, dt) {
  const [kick, low, dust, voice, metal, air] = lit, C = dyed(VIOLET, 6), t = now / 1000, room = h * clear, px = max(.5, round(.66 * max(u, h / 900) * 4) / 4), cw = 9 * px, ch = 16 * px, hh = ch / 2, cols = ceil(w / cw), rows = ceil(h / ch), near = mix(1, .3, v[3]);
  run.fly += dt * (.35 + 1.1 * dust); run.sway += dt * (.6 + 2 * v[2]);
  const shore = round(mix(.8, .66, v[2]) * room / ch), sky = g.createLinearGradient(0, 0, 0, shore * ch), red = 1 - v[1]; sky.addColorStop(0, C.bg); sky.addColorStop(.45, C.bg); sky.addColorStop(1, `rgb(${round(4 + 150 * red)},${round(6 + 10 * red)},${round(14 + 120 * red)})`); g.fillStyle = C.bg; g.fillRect(0, 0, w, h); g.fillStyle = sky; g.fillRect(0, 0, w, shore * ch);
  for (let i = 0; i < cols * 2.4; i++) if (chance(i, 8) < v[1]) { const on = chance(i, 5) < .3, blink = chance(i, floor(t * 4)) < air ? 1 : 0; box(on ? C.blue : C.ink, .45 + .4 * chance(i, 6) + blink, floor(chance(i, 1) * cols) * cw + 3.5 * px, floor(chance(i, 2) * shore) * ch + hh, 2 * px, 2 * px); }
  const mr = min(.17 * w, .14 * room) * L[KICK].size * L[KICK].far * mix(1, .55, v[3]) * (1 + .07 * kick), mx = .72 * w, my = shore * ch * mix(.24, .6, red);
  disc(mx, my, mr * (1.4 + .4 * voice), cw, hh, shade(1, C.deep, px), .5 + .5 * voice, shore * ch); disc(mx, my, mr, cw, hh, C.pink, .55 + .3 * red + .15 * kick, shore * ch); flush();
  const tops = new Float32Array(cols + 1).fill(shore);
  for (let far = 0; far < 3; far++) {                       // three rows of it, the nearest last
    const tall = shore * near * [1.02, .82, .6][far]; let c = -floor(3 * chance(far, 1)), i = 0, mast = { top: rows };
    while (c < cols) {
      const bw = max(2, round((3 + 7 * chance(i, 20 + far)) * mix(.45, 1, near))), mid = exp(-((((c + bw / 2) / cols - [.3, .7, .45][far]) / .3) ** 2)), bh = max(1, round(tall * (.2 + .5 * chance(i, 30 + far) + .34 * mid))), top = shore - bh, beat = (i + far) % 6 === (step >> 2) % 6 ? kick : 0;
      box(C.body[far], 1, c * cw, top * ch, bw * cw, bh * ch); box(C.edge[far], 1, c * cw, top * ch, bw * cw, px * (1 + 2 * beat)); if (beat > .1) box(C.pink, beat, c * cw, top * ch, bw * cw, px * 1.5);
      if (top < mast.top) mast = { c: c + (bw >> 1), top }; for (let k = max(0, c); k < min(cols, c + bw); k++) tops[k] = min(tops[k], top);
      for (let y = top + 1; y < shore; y++) for (let x = c + 1; x < c + bw - 1; x++) {
        const id = far * 7919 + i * 131 + x * 17, roll = chance(id, y); if (roll > mix(.03, .6, v[0])) continue;
        const kind = chance(id, y + 500), wake = lit[[1, 2, 3, 4, 5][floor(5 * kind)]], blink = chance(id, floor(t * 1.5) + y) < .06 ? .2 : 1; box(kind < .16 ? C.accent : kind < .45 ? C.blue : C.pink, (.36 + .22 * far + .6 * wake) * blink * L[[1, 2, 3, 4, 5][floor(5 * kind)]].wave(x / 12, y / 9), x * cw + 2 * px, y * ch + 5 * px, 5 * px, 6 * px);
      }
      c += bw + (chance(i, 40 + far) < .3 ? 1 : 0); i++;
    }
    flush(); if (far === 1) { box(C.ink, .8, mast.c * cw + 4 * px, (mast.top - 3) * ch, px, 3 * ch); box(C.pink, .3 + .7 * max(metal, step % 8 < 1 ? 1 : 0), mast.c * cw + 2.5 * px, (mast.top - 3) * ch - 3 * px, 4 * px, 4 * px); flush(); }
  }
  g.fillStyle = "#0a0412"; g.fillRect(0, shore * ch, w, h);   // the water, tight as a skin: it has the town in it, and the voice shakes it
  for (let y = shore; y < rows; y++) for (const half of [0, 1]) {
    const d = y - shore + half / 2, sw = round((v[2] * 5 + .5) * sin(d * 1.3 - 2 * run.sway) * (.25 + voice + .5 * low)), up = shore - d * mix(2.2, .9, v[2]);
    for (let c = 0, from = -1; c <= cols; c++) { const in_ = c < cols && tops[clamp(c + sw, 0, cols - 1)] < up; if (in_ && from < 0) from = c; if (!in_ && from >= 0) { box((y * 2 + half) % 2 ? C.deep : C.edge[1], L[LOW].wave(d / 5) * clamp((.3 + .55 * v[2]) * (1 - .55 * d / max(1, rows - shore)) + .3 * voice), from * cw, y * ch + half * hh, (c - from) * cw, hh * .55); from = -1; } }
    if (chance(y, half + 3) < .7) box(C.pink, .35 + .5 * voice, mx - mr * (.7 + .5 * chance(y, half)) + sw * cw, y * ch + half * hh, mr * (1.1 + chance(y, 9)), hh * .4);
  }
  box(C.pink, .4 + .6 * low, 0, shore * ch, w, px); flush();
  const many = 160 * v[0] ** 1.3;                           // and what flies, round the mast light and the moon
  for (let i = 0; i < many; i++) { const s = .3 + .7 * chance(i, 3), r = (.08 + .5 * chance(i, 4)) * mix(1, .55, v[3]) * (1 + .5 * dust), x = mx + w * r * sin(run.fly * s + TAU * chance(i, 1)), y = my + room * .55 * r * sin(run.fly * s * 1.37 + TAU * chance(i, 2)), q = chance(i, floor(t * 9)) < .5 ? 0 : px; if (y > shore * ch) continue; const X = round(x / px) * px, Y = round(y / px) * px; box(i % 5 ? C.accent : C.pink, .5 + .5 * dust, X - 2 * px, Y - q, 2 * px, px); box(i % 5 ? C.accent : C.pink, .5 + .5 * dust, X + px, Y - q, 2 * px, px); box(C.accent, .5 + .5 * dust, X, Y, px, px); }
  flush(); g.fillStyle = "#000"; g.globalAlpha = .3; g.beginPath(); for (let y = 2 * px; y < h; y += 3 * px) g.rect(0, y, w, px); g.fill();
}

/* ---- a figure on a scope's glass, many times over and each smaller */
const PHOS = { bg: "#04060e", green: "#55ff55", cyan: "#55ffff", deep: "#00aa00", hot: "#d8ffd8", grid: "#3f5a4a" };
function scope({ v, lit, now, w, h, u, clear = 1 }, dt) {
  const [kick, low, dust, voice, metal, air] = lit, C = dyed(PHOS, 7), room = h * clear, S = min(w * .96, room * .92), half = S / 2, cx = w / 2, cy = room / 2;
  run.beam += dt * (.35 + .5 * low); run.leak += dt * (.5 + voice);
  g.fillStyle = C.bg; g.fillRect(0, 0, w, h); const aura = g.createRadialGradient(cx, cy, S * .2, cx, cy, S * .95); aura.addColorStop(0, `rgba(40,150,140,${.2 + .3 * v[0] + .12 * kick})`); aura.addColorStop(1, "rgba(4,6,14,0)"); g.fillStyle = aura; g.fillRect(0, 0, w, h);
  const plate = (r, c, e) => { g.fillStyle = c; g.beginPath(); g.roundRect ? g.roundRect(cx - r, cy - r, 2 * r, 2 * r, r * .09) : g.rect(cx - r, cy - r, 2 * r, 2 * r); g.fill(); if (e) { g.strokeStyle = e; g.lineWidth = u; g.stroke(); } };
  plate(half, "#12161c", "#2b343c"); const r = half * .9; plate(r, "#030805", "#1a241e"); g.save(); g.clip();
  g.strokeStyle = C.grid; g.lineWidth = u * .8 * L[METAL].thick * heavy; g.globalAlpha = .45 + .4 * metal; g.beginPath(); for (let i = -4; i <= 4; i++) { g.moveTo(cx + r * i / 5, cy - r); g.lineTo(cx + r * i / 5, cy + r); g.moveTo(cx - r, cy + r * i / 5); g.lineTo(cx + r, cy + r * i / 5); } for (let i = -25; i <= 25; i++) { g.moveTo(cx + r * i / 25, cy - 3 * u); g.lineTo(cx + r * i / 25, cy + 3 * u); g.moveTo(cx - 3 * u, cy + r * i / 25); g.lineTo(cx + 3 * u, cy + r * i / 25); } g.stroke();
  const turns = round(mix(2, 20, v[2])), am = mix(.25, .94, v[2]), sunk = v[3], size = r * .86 * L[VOICE].size * mix(1, .5, sunk) * (1 + .08 * kick), oy = cy + r * .5 * sunk, tilt = .42 + .25 * sin(.23 * run.beam), ct = cos(tilt), st = sin(tilt), nrm = 1.25 / (ct + st), dim = 1 - .45 * sunk;
  const at = (q, k) => { const f = 1 - am * k, th = q + .5 * run.beam + 1.1 * k * v[2], X = sin(th), Z = cos(th), Y = sin(2 * q + .35 * run.beam * .6), n = 1 + (.012 + .05 * low) * sin(9 * q + 6 * run.beam) + .05 * air * (chance(q * 50 | 0, now / 40 | 0) - .5); return [cx + X * f * size * n, oy - (Y * ct - Z * st) * nrm * f * size * n + r * .1 * k * sunk]; };
  const N = 48, trace = new Path2D(), blur = new Path2D(), total = turns * N; let last;
  for (let i = 0; i <= total; i++) { last = at(TAU * i / N, i / total); trace[i ? "lineTo" : "moveTo"](...last); if (floor(i / N) % 3 === 0) blur[i % N ? "lineTo" : "moveTo"](...last); }
  g.lineJoin = "round"; g.globalCompositeOperation = "lighter";
  for (const [c, a, wide] of [[C.deep, .1 + .34 * v[0], 5 + 22 * v[0]], [C.green, .16 + .26 * v[0], 3 + 6 * v[0]], [C.green, .62 + .3 * voice, 1.4], [C.hot, .12 + .5 * kick, .8]]) { g.strokeStyle = c; g.globalAlpha = clamp(a * dim); g.lineWidth = wide * u * L[VOICE].thick * heavy; if (wide < 2) L[VOICE].dash(g, u); g.stroke(wide > 4 ? blur : trace); L[VOICE].solid(g); }
  for (let i = 0; i < 26 * v[0]; i++) { const f = run.leak * (.1 + .12 * chance(i, 7)) + chance(i, 8), k = floor(f), a = f - k, R = (20 + 70 * a) * u, x = cx + r * (2 * chance(i, k) - 1) * .8, y = oy + r * (.5 - 1.5 * a), q = g.createRadialGradient(x, y, 0, x, y, R); q.addColorStop(0, `rgba(85,255,140,${(.11 + .14 * air) * v[0] * min(1, 5 * a) * (1 - a)})`); q.addColorStop(1, "rgba(85,255,140,0)"); g.globalAlpha = 1; g.fillStyle = q; g.fillRect(x - R, y - R, 2 * R, 2 * R); }
  const head = at(TAU * turns * (run.beam * .4 % 1), run.beam * .4 % 1); g.globalAlpha = 1; g.fillStyle = C.hot; g.beginPath(); g.arc(head[0], head[1], (2.5 + 5 * kick) * u, 0, TAU); g.fill();
  g.strokeStyle = C.cyan; g.lineWidth = 1.7 * u * L[DUST].thick * heavy; g.lineCap = "round"; g.globalAlpha = .55 + .45 * max(dust, voice); g.beginPath();   // it leaks: light runs off the figure, and lies at the foot of the glass
  const foot = cy + r * .95; for (let i = 0; i < 1 + 44 * v[1]; i++) { const f = run.leak * (.45 + .4 * chance(i, 3)) + chance(i, 4), k = floor(f), a = f - k, [x, y] = at(TAU * chance(i, k), am * chance(i, k + 3) * .5), Y = mix(y, foot, a * a); if (a > .93) { g.moveTo(x - 9 * u, foot); g.lineTo(x + 9 * u, foot); } else { g.moveTo(x, Y); g.lineTo(x, min(foot, Y + (4 + 22 * a) * u * L[DUST].far)); } } g.stroke();
  if (v[1] > .05) { g.fillStyle = C.cyan; g.globalAlpha = .2 + .25 * voice; const lie = r * .16 * v[1]; g.beginPath(); g.moveTo(cx - r, foot + r * .1); for (let i = 0; i <= 40; i++) g.lineTo(cx - r + 2 * r * i / 40, foot - lie + 3 * u * sin(i * .7 + 3 * run.leak) * (1 + 2 * voice)); g.lineTo(cx + r, foot + r * .1); g.fill(); }
  g.globalCompositeOperation = "source-over"; if (sunk > .02) { const e = g.createLinearGradient(0, cy - r, 0, cy + r * .5); e.addColorStop(0, `rgba(2,4,3,${.96 * sunk})`); e.addColorStop(.6, `rgba(2,4,3,${.75 * sunk})`); e.addColorStop(1, "rgba(2,4,3,0)"); g.globalAlpha = 1; g.fillStyle = e; g.fillRect(cx - r, cy - r, 2 * r, 1.5 * r); g.strokeStyle = C.deep; g.lineWidth = u; for (let k = 0; k < 13 * sunk; k++) { g.globalAlpha = .25 + .04 * k + .2 * low; g.beginPath(); for (let i = 0; i <= 40; i++) g[i ? "lineTo" : "moveTo"](cx - r + 2 * r * i / 40, cy - r + r * .085 * (k + 1) + 5 * u * sin(.16 * i + .6 * k)); g.stroke(); } }
  g.globalAlpha = 1; const glass = g.createLinearGradient(cx - r, cy - r, cx + r * .2, cy + r * .4); glass.addColorStop(0, "rgba(255,255,255,.07)"); glass.addColorStop(.6, "rgba(255,255,255,0)"); g.fillStyle = glass; g.fillRect(cx - r, cy - r, 2 * r, 2 * r);
  g.fillStyle = "#000"; g.globalAlpha = .28; g.beginPath(); for (let y = cy - r; y < cy + r; y += 3 * u) g.rect(cx - r, y, 2 * r, u); g.fill(); g.restore();
}
