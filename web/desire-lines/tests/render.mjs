// SPDX-License-Identifier: MPL-2.0
// The same sound without a page:   node web/desire-lines/tests/render.mjs OUT.s16 SECONDS SEED MAP [solo:SOUND]
// 48 kHz stereo 16-bit. MAP is 0 to 4. solo:SOUND plays that map with every road but the kick's on one sound, and no kick.
import { createRequire } from 'node:module';
import { writeFileSync } from 'node:fs';
import { sound } from '../build.mjs';
const { chromium } = createRequire(import.meta.url)('playwright');
const [out, secs = '60', seed = '1', map = '0', what = ''] = process.argv.slice(2);
const b = await chromium.launch(), p = await b.newPage(); p.on('pageerror', e => { console.error(e.message); process.exitCode = 1; });
await p.addScriptTag({ content: sound() + '\nObject.assign(window,{Walks,Clock,Ground,MAPS,SOUNDS});' });
const res = await p.evaluate(async ([secs, seed, map, what]) => {
  let s = seed >>> 0; const rnd = () => { s = s + 0x6D2B79F5 | 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
  const c = new OfflineAudioContext(2, secs * 48000, 48000), e = new Walks(c, c.destination, rnd), g = new Ground(rnd).load(MAPS[map]), k = new Clock(e, g), count = {};
  if (what.startsWith('solo:')) for (const r of g.roads) { if (r.sound === 'kick') r.mute = what !== 'solo:kick'; else if (what === 'solo:kick') r.mute = true; else r.sound = what.slice(5); }
  if (what.startsWith('only:')) for (const r of g.roads) r.mute = r.sound !== what.slice(5);
  if (what === 'solo:kick') for (const r of g.roads) r.mute = r.sound !== 'kick';
  let from = 0; k.begin(0.1); const go = t => { k.advance(t + 0.6); for (const h of k.hits) if (h.t >= from - 1e-6 && !h.mute) count[h.sound] = (count[h.sound] || 0) + 1; from = k.t; };
  go(0); for (let t = 0.5; t < secs; t += 0.5) c.suspend(t).then(() => { go(t); c.resume(); });
  const a = await c.startRendering(), L = a.getChannelData(0), R = a.getChannelData(1), o = new Int16Array(L.length * 2);
  let peak = 0; for (let i = 0; i < L.length; i++) { peak = Math.max(peak, Math.abs(L[i]), Math.abs(R[i])); o[2 * i] = L[i] * 32000; o[2 * i + 1] = R[i] * 32000; }
  let str = ''; const u = new Uint8Array(o.buffer); for (let i = 0; i < u.length; i += 32768) str += String.fromCharCode(...u.subarray(i, i + 32768));
  return { b64: btoa(str), peak, count, moved: k.moved.length, name: g.name, bars: secs * MAPS[map].bpm / 240 };
}, [+secs, +seed, +map, what]);
writeFileSync(out, Buffer.from(res.b64, 'base64')); console.log(res.name, what, 'peak', res.peak.toFixed(3), 'hits a bar', JSON.stringify(Object.fromEntries(Object.entries(res.count).map(([k, v]) => [k, +(v / res.bars).toFixed(1)]))), 'walls moved', res.moved);
await b.close();
