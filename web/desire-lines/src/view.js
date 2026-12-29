// SPDX-License-Identifier: MPL-2.0
// DESIRE LINES, the picture and the hands. The picture is drawn from the audio clock: a corner lights when you hear it.

const $ = id => document.getElementById(id), cv = $('ground'), g = cv.getContext('2d'), calm = matchMedia('(prefers-reduced-motion: reduce)');
const ground = new Ground(), KEY = 'desire-lines';
let ctx, eng, clock, W = 0, H = 0, C = 28, X0 = 0, Y0 = 0, sel = 0, spot = null, drag = null, mapAt = 0, undo = [], msg = null, seenMoves = 0, warm = {};
try { const s = localStorage.getItem(KEY); ground.load(s || MAPS[0]); } catch { ground.load(MAPS[0]); }
mapAt = Math.max(0, MAPS.findIndex(m => m.name === ground.name));

const px = (x, y) => [X0 + x * C, Y0 + y * C], col = r => SOUNDS[r.sound].color, off = r => ((r.id * 5) % 7 - 3) * 0.9;
const now = () => clock ? clock.at(ctx.currentTime - (ctx.outputLatency || ctx.baseLatency || 0)) : 0;
const keep = () => { try { localStorage.setItem(KEY, ground.save(clock ? clock.step : 0)); } catch { /* private window: it plays all the same */ } };
const before = () => { const s = ground.save(); if (undo[undo.length - 1] !== s) undo.push(s); if (undo.length > 40) undo.shift(); };
const changed = () => { if (clock) clock.quiet = clock.step; keep(); panel(); };
const words = r => `${r.len} steps, ${r.hits.size} hit${r.hits.size === 1 ? '' : 's'}`;
const say = (t, ms = 3500) => { msg = { t, until: performance.now() + ms }; };

// Each of these is shown until it has been done once.
const LESSONS = [['draw', 'Draw a road. Its corners are the hits'], ['push', 'Push a side. A longer side is a longer wait'], ['pick', 'Tap a road to change its sound'], ['branch', 'Pull the plus: a way off, taken every third lap'], ['nth', 'Tap the number: how often it goes that way'], ['fog', 'Drag the fog. Everything in it is farther away']];
let learned; try { learned = new Set(JSON.parse(localStorage.getItem(KEY + '-seen') || '[]')); } catch { learned = new Set(); }
const did = k => { if (learned.has(k)) return; learned.add(k); try { localStorage.setItem(KEY + '-seen', JSON.stringify([...learned])); } catch { /* same */ } };

function panel() {
  const r = ground.get(sel); if (!r) { sel = 0; spot = null; }
  $('all').classList.toggle('on', !r); $('one').classList.toggle('on', !!r);
  $('bpm').textContent = ground.bpm; $('mapname').textContent = ground.name || 'Your own'; $('wander').setAttribute('aria-pressed', ground.wander);
  document.querySelector('.undo').disabled = !undo.length;
  if (r) { $('sound').textContent = SOUNDS[r.sound].label[0] + SOUNDS[r.sound].label.slice(1).toLowerCase(); $('sound').style.color = col(r); $('mute').setAttribute('aria-pressed', r.mute); for (const k of ['tone', 'tail', 'level']) { $(k).value = r[k]; $(k).style.setProperty('--c', col(r)); } }
}
function size() {
  const d = Math.min(3, devicePixelRatio || 1); W = innerWidth; H = innerHeight; cv.width = W * d; cv.height = H * d; cv.style.width = W + 'px'; cv.style.height = H + 'px'; g.setTransform(d, 0, 0, d, 0, 0);
  const top = $('hint').offsetTop + 38 + 14, bottom = $('panel').offsetHeight + 14; C = Math.max(12, Math.min((W - 36) / COLS, (H - top - bottom) / ROWS)); X0 = (W - C * COLS) / 2; Y0 = top + (H - top - bottom - C * ROWS) / 2;
}

