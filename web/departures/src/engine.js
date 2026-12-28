// SPDX-License-Identifier: MPL-2.0
// DEPARTURES, the sound. Every hit is worked out once into a buffer; playing is only placing them in a room.
// The same code runs live and in an OfflineAudioContext (tests/render.mjs).

const KINDS = {
  low:   { label: 'LOW',   div: 1, lock: 16, gain: 0.95, room: 0.04, echo: 0.00, pan: 0,     duck: 1 },
  hats:  { label: 'HATS',  div: 1, lock: 0,  gain: 0.33, room: 0.95, echo: 0.10, pan: 0.25,  duck: 0 },
  rails: { label: 'RAILS', div: 1, lock: 0,  gain: 0.42, room: 0.34, echo: 0.16, pan: -0.3,  duck: 0 },
  bell:  { label: 'BELL',  div: 2, lock: 0,  gain: 0.25, room: 0.40, echo: 0.62, pan: 0.35,  duck: 0 },
  voice: { label: 'VOICE', div: 2, lock: 0,  gain: 0.38, room: 0.42, echo: 0.30, pan: -0.12, duck: 0 },
  hum:   { label: 'HUM',   div: 4, lock: 0,  gain: 0.30, room: 0.30, echo: 0.12, pan: 0,     duck: 1 },
};
const KIND_KEYS = Object.keys(KINDS);

// A letter that sounds, and which of the five sounds it is. Everything else is a rest you can read.
const SOUNDING = { A: 0, E: 1, I: 2, O: 3, U: 4, Y: 2, 4: 0, 3: 1, 1: 2, 0: 3 };
const ROOT = 43.65;                                   // F1
const LOW_NOTES = [0, 3, 5, 0, -2], BELL_NOTES = [0, 3, 7, -2, -5];
const FORMANTS = [[700, 1150], [470, 1750], [300, 2150], [450, 830], [330, 700]];

class Engine {
  constructor(ctx, dest = ctx.destination, rnd = Math.random) {
    this.ctx = ctx; this.rnd = rnd; this.bpm = 118;
    this.kickOn = true; this.lastKick = null;
    const g = (v, to) => { const n = ctx.createGain(); n.gain.value = v; if (to) n.connect(to); return n; };

    const clip = ctx.createWaveShaper(), curve = new Float32Array(2049);
    for (let i = 0; i < 2049; i++) { const x = (i / 1024 - 1) * 1.5; curve[i] = Math.tanh(x) * 0.92; }
    clip.curve = curve; clip.oversample = '2x'; clip.connect(dest);
    const hp = ctx.createBiquadFilter(); hp.type = 'highpass'; hp.frequency.value = 27; hp.Q.value = 0.6; hp.connect(clip);
    this.out = g(0.72, hp);

    this.kickBus = g(1, this.out);
    this.dry = g(1, this.out);
    this.ducked = g(1, this.out);                     // what the kick leans on
    this.roomOut = g(0.9, this.ducked);
    const room = ctx.createConvolver(); room.normalize = false; room.buffer = this.roomBuffer(); room.connect(this.roomOut);
    this.room = g(1, room);

    // The tunnel: a ping and a pong, darker at every pass.
    this.echo = g(1); this.dl = ctx.createDelay(2); this.dr = ctx.createDelay(2);
    const lp = f => { const b = ctx.createBiquadFilter(); b.type = 'lowpass'; b.frequency.value = f; b.Q.value = 0.3; return b; };
    const hpf = ctx.createBiquadFilter(); hpf.type = 'highpass'; hpf.frequency.value = 170;
    const la = lp(1900), lb = lp(1500);
    this.echo.connect(hpf); hpf.connect(this.dl); this.dl.connect(la); la.connect(this.dr); this.dr.connect(lb);
    this.fb = g(0.56, this.dl); lb.connect(this.fb);
    const pl = ctx.createStereoPanner(), pr = ctx.createStereoPanner(); pl.pan.value = -0.65; pr.pan.value = 0.65;
    la.connect(pl); lb.connect(pr);
    const wet = g(0.62, this.ducked); pl.connect(wet); pr.connect(wet); wet.connect(g(0.35, this.room));

    this.makeBuffers();
    this.setTempo(118, 0);
  }

  get step() { return 15 / this.bpm; }
  setTempo(bpm, t) {
    this.bpm = bpm;
    this.dl.delayTime.setTargetAtTime(this.step * 3, t, 0.08);
    this.dr.delayTime.setTargetAtTime(this.step * 3, t, 0.08);
  }

