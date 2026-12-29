// SPDX-License-Identifier: MPL-2.0
// DESIRE LINES, the ground. Roads are right-angled lines on a grid; one square takes one sixteenth to walk, and every
// corner is a hit. Where a walker is depends only on the step and the shape, so a side pushed out and back
// brings the groove back with it. No sound and no picture in here (tests/roads.mjs runs it alone).
// After PATHS in lf1m's techno-breakout: distance is time, every nth visit goes somewhere else, the fog walks too.

const COLS = 12, ROWS = 15;                            // squares; crossings go 0..COLS, 0..ROWS
const NTH = [1, 2, 3, 4, 5, 7], MAX_ROADS = 8, MAX_SIDES = 6;
const clampX = x => Math.max(0, Math.min(COLS, x)), clampY = y => Math.max(0, Math.min(ROWS, y));
const same = (a, b) => a[0] === b[0] && a[1] === b[1];
const dist = (a, b) => Math.abs(a[0] - b[0]) + Math.abs(a[1] - b[1]);
const mod = (a, n) => ((a % n) + n) % n;

// Drops what isn't a corner. A turn on the spot is one: the walker goes back the way it came.
function normal(pts, closed) {
  let p = [], again = true;
  pts.forEach((q, i) => {                               // a wall pulled off its own line gets a corner, never a slant
    const b = i ? pts[i - 1] : closed ? pts[pts.length - 1] : q; if (b[0] !== q[0] && b[1] !== q[1]) p.push([q[0], b[1]]); p.push([q[0], q[1]]);
  });
  while (again && p.length > 1) {
    again = false;
    for (let i = 0; i < p.length; i++) {
      const end = !closed && (i === 0 || i === p.length - 1), n = p[(i + 1) % p.length], b = p[mod(i - 1, p.length)];
      if ((closed || i < p.length - 1) && same(p[i], n)) { p.splice(closed || i > 0 ? i : 1, 1); again = true; break; }
      if (end || p.length < 3) continue;
      const ax = Math.sign(p[i][0] - b[0]), ay = Math.sign(p[i][1] - b[1]), cx = Math.sign(n[0] - p[i][0]), cy = Math.sign(n[1] - p[i][1]);
      if (ax === cx && ay === cy) { p.splice(i, 1); again = true; break; }
    }
  }
  return p;
}
function lengthOf(pts, closed) { let n = 0; for (let i = 1; i < pts.length; i++) n += dist(pts[i - 1], pts[i]); return closed && pts.length > 1 ? n + dist(pts[pts.length - 1], pts[0]) : n; }

// A finger's stairs become fewer, longer walls: a jog of one square between two walls going the same way is ironed out.
function tidy(pts, closed) {
  let p = normal(pts, closed);
  for (let guard = 0; guard < 80 && p.length > 4; guard++) {
    const n = p.length, at = i => p[mod(i, n)]; let best = -1, score = 99;
    for (let i = 0; i < n; i++) {
      if (!closed && (i < 1 || i > n - 3)) continue;
      const a = at(i - 1), b = at(i), c = at(i + 1), d = at(i + 2);
      if (dist(b, c) !== 1) continue;
      const s1 = [Math.sign(b[0] - a[0]), Math.sign(b[1] - a[1])], s2 = [Math.sign(d[0] - c[0]), Math.sign(d[1] - c[1])];
      if (!same(s1, s2)) continue;
      const s = Math.min(dist(a, b), dist(c, d)); if (s < score) { score = s; best = i; }
    }
    if (best < 0) break;
    const a = mod(best - 1, n), b = best, c = mod(best + 1, n), d = mod(best + 2, n), k = p[b][0] === p[c][0] ? 1 : 0;   // the axis the jog moves along
    if ((dist(p[a], p[b]) <= dist(p[c], p[d]) && (closed || a > 0)) || (!closed && d === n - 1)) { p[a][k] = p[c][k]; p[b][k] = p[c][k]; } else { p[c][k] = p[b][k]; p[d][k] = p[b][k]; }
    p = normal(p, closed);
  }
  return p;
}