// ---- what is under the finger
function nearest(x, y, only) {                          // the closest road: which wall, which corner, how far along
  let best = null;
  for (const r of ground.roads) { if (only && r.id !== only) continue; const p = r.pts, n = r.closed ? p.length : p.length - 1; let along = 0;
    for (let i = 0; i < n; i++) {
      const a = p[i], b = p[(i + 1) % p.length], L = dist(a, b), u = Math.max(0, Math.min(1, ((x - a[0]) * (b[0] - a[0]) + (y - a[1]) * (b[1] - a[1])) / (L * L || 1)));
      const q = [a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u], d = Math.hypot(x - q[0], y - q[1]) - (r.id === sel ? 0.12 : 0);
      if (!best || d < best.d) best = { r, i, d, q, at: Math.round(along + L * u) }; along += L;
    } }
  if (best) { const p = best.r.pts; best.corner = p.findIndex(v => Math.hypot(v[0] - x, v[1] - y) < 0.5); if (best.r.parent && best.corner === 0) best.corner = -1; }
  return best;
}
const middle = r => { const xs = r.pts.map(p => p[0]), ys = r.pts.map(p => p[1]); return [(Math.min(...xs) + Math.max(...xs)) / 2, (Math.min(...ys) + Math.max(...ys)) / 2]; };
const badge = s => { const a = s.pts[0], b = s.pts[1]; return [a[0] + Math.sign(b[0] - a[0]) * 0.62, a[1] + Math.sign(b[1] - a[1]) * 0.62]; };
function stub() {                                        // the plus: beside the place that was tapped, pointing away from the road's middle
  const r = ground.get(sel); if (!r || r.parent || spot === null) return null;
  const at = Math.min(spot, r.len - 1), p = ground.point(r, at), q = ground.point(r, mod(at + 1, r.len)), m = middle(r), flat = p[1] === q[1];
  let s = flat ? [0, p[1] >= m[1] ? 1 : -1] : [p[0] >= m[0] ? 1 : -1, 0]; if (p[0] + s[0] * 1.3 > COLS + 0.4 || p[0] + s[0] * 1.3 < -0.4 || p[1] + s[1] * 1.3 > ROWS + 0.4 || p[1] + s[1] * 1.3 < -0.4) s = [-s[0], -s[1]];
  return { at, p, x: p[0] + s[0] * 1.2, y: p[1] + s[1] * 1.2 };
}
const inside = (r, x, y) => { const m = middle(r); return r.pts.length > 2 && Math.hypot(m[0] - x, m[1] - y) < 0.75; };

