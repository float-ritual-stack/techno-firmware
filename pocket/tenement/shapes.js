/* SPDX-License-Identifier: MPL-2.0 */
/* Two scenes wear pictures from lf1m's own SVG generator, EP0CH (svg-generation-of-fun: generators/ansiTerminal.ts and families/classicMoire.ts).
 * Its geometry, its cells and its palettes, drawn on the page's canvas so that the four dials bend it and the six sounds move it while it runs;
 * the generator itself writes a finished SVG, whose motion knows nothing of either. The same p as world() in worlds.js.
 *   LOW TIDE   36 / AMBER TIDE    TIDE: where the horizon is   DRIPS: its rain   PULL: how far the swells drag   FOG: the shade glyphs roll in
 *   SINE WALL  08 / MOIRE         BARS: how many lines         BEND: how far the two sets are turned and pulled apart
 *                                 EDGE: soft and broad, or thin and hard         GAP: the void, which the kick opens */
export const SHAPED = { 0: "36 / AMBER TIDE", 1: "08 / MOIRÉ" };
const { sin, cos, min, max, abs, floor, round, ceil, sqrt, exp, hypot, PI } = Math, TAU = 2 * PI;
const clamp = (v, a = 0, b = 1) => min(b, max(a, v)), mix = (a, b, w) => a + (b - a) * w;
const chance = (a, b) => { let h = Math.imul(a, 374761393) ^ Math.imul(b, 668265263) + 1013904223; h = Math.imul(h ^ h >>> 13, 1274126177); return ((h ^ h >>> 16) & 4095) / 4096; };
const AMBER = { bg: "#04060e", stop1: "#ffff55", stop2: "#ff5555", stop3: "#aa5500", accent: "#ffffff", ink: "#aaaaaa", grid: "#555555", bloom: "#1f1309" };
const MOIRE = { bg: "#0d1020", stop1: "#ff4fa3", stop2: "#8a6cff", stop3: "#39d5d0", ink: "#e9e4da" };
let g, was = 0;
const run = { sway: 0, fall: 0, fog: 0, turn: 0, out: 0, wave: 0 };   // what goes on by itself: added up, so that a dial changes its speed and never its place
const lamps = Array.from({ length: 6 }, () => new Float32Array(16)), FALL = [6, 3, 7, 5, 3.5, 4];   // the wall's sixteen columns

