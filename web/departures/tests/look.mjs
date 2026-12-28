// SPDX-License-Identifier: MPL-2.0
// Plays the built page with a finger and takes pictures:   node web/departures/tests/look.mjs OUTDIR
import { createRequire } from 'node:module';
const { chromium } = createRequire(import.meta.url)('playwright');
const out = process.argv[2] || '/tmp', page0 = new URL('../../../build/departures/index.html', import.meta.url).href;
const b = await chromium.launch({ args: ['--autoplay-policy=no-user-gesture-required'] });
const c = await b.newContext({ viewport: { width: 390, height: 750 }, deviceScaleFactor: 2, hasTouch: true, isMobile: true }), p = await c.newPage(), bad = [];
p.on('pageerror', e => bad.push(e.message)); p.on('console', m => m.type() === 'error' && bad.push(m.text()));
const cdp = await c.newCDPSession(p), touch = (type, x, y) => cdp.send('Input.dispatchTouchEvent', { type, touchPoints: type === 'touchEnd' ? [] : [{ x, y }] });
const S = f => p.evaluate(f), wait = ms => p.waitForTimeout(ms), shot = n => p.screenshot({ path: `${out}/${n}.png` });
const must = (ok, what) => { console.log(ok ? 'ok  ' : 'FAIL', what); if (!ok) process.exitCode = 1; };
const rowY = r => S(`(${r}+.35)*((750-74-64-93.75-6)/6)+74`), names = () => S(`departures.st.trains.map(t=>t&&[t.name.trim(),t.kind,t.state,t.late,+t.near.toFixed(2)].join(' '))`);
await p.goto(page0); await wait(3000); await shot('1-closed');
await p.touchscreen.tap(200, 400); await wait(1200); await shot('2-opening');
must(await S(`departures.ctx.state`) === 'running', 'the tap opened the sound');
await S(`departures.st.auto = false`);      // or it may call a train to the row the finger is going for
await wait(7000);
await p.touchscreen.tap(150, await rowY(2)); await wait(700); await shot('3-called'); must(await S(`!!departures.st.trains[2]`), 'tapping an empty row calls a train');
await wait(5000); await shot('4-running');
const y = await rowY(2); await touch('touchStart', 100, y); for (let i = 1; i <= 12; i++) { await touch('touchMove', 100 + i * 10, y); await wait(20); } await wait(300); await shot('5-late'); await touch('touchEnd');
must(await S(`departures.st.trains[2].late`) >= 4, 'dragging sideways makes it late');
await touch('touchStart', 100, y); for (let i = 1; i <= 10; i++) { await touch('touchMove', 100, y + i * 9); await wait(20); } await touch('touchEnd'); must(await S(`departures.st.trains[2].near`) < 0.7, 'dragging down sends it farther');
await touch('touchStart', 100, y); await wait(1500); must(await S(`!!departures.st.trains[2].held`), 'holding sticks it'); await shot('6-held'); await touch('touchEnd'); must(await S(`!departures.st.trains[2].held`), 'letting go lets go');
const k = await S(`departures.st.trains[2].kind`); await p.touchscreen.tap(360, (await rowY(2)) + 33); must(await S(`departures.st.trains[2].kind`) !== k, 'tapping its sound changes it');
await p.tap('#type'); await p.keyboard.type('kebab o clock', { delay: 60 }); await wait(900); await shot('7-typing'); await p.keyboard.press('Enter'); await wait(300);
must((await names()).some(n => n && n.startsWith('KEBAB O CLOCK')), 'a typed name is a train');
await wait(4000); await p.touchscreen.tap(150, await rowY(2)); must(await S(`departures.st.trains[2].state`) === 'gone', 'tapping a train sends it off'); await wait(1500); await shot('8-leaving'); await wait(1500); await shot('9-gone');
await S(`departures.st.auto = true`); await p.tap('#last'); await wait(14000); await shot('10-last'); console.log(await names());
must(await S(`departures.eng.kickOn`), 'the kick was never touched');
await p.touchscreen.tap(352, 38); must(!(await S(`departures.eng.kickOn`)), 'the clock is the kick');
console.log(bad.length ? bad : 'no errors'); if (bad.length) process.exitCode = 1;
await b.close();
