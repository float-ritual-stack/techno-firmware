// SPDX-License-Identifier: MPL-2.0
// QUARTERS' phone page in a phone-sized browser, with real touches, several at once.   node pocket/tests/fingers.mjs URL [shots folder]
import { createRequire } from "node:module";
import { execSync } from "node:child_process";
import { mkdirSync } from "node:fs";
const require = createRequire(import.meta.url);
let pw;
try { pw = require("playwright"); } catch { pw = require(execSync("npm root -g").toString().trim() + "/playwright"); }
const [url, shots] = process.argv.slice(2);
if (shots) mkdirSync(shots, { recursive: true });
let bad = 0;
const check = (ok, t) => { console.log(`${ok ? "ok    " : "FAILED"} ${t}`); bad += !ok; };
const browser = await pw.chromium.launch({ args: ["--autoplay-policy=no-user-gesture-required"] });
const ctx = await browser.newContext({ ...pw.devices["iPhone 13"], defaultBrowserType: undefined }), page = await ctx.newPage(), cdp = await ctx.newCDPSession(page);
const errors = [];
page.on("pageerror", (e) => errors.push(e.message));
page.on("console", (m) => m.type() === "error" && errors.push(m.text()));
page.on("response", (r) => r.status() >= 400 && !r.url().endsWith("favicon.ico") && errors.push(`${r.status()} ${r.url()}`));
// the page's messages from the sound are read as they come
await page.addInitScript((look) => {
  if (!localStorage.getItem("quarters-pocket")) localStorage.setItem("quarters-pocket", JSON.stringify({ look }));   // most of this is about the hands: in the look with no other view
  const N = AudioWorkletNode;
  window.AudioWorkletNode = class extends N { constructor(c, ...a) { super(c, ...a); window.port = this.port; window.ctx = c; window.seen = { st: null, says: [], keeps: 0 };
    this.port.addEventListener("message", ({ data: d }) => { if (d.st) { seen.st = Array.from(d.st); seen.says = d.says; } if (d.store) seen.keeps++; });
    const an = new AnalyserNode(c, { fftSize: 32768 }); this.connect(an); window.level = () => { const b = new Float32Array(32768); an.getFloatTimeDomainData(b); return [Math.sqrt(b.reduce((s, x) => s + x * x, 0) / b.length), Math.max(...b.map(Math.abs))]; }; } };
}, "texture");
await page.goto(url);
await page.waitForFunction(() => document.querySelector(".name")?.textContent);
const shot = (n) => shots && page.screenshot({ path: `${shots}/${n}.png` });
await page.waitForTimeout(600);
await shot("1-start");
await page.tap("#start");
await page.waitForFunction(() => window.seen?.st && document.getElementById("start").hidden, null, { timeout: 15000 });
const box = await page.locator("#field").boundingBox(), W = box.width, H = box.height;
const at = (i, x, y) => ({ x: box.x + (i & 1) * W / 2 + x * W / 2, y: box.y + (i >> 1) * H / 2 + y * H / 2 });
const touch = (type, pts) => cdp.send("Input.dispatchTouchEvent", { type, touchPoints: pts.map((p, id) => ({ x: p.x, y: p.y, id: p.id ?? id })) });
const q = async (i) => { const s = await page.evaluate(() => seen.st); const p = s.slice(8 + 24 * i, 32 + 24 * i); return { x: p[0], y: p[1], loop: p[2], held: p[3], at: p[4], speed: p[5], way: p[6], size: p[7], what: [p[9], p[10]], had: p[14], len: p[16], off: [p[17], p[18]], rec: s[0], stopped: s[3], groove: s[5], tempo: s[6] }; };
const wait = (ms) => page.waitForTimeout(ms);
const circle = async (i, turns = 1, mid) => { const p = (k) => at(i, .5 + .28 * Math.cos(k), .5 + .22 * Math.sin(k)); await touch("touchStart", [p(0)]); const n = 40 * turns; for (let k = 1; k <= n; k++) { await touch("touchMove", [p(k / 40 * 2 * Math.PI)]); await wait(16); if (mid && k === n >> 1) await mid(); } await touch("touchEnd", []); };
const tap = async (p) => { await touch("touchStart", [p]); await wait(60); await touch("touchEnd", []); await wait(150); };