export function shaped(ctx, scene, p) {
  g = ctx; const dt = clamp((p.now - was) / 1000, 0, .1); was = p.now;
  g.save(); g.beginPath(); g.rect(p.x, p.y, p.w, p.h); g.clip(); g.translate(p.x, p.y); g.imageSmoothingEnabled = false;
  (scene ? moire : tide)(p, dt); g.restore();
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
  const [kick, low, dust, voice, metal, air] = lit, C = AMBER, t = now / 1000, room = h * clear;
  const px = max(1, round(1.15 * max(u, h / 900) * 2) / 2), cw = 9 * px, ch = 16 * px, hh = ch / 2, cols = ceil(w / cw), rows = ceil(h / ch);
  run.sway += dt * mix(.12, 1.5, v[2]); run.fall += dt * (5 + 5 * v[2]); run.fog += dt * (.5 + 1.2 * air);
  const light = g.createRadialGradient(.62 * w, .28 * room, 0, .62 * w, .28 * room, .8 * max(w, room)); light.addColorStop(0, C.bloom); light.addColorStop(1, C.bg); g.fillStyle = light; g.fillRect(0, 0, w, h);
  const fc = round(.62 * cols), level = mix(.93, .1, v[0]) * room / ch, horizon = floor(2 * level) / 2, sea = horizon * ch, mr = min(.17 * w, .15 * room) * (1 + .07 * air + .1 * kick), mx = fc * cw, my = .3 * room;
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
    const by = l % 2 ? C.stop1 : C.stop3, lamp = (l % 2 ? .5 + .2 * low + .4 * kick : .75 + .5 * low) * mix(1, .72, l / rows);
    for (let c = 0, from = 0, k0 = 0, k1 = -1, ink = ""; c <= cols; c++) {
      let a0 = 0, a1 = -1, i = "";
      if (c < cols) { const k = floor(2 * ys[c + 1]), m0 = (k + floor(2 * ys[c])) / 2, m1 = (k + floor(2 * ys[c + 2])) / 2; a0 = min(k, ceil(min(m0, m1))); a1 = max(k, floor(max(m0, m1))); a0 = max(a0, 2 * horizon); i = abs(c - fc) < mr / cw * .75 + .3 * l ? C.accent : by; }
      if (a0 !== k0 || a1 !== k1 || i !== ink) { if (k1 >= k0) box(ink, ink === C.accent ? .42 + .36 * voice : lamp, from * cw, k0 * hh, (c - from) * cw, (k1 - k0 + 1) * hh); from = c; k0 = a0; k1 = a1; ink = i; }
    }
    for (let k = 0; k < 2 + l / 2; k++) if (chance(l * 31 + k, floor(t * 3 + chance(k, l))) < .45 + .5 * voice) box(C.stop2, .9, (fc - 1 - floor(l / 2) + floor(chance(l, k + 40) * (3 + l))) * cw, (base + .4) * ch, 2 * cw, px * (1 + voice));
  }
  flush();
  const many = 1 + round((cols * .75 - 1) * v[1] ** 1.4);   // the rain, a column each: a bright head, and a tail of shade
  for (let i = 0; i < many; i++) {
    const speed = .6 + .8 * chance(i, 3), long = 2 * (rows + 6), at = run.fall * speed * 2 + chance(i, 1) * long, n = floor(at / long), head = floor(at % long), c = floor(chance(i, n) * cols), into = 2 * horizon + floor(chance(i, n + 7) * (2 * rows - 2 * horizon) * .6), len = 3 + floor(5 * chance(i, 4));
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
  const [kick, low, dust, voice, metal, air] = lit, C = MOIRE, room = h * clear, big = max(w, room), unit = max(u, min(w, room) / 620), col = step & 15;
  run.turn += dt * mix(.05, .22, v[1]); run.out += dt * (.12 + .5 * voice); run.wave += dt * (.25 + .9 * low);
  lamps.forEach((row, l) => { for (let i = 0; i < 16; i++) row[i] *= exp(-FALL[l] * dt); row[col] = max(row[col], lit[l]); });
  const bend = v[1], gap = mix(58, 8.5, v[0] ** .4) * unit, thin = mix(6.5, 1, v[2] ** .5) * unit, hard = mix(.55, 1.25, v[2]), curl = clamp(2.2 * bend), rot = mix(0, 26, bend) + mix(.6, 5, bend) * sin(run.turn);
  const x1 = w * mix(.5, .62, bend), y1 = room * .5, apart = mix(.02, .34, bend) * w, x2 = x1 - apart * (1 + .25 * sin(.7 * run.turn)), y2 = y1 + room * mix(0, .2, bend) * sin(.43 * run.turn + 1);
  g.fillStyle = C.bg; g.fillRect(0, 0, w, h);
  const aura = g.createRadialGradient(x2, y2, 0, x2, y2, .75 * big); aura.addColorStop(0, C.stop1 + "66"); aura.addColorStop(.45, C.stop2 + "44"); aura.addColorStop(1, C.bg + "00"); g.globalAlpha = .45 + .4 * air; g.fillStyle = aura; g.fillRect(0, 0, w, h); g.globalAlpha = 1;
  const line = (c, a, wide, f) => { a = clamp(a); if (a < .02) return; g.strokeStyle = c; g.globalAlpha = a; g.lineWidth = wide; g.beginPath(); f(); g.stroke(); }, next = () => { g.stroke(); g.beginPath(); };   // (a stroke a line, as in the SVG: they add up where they cross, and it is quicker than one shape of all)
  const far = hypot(w, h) / 2 + gap, grating = (deg, c, a, pitch) => {
    const q = deg * PI / 180, cs = cos(q), sn = sin(q); line(c, a, thin, () => { for (let d = -ceil(far / pitch) * pitch; d <= far; d += pitch) { const x = w / 2 + d * cs, y = h / 2 + d * sn; g.moveTo(x + far * sn, y - far * cs); g.lineTo(x - far * sn, y + far * cs); next(); } });
  };
  grating(rot * .5, C.stop1, (.5 + .5 * metal) * hard, gap);
  grating(-rot * .425 - 3.5 * bend, C.stop3, (.44 + .5 * air) * hard, gap * mix(1.03, .94, bend));
  const n = round(mix(5, 30, v[0])), amp = (8 + 90 * bend + 60 * low) * unit;   // the waves across it
  for (let part = 0; part < 3; part++) line([C.stop1, C.stop3, C.stop2][part], (.34 + .5 * low) * hard * curl, thin * .8, () => {
    for (let i = part; i < n; i += 3) { const y = h * (.02 + .96 * i / (n - 1)), f = i / n * PI * 3 + run.wave; g.moveTo(-20, y); g.bezierCurveTo(.5 * x1, y + amp * sin(f), x1 + .45 * (w - x1), y - amp * cos(f), w + 20, y); next(); }
  });
  const reach = hypot(w, h) * .72, wide = gap * 1.45, off = run.out % 1 * wide;   // rings round two poles, going outward
  line(C.stop1, (.46 + .54 * voice) * hard * curl, thin * .85, () => { for (let r = off + .01; r < reach; r += wide) { g.moveTo(x1 + r, y1); g.arc(x1, y1, r, 0, TAU); next(); } });
  line(C.stop3, (.42 + .4 * voice) * hard * curl, thin * .85, () => { for (let r = off * .94 + .01; r < reach; r += wide * .94) { g.moveTo(x2 + r, y2); g.arc(x2, y2, r, 0, TAU); next(); } });
  g.globalAlpha = 1; const dim = g.createRadialGradient(x1, y1, 0, x1, y1, .85 * big); dim.addColorStop(0, C.bg + "00"); dim.addColorStop(.5, C.bg + "33"); dim.addColorStop(1, C.bg + "dd"); g.fillStyle = dim; g.fillRect(0, 0, w, h);
  g.globalCompositeOperation = "color-dodge";               // its read head: the sixteen columns burn where something plays in them
  for (let i = 0; i < 16; i++) { const a = clamp(.75 * max(lamps[4][i], lamps[2][i], .8 * lamps[0][i], .8 * lamps[3][i]) * (.6 + .5 * v[0])); if (a < .04) continue; const e = round(100 * a); g.fillStyle = `rgb(${e},${e},${e})`; g.fillRect(w * i / 16, 0, w / 16 + .5, h); }
  g.globalCompositeOperation = "source-over";
  const hole = (r, x, y, c, a) => { g.globalAlpha = 1; g.fillStyle = C.bg; g.beginPath(); g.arc(x, y, r, 0, TAU); g.fill(); line(c, a, 1.3 * unit, () => g.arc(x, y, r, 0, TAU)); };
  for (let i = 0; i < 5; i++) { const q = run.turn * (.3 + .4 * chance(i, 5)) + TAU * chance(i, 1), r = min(w, room) * mix(.22, .5, chance(i, 2)); hole((5 + 14 * chance(i, 3)) * unit * (1 + .9 * dust), x1 + r * cos(q), y1 + r * sin(q), C.stop2, .8); }
  const open = min(w, room) * .56 * v[3] ** 1.6 * mix(.8, 1.12, kick) + min(w, room) * .02 * kick;
  if (open > 2) { hole(open, x1, y1, C.ink, .9); g.setLineDash([4 * unit, 6 * unit]); g.lineDashOffset = -40 * run.turn * unit; line(C.stop3, .68, unit, () => g.arc(x1, y1, open * (1.24 + .2 * kick), 0, TAU)); g.setLineDash([]); }
  g.globalAlpha = 1;
}