  // ---- buffers
  buf(sec, fn, ch = 1) {
    const sr = this.ctx.sampleRate, n = Math.floor(sec * sr), b = this.ctx.createBuffer(ch, n, sr);
    for (let c = 0; c < ch; c++) fn(b.getChannelData(c), sr, c, n);
    return b;
  }
  noise() { return this.rnd() * 2 - 1; }

  roomBuffer() {                                      // a tiled hall: bright for a moment, then only its low hum
    return this.buf(2.8, (d, sr, c, n) => {
      let a = 0, b = 0, h = 0, e = 0;
      for (let i = 0; i < n; i++) {
        const t = i / sr, cut = 420 + 5200 * Math.exp(-t * 7), k = 1 - Math.exp(-2 * Math.PI * cut / sr);
        a += k * (this.noise() - a); b += k * (a - b); h += 0.012 * (b - h);
        d[i] = (b - h) * Math.exp(-t * 2.5) * Math.min(1, t / 0.014);
      }
      for (const [ms, g] of c ? [[11, .5], [19, -.4], [31, .33], [47, -.25]] : [[8, .5], [23, -.4], [29, .33], [53, -.25]]) d[Math.floor(ms * sr / 1000)] += g * 0.6;
      const f = c ? 249 : 263;
      for (let i = 0; i < n; i++) { const t = i / sr; d[i] += 0.012 * Math.sin(2 * Math.PI * f * t) * Math.exp(-t * 3) * Math.min(1, t / 0.02); }
      for (let i = 0; i < n; i++) e += d[i] * d[i];
      const s = 0.85 / Math.sqrt(e); for (let i = 0; i < n; i++) d[i] *= s;
    }, 2);
  }