await wait(700);
if (process.env.LONG) { // a take that fills the tape while another finger has a loop caught
  const p = (k) => ({ ...at(0, .5 + .25 * Math.cos(k), .5 + .2 * Math.sin(k)), id: 1 }), hold = { ...at(2, .5, .4), id: 0 };
  await touch("touchStart", [hold]); await wait(500); await touch("touchStart", [hold, p(0)]);
  const from = Date.now(); let k = 0, s;
  do { await touch("touchMove", [hold, p(k += .15)]); await wait(50); s = await q(0); } while ((!s.loop || s.rec) && Date.now() - from < 45000);
  check(s.loop && s.len === 1024, `the tape is full after ${((Date.now() - from) / 1000).toFixed(0)} s and goes round, the finger still down (${s.len} points)`);
  check((await q(2)).at >= 0, "the loop another finger has caught stays caught"); await wait(1800); check(await page.evaluate(() => seen.keeps > 0), "it is kept without anything more done");
  await touch("touchEnd", []); await wait(200); const c = await q(2); check(c.at < 0 && c.loop && (await q(0)).loop, "both lifted: both go on"); check(!errors.length, `no errors ${errors.join("; ")}`);
  await browser.close(); process.exit(bad ? 1 : 0);
}
check(!(await q(0)).loop && (await q(2)).loop, "it opens as the FM-1 does: two still squares, two that go round");
await tap(at(0, .3, .75));
{ const a = await q(0); check(!a.loop && a.x < .4 && a.y < .35, `a tap in a still square puts the dot there (${a.x.toFixed(2)}, ${a.y.toFixed(2)})`); }
let during;
await circle(0, 1, async () => { during = await q(0); await shot("2-drawing"); });
check(during.rec === 2 && !during.loop, "a finger that moves is a take, with nothing pressed");
await wait(300);
{ const a = await q(0); check(a.loop && a.rec === 0 && a.speed === 3, `lifted: it goes round at 1/4 (${a.len} points)`);
  const xs = []; for (let k = 0; k < 45; k++) { xs.push((await q(0)).x); await wait(130); } check(Math.max(...xs) - Math.min(...xs) > .4, `and the sound's value moves with it (${Math.min(...xs).toFixed(2)} to ${Math.max(...xs).toFixed(2)})`); }
