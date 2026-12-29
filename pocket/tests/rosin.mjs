// SPDX-License-Identifier: MPL-2.0
// ROSIN's phone page in a phone-sized browser, with real touches.   node pocket/tests/rosin.mjs URL [shots folder]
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
await page.addInitScript(() => {
  const N = AudioWorkletNode;
  window.AudioWorkletNode = class extends N { constructor(c, ...a) { super(c, ...a); window.seen = { st: null, keeps: 0 }; window.sound = c;
    this.port.addEventListener("message", ({ data: d }) => { if (d.st) seen.st = Array.from(d.st); if (d.store) seen.keeps++; });
    const an = new AnalyserNode(c, { fftSize: 32768 }); this.connect(an); window.level = () => { const b = new Float32Array(32768); an.getFloatTimeDomainData(b); return Math.sqrt(b.reduce((s, x) => s + x * x, 0) / b.length); }; } };
});
await page.goto(url);
await page.waitForFunction(() => document.querySelectorAll("#skins button").length === 5);
const shot = (n) => shots && page.screenshot({ path: `${shots}/${n}.png` });
const wait = (ms) => page.waitForTimeout(ms);
await wait(500);
await shot("1-start");
await page.tap("#start");
await page.waitForFunction(() => window.seen?.st && document.getElementById("start").hidden, null, { timeout: 15000 });
const s = async () => { const v = await page.evaluate(() => seen.st); return { turn: v[1], e: v[2], sp: v[3], bpm: v[5], run: v[6], stopped: v[11], mute: v[12], skin: v[13], pinned: v[14], brake: v[15], bad: v[17], clips: v[18], rattle: v[22], rim: v.slice(56, 72), dial: v.slice(72, 108) }; };
const text = (q) => page.textContent(q);
const touch = (type, pts) => cdp.send("Input.dispatchTouchEvent", { type, touchPoints: pts });
const mid = await page.evaluate(() => { const r = cv.getBoundingClientRect(); return { x: r.left + cx, y: r.top + cy, r: R * .64 }; });
const p = (turn, id = 0) => ({ x: mid.x + mid.r * Math.sin(turn * 2 * Math.PI), y: mid.y - mid.r * Math.cos(turn * 2 * Math.PI), id });
const crank = async (turns, each = 1000, id = 0, inside) => { await touch("touchStart", [p(0, id)]); const t0 = Date.now(), long = Math.abs(turns) * each; let k = 0; while (k < 1) { k = Math.min(1, (Date.now() - t0) / long); await touch("touchMove", [p(k * turns, id)]); await wait(12); if (inside && k > .6) { await inside(); inside = null; } } await touch("touchEnd", []); };

