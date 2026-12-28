// SPDX-License-Identifier: MPL-2.0
// Three hours of nobody touching it, without sound:   node web/departures/tests/station.mjs
import { readFileSync as r } from 'node:fs';
const src = new URL('../src/', import.meta.url), { Station, KINDS, WHEEL, PLACES, EXCUSES, SOUNDING } = new Function(['engine.js', 'station.js'].map(f => r(new URL(f, src), 'utf8')).join('\n') + '\nreturn {Station,KINDS,WHEEL,PLACES,EXCUSES,SOUNDING}')();
let bad = 0; const must = (ok, what) => { if (!ok) { bad++; console.log('FAIL', what); } };
for (const p of PLACES) must(p.length <= 16 && [...p].every(c => WHEEL.includes(c)) && [...p].some(c => c in SOUNDING), p);
for (const p of EXCUSES) must(p.length <= 16, p);
for (let seed = 1; seed <= 6; seed++) {
  let s = seed; const rnd = () => (s = (s * 1103515245 + 12345) & 0x7fffffff, (s >> 8) / 0x7fffff % 1), count = [0, 0, 0, 0, 0, 0, 0], kinds = {}; let opened = 0, closed = 0, late = 0, worst = 0, run = 0, clacks = 0;
  const e = { step: 15 / 118, kickOn: true, open: kind => (opened++, { kind }), close: () => closed++, clack: (t, n) => { clacks++; must(t > now - 2.6, 'a flap scheduled in the past ' + (now - t)); }, kick() {}, place() {}, hit() {}, rest() {}, pass() {} };
  const st = new Station(e, { rnd }); let now = 0; st.begin(0); const bars = 5300 / 6 | 0;
  for (let b = 0; b < bars; b++) { now = b * 16 * e.step; st.advance(now + 0.001); const live = st.live(); count[live.length]++; for (const t of live) kinds[t.kind] = (kinds[t.kind] || 0) + 1; if (live.some(t => t.late)) late++;
    run = live.length ? 0 : run + 1; worst = Math.max(worst, run); must(new Set(live.map(t => t.kind)).size === live.length, 'two of a kind'); must(live.length <= 4, 'crowded');
    st.trains.forEach((t, r) => { if (!t) { const txt = st.flaps.rows[r].flat().map(c => WHEEL[st.flaps.at(c, now + 99)[0]]).join('').trim(); must(!txt, 'a row with no train still says ' + txt); } }); }
  must(opened - closed === st.trains.filter(Boolean).length, 'a train was not let go'); must(worst <= 16, 'kick alone for ' + worst + ' bars');
  console.log('seed', seed, 'bars with 0..4 trains', count.slice(0, 5).join(' '), '| kick alone at most', worst, '| late', late, '| clack ticks a bar', (clacks / bars).toFixed(1), JSON.stringify(kinds));
}
console.log(bad ? bad + ' wrong' : 'all right'); process.exitCode = bad ? 1 : 0;