await wait(400); await shot("3-going-round");
await tap(at(0, .5, .5)); check((await q(0)).held === 1, "a tap: it waits"); await shot("4-waits");
await tap(at(0, .5, .5)); check((await q(0)).held === 0, "a tap: it goes on");
{ // press and stay, drag
  await touch("touchStart", [at(0, .78, .5)]); await wait(480); const a = await q(0); await touch("touchMove", [at(0, .22, .5)]); await wait(250); const b = await q(0); await shot("5-caught"); await touch("touchEnd", []); await wait(150); const c = await q(0);
  check(a.at >= 0 && b.at >= 0 && a.at !== b.at && b.x < a.x && c.at < 0 && c.loop && !c.held, `press and stay catches it at ${a.at}, a drag takes it to ${b.at}, letting go lets it go`); }
{ // two fingers in one square
  const a = await q(0); let p = [at(0, .4, .5), at(0, .6, .5)]; await touch("touchStart", p); for (let k = 1; k <= 10; k++) { p = [at(0, .4 + .006 * k, .5 - .01 * k), at(0, .6 - .006 * k, .5 - .01 * k)]; await touch("touchMove", p); await wait(16); } await touch("touchEnd", []); await wait(200);
  const b = await q(0); check(b.loop && b.size < a.size - 20 && b.off[1] > a.off[1] + .05 && b.len === a.len, `two fingers: smaller (${a.size} to ${b.size}) and higher (${b.off[1].toFixed(2)}), the same take`); }
{ // two thumbs in two squares, the second later and longer
  const p = (i, k) => at(i, .5 + .25 * Math.cos(k), .5 + .2 * Math.sin(2 * k)); await touch("touchStart", [p(1, 0)]);
  for (let k = 1; k <= 20; k++) { await touch("touchMove", [p(1, k / 6)]); await wait(16); }
  await touch("touchStart", [p(1, 20 / 6), p(3, 0)]); for (let k = 1; k <= 30; k++) { await touch("touchMove", [p(1, (20 + k) / 6), p(3, k / 6)]); await wait(16); } await shot("6-two-thumbs");
  await touch("touchEnd", [{ ...p(3, 5), id: 1 }]); await wait(60); const mid = await q(1); for (let k = 1; k <= 20; k++) { await touch("touchMove", [{ ...p(3, 5 + k / 6), id: 1 }]); await wait(16); } await touch("touchEnd", []); await wait(200);
  const a = await q(1), b = await q(3); check(mid.rec === 2 && a.loop && b.loop && a.len === b.len, `two thumbs in two squares are one take, which ends with the last (${a.len} points each)`); }
{ const a = await q(1); await tap({ x: 330, y: box.y + box.height + 28 }); const s = await q(1); await tap({ x: 330, y: box.y + box.height + 28 }); check(!a.stopped && s.stopped && !(await q(1)).stopped, "Stop, and Play"); }
{ const a = await q(1); await page.tap("#undo"); await wait(200); const b = await q(1), c = await q(3); check(a.loop && !b.loop && c.loop, "Undo: the last take is gone from both its squares; the one that had a loop has it back"); await page.tap("#undo"); await wait(200); check((await q(1)).loop === 1, "again: it is back"); }
// flicks: over before the tape has the points of a take. They go round all the same, along the finger's own line
const flick = async (i, from, to, n, ms) => { await touch("touchStart", [at(i, ...from)]); for (let k = 1; k <= n; k++) { await touch("touchMove", [at(i, from[0] + (to[0] - from[0]) * k / n, from[1] + (to[1] - from[1]) * k / n)]); if (ms) await wait(ms); } await touch("touchEnd", []); await wait(200); };
for (const [n, ms, name] of [[1, 0, "one move, no time at all"], [3, 16, "three moves"], [6, 16, "six moves"]]) {
  await flick(2, [.2, .8], [.8, .3], n, ms); const b = await q(2), xs = [], ys = [];
  for (let k = 0; k < 24; k++) { const p = await q(2); xs.push(p.x); ys.push(p.y); await wait(60); }
  const w = Math.max(...xs) - Math.min(...xs), h = Math.max(...ys) - Math.min(...ys), told = await page.textContent("#word");
  check(b.loop && !b.rec && b.len >= 8 && b.len < 20 && w > .4 && h > .25 && !/Draw a line/.test(told), `a flick, ${name}: it goes round (${b.len} points, ${w.toFixed(2)} across, ${h.toFixed(2)} up)`);
}
{ await flick(2, [.8, .8], [.2, .8], 2, 0); const mid = async () => { const ys = []; for (let k = 0; k < 20; k++) { ys.push((await q(2)).y); await wait(60); } return Math.max(...ys) - Math.min(...ys); };
  const flat = await mid(); await page.tap("#undo"); await wait(300); const before = await mid(); check(flat < .05 && before > .25, `Undo after a flick: the loop before it is back (${flat.toFixed(2)}, then ${before.toFixed(2)} up)`); }
{ const s = await page.locator(".speed").nth(0).boundingBox(), p = { x: s.x + s.width / 2, y: s.y + s.height / 2 }; const a = await q(0);
  await touch("touchStart", [p]); for (let k = 1; k <= 10; k++) await touch("touchMove", [{ x: p.x - 9 * k * .5, y: p.y }]); await touch("touchEnd", []); await wait(200); const b = await q(0); check(b.speed === a.speed - 2, `a square's speed slides (${a.speed} to ${b.speed})`);
  await tap(p); check((await q(0)).way === 1, "and a tap sends it backward"); await tap(p); await tap(p); await tap(p); }
{ const h = { x: box.x + W / 2, y: box.y + H / 2 }, a = [await q(0), await q(2)]; await touch("touchStart", [h]); for (let k = 1; k <= 10; k++) await touch("touchMove", [{ x: h.x + 7.2 * k, y: h.y }]); await wait(120); await shot("7-the-middle"); await touch("touchEnd", []); await wait(200); const b = [await q(0), await q(2)];
  check(b[0].speed === a[0].speed + 2 && b[1].speed === a[1].speed + 2, "the middle, slid right: all of them faster"); await tap(h); }