// ---- hands
function down(e) {
  if (drag || !clock) return; e.preventDefault(); try { cv.setPointerCapture(e.pointerId); } catch { /* a made-up touch */ }
  const x = (e.clientX - X0) / C, y = (e.clientY - Y0) / C, f = ground.fogAt(now()), pad = Math.max(0.7, 21 / C), d = { id: e.pointerId, x, y, sx: e.clientX, sy: e.clientY, was: ground.save() };
  const num = ground.roads.filter(r => r.parent).map(r => [r, Math.hypot(badge(r)[0] - x, badge(r)[1] - y)]).sort((a, b) => a[1] - b[1])[0], st = stub(), n = nearest(x, y), own = ground.get(sel);
  if (st && Math.hypot(st.x - x, st.y - y) < 0.75) { d.do = 'branch'; d.r = own; d.at = st.at; d.trace = new Trace(...st.p); }
  else if (num && num[1] < 0.55) { d.do = 'nth'; d.r = num[0]; }
  else if (n && n.d < 0.45) d.do = 'push';
  else if (own && inside(own, x, y)) { d.do = 'move'; d.r = own; }
  else if (ground.fog.on && Math.hypot(f[0] - x, f[1] - y) < 0.85) { d.do = 'fog'; d.dx = f[0] - x; d.dy = f[1] - y; }
  else if (n && n.d < pad) d.do = 'push'; else d.do = 'draw';
  if (d.do === 'push') Object.assign(d, { r: n.r, wall: n.i, corner: n.corner, at: n.at });
  if (d.r) { d.from = d.r.pts.map(p => [...p]); d.kids = ground.sides(d.r.id).map(s => [s, s.pts.map(p => [...p])]); }
  drag = d; if (clock) clock.held = d.r ? d.r.id : sel;
}
function move(e) {
  const d = drag; if (!d || e.pointerId !== d.id) return; const x = (e.clientX - X0) / C, y = (e.clientY - Y0) / C;
  if (!d.far && Math.hypot(e.clientX - d.sx, e.clientY - d.sy) < 8) return; d.far = true;
  const dx = Math.round(x - d.x), dy = Math.round(y - d.y);
  if (d.do === 'draw') { d.trace ||= new Trace(d.x, d.y); d.trace.to(x, y); d.shape = d.trace.shape(true); }
  if (d.do === 'branch') { d.trace.to(x, y); d.shape = d.trace.shape(false); }
  if (d.do === 'fog') { ground.fogTo(Math.max(0, Math.min(COLS, x + d.dx)), Math.max(0, Math.min(ROWS, y + d.dy)), now()); did('fog'); }
  if ((d.do === 'push' || d.do === 'move') && (dx !== d.dx || dy !== d.dy)) {
    d.dx = dx; d.dy = dy; for (const [s, p] of d.kids) s.pts = p.map(q => [...q]);
    const p = d.do === 'move' ? shift(d.from, dx, dy) : d.corner >= 0 ? pushVertex(d.from, d.r.closed, d.corner, dx, dy) : pushWall(d.from, d.r.closed, d.wall, dx, dy);
    if (!ground.reshape(d.r, p)) ground.measure(d.r);
  }
}
function up(e) {
  const d = drag; if (!d || e.pointerId !== d.id) return; drag = null; const gone = e.type === 'pointercancel';
  const commit = () => { if (undo[undo.length - 1] !== d.was) undo.push(d.was); if (undo.length > 40) undo.shift(); };
  if (gone) { if (d.far && (d.do === 'push' || d.do === 'move')) commit(); }
  else if (!d.far) {                                     // a tap
    if (d.do === 'nth') { commit(); d.r.nth = NTH[(NTH.indexOf(d.r.nth) + 1) % NTH.length]; did('nth'); say(d.r.nth === 1 ? 'Every lap' : `Every ${['', '', 'second', 'third', 'fourth', 'fifth', '', 'seventh'][d.r.nth]} lap`); }
    else if (d.do === 'push') { sel = d.r.id; spot = d.r.closed ? d.at : Math.min(d.at, d.r.len - 1); did('pick'); }
    else if (d.do === 'draw') { sel = 0; spot = null; }
    else if (d.do === 'branch') say('Pull it away from the road');
  } else if (d.do === 'draw' || d.do === 'branch') {
    const s = d.shape, side = d.do === 'branch';
    if (!s || s.pts.length < 2 || lengthOf(s.pts, s.closed) < 2) say('Too short to walk');
    else {
      commit(); const used = new Set(ground.roads.map(r => r.sound)), sound = ['hats', 'sub', 'slap', 'rail', 'drum', 'bell', 'throat', 'hum'].find(k => !used.has(k)) || 'hats', set = { sound, level: 0.6, tone: 0.5, tail: 0.5 };
      const r = side ? ground.branch(d.r, d.at, s.pts) : ground.add({ pts: s.pts, closed: s.closed, anchor: Math.ceil(clock.step / 4) * 4, ...set });
      if (!r) { undo.pop(); say(side ? 'Six side roads is the most' : 'Eight roads is the most. Remove one first'); }
      else { if (side) Object.assign(r, set, { tail: 0.7 }); sel = r.id; spot = side ? null : 0; if (!side && s.closed) spot = Math.min(r.len - 1, Math.floor(dist(r.pts[0], r.pts[1]) / 2)); did(side ? 'branch' : 'draw'); say(`${SOUNDS[r.sound].label[0]}${SOUNDS[r.sound].label.slice(1).toLowerCase()}: ${words(r)}`); }
    }
  } else if (ground.save() !== d.was) { commit(); if (d.do === 'push') did('push'); if (d.r) say(words(d.r)); }
  clock.held = sel; changed();
}
cv.addEventListener('pointerdown', down); cv.addEventListener('pointermove', move); cv.addEventListener('pointerup', up); cv.addEventListener('pointercancel', up);

