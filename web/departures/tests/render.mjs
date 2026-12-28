// SPDX-License-Identifier: MPL-2.0
// The same engine without a page:   node web/departures/tests/render.mjs OUT.s16 SECONDS SEED [solo:KIND | alone | demo]
// Writes 48 kHz stereo 16-bit samples and prints what the station did.
import { createRequire } from 'node:module';
import { readFileSync as r, writeFileSync } from 'node:fs';
const { chromium } = createRequire(import.meta.url)('playwright');
const [out, secs = '60', seed = '1', what = 'alone'] = process.argv.slice(2), src = new URL('../src/', import.meta.url);
const b = await chromium.launch(), p = await b.newPage(); p.on('pageerror', e => { console.error(e.message); process.exitCode = 1; });
await p.addScriptTag({ content: ['engine.js', 'station.js'].map(f => r(new URL(f, src), 'utf8')).join('\n') + '\nObject.assign(window,{Engine,Station,KINDS});' });
const res = await p.evaluate(async ([secs, seed, what]) => {
  let s = seed >>> 0; const rnd = () => { s = s + 0x6D2B79F5 | 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
  const c = new OfflineAudioContext(2, secs * 48000, 48000), e = new Engine(c, c.destination, rnd), st = new Station(e, { rnd, auto: what === 'alone', clock: () => new Date(2026, 0, 1, 22, 0) }), log = []; let todo = [];
  const say = st.say.bind(st); st.say = (tr, t, o) => { const x = st.status(tr); if (tr.said !== x.replace(/\d+/, '#')) { tr.said = x.replace(/\d+/, '#'); log.push(t.toFixed(1) + ' ' + tr.name.trim() + ' [' + tr.kind + '] ' + x); } say(tr, t, o); };
  st.begin(0.1);
  if (what.startsWith('solo:')) { const k = what.slice(5); if (k !== 'kick') e.kickOn = false; if (KINDS[k]) { const tr = st.call(0, { kind: k, name: 'UNDERPASS IOY', t: 0.1, mine: true, bars: 1 }); tr.near = 1; e.place(tr.ch, 1, 0, 0.1, 0.01); } }
  if (what === 'alone') { st.call(0, { kind: 'hats', t: 0.6, bars: 2 }); st.trains[0].from = 16; }
  if (what === 'demo') { const at = (t, f) => todo.push([t, f]);
    at(4, t => st.call(0, { kind: 'hats', name: 'SMOKING AREA', t, mine: true, bars: 2 })); at(12, t => st.call(2, { kind: 'low', name: '   UNDERPASS', t, mine: true, bars: 2 })); at(22, t => st.call(3, { kind: 'voice', name: 'NEEDS A MINUTE', t, mine: true, bars: 2 }));
    at(34, t => st.delay(st.trains[3], 5, t)); at(42, t => st.tap(3, t)); at(54, t => st.call(1, { kind: 'bell', name: 'NOWHERE', t, mine: true, bars: 2 })); at(70, t => st.tap(0, t)); at(80, t => st.tap(1, t)); }
  const go = t => { for (const x of todo) if (!x.done && x[0] <= t) { x.done = 1; x[1](t + 0.02); } st.advance(t + 0.6); };
  go(0); for (let t = 0.5; t < secs; t += 0.5) c.suspend(t).then(() => { go(t); c.resume(); });      // a little ahead at a time, as it runs live
  const a = await c.startRendering(), L = a.getChannelData(0), R = a.getChannelData(1), o = new Int16Array(L.length * 2);
  let peak = 0; for (let i = 0; i < L.length; i++) { peak = Math.max(peak, Math.abs(L[i]), Math.abs(R[i])); o[2 * i] = L[i] * 32000; o[2 * i + 1] = R[i] * 32000; }
  let str = ''; const u = new Uint8Array(o.buffer); for (let i = 0; i < u.length; i += 32768) str += String.fromCharCode(...u.subarray(i, i + 32768));
  return { b64: btoa(str), log, peak };
}, [+secs, +seed, what]);
writeFileSync(out, Buffer.from(res.b64, 'base64')); console.log(what, 'peak', res.peak.toFixed(3)); if (what === 'alone' || what === 'demo') console.log(res.log.join('\n'));
await b.close();