await page.tap(".name >> nth=2"); await wait(200); await shot("8-what-it-moves");
{ const s = await page.locator("#sheet").boundingBox(); check(s.y - box.y < H * .1 && s.y - box.y + s.height < H * .52, "a lower square's sheet opens over the upper half: the square stays in reach");
  await page.tap("#sheet .set button >> nth=9"); await wait(250); check((await q(2)).what.join() === "16,17", "Kick, tapped: the square moves the kick"); await page.tap("#sheet header button"); }
await page.tap("#song"); await page.waitForSelector("#levels"); await wait(200); await shot("9-sound");
{ await page.tap("#sheet .set button >> nth=2"); await wait(300); const a = await q(0); check(a.groove === 2 && Math.round(a.tempo) === 104, `another groove, at its own tempo (${a.tempo})`);
  await page.evaluate(() => { document.getElementById("sheet").scrollTop = 0; }); const l = await page.locator("#levels").boundingBox(), v = await page.evaluate(() => 1); await touch("touchStart", [{ x: l.x + 10, y: l.y + 40 }]); for (let k = 1; k <= 30; k++) await touch("touchMove", [{ x: l.x + 10 + (l.width - 20) * k / 30, y: l.y + 40 + k * 2 }]); await touch("touchEnd", []); await wait(200);
  const lv = await page.$$eval("#levels div", (d) => d.map((x) => parseFloat(x.style.getPropertyValue("--at")))); check(v && lv.every((x, k) => !k || x < lv[k - 1]), `one stroke across the six levels sets them all (${lv.join(" ")})`);
  await shot("10-levels"); await page.evaluate(() => { document.getElementById("sheet").scrollTop = 420; }); await wait(100); await shot("11-sound-further"); await page.tap("#sheet header button"); }
