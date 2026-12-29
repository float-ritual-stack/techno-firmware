// SPDX-License-Identifier: MPL-2.0
// DESIRE LINES, the sound: the hall, the tunnel echo and most of the hits are DEPARTURES' (../../departures/src/engine.js,
// put in front of this file by build.mjs). Here is what a road needs on top: a drum, a slap, and one way to hit anything.

const SOUNDS = {                                        // semis: does height on the map play notes, or only lean the pitch
  kick:   { label: 'KICK',   color: '#efa970', gain: 0.95, room: 0.05, echo: 0.00, notes: 0 },
  sub:    { label: 'SUB',    color: '#81aee9', gain: 0.62, room: 0.04, echo: 0.00, notes: 1, duck: 1 },
  hats:   { label: 'HATS',   color: '#e5d58b', gain: 0.62, low: 800, oct: 4.4, room: 0.70, echo: 0.06, notes: 0 },
  slap:   { label: 'SLAP',   color: '#e88c99', gain: 0.95, low: 600, oct: 4.4, room: 0.60, echo: 0.10, notes: 0 },
  drum:   { label: 'DRUM',   color: '#d98a5f', gain: 0.46, low: 260, oct: 5.6, room: 0.22, echo: 0.10, notes: 0 },
  rail:   { label: 'RAIL',   color: '#9fc0c4', gain: 0.42, low: 300, oct: 5.6, room: 0.40, echo: 0.28, notes: 1 },
  throat: { label: 'THROAT', color: '#c99be8', gain: 0.46, room: 0.40, echo: 0.34, notes: 1 },
  bell:   { label: 'BELL',   color: '#a6e4c5', gain: 0.24, room: 0.45, echo: 0.60, notes: 1 },
  hum:    { label: 'HUM',    color: '#8f8be0', gain: 0.30, room: 0.30, echo: 0.10, notes: 1, duck: 1 },
};
const SOUND_KEYS = Object.keys(SOUNDS);
const PENTA = [-5, -2, 0, 0, 3, 5, 7, 7, 10, 12];       // every two squares up is the next one; the low end stays near home
const semisFor = (sound, y) => SOUNDS[sound].notes ? PENTA[Math.max(0, Math.min(9, Math.floor((ROWS - y) * 0.6)))] : (ROWS / 2 - y) * 0.45;