// The road under a finger, square by square. It keeps going straight until the finger is clearly somewhere else.
class Trace {
  constructor(x, y) { this.p = [[clampX(Math.round(x)), clampY(Math.round(y))]]; this.axis = -1; this.start = this.p[0]; }
  to(x, y) {
    const f = [clampX(x), clampY(y)];
    for (let guard = 0; guard < 60; guard++) {
      const c = this.p[this.p.length - 1], d = [f[0] - c[0], f[1] - c[1]], far = k => Math.abs(d[k]);
      let k = far(0) >= far(1) ? 0 : 1;
      if (this.axis >= 0 && k !== this.axis && far(k) < 0.85) k = this.axis;
      if (far(k) < 0.6) break;
      const q = [c[0], c[1]]; q[k] += Math.sign(d[k]); this.axis = k;
      if (this.p.length > 1 && same(q, this.p[this.p.length - 2])) this.p.pop(); else this.p.push(q);
    }
    return this;
  }
  // What it would be if the finger left now.
  shape(canClose = true) {
    const e = this.p[this.p.length - 1], s = this.start, raw = lengthOf(this.p, false);
    if (canClose && raw >= 6 && dist(e, s) <= 2 && dist(e, s) < raw / 3) {
      const ways = [[[e[0], s[1]]], [[s[0], e[1]]]].map(w => tidy([...this.p, ...w], true)).sort((a, b) => a.length - b.length);
      if (ways[0].length >= 2 && lengthOf(ways[0], true) >= 4) return { pts: ways[0], closed: true };
    }
    return { pts: tidy(this.p, false), closed: false };
  }
}

// Pushing. `pts` is the shape when the finger landed, so going back is going back exactly.
function pushVertex(pts, closed, i, dx, dy) {
  const n = pts.length, p = pts.map(q => [...q]), nx = clampX(p[i][0] + dx), ny = clampY(p[i][1] + dy);
  for (const j of [i - 1, i + 1]) {
    if (!closed && (j < 0 || j >= n)) continue;
    const m = mod(j, n); if (m === i) continue;
    if (pts[m][1] === pts[i][1]) p[m][1] = ny; else p[m][0] = nx;
  }
  p[i] = [nx, ny]; return p;
}
function pushWall(pts, closed, i, dx, dy) {             // the wall from corner i to the next
  const p = pts.map(q => [...q]), j = (i + 1) % pts.length;
  if (pts[i][1] === pts[j][1]) p[i][1] = p[j][1] = clampY(pts[i][1] + dy); else p[i][0] = p[j][0] = clampX(pts[i][0] + dx);
  return p;
}
function shift(pts, dx, dy) {
  const xs = pts.map(p => p[0]), ys = pts.map(p => p[1]);
  dx = Math.max(-Math.min(...xs), Math.min(COLS - Math.max(...xs), dx)); dy = Math.max(-Math.min(...ys), Math.min(ROWS - Math.max(...ys), dy));
  return pts.map(p => [p[0] + dx, p[1] + dy]);
}

class Ground {
  constructor(rnd = Math.random) { this.rnd = rnd; this.roads = []; this.next = 1; this.fog = { x: 0, y: 0, on: true }; this.bpm = 116; this.wander = true; this.name = ''; }
  get(id) { return this.roads.find(r => r.id === id); }
  sides(id) { return this.roads.filter(r => r.parent === id); }

  add(o) {
    const r = { id: o.id || this.next++, sound: 'hats', level: 0.7, tone: 0.55, tail: 0.4, mute: false, anchor: 0, closed: true, parent: 0, nth: 3, at: 0, ...o };
    if (r.parent ? this.roads.filter(q => q.parent).length >= MAX_SIDES : this.roads.filter(q => !q.parent).length >= MAX_ROADS) return null;
    this.roads.push(r); this.measure(r); return r;
  }
  remove(id) { this.roads = this.roads.filter(r => r.id !== id && r.parent !== id); }