const [rms, peak] = await page.evaluate(() => level()); check(rms > .01 && peak <= 1, `it sounds (rms ${rms.toFixed(3)}, peak ${peak.toFixed(2)})`);
await wait(1700); check(await page.evaluate(() => seen.keeps > 0), "it keeps what you did by itself");
{ const a = [await q(0), await q(1), await q(2)]; await page.reload(); await page.waitForFunction(() => document.querySelector(".name")?.textContent); await wait(300); await page.tap("#start"); await page.waitForFunction(() => window.seen?.st, null, { timeout: 15000 }); await wait(500);
  const b = [await q(0), await q(1), await q(2)]; check(b.every((x, i) => x.loop === a[i].loop && x.len === a[i].len && x.speed === a[i].speed && x.what.join() === a[i].what.join()) && b[0].groove === 2, "opened again, it is all as you left it"); }
{ const wide = await page.evaluate(() => [...document.querySelectorAll(".name,.says,#bar button")].filter((e) => e.scrollWidth > e.clientWidth + 1).map((e) => e.textContent)); check(!wide.length, `no word is too wide for its place ${wide.join("; ")}`); }
{ // Fresh, and the way back; over a reload too; and from the first screen
  const all = async () => Promise.all([0, 1, 2, 3].map(q)), same = (a, b) => a.every((x, i) => x.loop === b[i].loop && x.len === b[i].len && x.speed === b[i].speed && x.what.join() === b[i].what.join() && x.groove === b[i].groove);
  const mine = await all(); await page.tap("#fresh"); await wait(500); const clean = await all();
  check(!same(mine, clean) && clean[0].groove === 0 && !clean[0].loop && clean[2].loop && !clean[0].stopped && !clean[0].held, "Fresh: all of it as it came, and playing");
  await wait(500); const [r] = await page.evaluate(() => level()); check(r > .01, `and it sounds (rms ${r.toFixed(3)})`);
  await page.tap("#undo"); await wait(500); check(same(mine, await all()), "Undo: yours is back"); await page.tap("#undo"); await wait(500); check(same(clean.map((x, i) => (i > 1 ? { ...x } : x)), await all()), "again: the clean one"); 
  await page.tap("#undo"); await wait(500); await page.tap("#fresh"); await touch("touchStart", [at(1, .2, .2)]); for (let k = 1; k < 25; k++) { await touch("touchMove", [at(1, .2 + k * .02, .3)]); await wait(16); } await touch("touchEnd", []); await wait(400);
  await page.tap("#undo"); await wait(500); check(same(mine, await all()), "a finger that draws on while Fresh comes: Undo still has yours"); await page.tap("#undo"); await wait(500);
  const again = async () => { await page.reload(); await page.waitForFunction(() => document.querySelector(".name")?.textContent && window.document.querySelector("#start em").textContent !== "Starting"); await wait(300); };
  await again(); await page.tap("#start"); await page.waitForFunction(() => window.seen?.st, null, { timeout: 15000 }); await wait(400); await page.tap("#undo"); await wait(500); check(same(mine, await all()), "Undo after a reload: yours is back all the same");
  await again(); await shot("14-kept"); check(await page.isVisible("#anew"), "opened with something kept, it offers a clean slate"); await page.tap("#anew"); await page.waitForFunction(() => window.seen?.st, null, { timeout: 15000 }); await wait(500);
  check((await q(0)).groove === 0 && !(await q(0)).loop, "taken: it starts as it came"); await page.tap("#undo"); await wait(500); check(same(mine, await all()), "and Undo has yours"); }
{ // a square's texture: it moves with the dot and heaves with the sound, lies flat when nothing sounds, and can be another one, which is kept
  const grain = () => page.evaluate(() => { const c = document.getElementById("c"), d = c.width / c.clientWidth, w = c.clientWidth / 2, h = c.clientHeight / 2; return Array.from(c.getContext("2d").getImageData((w + 6) * d, (h - 60) * d, 1 * d, 50 * d).data); });
  const moved = async (ms) => { const a = await grain(); await wait(ms); const b = await grain(); return a.length !== b.length ? moved(ms) : a.reduce((n, v, k) => n + Math.abs(v - b[k]), 0) / a.length; };
  const alive = Math.max(await moved(150), await moved(150), await moved(150)); await page.tap("#stop"); await wait(1200); const flat = await moved(400); await page.tap("#stop"); await wait(300);
  check(alive > .1 && flat < .02, `the texture moves while it sounds and lies still when it is stopped (${alive.toFixed(2)}, ${flat.toFixed(2)})`);
  const looks = () => page.evaluate(() => JSON.parse(localStorage.getItem("quarters-pocket")).looks);
  await page.tap(".tag:nth-of-type(1) .name").catch(() => page.locator(".tag .name").first().tap()); await page.locator("#sheet").getByRole("button", { name: "Cubo" }).tap(); await wait(400); await shot("16-texture"); check((await looks())?.[0] === "cubo", "another texture for a square, from its sheet"); await page.getByRole("button", { name: "Done" }).tap();
  await page.tap("#fresh"); await wait(500); const clean = await looks(); await page.tap("#undo"); await wait(500); check(!clean && (await looks())?.[0] === "cubo", "Fresh has the first ones, Undo brings yours back"); }
{ // the drawn line goes when the finger has, and its texture has another color where it ran
  const count = () => page.evaluate(() => { const c = document.getElementById("c"), w = c.width >> 1, h = c.height >> 1, d = c.getContext("2d").getImageData(w + 30, h + 30, w - 60, h - 160).data; let own = 0, other = 0;
    for (let k = 0; k < d.length; k += 4) { const [r, , b] = d.subarray(k, k + 3); if (r - b > 50) other++; else if (b - r > 20 && b > 110) own++; } return [own, other]; });
  await circle(3); await wait(60); const [line] = await count(); await wait(2300); const [gone, mask] = await count(); await shot("17-the-texture-has-it");
  check(line > 3 * gone && mask > 1500, `the line fades after the finger lifts, and the texture has another color where it ran (${line} to ${gone}, ${mask})`); }
{ // left alone, the dot goes and the loop's colors show its time; a touch brings the dot back. Drawn from left to right: green, amber, red
  const cream = () => page.evaluate(() => { const c = document.getElementById("c"), d = c.width / c.clientWidth, w = c.width >> 1, h = c.height >> 1, m = 50 * d, p = c.getContext("2d").getImageData(w + m, h + m, w - m - 9, h - 2.6 * m).data; let n = 0;
    for (let k = 0; k < p.length; k += 4) if (p[k] > 245 && p[k + 1] > 230 && p[k + 2] > 200) n++; return n; });
  const warm = (x) => page.evaluate((x) => { const c = document.getElementById("c"), d = c.width / c.clientWidth, w = c.width / 2, h = c.height / 2, p = c.getContext("2d").getImageData(w + x * w - 9 * d, h + .5 * h - 12 * d, 18 * d, 24 * d).data; let r = 0, g = 0, n = 0;
    for (let k = 0; k < p.length; k += 4) if (Math.max(p[k], p[k + 1]) - p[k + 2] > 40) { r += p[k]; g += p[k + 1]; n++; } return n > 30 ? r / g : 0; }, x);
  await touch("touchStart", [at(3, .2, .5)]); for (let k = 1; k <= 40; k++) { await touch("touchMove", [at(3, .2 + .6 * k / 40, .5)]); await wait(16); } await touch("touchEnd", []);
  await wait(900); const there = await cream(); let gone = there; for (let k = 0; k < 80 && gone; k++) { await wait(250); gone = await cream(); } await shot("18-left-alone");
  const [from, mid, to] = [await warm(.24), await warm(.5), await warm(.76)];
  await touch("touchStart", [at(3, .5, .5)]); await wait(260); const back = await cream(); await touch("touchEnd", []); await wait(300);
  check(there > 20 && !gone && back > 20, `the dot goes when a square is left alone, and is there again for a finger (${there}, ${gone}, ${back})`);
  check(from > 0 && from < mid && mid < to && to > 1.3, `the loop's color runs from its start to its end (red to green: ${[from, mid, to].map((v) => v.toFixed(2)).join(", ")})`); if ((await q(3)).held) await tap(at(3, .5, .5)); }
{ // a loop left caught with nobody's finger on it, and a take nobody ends: it lets go by itself
  await page.evaluate(() => { window.port.postMessage([["ph_do", 6, 2, 5]]); }); await wait(100); const a = await q(2); await wait(900); const b = await q(2); check(a.at === 5 && b.at === -1, "a loop caught by no finger is let go");
  await page.evaluate(() => { window.port.postMessage([["ph_draw", 1, .2, .2, 1], ["ph_draw", 1, .8, .8, 0]]); }); await wait(100); const c = await q(1); await wait(1200); const d = await q(1); check(c.rec === 2 && d.rec === 0 && d.loop, "a take no finger is on ends, and goes round"); }
{ // the phone takes a finger away and says nothing: the next one works
  await page.evaluate(() => { const f = document.getElementById("c"), s = f.setPointerCapture; f.setPointerCapture = () => {}; const r = f.getBoundingClientRect(); f.dispatchEvent(new PointerEvent("pointerdown", { pointerId: 777, pointerType: "touch", clientX: r.x + 60, clientY: r.y + r.height - 100, bubbles: true })); f.setPointerCapture = s;
    f.dispatchEvent(new TouchEvent("touchstart", { touches: [new Touch({ identifier: 777, target: f, clientX: r.x + 60, clientY: r.y + r.height - 100 })], bubbles: true, cancelable: true })); });
  await wait(500); const a = await q(2); await tap(at(2, .5, .5)); await wait(100); const b = await q(2); check(a.at >= 0 && b.at < 0 && b.held !== a.held, "a finger that vanished is forgotten at the next touch, which does what it should"); if (b.held) await tap(at(2, .5, .5)); }
{ // a square turned all the way down says so
  await page.evaluate(() => { window.port.postMessage([["ph_dial", 0, 21, 0]]); }); await wait(200); await flick(2, [.2, .8], [.8, .3], 3, 16); const w = await page.textContent("#word"), c = await page.locator(".tag").nth(2).getAttribute("class"); await shot("15-silent");
  check(/turned all the way down/.test(w) && /quiet/.test(c), `a silent square says so (${w})`); await page.evaluate(() => { window.port.postMessage([["ph_dial", 0, 21, 70]]); }); await wait(200); check(!/quiet/.test(await page.locator(".tag").nth(2).getAttribute("class")), "and no longer when it is up"); }
{ // the sound stands still, and the phone won't have it go on: a tap makes another
  const mine = await q(0); await wait(1500); await page.evaluate(() => { const c = window.ctx; c.suspend(); c.resume = () => new Promise(() => {}); }); await wait(700); check(await page.isVisible("#start"), "stopped by the phone: it says so"); const old = await page.evaluate(() => { window.seen0 = window.seen; return 1; });
  await page.tap("#start"); await wait(500); if (await page.isVisible("#start")) await page.tap("#start"); await page.waitForFunction(() => window.seen !== window.seen0 && window.seen.st && document.getElementById("start").hidden, null, { timeout: 15000 }); await wait(1200); const [r] = await page.evaluate(() => level()), b = await q(0); check(old && r > .01 && b.loop === mine.loop && b.len === mine.len, `a tap, or two in a hurry: it plays again, as it was (rms ${r.toFixed(3)})`); }
{ // the three looks after lf1m's redesign: the same hands, one square up close, and what it shows is the firmware's
  const st = () => page.evaluate(() => seen.st), shown = () => page.textContent("#look"), saved = () => page.evaluate(() => JSON.parse(localStorage.getItem("quarters-pocket")));
  await page.setViewportSize({ width: 390, height: 664 }); await page.evaluate(() => localStorage.setItem("quarters-pocket", "{}")); await page.reload(); await page.waitForFunction(() => document.querySelector(".name")?.textContent); await wait(400);
  check(/03 .*VECTOR/.test(await shown()), "opened for the first time, it is VECTOR"); await page.tap("#start"); await page.waitForFunction(() => window.seen?.st && document.getElementById("start").hidden, null, { timeout: 15000 });
  for (const name of ["VECTOR", "INDEX", "SURFACE"]) {
    while (!(await shown()).includes(name)) { await page.tap("#look"); await wait(150); }
    await wait(300);
    const f = await page.locator("#field").boundingBox(), u = f.width / 400, spot = (x, y) => ({ x: f.x + x * u, y: f.y + y * u }), h = f.height / u;
    const loop = async (cx, cy, r) => { let rec; const p = (k) => spot(cx + r * Math.cos(k), cy + .8 * r * Math.sin(k)); await touch("touchStart", [p(0)]); for (let k = 1; k <= 30; k++) { await touch("touchMove", [p(k / 30 * 6.28)]); await wait(16); } rec = (await q(1)).rec; await touch("touchEnd", []); await wait(300); return rec === 2; };
    const changed = (ms) => page.evaluate(async (ms) => { const c = document.getElementById("c"), look = () => c.getContext("2d").getImageData(0, 0, c.width, c.height).data, a = look(); await new Promise((r) => setTimeout(r, ms)); const b = look(); let n = 0; if (a.length !== b.length) return -1;
      for (let k = 0; k < a.length; k += 4) n += Math.abs(a[k] - b[k]) + Math.abs(a[k + 1] - b[k + 1]) + Math.abs(a[k + 2] - b[k + 2]) > 24; return n; }, ms);
    const wide = () => page.evaluate(() => [...document.querySelectorAll(".name,.speed,.says,.says div,#bar button,#head button,#what")].filter((e) => e.offsetParent && e.scrollWidth > e.clientWidth + 1).map((e) => e.className + e.id + " " + e.textContent));
    const took = await loop(300, h / 4 + 30, 50), a = await q(1); check(took && a.loop && !a.rec, `${name}: drawn in the square top right, it goes round (${a.len} points)`);
    const all = await wide(); await page.tap(".name >> nth=1"); await wait(400); const near = await wide();
    check(await page.isVisible("#what") && (await page.locator(".name:visible").count()) === 1 && !all.length && !near.length, `${name}: its name shows it up close, and every word has room ${[...all, ...near].join("; ")}`);
    await loop(200, (h - 133) / 2, 90); const b = await q(1); check(b.loop && !b.rec, `${name}: drawn up close, it goes round (${b.len} points)`);
    await tap(spot(200, (h - 133) / 2)); const c = await q(1); check(c.held === 1 && /HOLD/.test(await page.textContent(".tag.on small")), `${name}: a tap holds it, and it says so`); await shot(`20-${name}`);
    const bar = (k) => spot(k ? 208 : 18, h - 60 + 38), at0 = bar(0); await touch("touchStart", [{ x: at0.x + 20 * u, y: at0.y }]); await wait(120); const l = await q(1); for (let k = 1; k <= 10; k++) await touch("touchMove", [{ x: at0.x + (20 + 13 * k) * u, y: at0.y }]); await touch("touchEnd", []); await wait(250);
    const m = await q(1); check(m.x > l.x + .2 && Math.abs(m.y - l.y) < .03 && m.loop && m.len === b.len, `${name}: a bar moves the whole loop along one value (${l.x.toFixed(2)} to ${m.x.toFixed(2)})`);
    await tap(spot(200, (h - 133) / 2)); const s0 = (await q(1)).speed, sp = await page.locator(".tag.on .speed").boundingBox(), sx = { x: sp.x + sp.width / 2, y: sp.y + sp.height / 2 };
    await tap(sx); const way = (await q(1)).way; await tap(sx); await tap(sx); await tap(sx); check(way === 1 && s0 === (await q(1)).speed, `${name}: its arrow, tapped, turns it round`);
    await page.tap("#what"); await wait(200); const sheet = await page.locator("#sheet").boundingBox(); check(sheet.y > f.y + f.height * .4, `${name}: the line on top opens what it moves, below the picture`); await shot(`21-${name}-sheet`); await page.tap("#sheet header button");
    await page.tap("#stop"); await wait(1100); const still = await changed(400); await page.tap("#stop"); await wait(300); const going = await changed(400);   // (a dot that is leaving is a few hundred points)
    check(still >= 0 && going > 5000 && still < going / 20, `${name}: it moves while it plays and stands still when it is stopped (${going}, ${still} points)`);
    await page.tap("#view"); await wait(300); check((await page.locator(".name:visible").count()) === 4, `${name}: and back to all four`); await shot(`22-${name}`);
  }
  { const s = await st(), bars = [0, 1, 2, 3].map((i) => s.slice(108 + 16 * i, 124 + 16 * i).join("")); check(bars[0] === "3000200020002000" && bars.every((b) => /[123]/.test(b)), `the bar shown is the one that plays (${bars.join(" ")})`); }
  { let w = 0; const h = await page.locator("#hub").boundingBox(), p = { x: h.x + h.width / 2, y: h.y + h.height / 2 }; await page.waitForFunction(() => seen.st[2] === 1); await touch("touchStart", [p]); await wait(40); await touch("touchEnd", []); for (let k = 0; k < 30 && !w; k++) { w = (await st())[172]; await wait(20); } let done = 1; for (let k = 0; k < 60 && done; k++) { await wait(60); done = (await st())[172]; }
    check(w && !done, "the clock, tapped: all four wait for the next one, and start over"); }
  await page.tap("#look"); await wait(200); const was = (await saved()).look; await page.reload(); await page.waitForFunction(() => document.querySelector(".name")?.textContent); await wait(400); check(was === "vector" && /VECTOR/.test(await shown()), "the look is kept"); }
for (const [w, h, n] of [[320, 568, "12-small"], [844, 390, "13-landscape"]]) { await page.setViewportSize({ width: w, height: h }); await wait(400); await shot(n); }
check(!errors.length, `no errors ${errors.join("; ")}`);
await browser.close();
if (bad) { console.log(`${bad} FAILED`); process.exit(1); }