const onSel = f => () => { const r = ground.get(sel); if (!r) return; before(); f(r); changed(); };
const turn = k => onSel(r => { const i = SOUND_KEYS.indexOf(r.sound); r.sound = SOUND_KEYS[mod(i + k, SOUND_KEYS.length)]; });
$('prev').onclick = turn(-1); $('next').onclick = turn(1); $('mute').onclick = onSel(r => { r.mute = !r.mute; }); $('remove').onclick = onSel(r => { ground.remove(r.id); sel = 0; spot = null; });
for (const k of ['tone', 'tail', 'level']) { $(k).addEventListener('pointerdown', before); $(k).addEventListener('input', () => { const r = ground.get(sel); if (r) { r[k] = +$(k).value; clock.quiet = clock.step; } }); $(k).addEventListener('change', () => { changed(); }); }
const tempo = d => { before(); ground.bpm = Math.max(80, Math.min(150, ground.bpm + d)); changed(); };
$('slower').onclick = () => tempo(-2); $('faster').onclick = () => tempo(2);
$('map').onclick = () => { before(); mapAt = (mapAt + 1) % MAPS.length; ground.load(MAPS[mapAt], Math.ceil(clock.step / 16) * 16 - 16); sel = 0; changed(); };
$('wander').onclick = () => { before(); ground.wander = !ground.wander; say(ground.wander ? 'Left alone, one side moves at a time' : 'Nothing moves unless you move it'); changed(); };
$('line').onclick = () => { before(); clock.line = true; say('Everyone starts again on the next bar'); changed(); };
document.querySelector('.undo').onclick = () => { const s = undo.pop(); if (s) { ground.load(s); changed(); } };
addEventListener('keydown', e => { if (e.key === ' ' && ctx && e.target === document.body) { e.preventDefault(); ctx.state === 'running' ? ctx.suspend() : ctx.resume(); } if (e.key === 'Escape') { sel = 0; panel(); } });

// ---- time
function pump() {
  if (!clock || ctx.state !== 'running') return; const t = ctx.currentTime;
  if (clock.t < t - 0.15) clock.t = t + 0.03;            // the phone slept: go on from here, don't catch up
  clock.advance(t + (document.hidden ? 1.6 : 0.13));
}
$('start').onclick = () => {
  if (ctx) return; try { if (navigator.audioSession) navigator.audioSession.type = 'playback'; } catch { /* not this browser */ }
  ctx = new (window.AudioContext || window.webkitAudioContext)(); ctx.resume(); $('start').querySelector('u').textContent = 'Laying the ground';
  setTimeout(() => { eng = new Walks(ctx, ctx.destination); clock = new Clock(eng, ground); clock.begin(ctx.currentTime + 0.1); $('start').remove(); setInterval(pump, 40); setInterval(keep, 10000); pump(); window.desire = { ctx, eng, clock, ground, get sel() { return sel; }, px, stub, badge, middle, fog: () => ground.fogAt(now()) }; }, 30);
};
document.addEventListener('visibilitychange', () => { pump(); if (!document.hidden && ctx && ctx.state !== 'running') ctx.resume(); });
addEventListener('pointerdown', () => { if (ctx && ctx.state === 'interrupted') ctx.resume(); }); addEventListener('pagehide', keep);