  makeBuffers() {
    const P2 = 2 * Math.PI, B = this.b = {};
    // Four kicks in a row, each with the same thump and a slightly different simmer under it.
    B.kick = [0, 1, 2, 3].map(v => this.buf(0.62, (d, sr, c, n) => {
      let ph = 0, l1 = 0, l2 = 0, l3 = 0;
      for (let i = 0; i < n; i++) {
        const t = i / sr, f = 46 + 128 * Math.exp(-t * 38) + 26 * Math.exp(-t * 9);
        ph += P2 * f / sr;
        const body = Math.tanh(1.9 * Math.sin(ph) * Math.exp(-t * 7.5));
        const w = this.noise(); l1 += 0.011 * (w - l1); l2 += 0.011 * (l1 - l2);
        const swell = Math.min(1, Math.max(0, (t - 0.09) / 0.12)) * Math.exp(-Math.max(0, t - 0.24) * (4 + v));
        const simmer = Math.tanh((l2 * 26 + 0.5 * Math.sin(P2 * (ROOT + 2) * t + v)) * 1.5) * swell * (0.2 + 0.035 * v);
        l3 += 0.4 * (w - l3);
        d[i] = (body * 0.86 + simmer + 0.10 * l3 * Math.exp(-t * 420)) * Math.min(1, (n - i) / (0.03 * sr));
      }
    }));

    B.low = LOW_NOTES.map((s, v) => this.buf(0.46, (d, sr, c, n) => {
      const f = ROOT * 2 ** (s / 12); let l = 0;
      for (let i = 0; i < n; i++) {
        const t = i / sr, e = Math.min(1, t / 0.006) * Math.exp(-t * 5.2) * Math.min(1, (n - i) / (0.05 * sr));
        const x = Math.sin(P2 * f * t) + 0.42 * Math.sin(P2 * 2 * f * 1.004 * t + 0.6);
        const y = Math.sin(x * (1.1 + 1.5 * Math.exp(-t * (9 + v))));                       // folded, and it unfolds: small speakers hear this part
        l += 0.12 * (y - l); d[i] = l * e * 0.8;
      }
    }));

    B.hats = [[.05, 2600, .5], [.09, 1500, .35], [.03, 4300, .7], [.15, 900, .3], [.22, 620, .2]].map(([len, cut, tick]) => this.buf(0.55, (d, sr, c, n) => {
      let a = 0, h = 0, q = 0, k = 1 - Math.exp(-P2 * cut * 2 / sr), kh = 1 - Math.exp(-P2 * cut * 0.45 / sr);
      for (let i = 0; i < n; i++) {
        const t = i / sr, w = this.noise(); a += k * (w - a); h += kh * (a - h);
        q = (a - h) * Math.min(1, t / 0.004) * Math.exp(-t / len);
        d[i] = Math.tanh(q * 2.4) * 0.8 + tick * 0.4 * Math.sin(P2 * 250 * t) * Math.exp(-t * 34);
      }
    }));

    // Rail joints and pipes: a knock, and the second axle just behind it.
    B.rails = [[196, .10], [262, .08], [349, .07], [147, .13], [118, .17]].map(([f, len]) => this.buf(0.6, (d, sr, c, n) => {
      const modes = [[1, 1, 1], [2.32, .5, .7], [4.25, .28, .45], [6.63, .13, .3]];
      const hit = (at, g) => { for (let i = Math.floor(at * sr); i < n; i++) {
        const t = i / sr - at; let y = 0;
        for (const [m, a, l] of modes) y += a * Math.sin(P2 * f * m * t) * Math.exp(-t / (len * l));
        d[i] += g * Math.tanh(1.4 * (y + 0.35 * this.noise() * Math.exp(-t * 500))) * Math.min(1, t / 0.0008);
      } };
      hit(0, 0.62); hit(0.064, 0.26);
    }));

    B.bell = BELL_NOTES.map(s => this.buf(1.6, (d, sr, c, n) => {
      const f = ROOT * 8 * 2 ** (s / 12);
      for (let i = 0; i < n; i++) {
        const t = i / sr, m = Math.sin(P2 * f * 2.76 * t) * 1.5 * Math.exp(-t * 9);
        d[i] = 0.6 * Math.sin(P2 * f * t + m + 0.12 * Math.sin(P2 * 4.7 * t)) * Math.exp(-t * 3.4) * Math.min(1, t / 0.007) * Math.min(1, (n - i) / (0.1 * sr));
      }
    }));

    // Someone reading the name out over a speaker that has been damp since 1994. Vowels only, it's all that gets through.
    B.voice = FORMANTS.map(([f1, f2], v) => this.buf(0.42, (d, sr, c, n) => {
      const bp = (f, q) => { const w = P2 * f / sr, al = Math.sin(w) / (2 * q), a0 = 1 + al; let x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        return x => { const y = (al * (x - x2) + 2 * Math.cos(w) * y1 - (1 - al) * y2) / a0; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; }; };
      const A = bp(f1, 6), C = bp(f2, 9), D = bp(2700, 8), spk = bp(1050, 0.6); let ph = 0;
      for (let i = 0; i < n; i++) {
        const t = i / sr, f = (v === 2 ? 98 : 87.3) * (1.06 - 0.22 * t) * (1 + 0.012 * Math.sin(P2 * 5.3 * t));
        ph = (ph + f / sr) % 1;
        const src = Math.exp(-ph * 7) * 2 - 0.5 + 0.10 * this.noise();
        const y = A(src) * 1.0 + C(src) * 0.7 + D(src) * 0.22;
        const e = Math.min(1, t / 0.035) * Math.min(1, Math.max(0, (0.34 - t) / 0.16));
        d[i] = Math.tanh(spk(Math.tanh(y * 5)) * 2.2) * e * 0.6;
      }
    }));

    B.clack = Array.from({ length: 10 }, (_, v) => this.buf(0.06, (d, sr, c, n) => {
      const f = 820 + 95 * v, g = 205 + 9 * v; let h = 0;
      for (let i = 0; i < n; i++) {
        const t = i / sr, w = this.noise(); h += 0.5 * (w - h);
        d[i] = 0.55 * h * Math.exp(-t * 900) + 0.34 * Math.sin(P2 * f * t) * Math.exp(-t * 210) + 0.26 * Math.sin(P2 * g * t) * Math.exp(-t * 95);
      }
    }));

    B.wing = this.buf(0.07, (d, sr, c, n) => { let a = 0; for (let i = 0; i < n; i++) { const t = i / n; a += 0.16 * (this.noise() - a); d[i] = a * Math.sin(Math.PI * t) ** 2; } });
    B.coo = this.buf(0.75, (d, sr, c, n) => { let ph = 0; for (let i = 0; i < n; i++) {
      const t = i / sr, e = t < 0.2 ? Math.sin(Math.PI * t / 0.2) * 0.6 : t > 0.26 ? Math.sin(Math.PI * Math.min(1, (t - 0.26) / 0.48)) : 0;
      ph += P2 * (t < 0.23 ? 300 + 200 * t : 372 - 110 * (t - 0.26)) / sr;
      d[i] = 0.3 * Math.max(0, e) * (Math.sin(ph) + 0.12 * Math.sin(2 * ph)) * (0.75 + 0.25 * Math.sin(P2 * 26 * t)); } });
    B.wind = this.buf(3, (d, sr, c, n) => { let a = 0; for (let i = 0; i < n; i++) { a += 0.2 * (this.noise() - a); d[i] = a; }
      const x = Math.floor(0.2 * sr); for (let i = 0; i < x; i++) d[i] = d[i] * i / x + d[n - x + i] * (1 - i / x); });
  }