class Walks extends Engine {
  constructor(ctx, dest, rnd) {
    super(ctx, dest, rnd); this.hums = new Map(); const P2 = 2 * Math.PI;
    this.b.drum = [0, 1, 2].map(v => this.buf(0.5, (d, sr, c, n) => {        // a tom with a wet skin
      let ph = 0, l = 0;
      for (let i = 0; i < n; i++) { const t = i / sr; ph += P2 * (88 + 46 * Math.exp(-t * (30 + 4 * v))) / sr; l += 0.09 * (this.noise() - l);
        d[i] = Math.tanh(1.5 * (Math.sin(ph) + 0.2 * Math.sin(2.31 * ph)) * Math.exp(-t * 9) + 1.4 * l * Math.exp(-t * 34)) * 0.8 * Math.min(1, t / 0.0015) * Math.min(1, (n - i) / (0.03 * sr)); }
    }));
    this.b.slap = [0, 1, 2, 3].map(v => this.buf(0.4, (d, sr, c, n) => {     // hands on tile, not quite together
      const at = [0, 0.009 + 0.002 * v, 0.021 - 0.002 * v]; let a = 0, h = 0;
      for (let i = 0; i < n; i++) { const t = i / sr; let e = 0; for (const s of at) if (t >= s) e += Math.exp(-(t - s) * (s === at[2] ? 26 : 210)) * 0.6;
        a += 0.24 * (this.noise() - a); h += 0.055 * (a - h); d[i] = Math.tanh((a - h) * e * 3.2) * 0.75 * Math.min(1, t / 0.001); }
    }));
  }
  source(sound, n) {
    const b = this.b;
    return { kick: b.kick[n % 4], sub: b.low[0], hats: b.hats[[0, 1, 0, 3, 1][n % 5]], slap: b.slap[n % 4], drum: b.drum[n % 3], rail: b.rails[1], throat: b.voice[[3, 0, 4, 1][n % 4]], bell: b.bell[0] }[sound];
  }
  // One corner. wet 0..1 is the fog: the hit steps back into the room. `n` counts laps and corners, for the small differences.
  strike(o, t) {
    const { sound, loud, level, tone, tail, semis, pan, wet, n } = o, S = SOUNDS[sound], c = this.ctx, kick = sound === 'kick';
    const s = c.createBufferSource(), f = c.createBiquadFilter(), g = c.createGain(), p = c.createStereoPanner(), dry = c.createGain();
    const r = k => { const x = Math.sin((n + 1) * 12.9898 + k * 78.233) * 43758.5453; return x - Math.floor(x) - 0.5; };       // the same corner on the same lap is the same every time
    const v = S.gain * (level / 0.7) * loud ** 1.3 * (kick ? 1 : 1 + 0.34 * r(1)), len = 0.05 * 2 ** (tail * 5);
    s.buffer = this.source(sound, n); s.playbackRate.value = 2 ** ((semis + (kick || S.notes ? 0 : r(2) * 0.7)) / 12);
    f.type = 'lowpass'; f.Q.value = 0.9; f.frequency.value = Math.min(16000, (S.low || 170) * 2 ** (tone * (S.oct || 6.6) + (kick || S.notes ? 0 : r(3) * 0.5) - (1 - loud) * 0.9 - wet * 1.3));
    g.gain.setValueAtTime(v, t); if (tail < 0.95) g.gain.setTargetAtTime(0, t + len * 0.5, len * 0.5);
    p.pan.value = kick || sound === 'sub' ? 0 : pan * 0.7; dry.gain.value = 1 - 0.72 * wet * (kick || sound === 'sub' ? 0.3 : 1);
    s.connect(f); f.connect(g); g.connect(p); p.connect(dry); dry.connect(kick ? this.kickBus : S.duck ? this.ducked : this.dry);
    const send = (to, a) => { if (a < 0.004) return; const q = c.createGain(); q.gain.value = a; p.connect(q); q.connect(to); };
    const low = kick || sound === 'sub' ? 0.25 : 1;
    send(this.room, S.room * (0.35 + 0.9 * tail) + 1.1 * wet * low); send(this.echo, S.echo * (0.2 + 1.2 * tail) + 0.35 * wet * low * (S.echo ? 1 : 0));
    s.onended = () => { g.disconnect(); p.disconnect(); dry.disconnect(); }; s.start(t);
    if (kick) {
      if (this.lastKick) this.lastKick.g.gain.cancelScheduledValues(t), this.lastKick.g.gain.setTargetAtTime(0, t, 0.004);
      this.lastKick = { g }; const d = this.ducked.gain, deep = 1 - 0.55 * loud * Math.min(1, level / 0.7);
      d.setTargetAtTime(deep, t, 0.006); d.setTargetAtTime(1, t + 0.07, 0.09);
    }
  }
  // The hum never stops: it slides from corner to corner, and takes as long as the road between them does.
  hum(id, o, t, glide) {
    let h = this.hums.get(id); const c = this.ctx, f0 = ROOT * 2 * 2 ** (o.semis / 12);
    if (!h) {
      h = { osc: [0, 1, 2].map(i => { const x = c.createOscillator(); x.type = 'sawtooth'; x.frequency.setValueAtTime(f0 * [1, 1.0045, 0.5][i], t); return x; }), f: c.createBiquadFilter(), g: c.createGain(), p: c.createStereoPanner(), room: c.createGain(), echo: c.createGain(), at: f0 };
      h.f.type = 'lowpass'; h.f.Q.value = 3.5; h.g.gain.value = 0; for (const x of h.osc) { x.connect(h.f); x.start(t); }
      h.f.connect(h.g); h.g.connect(h.p); h.p.connect(this.ducked); h.p.connect(h.room); h.room.connect(this.room); h.p.connect(h.echo); h.echo.connect(this.echo); this.hums.set(id, h);
    }
    const v = SOUNDS.hum.gain * (o.level / 0.7) * 0.5, to = ROOT * 2 * 2 ** (o.next / 12), cut = 110 * 2 ** (o.tone * 5.2 - o.wet * 0.6);
    h.osc.forEach((x, i) => { const k = [1, 1.0045, 0.5][i]; x.frequency.cancelScheduledValues(t); x.frequency.setValueAtTime(f0 * k, t); x.frequency.exponentialRampToValueAtTime(to * k, t + glide); });
    h.f.frequency.cancelScheduledValues(t); h.f.frequency.setTargetAtTime(cut * 2.6, t, 0.02); h.f.frequency.setTargetAtTime(cut, t + 0.09, 0.1 + o.tail * 0.7);
    h.g.gain.cancelScheduledValues(t); h.g.gain.setTargetAtTime(v * o.loud, t, 0.03); h.g.gain.setTargetAtTime(v * o.tail * 0.8, t + 0.12, 0.08 + o.tail * 0.8);
    h.p.pan.setTargetAtTime(o.pan * 0.5, t, 0.2); h.room.gain.setTargetAtTime(0.25 + o.wet * 1.1, t, 0.1); h.echo.gain.setTargetAtTime(0.06 + 0.3 * o.wet, t, 0.1);
  }
  hush(id, t) { const h = this.hums.get(id); if (!h) return; this.hums.delete(id); h.g.gain.cancelScheduledValues(t); h.g.gain.setTargetAtTime(0, t, 0.05); h.osc.forEach(x => x.stop(t + 0.5)); setTimeout(() => h.p.disconnect(), 900); }
}

