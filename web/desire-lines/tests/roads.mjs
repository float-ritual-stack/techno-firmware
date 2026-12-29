// SPDX-License-Identifier: MPL-2.0
// The ground without sound or picture:   node web/desire-lines/tests/roads.mjs
import { readFileSync as r } from 'node:fs';
import assert from 'node:assert/strict';
const { Ground, Trace, MAPS, normal, tidy, lengthOf, pushWall, pushVertex, box, COLS, ROWS } = new Function(r(new URL('../src/roads.js', import.meta.url), 'utf8') + '\nreturn { Ground, Trace, MAPS, normal, tidy, lengthOf, pushWall, pushVertex, box, COLS, ROWS };')();
let seed = 7; const rnd = () => { seed = seed + 0x6D2B79F5 | 0; let t = Math.imul(seed ^ seed >>> 15, 1 | seed); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
const steps = (g, id, n) => { const o = []; for (let s = 0; s < n; s++) for (const h of g.hitsAt(s)) if (h.road.id === id) o.push(s); return o; };
const ok = (name, f) => { f(); console.log('ok  ', name); };

ok('a 4 by 4 square is four on the floor', () => { const g = new Ground(rnd), k = g.add({ pts: box(2, 2, 4, 4) }); assert.deepEqual(steps(g, k.id, 16), [0, 4, 8, 12]); });
ok('3 by 5 is 1, 4, 9, 12', () => { const g = new Ground(rnd), k = g.add({ pts: box(2, 2, 3, 5) }); assert.deepEqual(steps(g, k.id, 16), [0, 3, 8, 11]); });
ok('an open road is there and back', () => { const g = new Ground(rnd), k = g.add({ pts: [[1, 1], [9, 1]], closed: false }); assert.equal(k.len, 16); assert.deepEqual(steps(g, k.id, 32), [0, 8, 16, 24]); });
ok('a side road goes every third lap and gets quieter', () => {
  const g = new Ground(rnd), k = g.add({ pts: box(2, 2, 4, 4) }), s = g.branch(k, 6, [[6, 4], [9, 4], [9, 7]]);
  assert.deepEqual(steps(g, s.id, 96), [41, 44, 89, 92]); const l = [41, 44].map(t => g.hitsAt(t).find(h => h.road === s).loud); assert.ok(l[1] < 1 && l[1] < l[0] + 0.3);
  assert.equal(g.count(s, 6), 1); assert.equal(g.count(s, 22), 2); assert.equal(g.count(s, 38), 0);
});
ok('a side road holds on when its road is pushed, and comes back', () => {
  const g = new Ground(rnd), k = g.add({ pts: box(2, 2, 4, 4) }), s = g.branch(k, 6, [[6, 4], [9, 4], [9, 7]]), was = g.save(), from = k.pts;
  assert.ok(g.reshape(k, pushWall(from, true, 1, 2, 0))); assert.deepEqual(s.pts[0], g.point(k, s.at)); assert.ok(g.reshape(k, from)); assert.deepEqual(s.pts[0], g.point(k, s.at)); assert.equal(k.len, 16); assert.ok(was);
});
ok('pushing a wall out and back is the same groove', () => {
  const g = new Ground(rnd), k = g.add({ pts: box(2, 2, 4, 4) }), a = steps(g, k.id, 200), from = k.pts; g.reshape(k, pushWall(from, true, 1, 3, 0)); assert.notDeepEqual(steps(g, k.id, 200), a);
  g.reshape(k, pushWall(from, true, 1, 0, 0)); assert.deepEqual(steps(g, k.id, 200), a);
});
ok('a drawn circle closes and has few corners', () => {
  for (let q = 0; q < 40; q++) { const R = 2 + 3 * rnd(), cx = 6 + rnd(), cy = 7 + rnd(), a0 = rnd() * 6; let t; for (let i = 0; i <= 60; i++) { const a = a0 + i / 60 * 6.1, x = cx + R * Math.cos(a) + 0.2 * rnd(), y = cy + R * Math.sin(a) + 0.2 * rnd(); t ? t.to(x, y) : t = new Trace(x, y); }
    const s = t.shape(); assert.ok(s.closed, 'closed'); assert.ok(s.pts.length <= 14, 'corners ' + s.pts.length); }
});
ok('any scribble is a road you can walk', () => {
  let n = 0; for (let q = 0; q < 4000; q++) {
    let x = rnd() * COLS, y = rnd() * ROWS; const t = new Trace(x, y); for (let i = 0; i < 60 * rnd(); i++) { x += (rnd() - 0.5) * 3; y += (rnd() - 0.5) * 3; t.to(x, y); }
    const s = t.shape(); if (s.pts.length < 2) continue; n++;
    const pts = s.pts, m = s.closed ? pts.length : pts.length - 1; for (let i = 0; i < m; i++) { const a = pts[i], b = pts[(i + 1) % pts.length]; assert.ok((a[0] === b[0]) !== (a[1] === b[1]), 'right angles ' + JSON.stringify(s)); assert.ok(a[0] >= 0 && a[0] <= COLS && a[1] >= 0 && a[1] <= ROWS); }
    const g = new Ground(rnd), r = g.add({ ...s }); assert.ok(r.hits.size >= 1 && r.len >= 2);
    for (let i = 0; i < 6; i++) { g.reshape(r, rnd() < 0.5 && (s.closed || r.pts.length > 1) ? pushWall(r.pts, r.closed, Math.floor(rnd() * (r.closed ? r.pts.length : r.pts.length - 1)), Math.floor(rnd() * 7 - 3), Math.floor(rnd() * 7 - 3)) : pushVertex(r.pts, r.closed, Math.floor(rnd() * r.pts.length), Math.floor(rnd() * 7 - 3), Math.floor(rnd() * 7 - 3)));
      for (const [d, h] of r.hits) assert.deepEqual(g.point(r, d), [h.x, h.y]); assert.ok(r.hits.size >= 1); }
  } assert.ok(n > 3000);
});
ok('the maps load, save and stay on the ground', () => { for (const m of MAPS) { const g = new Ground(rnd).load(m), h = new Ground(rnd).load(g.save()); assert.equal(g.save(), h.save()); for (const x of g.roads) for (const p of x.pts) assert.ok(p[0] >= 0 && p[0] <= COLS && p[1] >= 0 && p[1] <= ROWS); for (const s of g.roads.filter(x => x.parent)) assert.deepEqual(s.pts[0], g.point(g.get(s.parent), s.at), m.name); } });
ok('left alone for hours, the kick never moves and walls go home', () => {
  for (const m of MAPS) { const g = new Ground(rnd).load(m), k = JSON.stringify(g.roads.find(r => r.sound === 'kick').pts), all = JSON.stringify(g.roads.map(r => r.pts)); let away = 0, moved = 0, home = 0;
    for (let i = 0; i < 1000; i++) { if (g.stray(0)) moved++; const n = g.roads.filter(r => r.home).length; away = Math.max(away, n); if (JSON.stringify(g.roads.map(r => r.pts)) === all) home++; }
    assert.equal(JSON.stringify(g.roads.find(r => r.sound === 'kick').pts), k); assert.ok(away <= 2); if (m.name !== 'An empty field') assert.ok(moved > 500 && home > 20, m.name + ' ' + moved + ' ' + home); }
});
ok('the fog goes where it is put and stays on the ground', () => { const g = new Ground(rnd); for (let i = 0; i < 500; i++) { const s = Math.floor(rnd() * 9999), x = rnd() * COLS, y = rnd() * ROWS; g.fogTo(x, y, s); const f = g.fogAt(s); assert.ok(Math.hypot(f[0] - x, f[1] - y) < 1e-9); const q = g.fogAt(s + rnd() * 5000); assert.ok(q[0] >= 0 && q[0] <= COLS && q[1] >= 0 && q[1] <= ROWS); } });