  // Works out where the hits are. Everything that plays or draws reads what this leaves.
  measure(r) {
    const p = r.pts, n = p.length, line = r.closed ? [...p, p[0]] : r.parent ? p : [...p, ...p.slice(0, -1).reverse()];
    r.line = line; r.len = lengthOf(line, false); r.hits = new Map();
    let area = 0; if (r.closed) for (let i = 0; i < n; i++) { const a = p[i], b = p[(i + 1) % n]; area += a[0] * b[1] - b[0] * a[1]; }
    let d = 0;
    const last = r.parent ? line.length : line.length - 1;
    for (let i = r.parent ? 1 : 0; i < last; i++) {     // a side road starts at the turn-off, which is not a corner of its own
      const b = line[i ? i - 1 : line.length - 2], c = line[i], a = line[i + 1] || c;
      if (r.parent || i) d += dist(b, c);
      const cross = (c[0] - b[0]) * (a[1] - c[1]) - (c[1] - b[1]) * (a[0] - c[0]);
      const loud = r.closed ? (cross === 0 || Math.sign(cross) === Math.sign(area) ? 1 : 0.58) : cross === 0 ? 1 : 0.76;
      r.hits.set(d, { x: c[0], y: c[1], loud, to: a, run: dist(c, a), i });
    }
    for (const s of this.sides(r.id)) this.rehang(s, r);
    return r;
  }
  // A side road holds on to its turn-off when the road it leaves is pushed.
  rehang(s, r) {
    const p = this.point(r, Math.min(s.at, r.len - 1)), q = s.pts.map(v => [...v]), o = q[0];
    if (!same(o, p)) {
      const flat = q[0][1] === q[1][1]; q[0] = [...p];
      if (flat) q[1][1] = p[1]; else q[1][0] = p[0];
      const t = normal(q, false); if (t.length > 1) s.pts = t; else return;
    }
    this.measure(s);
  }
  point(r, d) {                                         // where `d` squares along the road is (d may be a fraction)
    const l = r.line; for (let i = 1; i < l.length; i++) { const n = dist(l[i - 1], l[i]); if (d <= n) { const u = n ? d / n : 0; return [l[i - 1][0] + (l[i][0] - l[i - 1][0]) * u, l[i - 1][1] + (l[i][1] - l[i - 1][1]) * u]; } d -= n; }
    return [...l[l.length - 1]];
  }
  along(r, p, near = 0) {                               // how far along the road a crossing is, or -1. The one closest to `near` if it is passed twice
    let best = -1; for (let d = 0; d < r.len; d++) if (same(this.point(r, d), p) && (best < 0 || Math.abs(d - near) < Math.abs(best - near))) best = d; return best;
  }
  reshape(r, pts, asIs = false) {
    const p = normal(pts, r.closed);
    if (p.length < 2 || lengthOf(p, r.closed) < 2) return false;
    if (r.parent) { const at = this.along(this.get(r.parent), p[0], r.at); if (at < 0) return false; r.at = at; }   // the turn-off can slide along the road it leaves
    r.pts = p; if (!asIs) delete r.home; this.measure(r); return true;
  }
  branch(r, at, pts) { return this.add({ parent: r.id, at, pts: normal(pts, false), closed: false, anchor: 0, nth: 3 }); }