  play(buffer, t, gain, { rate = 1, to = this.dry, room = 0, echo = 0, pan = 0 } = {}) {
    const s = this.ctx.createBufferSource(), g = this.ctx.createGain(), p = this.ctx.createStereoPanner();
    s.buffer = buffer; s.playbackRate.value = rate; g.gain.value = gain; p.pan.value = Math.max(-1, Math.min(1, pan));
    s.connect(g); g.connect(p); p.connect(to); s.onended = () => { g.disconnect(); p.disconnect(); };
    if (room) { const r = this.ctx.createGain(); r.gain.value = room; g.connect(r); r.connect(this.room); }
    if (echo) { const r = this.ctx.createGain(); r.gain.value = echo; g.connect(r); r.connect(this.echo); }
    s.start(Math.max(t, 0)); return { s, g };
  }

  kick(t, n) {
    if (this.lastKick) this.lastKick.g.gain.setTargetAtTime(0, t, 0.004);
    this.lastKick = this.play(this.b.kick[n % 4], t, 0.86, { to: this.kickBus, room: 0.02 });
    const d = this.ducked.gain; d.setTargetAtTime(0.42, t, 0.006); d.setTargetAtTime(1, t + 0.07, 0.09);
  }
  clack(t, many, x, size) {                            // `many` flaps falling at once, centred on x (-1..1)
    const v = size * 0.14 * Math.sqrt(many);
    for (let i = 0; i < Math.min(2, many); i++)
      this.play(this.b.clack[Math.floor(this.rnd() * 10)], t + i * 0.006, v * (0.75 + 0.4 * this.rnd()) / (1 + i * 0.6), { rate: 0.9 + 0.2 * this.rnd(), pan: x * 0.7, room: 0.22 });
  }
  chime(t) { for (const [i, s] of [[0, 3], [1, -2]]) this.play(this.b.bell[0], t + i * this.step * 4, 0.045, { rate: 2 ** (s / 12), room: 0.8, echo: 0.3 }); }
  flutter(t) { for (let i = 0; i < 9; i++) this.play(this.b.wing, t + i * 0.062 + 0.004 * i * i * 0.3, 0.55 * (1 - i / 11), { room: 0.35, pan: -0.3 + i * 0.08 }); }
  coo(t, x) { this.play(this.b.coo, t, 0.16, { room: 0.5, pan: x }); }

  // A train going by: air, and joints in the rail that come quicker (leaving) or slower (coming in), all on the grid.
  pass(t, leaving, dir) {
    const c = this.ctx, len = this.step * (leaving ? 30 : 34), s = c.createBufferSource(), f = c.createBiquadFilter(), g = c.createGain(), p = c.createStereoPanner();
    s.buffer = this.b.wind; s.loop = true; f.type = 'bandpass'; f.Q.value = 0.7; g.gain.value = 0;
    s.connect(f); f.connect(g); g.connect(p); p.connect(this.dry); const r = c.createGain(); r.gain.value = 0.5; g.connect(r); r.connect(this.room);
    f.frequency.setValueAtTime(leaving ? 160 : 620, t); f.frequency.linearRampToValueAtTime(leaving ? 640 : 150, t + len * 0.6);
    if (leaving) f.frequency.linearRampToValueAtTime(260, t + len);
    g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(0.30, t + len * (leaving ? 0.5 : 0.35)); g.gain.linearRampToValueAtTime(0, t + len);
    p.pan.setValueAtTime(leaving ? -0.2 * dir : -0.9 * dir, t); p.pan.linearRampToValueAtTime(leaving ? 0.95 * dir : 0, t + len);
    s.start(t); s.stop(t + len + 0.1); s.onended = () => { g.disconnect(); p.disconnect(); r.disconnect(); };
    const at = leaving ? [4, 8, 11, 14, 16, 18, 19, 20, 21, 22, 23] : [0, 1, 2, 4, 6, 9, 12, 16, 22];
    at.forEach((k, i) => { const u = i / (at.length - 1), v = leaving ? 0.17 * Math.sin(Math.PI * (0.18 + 0.8 * u)) : 0.13 * Math.sin(Math.PI * (0.15 + 0.7 * u));
      this.play(this.b.rails[3 + (i & 1)], t + k * this.step, v, { rate: leaving ? 1.05 - 0.25 * u : 1, room: 0.45, pan: dir * (leaving ? u : u - 1) * 0.8 }); });
  }