// The clock: walks the ground a step at a time and hits what the walkers reach. Remembers when each step was, for the picture.
class Clock {
  constructor(eng, ground) { this.eng = eng; this.ground = ground; this.step = 0; this.t = 0; this.steps = []; this.hits = []; this.moved = []; this.held = 0; this.quiet = 0; this.live = new Set(); }
  begin(t) { this.t = t; }
  // Sixteenths off the beat come a little late: swung, not rolling.
  when(step, t) { return t + (step & 1 ? this.eng.step * 0.13 : 0); }
  advance(until) {
    const E = this.eng, G = this.ground;
    while (this.t < until) {
      if (E.bpm !== G.bpm) E.setTempo(G.bpm, Math.max(this.t, E.ctx.currentTime));
      const s = this.step, t = Math.max(this.when(s, this.t), E.ctx.currentTime);
      if (this.line && s % 16 === 0) { this.line = false; G.lineUp(s); }
      this.steps.push([this.t, s]); if (this.steps.length > 400) this.steps.splice(0, 200);
      if (s % 128 === 0 && s && G.wander && s - this.quiet >= 96) { const r = G.stray(this.held); if (r) this.moved.push({ t: this.t, id: r.id }); }
      const humming = new Set();
      for (const r of G.roads) if (r.sound === 'hum' && !r.mute && G.walkers(r, s).length) humming.add(r.id);
      for (const id of [...E.hums.keys()]) if (!humming.has(id)) E.hush(id, t);
      for (const h of G.hitsAt(s)) {
        const r = h.road, c = h.hit, wet = G.wet(c.x, c.y, s), n = Math.abs(h.lap) * 7 + c.i * 3 + r.id * 11;
        this.hits.push({ t, x: c.x, y: c.y, loud: h.loud, id: r.id, wet, sound: r.sound, mute: r.mute }); if (this.hits.length > 260) this.hits.splice(0, 130);
        if (r.mute) continue;
        const o = { sound: r.sound, loud: h.loud, level: r.level, tone: r.tone, tail: r.tail, semis: semisFor(r.sound, c.y), pan: c.x / COLS * 2 - 1, wet, n };
        if (r.sound === 'hum') { o.next = semisFor('hum', c.to[1]); E.hum(r.id, o, t, Math.max(0.05, c.run * E.step * 0.96)); } else E.strike(o, t);
      }
      this.t += E.step; this.step++;
    }
  }
  at(t) {                                               // the step at a moment, with its fraction
    const a = this.steps; for (let i = a.length - 1; i >= 0; i--) if (a[i][0] <= t) return a[i][1] + Math.min(1.5, (t - a[i][0]) / this.eng.step); return a.length ? a[0][1] : 0;
  }
}