// ---- picture
const path = (p, closed, o = 0) => { g.beginPath(); p.forEach((q, i) => { const [x, y] = px(q[0], q[1]); i ? g.lineTo(x + o, y + o) : g.moveTo(x + o, y + o); }); if (closed) g.closePath(); };
const disc = (x, y, r) => { g.beginPath(); g.arc(x, y, r, 0, 7); };
function draw() {
  requestAnimationFrame(draw); const t = ctx ? ctx.currentTime - (ctx.outputLatency || ctx.baseLatency || 0) : 0, s = now(), si = Math.floor(s), sf = s - si, F = ground.fogAt(s);
  g.globalAlpha = 1; g.fillStyle = '#0a1418'; g.fillRect(0, 0, W, H); g.lineJoin = g.lineCap = 'round';
  const live = clock ? clock.hits.filter(h => t >= h.t && t < h.t + 0.9 && !h.mute) : [];

  // The ground: dots that every hit runs through, and that the fog swells.
  const waves = calm.matches ? [] : live.slice(-14).map(h => [h.x, h.y, (t - h.t) * 9, (h.sound === 'kick' ? 1 : 0.55) * h.loud * (1 - (t - h.t) / 0.9)]), step = C < 20 ? 1 : 0.5;
  for (let y = 0; y <= ROWS; y += step) for (let x = 0; x <= COLS; x += step) {
    let dx = 0, dy = 0, lit = 0; for (const w of waves) { const ax = x - w[0], ay = y - w[1], d = Math.hypot(ax, ay), k = 1 - Math.abs(d - w[2]) / 0.9; if (k > 0) { const v = k * w[3]; lit += v; if (d > 0.01) { dx += ax / d * v * 0.17; dy += ay / d * v * 0.17; } } }
    const f = ground.fog.on ? Math.max(0, 1 - Math.hypot(x - F[0], y - F[1]) / 5) : 0, whole = x % 1 === 0 && y % 1 === 0, z = (whole ? 1.7 : 1.1) + f * f * C * 0.17 + Math.min(1, lit) * 1.3, [X, Y] = px(x + dx, y + dy);
    g.globalAlpha = Math.min(0.95, (whole ? 0.5 : 0.24) + f * 0.2 + lit * 0.5); g.fillStyle = f > 0.12 ? '#5d6c8c' : '#4a6b72'; if (z > 2.2) { disc(X, Y, z / 2); g.fill(); } else g.fillRect(X - z / 2, Y - z / 2, z, z);
  }
  if (ground.fog.on) { const [x, y] = px(F[0], F[1]), hot = drag && drag.do === 'fog'; g.globalAlpha = hot ? 1 : 0.75; g.strokeStyle = g.fillStyle = '#a9b6d6'; g.lineWidth = 1.5; disc(x, y, C * 0.36); g.stroke(); g.font = '600 13px Sign'; g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillText('fog', x, y); }

  // Roads. One warms up as it is walked, and one that is about to be taken shows it.
  for (const r of ground.roads) {
    const c = col(r), o = off(r), on = r.id === sel, w = ground.walkers(r, si), due = r.parent && !w.length && ground.count(r, si) === r.nth - 1; warm[r.id] = (warm[r.id] || 0) + ((w.length ? 1 : due ? 0.45 : 0) - (warm[r.id] || 0)) * 0.08;
    if (r.home) { g.globalAlpha = 0.5; g.strokeStyle = c; g.lineWidth = 1.2; g.setLineDash([2, 5]); path(r.home, true, o); g.stroke(); g.setLineDash([]); }
    g.strokeStyle = c; path(r.pts, r.closed, o); if (r.mute) g.setLineDash([3, 7]);
    if (!r.mute) { g.globalAlpha = 0.07 + 0.05 * warm[r.id] + (on ? 0.12 : 0); g.lineWidth = 11; g.stroke(); }
    g.globalAlpha = on ? 0.95 : (r.mute ? 0.3 : 0.34 + 0.3 * warm[r.id]); g.lineWidth = on ? 2.6 : 1.8; g.stroke(); g.setLineDash([]);
    g.fillStyle = c; for (const [d, h] of r.hits) { const [x, y] = px(h.x, h.y); g.globalAlpha = (on ? 1 : 0.7) * (r.mute ? 0.4 : 1) * (r.parent ? 1 - 0.5 * d / r.len : 1); disc(x + o, y + o, h.loud > 0.9 ? 3.6 : 2.5); g.fill(); }
    if (!clock) continue;
    for (const q of w) { const at = Math.min(q + sf, r.len), fade = (r.mute ? 0.25 : 1) * (r.parent ? 1 - 0.55 * at / r.len : 1);
      for (let k = 14; k >= 0; k--) { const a = at - k * 0.13; if (a < 0 && r.parent) continue; const p = ground.point(r, r.parent ? a : mod(a, r.len)), [x, y] = px(p[0], p[1]); g.globalAlpha = fade * (k ? 0.36 * (1 - k / 15) ** 1.6 : 1); g.fillStyle = k ? c : '#fff6e6'; disc(x + o, y + o, k ? 4.6 * (1 - k / 22) : 4.2); g.fill(); } }
  }
  for (const h of live) { const r = ground.get(h.id); if (!r) continue; const a = (t - h.t) / 0.45; if (a > 1) continue; const [x, y] = px(h.x, h.y), o = off(r), big = h.sound === 'kick' ? 1.15 : 0.7; g.strokeStyle = SOUNDS[h.sound].color; g.globalAlpha = (1 - a) ** 1.5 * h.loud * (1 - 0.45 * h.wet); g.lineWidth = 1 + 3 * (1 - a) + h.wet * 5; disc(x + o, y + o, C * (0.16 + big * (1 - (1 - a) ** 2.4) * (0.7 + 0.6 * h.wet))); g.stroke(); }

  // How often each side road is taken, and how far along the count is.
  for (const r of ground.roads) if (r.parent) { const b = badge(r), [x, y] = px(b[0], b[1]), n = ground.count(r, si), c = col(r); g.globalAlpha = 1; g.fillStyle = '#0a1418'; disc(x, y, 11); g.fill(); g.lineWidth = 2; g.strokeStyle = c; g.globalAlpha = 0.3; disc(x, y, 11); g.stroke(); g.globalAlpha = 1; if (r.nth > 1 && n) { g.beginPath(); g.arc(x, y, 11, -Math.PI / 2, -Math.PI / 2 + 2 * Math.PI * n / r.nth); g.stroke(); } g.fillStyle = '#e2e9df'; g.font = '600 15px Sign'; g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillText(r.nth, x, y + 0.5); }

  const own = ground.get(sel);
  if (own && !(drag && drag.far)) {
    const st = stub(), c = col(own); g.strokeStyle = c;
    if (st) { const [x, y] = px(st.x, st.y), [a, b] = px(st.p[0], st.p[1]); g.globalAlpha = 0.8; g.lineWidth = 1.5; g.setLineDash([2, 4]); g.beginPath(); g.moveTo(a, b); g.lineTo(x, y); g.stroke(); g.setLineDash([]); g.globalAlpha = 1; g.fillStyle = c; disc(x, y, 12); g.fill(); g.strokeStyle = '#0a1418'; g.lineWidth = 2.6; g.beginPath(); g.moveTo(x - 5, y); g.lineTo(x + 5, y); g.moveTo(x, y - 5); g.lineTo(x, y + 5); g.stroke(); }
    if (own.pts.length > 2) { const m = middle(own), [x, y] = px(m[0], m[1]); g.globalAlpha = 0.7; g.strokeStyle = c; g.lineWidth = 2; g.beginPath(); for (const [i, j] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { g.moveTo(x, y); g.lineTo(x + i * 10, y + j * 10); g.moveTo(x + i * 10 - (i ? i * 4 : 4), y + j * 10 - (j ? j * 4 : 4)); g.lineTo(x + i * 10, y + j * 10); g.lineTo(x + i * 10 - (i ? i * 4 : -4), y + j * 10 - (j ? j * 4 : -4)); } g.stroke(); }
  }
  let live1 = '';
  if (drag && drag.shape) { const h = drag.shape; g.globalAlpha = 0.25; g.strokeStyle = '#e2e9df'; g.lineWidth = 9; path(drag.trace.p, false); g.stroke(); g.globalAlpha = 1; g.lineWidth = 2.4; path(h.pts, h.closed); g.stroke(); g.fillStyle = '#e2e9df'; for (const p of h.pts) { const [x, y] = px(p[0], p[1]); disc(x, y, 4); g.fill(); }
    if (h.pts.length > 1) { const len = lengthOf(h.pts, h.closed), side = drag.do === 'branch'; live1 = h.closed ? `${len} steps, ${h.pts.length} hits` : side ? `${len} steps off, ${h.pts.length - 1} hits` : `${2 * len} steps, there and back`; } }
  else if (drag && drag.far && drag.r) live1 = words(drag.r);

  if (clock && clock.moved.length && clock.moved[0].t <= t) { const m = clock.moved.shift(), r = ground.get(m.id); if (r) say(`${SOUNDS[r.sound].label[0]}${SOUNDS[r.sound].label.slice(1).toLowerCase()} ${r.home ? 'moved a side' : 'went home'}`); }
  const lesson = LESSONS.find(([k]) => !learned.has(k) && (k !== 'branch' || (own && !own.parent)) && (k !== 'nth' || ground.roads.some(r => r.parent))), text = !clock ? '' : live1 || (msg && performance.now() < msg.until ? msg.t : lesson ? lesson[1] : own ? words(own) : ''), el = $('hint'); if (el.textContent !== text) el.textContent = text;
}
addEventListener('resize', size); size(); panel(); document.fonts.load('600 16px Sign').finally(() => requestAnimationFrame(draw));