  // ---- one train's own way to the speakers
  open(kind) {
    const c = this.ctx, k = KINDS[kind], ch = { kind, in: c.createGain(), lp: c.createBiquadFilter(), pan: c.createStereoPanner(), dry: c.createGain(), room: c.createGain(), echo: c.createGain() };
    ch.lp.type = 'lowpass'; ch.lp.Q.value = 0.8; ch.lp.frequency.value = 200; ch.pan.pan.value = k.pan;
    ch.in.connect(ch.lp); ch.lp.connect(ch.pan); ch.pan.connect(ch.dry); ch.dry.connect(k.duck ? this.ducked : this.dry);
    ch.pan.connect(ch.room); ch.room.connect(this.room); ch.lp.connect(ch.echo); ch.echo.connect(this.echo);
    ch.dry.gain.value = 0; ch.room.gain.value = 0; ch.echo.gain.value = 0;
    if (kind === 'hum') {
      ch.osc = [1, 1.006, 1.5].map((m, i) => { const o = c.createOscillator(), g = c.createGain(); o.type = 'sawtooth'; o.frequency.value = ROOT * 2 * m; g.gain.value = [0.5, 0.5, 0.22][i]; o.connect(g); o.start(); ch['g' + i] = g; return o; });
      ch.form = [0, 1].map(i => { const f = c.createBiquadFilter(); f.type = 'bandpass'; f.Q.value = 5 + i * 3; f.frequency.value = FORMANTS[3][i]; const g = c.createGain(); g.gain.value = [1.5, 0.75][i]; f.connect(g); g.connect(ch.in); return f; });
      const body = c.createBiquadFilter(); body.type = 'lowpass'; body.frequency.value = 170; body.connect(ch.in);
      for (let i = 0; i < 3; i++) { ch['g' + i].connect(ch.form[0]); ch['g' + i].connect(ch.form[1]); ch['g' + i].connect(body); }
    }
    return ch;
  }
  // near 0..1: far away it is all room and no edge. gone 0..1: how far down the tunnel.
  place(ch, near, gone, t, glide = 0.05, dir = 1) {
    const k = KINDS[ch.kind], here = near * (1 - gone), v = k.gain * (0.12 + 0.88 * near) * (near > 0.001 ? 1 : 0);
    ch.lp.frequency.setTargetAtTime(170 * 2 ** (6.4 * here ** 0.6), t, glide);
    ch.dry.gain.setTargetAtTime(v * (0.25 + 0.75 * near) * (1 - gone) ** 1.6, t, glide);
    ch.room.gain.setTargetAtTime(v * k.room * (1.5 - 0.5 * near) * (1 - gone * 0.75), t, glide);
    ch.echo.gain.setTargetAtTime(v * (k.echo + (ch.kind === 'low' ? 0 : 0.75 * Math.sin(Math.PI * Math.min(1, gone * 1.15)))), t, glide);
    ch.pan.pan.setTargetAtTime(k.pan * (1 - gone) + 0.9 * dir * gone, t, glide);
    if (ch.osc) ch.osc.forEach(o => o.detune.setTargetAtTime(-500 * gone ** 1.5, t, glide));
  }
  hit(ch, v, t, accent, gone = 0, late = 0) {
    if (ch.kind === 'hum') { ch.form.forEach((f, i) => f.frequency.setTargetAtTime(FORMANTS[v][i], t, 0.16)); ch.in.gain.setTargetAtTime(1.0, t, 0.02); ch.in.gain.setTargetAtTime(0.62, t + 0.2, 0.3); return; }
    const s = this.ctx.createBufferSource(), g = this.ctx.createGain();
    s.buffer = this.b[ch.kind][v]; s.playbackRate.value = 2 ** ((-5 * gone ** 1.4 - late * 0.03 + (ch.kind === 'hats' ? (this.rnd() - 0.5) * 0.9 : 0)) / 12);
    g.gain.value = accent; s.connect(g); g.connect(ch.in); s.onended = () => g.disconnect(); s.start(Math.max(t, 0));
  }
  rest(ch, t) { if (ch.kind === 'hum') ch.in.gain.setTargetAtTime(0.34, t, 0.12); }
  close(ch, t) {
    for (const n of [ch.dry, ch.room, ch.echo]) n.gain.setTargetAtTime(0, t, 0.03);
    if (ch.osc) ch.osc.forEach(o => o.stop(t + 0.5));
  }
}
