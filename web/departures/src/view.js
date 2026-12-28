// SPDX-License-Identifier: MPL-2.0
// DEPARTURES, the picture and the hands. Everything on screen is worked out from the audio clock, so what falls is what you hear.
(async () => {
  const $ = id => document.getElementById(id), cv = $('board'), g = cv.getContext('2d');
  const INK = '#ece6d6', DIM = '#8b877a', AMBER = '#f5ab35', FACE = '#1d1f20', FACE2 = '#161819';
  await document.fonts.load('600 20px Sign', 'A').catch(() => {});
  const calm = matchMedia('(prefers-reduced-motion: reduce)').matches;

  let W, H, D, L, atlas = {}, wall;
  let ctx = null, eng = null, st = null, open = false;

  // ---- layout
  function layout() {
    W = innerWidth; H = innerHeight; D = Math.min(3, devicePixelRatio || 1);
    cv.width = W * D; cv.height = H * D; cv.style.width = W + 'px'; cv.style.height = H + 'px';
    const top = Math.max(0, parseFloat(getComputedStyle(document.body).getPropertyValue('--top')) || 0);
    const foot = $('foot').offsetHeight, strip = H < 420 ? 0 : Math.max(64, Math.min(150, H * 0.125));      // a phone on its side has no room for a platform
    const y = top + 74, bh = H - foot - strip - y - 6, bw = Math.min(W - 16, 660, bh * 1.45), x = (W - bw) / 2, rh = Math.min(118, bh / ROWS);
    const cw = (bw - 12) / COLS, sw = (bw - 12) / SMALL, sh = Math.min(sw * 1.5, rh * 0.32), ch = Math.min(rh - sh - 5 - rh * 0.13, cw * 1.72);
    L = { top, x, bw, y, rh, cw, ch, sw, sh, strip, stripY: H - foot - strip, bh: rh * ROWS, clock: { x: x + bw - 30, y: top + 38, r: 24 } };
    for (const [k, w, h] of [['big', cw, ch], ['small', sw, sh]]) atlas[k] = cards(w - (k === 'big' ? 2 : 1.4), h);
    wall = document.createElement('canvas'); wall.width = W; wall.height = H; const q = wall.getContext('2d');
    q.fillStyle = '#0c1513'; q.fillRect(0, 0, W, H);
    const tw = 30, th = 15;
    for (let r = 0; r * th < H; r++) for (let c = -1; c * tw < W; c++) {
      const v = (Math.sin(r * 91.7 + c * 47.3) * 43758.5) % 1, xx = c * tw + (r & 1 ? tw / 2 : 0);
      q.fillStyle = `rgba(${120 + 30 * v},${170 + 20 * v},150,${0.035 + 0.03 * Math.abs(v)})`; q.fillRect(xx + 1, r * th + 1, tw - 1.5, th - 1.5);
    }
  }
  function cards(w, h) {                               // every card once, in three inks
    const out = {}, r = Math.min(3.5, w * 0.12);
    for (const [name, ink] of [['ink', INK], ['dim', DIM], ['hot', AMBER]]) {
      const c = document.createElement('canvas'), pw = Math.ceil(w * D), ph = Math.ceil(h * D); c.width = pw * WHEEL.length; c.height = ph; const q = c.getContext('2d');
      [...WHEEL].forEach((ch, i) => {
        q.save(); q.translate(i * pw, 0); q.scale(D, D);
        const a = q.createLinearGradient(0, 0, 0, h); a.addColorStop(0, '#26292a'); a.addColorStop(0.5, FACE); a.addColorStop(0.5, FACE2); a.addColorStop(1, '#1a1c1d');
        q.fillStyle = a; q.beginPath(); q.roundRect(0, 0, w, h, r); q.fill();
        const size = Math.min(h * 0.86, w * 1.52); q.font = `600 ${size}px Sign, sans-serif`; q.textAlign = 'center'; q.textBaseline = 'alphabetic'; q.fillStyle = ink;
        const mw = q.measureText(ch).width, k = Math.min(1, (w - 2) / mw); q.translate(w / 2, h / 2 + size * 0.35); q.scale(k, 1); q.fillText(ch, 0, 0);
        q.restore();
      });
      out[name] = c; out.pw = pw; out.ph = ph;
    }
    out.w = w; out.h = h; return out;
  }

  // ---- a card, and the one falling over it
  function card(A, x, y, i, p, next, ink, lift) {
    const { w, h, pw, ph } = A, half = h / 2, s = A[ink];
    const topHalf = (k, yy, hh) => g.drawImage(s, k * pw, 0, pw, ph / 2, x, yy, w, hh), low = (k, hh) => g.drawImage(s, k * pw, ph / 2, pw, ph / 2, x, y + half, w, hh);
    if (p > 0) {
      topHalf(next, y, half); low(i, half);
      if (p < 0.5) { const c = Math.cos(p * Math.PI); topHalf(i, y + half * (1 - c), half * c); g.fillStyle = `rgba(0,0,0,${0.5 * p * 2})`; g.fillRect(x, y + half * (1 - c), w, half * c); }
      else { const c = -Math.cos(p * Math.PI); low(next, half * c); g.fillStyle = `rgba(255,250,235,${0.10 * (1 - c)})`; g.fillRect(x, y + half, w, half * c); }
    } else if (lift > 0) {                             // struck: the top card lifts off its stop and drops back
      const c = 1 - 0.42 * lift; g.fillStyle = '#060707'; g.fillRect(x, y, w, half); low(i, half); topHalf(i, y + half * (1 - c), half * c);
    } else { topHalf(i, y, half); low(i, half); }
    g.fillStyle = 'rgba(0,0,0,.72)'; g.fillRect(x, y + half - 0.6, w, 1.2);
  }

  // ---- the tunnel, the passengers and the pigeon
  const car = 168, cars = 5, train = { mode: 'away', t0: 0, again: 0 };
  const bird = { x: 0.7, dir: -1, mode: 'walk', t0: 0, beat: 0, away: 0 };
  function beatPhase(t) { let last = -1; if (st) for (const b of st.beats) if (b <= t && b > last) last = b; if (last < 0) return [t / 0.51 % 1, Math.floor(t / 0.51)]; return [Math.min(1, (t - last) / (eng.step * 4)), Math.round(last / (eng.step * 4))]; }

  function trainX(t) {
    const full = car * cars, rest = (W - full) / 2, D1 = full + (W - full) / 2 + 40, u = t - train.t0;
    if (train.mode === 'in') { const k = Math.min(1, u / 4.2); if (k >= 1) train.mode = 'rest'; return rest - D1 * (1 - k) ** 2.4; }
    if (train.mode === 'rest') return rest;
    if (train.mode === 'out') { const k = Math.max(0, u) / 3.6; if (k > 1.15) { train.mode = 'away'; if (st && st.live().length) { train.mode = 'in'; train.t0 = t + 1; } return null; } return rest + (W + full) * k ** 2.3; }
    return null;
  }
  function tunnel(t, x) {
    if (!L.strip) return;
    const y = L.stripY, h = L.strip, floor = y + h - 15, [ph, nb] = beatPhase(t);
    g.fillStyle = '#050807'; g.fillRect(0, y, W, h);
    g.fillStyle = 'rgba(150,190,170,.05)'; for (let i = 0; i < W / 46 + 1; i++) g.fillRect(i * 46, y + 6, 44, h - 24);
    if (x != null) {
      const th = h - 26, ty = y + 8;
      for (let c = 0; c < cars; c++) {
        const cx = x + c * car; if (cx > W || cx + car < 0) continue;
        g.fillStyle = '#5d1f1b'; g.beginPath(); g.roundRect(cx + 1, ty, car - 2, th, [7, 7, 2, 2]); g.fill();
        g.fillStyle = '#d9cfb8'; g.fillRect(cx + 1, ty + th * 0.68, car - 2, 3);
        g.fillStyle = '#3f1311'; g.fillRect(cx + 1, ty + th * 0.84, car - 2, th * 0.16);
        for (let w = 0; w < 5; w++) {
          const wx = cx + 9 + w * 31, ww = 26, wy = ty + 9, wh = th * 0.5, door = w === 2;
          g.save(); g.beginPath(); g.roundRect(wx, wy, ww, door ? th - 12 : wh, 3); g.clip();
          const a = g.createLinearGradient(0, wy, 0, wy + wh); a.addColorStop(0, '#f7d58f'); a.addColorStop(1, '#d99a4c'); g.fillStyle = a; g.fillRect(wx, wy, ww, th);
          const id = c * 7 + w * 3, n = id % 5 === 1 ? 0 : id % 3 === 0 ? 2 : 1;
          for (let k = 0; k < n; k++) {                // everyone nods, not everyone on the same beat
            const slow = (id + k) % 4 === 0, q = eng && eng.kickOn && open ? Math.exp(-ph * 5) * (slow ? (nb & 1 ? 1 : 0) : 1) : 0, hx = wx + 8 + k * 11 + (id % 4), hy = wy + wh * 0.62 + q * 3.2 + (k ? 2 : 0);
            g.fillStyle = '#2a1410'; g.beginPath(); g.arc(hx + q * 1.2, hy, 4.6, 0, 7); g.fill(); g.beginPath(); g.ellipse(hx, wy + wh + 3, 8, 10, 0, 0, 7); g.fill();
            if ((id + k) % 6 === 2) { g.beginPath(); g.moveTo(hx - 4.4 + q, hy - 2); g.lineTo(hx - 4.8 + q, hy - 9); g.lineTo(hx - 0.4 + q, hy - 4); g.lineTo(hx + 4.6 + q, hy - 9); g.lineTo(hx + 4.4 + q, hy - 2); g.fill(); }   // ears
            if ((id + k) % 6 === 5) g.fillRect(hx - 6 + q, hy - 5.4, 12, 2.6), g.fillRect(hx - 4 + q, hy - 8.4, 8, 4);     // a hat
          }
          g.restore();
          if (door) { g.fillStyle = 'rgba(40,12,10,.8)'; g.fillRect(wx + ww / 2 - 0.7, wy, 1.4, th - 12); }
        }
      }
    }
    g.fillStyle = '#20241f'; g.fillRect(0, floor, W, 15); g.fillStyle = '#b98d36'; g.fillRect(0, floor + 3, W, 2.5);
    pigeon(t, floor + 9, ph, nb);
  }
  function pigeon(t, y, ph, nb) {
    let x = 30 + bird.x * (W - 60), up = 0, fly = false;
    if (bird.mode === 'fly') {
      const u = (t - bird.t0) / 5.2;
      if (u >= 1) { bird.mode = 'walk'; bird.x = bird.to; x = 30 + bird.x * (W - 60); }
      else if (u > 0) { fly = true; const s = u * u * (3 - 2 * u), x1 = 30 + bird.to * (W - 60); bird.dir = x1 > x ? 1 : -1; x += (x1 - x) * s + Math.sin(u * 9) * 26; up = Math.sin(Math.PI * u) ** 0.8 * Math.min(H * 0.55, 420); }
    } else if (nb !== bird.beat) {
      bird.beat = nb; const n = (nb * 7) % 16;
      if (n < 11) bird.x += bird.dir * 6 / (W - 60); if (n === 13 || bird.x < 0 || bird.x > 1) bird.dir = bird.x < 0.02 ? 1 : bird.x > 0.98 ? -1 : -bird.dir;
      bird.x = Math.max(0, Math.min(1, bird.x));
    }
    bird.px = x; bird.py = y - up - 9;
    const peck = !fly && (nb * 7) % 16 >= 14, thrust = fly ? 0 : Math.exp(-ph * 6) * 3.4, step = ph < 0.35 ? 1 : 0;
    g.save(); g.translate(x, y - up); g.scale(bird.dir * 1.15, 1.15);
    if (!fly) { g.strokeStyle = '#c9604a'; g.lineWidth = 1.3; g.beginPath(); g.moveTo(-1, -5); g.lineTo(-1 - step * 2, 0); g.lineTo(1.5 - step * 2, 0); g.moveTo(2, -5); g.lineTo(2 + step * 2.4, 0); g.lineTo(4.5 + step * 2.4, 0); g.stroke(); }
    g.fillStyle = '#6f7a80'; g.beginPath(); g.moveTo(-15, -8); g.lineTo(-6, -12); g.lineTo(-5, -6); g.fill();
    g.beginPath(); g.ellipse(0, -9, 8, 5.4, -0.14, 0, 7); g.fill();
    g.save(); if (peck) { g.translate(6, -10); g.rotate(1.15 + thrust * 0.05); g.translate(-6, 10); }
    g.fillStyle = '#3f6b5c'; g.beginPath(); g.moveTo(3, -13); g.lineTo(7 + thrust, -19); g.lineTo(11 + thrust, -16); g.lineTo(8, -7); g.fill();
    g.fillStyle = '#59646b'; g.beginPath(); g.arc(9 + thrust, -18, 3.6, 0, 7); g.fill();
    g.fillStyle = '#d8c9a8'; g.beginPath(); g.moveTo(12 + thrust, -19); g.lineTo(16 + thrust, -17.2); g.lineTo(12 + thrust, -16.6); g.fill();
    g.fillStyle = AMBER; g.beginPath(); g.arc(10 + thrust, -18.6, 1.1, 0, 7); g.fill(); g.restore();
    if (fly) { const f = Math.sin(t * 50); g.fillStyle = '#8d989e'; g.beginPath(); g.moveTo(-4, -11); g.quadraticCurveTo(-6, -11 - 15 * f, -13, -12 - 17 * f); g.quadraticCurveTo(2, -12 - 10 * f, 5, -10); g.fill(); }
    else { g.fillStyle = '#4c565c'; g.beginPath(); g.ellipse(-2.5, -9.6, 6, 3.4, 0.1, 0, 7); g.fill(); g.fillStyle = '#8d989e'; g.fillRect(-7, -9.4, 7, 1.2); }
    g.restore();
  }
  function startle(t) { if (bird.mode === 'fly') return; bird.mode = 'fly'; bird.t0 = t; bird.to = (bird.x + 0.3 + Math.random() * 0.4) % 1; if (eng) eng.flutter(Math.max(t, ctx.currentTime)); }

  function clock(t) {
    const { x, y, r } = L.clock, on = !eng || eng.kickOn, [ph, nb] = beatPhase(t), d = new Date();
    g.save(); g.translate(x, y); g.fillStyle = INK; g.beginPath(); g.arc(0, 0, r, 0, 7); g.fill(); g.strokeStyle = '#050606'; g.lineWidth = 2.5; g.stroke();
    g.fillStyle = '#17191a'; for (let i = 0; i < 12; i++) { g.save(); g.rotate(i * Math.PI / 6); g.fillRect(-1, -r + 3, 2, i % 3 ? 3 : 6); g.restore(); }
    const hand = (a, l, w, c) => { g.save(); g.rotate(a); g.fillStyle = c; g.fillRect(-w / 2, -l, w, l + 4); g.restore(); };
    hand((d.getHours() % 12 + d.getMinutes() / 60) * Math.PI / 6, r * 0.5, 3.4, '#17191a'); hand(d.getMinutes() * Math.PI / 30, r * 0.74, 2.4, '#17191a');
    if (open && on) { const s = nb + Math.min(1, ph * 6) - 1, a = s * Math.PI / 8; hand(a, r * 0.6, 1.4, '#c33a22'); g.save(); g.rotate(a); g.fillStyle = '#c33a22'; g.beginPath(); g.arc(0, -r * 0.6, 3.4, 0, 7); g.fill(); g.restore(); }
    g.restore();
  }

  // ---- a frame
  function draw() {
    const t = ctx ? ctx.currentTime - Math.min(0.25, ctx.outputLatency || ctx.baseLatency || 0) : performance.now() / 1000;
    if (st && open) for (const e of st.events.splice(0)) pending.push(e);
    for (let i = pending.length - 1; i >= 0; i--) if (pending[i].t <= t) {
      const e = pending.splice(i, 1)[0];
      if (e.type === 'come' && train.mode === 'away') { train.mode = 'in'; train.t0 = t; }
      if (e.type === 'go') { if (train.mode === 'away' || (train.mode === 'in' && t < train.t0)) train.mode = 'rest'; if (train.mode !== 'out') { train.mode = 'out'; train.t0 = t; } setTimeout(() => startle(ctx.currentTime), 500); }
    }
    g.setTransform(D, 0, 0, D, 0, 0); g.drawImage(wall, 0, 0, W, H);
    const x = trainX(t);
    if (x != null && !calm && train.mode !== 'rest') {  // its windows slide over the tiles
      g.fillStyle = 'rgba(245,190,110,.11)'; for (let c = 0; c < cars * 3; c++) { const wx = x * 1.15 + c * car / 3; g.beginPath(); g.moveTo(wx, 0); g.lineTo(wx + 34, 0); g.lineTo(wx + 14, L.stripY); g.lineTo(wx - 20, L.stripY); g.fill(); }
    }
    g.fillStyle = '#08090a'; g.beginPath(); g.roundRect(L.x, L.y - 4, L.bw, L.bh + 8, 5); g.fill();
    if (!typing) clock(t);
    const F = st ? st.flaps : null;
    for (let r = 0; r < ROWS && F; r++) {
      const tr = st.trains[r], y = L.y + r * L.rh + (L.rh - L.ch - L.sh - 5) / 2, bx = L.x + 6;
      let head = -1; if (tr) for (const [at, i] of tr.heads) if (at <= t) head = i;
      for (let line = 0; line < 2; line++) {
        const A = line ? atlas.small : atlas.big, cw = line ? L.sw : L.cw, yy = line ? y + L.ch + 5 : y;
        F.rows[r][line].forEach((c, i) => {
          const [k, p] = F.at(c, t); let ink = 'ink', lift = 0;
          if (!line) {
            const sounds = WHEEL[k] in SOUNDING; ink = !tr || sounds || !open ? 'ink' : 'dim';
            if (c.jolts) for (const j of c.jolts) { const u = t - j; if (u >= 0 && u < 0.26) { ink = 'hot'; if (u < 0.15) lift = Math.max(lift, Math.sin(Math.PI * Math.sqrt(u / 0.15))); } }
            if (tr && tr.held && tr.held.i === i) ink = 'hot';
          } else if (tr) { const late = tr.late >= 1 || tr.leaves != null || tr.state === 'gone' || tr.held || tr.excused; ink = i < 5 || i >= 17 && !tr.excused ? 'dim' : late ? 'hot' : 'ink'; }
          card(A, bx + i * cw, yy, k, p, (k + 1) % WHEEL.length, ink, lift);
        });
      }
      if (tr) {
        const far = Math.max(1 - tr.near, tr.state === 'gone' ? tr.goneNow * 0.8 : 0); if (far > 0.02) { g.fillStyle = `rgba(8,9,10,${far * 0.68})`; g.fillRect(L.x, y, L.bw, L.ch); }
        if (head >= 0 && tr.state !== 'gone' && !typing) { g.fillStyle = DIM; g.fillRect(bx + head * L.cw + 3, y + L.ch + 1.5, L.cw - 8, 1.8); }
        if (typing === tr) { g.fillStyle = AMBER; if (t % 0.8 < 0.5) g.fillRect(bx + Math.min(COLS - 1, tr.name.length) * L.cw + 2, y + L.ch - 5, L.cw - 6, 3); }
      }
    }
    tunnel(t, x);
    requestAnimationFrame(draw);
  }
  const pending = [];

  // ---- one hint at a time, gone once it's been done
  const HINTS = [['go', 'Tap a train and it leaves'], ['call', 'Tap an empty row to call one'], ['late', 'Drag a train sideways to make it late'], ['near', 'Drag up or down: nearer, farther'], ['hold', 'Hold a train and it sticks on a letter'], ['voice', 'Tap its sound (HATS, LOW…) to change it'], ['kick', 'The clock is the kick. Drag it for speed'], ['type', 'Vowels play. Type your own with Where to?']];
  const done = new Set(); let flash = 0;
  function did(k) { done.add(k); if (performance.now() > flash) hint(); }
  function hint(text) { if (text) { flash = performance.now() + 1600; $('hint').textContent = text; clearTimeout(hint.z); hint.z = setTimeout(() => { flash = 0; hint(); }, 1700); return; } const h = HINTS.find(([k]) => !done.has(k)); $('hint').textContent = h ? h[1] : ''; }

  // ---- hands
  let typing = null, touch = new Map();
  const now = () => ctx.currentTime + 0.02;
  const rowAt = y => { const r = Math.floor((y - L.y) / L.rh); return r >= 0 && r < ROWS && y < L.y + L.bh ? r : -1; };
  cv.addEventListener('pointerdown', e => {
    e.preventDefault(); if (!open) return; wake();
    if (typing) return endType();
    try { cv.setPointerCapture(e.pointerId); } catch {}
    const p = { x: e.clientX, y: e.clientY, x0: e.clientX, y0: e.clientY, at: performance.now(), row: rowAt(e.clientY), mode: null };
    if (Math.hypot(p.x - L.clock.x, p.y - L.clock.y) < 40) { p.mode = 'clock'; p.bpm = eng.bpm; touch.set(e.pointerId, p); return; }
    if (bird.px != null && Math.hypot(p.x - bird.px, p.y - bird.py) < 34) { startle(now()); if (Math.random() < 0.5) eng.coo(now() + 0.1, p.x / W * 2 - 1); return; }
    if (p.row < 0) { if (p.y > L.stripY) eng.coo(now(), p.x / W * 2 - 1); return; }
    p.tr = st.trains[p.row]; touch.set(e.pointerId, p);
    if (p.tr && p.tr.state !== 'gone') { p.late = p.tr.late; p.near = p.tr.near; p.timer = setTimeout(() => { if (!p.mode && st.trains[p.row] === p.tr) { p.mode = 'hold'; st.hold(p.tr, now()); did('hold'); } }, 330); }
  });
  cv.addEventListener('pointermove', e => {
    const p = touch.get(e.pointerId); if (!p) return; const dx = e.clientX - p.x0, dy = e.clientY - p.y0;
    if (p.mode === 'clock') { if (Math.abs(dy) > 8 || p.moved) { p.moved = true; const b = Math.round(Math.max(84, Math.min(140, p.bpm - dy / 5))); if (b !== eng.bpm) { eng.setTempo(b, now()); hint(b + ' BPM'); } } return; }
    if (!p.tr || p.tr.state === 'gone') return;
    if (!p.mode && Math.hypot(dx, dy) > 9) { p.mode = Math.abs(dx) > Math.abs(dy) ? 'late' : 'near'; clearTimeout(p.timer); p.tr.touching = true; p.q = performance.now(); }
    if (p.mode === 'late') { const v = Math.max(0, Math.min(12, Math.round(p.late + dx / (L.bw / 16)))); if (v !== p.v) { p.v = v; st.delay(p.tr, v, now()); did('late'); } }
    if (p.mode === 'near') { const v = Math.max(0.05, Math.min(1, p.near - dy / 190)); if (Math.abs(v - p.tr.near) > 0.015) { st.move(p.tr, v, now()); did('near'); } }
  });
  const up = e => {
    const p = touch.get(e.pointerId); if (!p) return; touch.delete(e.pointerId); clearTimeout(p.timer);
    if (p.mode === 'clock') { if (!p.moved && e.type === 'pointerup') { eng.kickOn = !eng.kickOn; hint(eng.kickOn ? 'The kick is back' : 'No kick. Tap the clock to bring it back'); done.add('kick'); } return; }
    if (p.mode === 'hold') return st.drop(p.tr, now());
    if (p.mode) return st.settle(p.tr, now());
    if (e.type !== 'pointerup') return;
    const tr = st.trains[p.row], low = p.y > L.y + p.row * L.rh + (L.rh + L.ch - L.sh - 5) / 2 + 2, label = p.x > L.x + L.bw * 0.7;
    if (tr && tr.state !== 'gone' && low && label) { const i = KIND_KEYS.indexOf(tr.kind); st.revoice(tr, KIND_KEYS[(i + 1) % KIND_KEYS.length], now()); return did('voice'); }
    did(!tr ? 'call' : 'go'); st.tap(p.row, now());
  };
  cv.addEventListener('pointerup', up); cv.addEventListener('pointercancel', up);

  // ---- your own train
  const box = $('name');
  $('type').onclick = () => {
    if (!open) return; wake(); if (typing) return endType();
    let row = st.trains.findIndex(x => !x);
    if (row < 0) { hint('Full board. Send one off first'); return; }
    const kind = KIND_KEYS.find(k => !st.live().some(x => x.kind === k)) || 'bell';
    typing = st.call(row, { kind, name: '', t: now(), mine: true, bars: 1 }); st.typing = true; typing.near = 1; typing.touching = true; typing.show = 'WHERE TO';
    st.say(typing, now()); box.value = ''; document.body.classList.add('typing'); chips(); box.focus();
  };
  box.addEventListener('input', () => {
    const v = box.value.toUpperCase().normalize('NFD').replace(/[^A-Z0-9:.\-!?'& ]/g, '').slice(0, COLS); if (box.value !== v) box.value = v;
    if (typing) { if (!typing.name) typing.from = st.n; st.rename(typing, v, now()); }
  });
  box.addEventListener('keydown', e => { if (e.key === 'Enter' || e.key === 'Escape') { e.preventDefault(); endType(); } });
  box.addEventListener('blur', () => setTimeout(() => { if (typing && document.activeElement !== box) endType(); }, 250));
  function endType() {
    const tr = typing; if (!tr) return; typing = null; st.typing = false; document.body.classList.remove('typing'); box.blur();
    if (!tr.name.trim()) { eng.close(tr.ch, now()); st.trains[tr.row] = null; st.flaps.set(tr.row, 0, '', now()); st.flaps.set(tr.row, 1, '', now()); return; }
    st.settle(tr, now()); eng.chime(now() + 0.1); did('type');
    if (![...tr.name].some(c => c in SOUNDING)) hint('No vowels, so it only rolls through');
  }
  function chips() { $('chips').replaceChildren(...KIND_KEYS.map(k => { const b = document.createElement('button'); b.textContent = KINDS[k].label; b.setAttribute('aria-pressed', typing.kind === k); b.onpointerdown = e => { e.preventDefault(); st.revoice(typing, k, now()); chips(); }; return b; })); }

  $('last').onclick = () => { if (!open) return; wake(); if (typing) endType(); const n = st.lastTrain(now()); hint(n ? 'Mind the doors' : 'They have all gone already'); };

  // ---- opening
  function wake() { if (ctx && ctx.state !== 'running') ctx.resume(); }
  const AC = window.AudioContext || window.webkitAudioContext;
  function idle() {                                    // before the first tap the board says how to start
    st = new Station({ step: 0.127, clack() {} }, { auto: false }); const at = performance.now() / 1000 + 0.4;
    [['', ''], ['TAP TO OPEN', ''], ['THE STATION', '']].forEach(([a, b], i) => { st.flaps.set(i, 0, a, at + i * 0.3); st.flaps.set(i, 1, b, at); });
  }
  function begin() {
    if (open) return; document.removeEventListener('pointerup', begin); document.removeEventListener('keydown', begin);
    try { if (navigator.audioSession) navigator.audioSession.type = 'playback'; } catch {}   // or the phone's silent switch mutes it
    ctx = new AC({ latencyHint: 'interactive' }); ctx.resume();
    eng = new Engine(ctx); const old = st; st = new Station(eng);
    const t0 = ctx.currentTime + 0.15;
    old.flaps.rows.forEach((row, r) => row.forEach((line, l) => line.forEach((c, i) => { st.flaps.rows[r][l][i].from = c.n ? (c.from + c.n) % WHEEL.length : c.from; })));
    for (let r = 0; r < ROWS; r++) st.flaps.set(r, 0, '', t0);
    st.begin(t0); open = true; hint(); window.departures = { st, eng, ctx };
    st.call(0, { kind: 'hats', t: t0 + 0.6, bars: 2 }); st.trains[0].from = 16;
    st.advance(t0 + 0.1);
    const run = () => { if (ctx.state === 'running') st.advance(ctx.currentTime + (document.hidden ? 1.6 : 0.12)); };
    setInterval(run, 25); document.addEventListener('visibilitychange', () => { run(); if (!document.hidden) wake(); });
  }
  document.addEventListener('pointerup', begin); document.addEventListener('keydown', begin);
  addEventListener('keydown', e => { if (!open || typing || e.repeat || e.metaKey || e.ctrlKey) return; if (/^[1-6]$/.test(e.key)) st.tap(+e.key - 1, now()); if (e.key === ' ') { e.preventDefault(); eng.kickOn = !eng.kickOn; } });
  addEventListener('resize', () => { if (!typing) layout(); });
  addEventListener('contextmenu', e => e.preventDefault());

  layout(); idle(); draw();
})();