  // ---- time
  // Which walkers are on a road at a step: how far along each is, and how far the road has got with its count.
  walkers(r, step) {
    if (!r.parent) { const s = step - r.anchor; return s < 0 ? [] : [s % r.len]; }
    const m = this.get(r.parent), s = step - m.anchor - Math.min(r.at, m.len - 1); if (s < 0) return [];
    const lap = Math.floor(s / m.len), out = [];
    for (let k = lap; k >= 0 && k > lap - 80; k--) { const q = s - k * m.len; if (q > r.len) break; if ((k + 1) % r.nth === 0) out.push(q); }
    return out;
  }
  count(r, step) { const m = this.get(r.parent), s = step - m.anchor - Math.min(r.at, m.len - 1); return s < 0 ? 0 : (Math.floor(s / m.len) + 1) % r.nth; }
  hitsAt(step) {
    const out = [];
    for (const r of this.roads) for (const q of this.walkers(r, step)) {
      const h = r.hits.get(q); if (!h) continue;
      out.push({ road: r, hit: h, loud: h.loud * (r.parent ? 1 - 0.55 * q / r.len : 1), lap: Math.floor((step - r.anchor) / r.len) });
    }
    return out;
  }
  lineUp(step) { for (const r of this.roads) if (!r.parent) r.anchor = step + (r.late || 0) - r.len; }   // a lap ago, so nothing goes quiet

  // The fog has its own two walks, one across and one down, that take a long time to meet again.
  fogAt(step) {
    const back = (v, n) => { v = mod(v, 2 * n); return v > n ? 2 * n - v : v; };
    return [back(COLS * (0.5 - 0.5 * Math.cos(step * 2 * Math.PI / 352)) + this.fog.x, COLS), back(ROWS * (0.5 + 0.45 * Math.sin(step * 2 * Math.PI / 544)) + this.fog.y, ROWS)];
  }
  fogTo(x, y, step) { this.fog.x = this.fog.y = 0; const f = this.fogAt(step); this.fog.x = x - f[0]; this.fog.y = y - f[1]; }
  wet(x, y, step) { if (!this.fog.on) return 0; const f = this.fogAt(step), d = Math.hypot(x - f[0], y - f[1]), u = Math.max(0, 1 - d / 5); return u * u * (3 - 2 * u); }

  // Left alone, one wall of one road moves a square; the next time, it goes home. Never the kick, never one in `hands`.
  stray(hands = 0) {
    const away = this.roads.filter(r => r.home && r.id !== hands);
    if (away.length && (away.length > 1 || this.rnd() < 0.6)) { const r = away[0], h = r.home; if (this.reshape(r, h)) return r; delete r.home; return null; }
    const can = this.roads.filter(r => r.closed && !r.home && !r.mute && r.id !== hands && r.sound !== 'kick'); if (!can.length) return null;
    for (let t = 0; t < 12; t++) {
      const r = can[Math.floor(this.rnd() * can.length)], i = Math.floor(this.rnd() * r.pts.length), d = this.rnd() < 0.5 ? 1 : -1, home = r.pts.map(q => [...q]), n = r.pts.length;
      const p = normal(pushWall(r.pts, true, i, d, d), true); if (p.length !== n || same(p.flat(), home.flat()) || lengthOf(p, true) === r.len) continue;
      if (this.reshape(r, p, true)) { r.home = home; return r; }
    }
    return null;
  }

  // `step` is now: anchors are kept from there, so a saved ground starts again where it was. Leave it out to undo.
  save(step = 0) { return JSON.stringify({ bpm: this.bpm, wander: this.wander, fog: this.fog, name: this.name, next: this.next, roads: this.roads.map(({ line, len, hits, ...r }) => ({ ...r, anchor: r.anchor - step })) }); }
  load(text, step = 0) {
    const d = typeof text === 'string' ? JSON.parse(text) : text;
    Object.assign(this, { bpm: d.bpm, wander: d.wander ?? true, fog: { x: 0, y: 0, on: true, ...d.fog }, name: d.name || '', next: d.next || 1, roads: [] });
    const all = d.roads.map(r => ({ ...r, anchor: (r.anchor ?? r.late ?? 0) + step, pts: r.pts.map(p => [...p]) }));
    for (const r of all.filter(q => !q.parent)) this.add(r); for (const r of all.filter(q => q.parent)) this.add(r);
    this.next = Math.max(this.next, 1 + Math.max(0, ...this.roads.map(r => r.id)));
    return this;
  }
}

