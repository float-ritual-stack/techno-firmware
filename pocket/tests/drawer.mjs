// SPDX-License-Identifier: MPL-2.0
// TENEMENT's scene drawer and the dials put away (drawer.js), by a finger in a phone-sized browser.   node pocket/tests/drawer.mjs URL [shots folder]   (a minute)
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
const page = await (await browser.newContext({ viewport: { width: 395, height: 716 }, deviceScaleFactor: 2, hasTouch: true, isMobile: true })).newPage(), cdp = await page.context().newCDPSession(page), errors = [];
page.on("pageerror", (e) => errors.push(e.message));
await page.addInitScript(() => { const N = AudioWorkletNode; window.AudioWorkletNode = class extends N { constructor(...a) { super(...a); this.port.addEventListener("message", ({ data: d }) => { if (d.st) window.st = Array.from(d.st); }); } }; });
const wait = (ms) => page.waitForTimeout(ms), shot = (n) => shots && page.screenshot({ path: `${shots}/${n}.png` }), S = () => page.evaluate(() => window.st);
const go = async (q = "#start") => { await page.goto(url); await page.waitForFunction((q) => document.querySelector("#title")?.textContent && !document.querySelector(q).hidden, q); await page.tap(q); await page.waitForFunction(() => window.st && document.getElementById("start").hidden); await wait(300); };
const box = (q) => page.locator(q).boundingBox(), seen = (q) => page.isVisible(q), high = async (q) => Math.round((await box(q)).height);
const touch = (type, pts) => cdp.send("Input.dispatchTouchEvent", { type, touchPoints: pts });
const swipe = async (q, dx, dy) => { const b = await box(q), x = b.x + b.width / 2, y = b.y + b.height / 2; await touch("touchStart", [{ x, y }]); for (let k = 1; k <= 6; k++) { await touch("touchMove", [{ x: x + dx * k / 6, y: y + dy * k / 6 }]); await wait(16); } await touch("touchEnd", []); await wait(250); };
const mode = async (m) => { await page.tap(`#modes button:nth-child(${m + 1})`); await wait(350); };
/* the words that are wider than their place, and what reaches under the page's foot */
const spills = () => page.evaluate(() => [...document.querySelectorAll("#fold .big, #fold .cap, #title, #takes button, #tuck")].filter((n) => n.clientWidth && n.scrollWidth > n.clientWidth + 1).map((n) => n.textContent));

await go(); await mode(2);
check(await seen("#fold") && !await seen("#takes") && !await seen("#title"), "it opens shut: one strip");
const small = await high("#figure"), name = (await S())[8];
await swipe("#fold", 0, -60); check(await seen("#takes") && !await seen("#fold"), "a swipe up on it: the takes"); const open = await high("#figure"); await shot("open");
check(small - open > 40, `shut, Noodle's picture is higher: ${small} px, not ${open}`);
await swipe("#takes button:nth-child(2)", 0, 60); await wait(900); check(!await seen("#takes") && (await S())[8] === name, "a swipe down that begins on a take shuts it, and doesn't choose that take");
await swipe("#keepit", 0, -50); check(await seen("#takes") && !/Kept/.test(await page.textContent("#word")), "a swipe up that begins on Keep opens it, and doesn't keep");
await page.tap("#takes button:nth-child(3)"); await page.waitForFunction((n) => window.st[8] === n, (name & ~3) + 2, { timeout: 8000 }); check(await seen("#takes"), "a tap on a take is that take, and it stays open for the next");
await page.tap("#shutit"); await wait(200); check(/Mud/.test(await page.textContent("#fold")), "shut by its arrow, the strip says which take plays");
await page.tap("#fold"); await wait(200); check(await seen("#takes"), "a tap on the strip opens it too"); await swipe("#title", 0, 50);
await swipe("#fold", -90, 4); await wait(1500); check((await S())[8] >> 2 === (name >> 2) + 1 && !await seen("#takes"), "sideways on the strip: the next scene, and it stays shut");

for (const [m, q, least] of [[2, "#figure", 1.9], [0, "#cells", 1.6]]) { await mode(m); const a = await high(q); await page.tap("#tuck"); await wait(300); const b = await high(q); await shot(`away-${m}`); check(b > least * a, `mode ${m + 1}, its dials away: the picture goes from ${a} to ${b} px`); }
await mode(1); check(await seen("#tab .band"), "each mode has its own: Coffee table's dials are still there"); await page.tap("#tuck"); await wait(300); check(!await seen("#tab .band"), "and away"); await shot("away-1");
{ const a = (await S()).slice(48, 52); await swipe("#grip", 120, -120); const b = (await S()).slice(48, 52); check(a.filter((v, k) => Math.abs(v - b[k]) > 5).length === 2, "a finger on the place still turns two of them"); }
await mode(2); { const dot = () => page.evaluate(() => document.getElementById("figure").dataset.dot), a = await dot(); await swipe("#figure", 90, -90); check(await dot() !== a, "a finger on Noodle's picture still moves its dot"); await page.tap("#throw", { timeout: 300 }).then(() => check(false, "Throw is away"), () => check(true, "Throw is away with the rest")); }
await page.tap("#keepit"); await wait(200); { const t = await page.evaluate(() => document.getElementById("strip").dataset.tip); check(t.startsWith("Kept") && !await page.evaluate(() => document.getElementById("word").classList.contains("on")), `what the page says goes in the strip then: ${t}`); } await shot("said");
await mode(3); check(!await seen("#tuck"), "Performance has nothing to put away"); await shot("performance");
await wait(1200); await go("#anew"); await mode(2); check(!await seen("#panel") && await seen("#fold"), "after a reload it is as it was left"); await page.tap("#tuck"); await wait(200); check(await seen("#panel"), "and the dials are back");

const wrong = [];
for (const [width, height] of [[395, 716], [320, 568]]) {
  await page.setViewportSize({ width, height });
  for (let s = 0; s < 9; s++) { await page.evaluate(() => document.getElementById("snext").click()); await wait(1100); for (const on of [true, false]) { await page.evaluate((on) => document.getElementById(on ? "fold" : "shutit").click(), on); await wait(60); wrong.push(...await spills()); } }
  await shot(`strip-${width}`); const bar = await box("#bar"); if (bar.y + bar.height > height + 1) wrong.push(`the bar at ${width}`);
}
check(!wrong.length, `every scene's names fit, open and shut, at 395 and 320 px ${[...new Set(wrong)]}`);
await page.evaluate(() => document.getElementById("tuck").click()); await page.setViewportSize({ width: 1280, height: 760 }); await wait(300); await shot("wide");
check(await seen("#title") && await seen("#takes") && !await seen("#strip") && !await seen("#shutit") && await seen("#panel"), "a wide window has all of it, whatever the phone's way was");
check(!errors.length, `no errors ${errors}`);
await browser.close();
process.exit(bad ? 1 : 0);