await wait(1200);
check(await page.evaluate(() => level()) > .01, "it sounds after one tap");
await page.tap("#lanes button:nth-child(3)"); await wait(250);
check((await s()).mute === 4, "a sound goes out");
await page.tap("#lanes button:nth-child(3)"); await wait(250);
check((await s()).mute === 0, "and comes back");
let a = await s();
await crank(4, 700, 0, async () => { check(await text("#says") === "You are cranking", "it says who cranks"); await shot("2-cranking"); });
let b = await s();
check(b.bpm > a.bpm + 25, `four turns of a finger: ${a.bpm.toFixed(0)} to ${b.bpm.toFixed(0)} BPM`);
check(b.rattle >= 0 && b.rattle < 1500, "and it rattles");
await wait(500); await shot("3-running");
await wait(8000);
let c = await s();
check(c.bpm < b.bpm - 12 && c.run > .9, `let go for eight seconds: ${c.bpm.toFixed(0)} BPM, still turning`);
await crank(-1.5, 700);
let d = await s();
check(d.e < c.e - .1 || d.e < .02, "turned the other way, it drags");
// a finger that rests on it
await crank(2, 700);
await touch("touchStart", [p(.2)]); await wait(1500);
b = await s();
check(b.brake === 1 && await text("#says") === "A hand on the rim", "a finger that rests on the wheel holds it back");
await shot("4-brake");
await touch("touchEnd", []); await wait(200);
check((await s()).brake === 0, "and lets go");
// flat out, held
const f = await page.locator("#full").boundingBox(), at = { x: f.x + f.width / 2, y: f.y + 20, id: 1 };
await touch("touchStart", [at]); await wait(2500);
b = await s();
check(b.pinned === 1 && b.sp > .9, `held flat out: ${b.bpm.toFixed(0)} BPM`);
await shot("5-flat-out");
await touch("touchCancel", []); await wait(250);
check((await s()).pinned === 0, "a finger the phone takes away lets go too");
// the panel: every dial has a slider, a slider moves its dial, the pins
await page.tap("#sound"); await wait(300);
check(await page.locator("#panel input").count() === 36, "every dial has a slider");
check(await page.locator('#back a[href="../../toys/"]').isVisible(), "a way back to all the toys");
await shot("6-sound");
await page.locator("#panel input").nth(1).evaluate((r) => { r.value = 90; r.dispatchEvent(new Event("input")); }); await wait(250);
check((await s()).dial[2] === 90, "a slider moves its dial");
const w = (await s()).rim[2];
await page.tap("#pins button:nth-child(3)"); await wait(250);
check((await s()).rim[2] === (w + 4) % 5, "a pin changes length");
await page.locator("#panel input").nth(20).scrollIntoViewIfNeeded(); await wait(200); await shot("7-more-sound");
check(await page.evaluate(() => { const q = document.getElementById("panel"); return q.scrollWidth <= q.clientWidth && document.body.scrollWidth <= innerWidth; }), "nothing is wider than the phone");
await page.tap("#sound");
for (let k = 5; k >= 1; k--) { await page.tap(`#skins button:nth-child(${k})`); await wait(k === 5 ? 1500 : 250); if (k === 5) { await crank(1, 700); await wait(300); await shot("8-undertaker"); } check((await s()).skin === k - 1, `cellar ${k}: ${await text(`#skins button:nth-child(${k})`)}`); }
await page.tap("#home"); await wait(200);
check((await text("#says")).startsWith("This is home"), "home is where it drifted to");
// kept
await page.tap("#skins button:nth-child(3)"); await wait(1500);
check(await page.evaluate(() => seen.keeps > 0 && !!localStorage.getItem("rosin-pocket")), "it is kept");
await page.reload(); await page.waitForFunction(() => document.querySelectorAll("#skins button").length === 5); await page.tap("#start");
await page.waitForFunction(() => window.seen?.st && document.getElementById("start").hidden, null, { timeout: 15000 }); await wait(400);
a = await s();
check(a.skin === 2 && a.rim[2] === (w + 4) % 5, "and there when the page is opened again");
await page.tap("#fresh"); await wait(400);
a = await s();
check(a.skin === 0 && a.rim[2] === w, "Fresh: all of it as it came");
// stop, go; the phone takes the sound away, a tap brings it back
await page.tap("#stop"); await wait(3500);
check((await s()).run < .05 && await text("#stop") === "Go", "it stops for real");
await page.tap("#stop"); await wait(900);
check((await s()).run > .5, "and goes");
await page.evaluate(() => sound.close()); await page.waitForFunction(() => !document.getElementById("start").hidden, null, { timeout: 6000 });
await page.tap("#start"); await page.waitForFunction(() => document.getElementById("start").hidden && sound.state === "running", null, { timeout: 15000 }); await wait(900);
check(await page.evaluate(() => level()) > .01, "sound that died comes back at a tap");
const small = await page.evaluate(() => [...document.querySelectorAll("button, a")].filter((b) => b.offsetParent).map((b) => b.getBoundingClientRect()).filter((r) => r.height < 44 || r.width < 44).length);
check(!small, "every button is big enough for a finger");
a = await s();
check(!a.bad && !a.clips, "no bad samples, nothing clips");
await page.setViewportSize({ width: 844, height: 390 }); await wait(600); await shot("9-landscape");
check(!errors.length, `no errors ${errors.join("; ")}`);
await browser.close();
console.log(bad ? `${bad} FAILED` : "all passed");
process.exit(bad ? 1 : 0);