const box = (x, y, w, h) => [[x, y], [x + w, y], [x + w, y + h], [x, y + h]];
// Places to start. Few roads each, room to draw. `late` is how many sixteenths behind the bar a walker sets off.
const MAPS = [
  { name: 'Four corners', bpm: 116, roads: [
    { id: 1, sound: 'kick', pts: box(4, 5, 4, 4), level: 0.8, tone: 0.5, tail: 0.5 },
    { id: 2, sound: 'sub', pts: box(2, 10, 5, 3), level: 0.7, tone: 0.45, tail: 0.5, late: 2 },
    { id: 3, sound: 'hats', pts: box(5, 1, 4, 3), level: 0.55, tone: 0.55, tail: 0.5, late: 2 },
    { id: 4, sound: 'rail', parent: 2, at: 5, nth: 3, closed: false, pts: [[7, 10], [11, 10], [11, 6]], level: 0.6, tone: 0.48, tail: 0.6 }] },
  { name: 'Every third visit', bpm: 118, roads: [
    { id: 1, sound: 'kick', pts: box(1, 9, 4, 4), level: 0.8, tone: 0.45, tail: 0.6 },
    { id: 2, sound: 'slap', parent: 1, at: 6, nth: 3, closed: false, pts: [[5, 11], [8, 11], [8, 14], [11, 14]], level: 0.55, tone: 0.5, tail: 0.5 },
    { id: 3, sound: 'hum', pts: box(1, 2, 10, 6), level: 0.6, tone: 0.48, tail: 0.5 },
    { id: 4, sound: 'hats', pts: box(6, 4, 2, 5), level: 0.5, tone: 0.55, tail: 0.6, late: 2 }] },
  { name: 'The long way back', bpm: 112, roads: [
    { id: 1, sound: 'kick', pts: box(1, 1, 4, 4), level: 0.8, tone: 0.4, tail: 0.65 },
    { id: 2, sound: 'throat', parent: 1, at: 13, nth: 7, closed: false, pts: [[1, 4], [1, 13], [11, 13], [11, 3], [7, 3]], level: 0.65, tone: 0.6, tail: 0.7 },
    { id: 3, sound: 'sub', pts: box(3, 8, 6, 3), level: 0.7, tone: 0.4, tail: 0.6, late: 3 },
    { id: 4, sound: 'bell', parent: 3, at: 8, nth: 4, closed: false, pts: [[9, 10], [9, 6], [6, 6]], level: 0.5, tone: 0.5, tail: 0.8 },
    { id: 5, sound: 'hats', pts: [[7, 1], [11, 1]], closed: false, level: 0.45, tone: 0.5, tail: 0.6, late: 2 }] },
  { name: 'Three kick rooms', bpm: 120, roads: [
    { id: 1, sound: 'kick', pts: [[3, 11], [7, 11], [7, 7], [3, 7]], level: 0.8, tone: 0.5, tail: 0.45 },
    { id: 2, sound: 'drum', pts: [[1, 14], [1, 5], [9, 5], [9, 8], [11, 8], [11, 14]], level: 0.6, tone: 0.4, tail: 0.5, late: 3 },
    { id: 3, sound: 'slap', pts: [[4, 9], [12, 9]], closed: false, level: 0.5, tone: 0.5, tail: 0.45, late: 4 },
    { id: 4, sound: 'rail', pts: box(3, 1, 3, 2), level: 0.45, tone: 0.48, tail: 0.6 }] },
  { name: 'An empty field', bpm: 116, roads: [{ id: 1, sound: 'kick', pts: box(4, 5, 4, 4), level: 0.8, tone: 0.45, tail: 0.55 }] },
];
