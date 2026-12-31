// SPDX-License-Identifier: MPL-2.0
// TENEMENT's Reset, in a phone-sized browser: a sound bent on all four of its tabs, with a loop going over it, is as its preset made it after one press, and one Undo has all of it back.   node pocket/tests/reset.mjs URL [shots folder]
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
const page = await (await browser.newContext({ ...pw.devices["iPhone 13"], defaultBrowserType: undefined })).newPage(), errors = [];
page.setDefaultTimeout(8000);
page.on("pageerror", (e) => errors.push(e.message)); page.on("console", (m) => m.type() === "error" && !/favicon|404/.test(m.text()) && errors.push(m.text()));
const wait = (ms) => page.waitForTimeout(ms), shot = (n) => shots && page.screenshot({ path: `${shots}/${n}.png` });
const tab = async (k) => { await page.tap(`#secs button:nth-child(${k + 1})`); await wait(250); }, lane = async (l) => { await page.tap(`#lanes button:nth-child(${l + 1})`); await wait(250); };
const said = () => page.evaluate(() => [...document.querySelectorAll("[data-tip]")].map((e) => e.dataset.tip).filter(Boolean).join(" | ") || document.querySelector("#word")?.textContent || "");
/* its four tabs, in the page's own words: the name on each, and what its dials say */
const all = async () => { const is = []; for (const k of [0, 1, 2, 3]) { await tab(k); is.push(await page.evaluate(() => document.querySelector("#name .big").textContent + " " + [...document.querySelectorAll("#panel .dial")].map((d) => d.textContent).join(" "))); } return is.join("\n"); };
const flip = async (n) => { for (let i = 0; i < n; i++) { await page.tap("#next"); await wait(200); } };
await page.goto(url); await page.waitForFunction(() => document.querySelector("#title")?.textContent); await page.tap("#start"); await page.waitForFunction(() => document.getElementById("start").hidden);
await page.tap("#modes button:nth-child(3)"); await wait(500); await lane(1);
await page.tap("#reset"); await wait(300); const own = await all();
await page.tap("#reset"); await wait(300); check(/already/.test(await said()), `nothing to do, and it says so (${await said()})`);
check(await page.evaluate(() => document.querySelector("#reset").textContent) === "\u21ba Reset Low", "the button names the sound");
for (const k of [0, 1, 2, 3]) { await tab(k); await flip(k + 1); await page.tap("#throw"); await wait(200); }
const bent = await all(); check(bent !== own, "bent on every tab"); await shot("bent");
await page.tap("#reset"); await wait(300); const t = await said(); await shot("reset"); check(/made it\. Undo/.test(t) && t.length < 62, `it says what it did (${t})`);
check(await all() === own, "one press, from the Pattern tab: all four are as the preset has them"); await page.tap("#undo"); await wait(400); check(await all() === bent, "one Undo: as they were, all four");
/* the same with a loop that goes on playing what was done to it */
await tab(1); await page.tap("#loopline .rec"); await wait(3500); await flip(1); await wait(1200); await flip(1); await wait(1200); await tab(0); await flip(2); await wait(800); await page.tap("#loopline .rec"); await wait(400);
await page.tap("#one"); await wait(300); await page.tap("#reset"); await wait(300); const u = await said(); check(/Loop 1 lets go of it/.test(u), `with a loop, in a solo (${u})`); await shot("solo");
check(await all() === own, "as the preset has it"); await wait(9000); check(await all() === own, "and the loop has been round: it still is"); await page.tap("#one"); await wait(4000); check(await all() === own, "out of the solo too");
/* another sound's loop stays, and a solo has its Hold beside it. Its buttons: none cut off, none over another, at a narrow phone's width and a wide window's */
await lane(2); await page.tap("#loopline .rec"); await wait(3500); await flip(1); await wait(900); await page.tap("#loopline .rec"); await wait(400); await lane(1); await page.tap("#one"); await wait(400); check(await page.isVisible("#stand"), "a solo, with a loop: all six are there");
for (const [w, h] of [[390, 664], [320, 568], [1280, 800]]) {
  await page.setViewportSize({ width: w, height: h }); await wait(500); await shot(`w${w}`);
  const r = await page.evaluate(() => [...document.querySelectorAll("#under button")].filter((b) => !b.hidden).map((b) => { const q = b.getBoundingClientRect(); return { t: b.textContent, l: q.left, r: q.right, top: q.top, b: q.bottom, h: q.height, lines: b.offsetHeight > 0 && b.scrollWidth > b.clientWidth + 1 }; }));
  check(r.every((a, i) => a.l >= 0 && a.r <= w && !a.lines && r.every((b, k) => k <= i || a.r <= b.l + .5 || b.r <= a.l + .5 || a.b <= b.top + .5 || b.b <= a.top + .5)), `${w} wide: ${r.map((a) => `${a.t} ${Math.round(a.l)}-${Math.round(a.r)}/${Math.round(a.h)}`).join(", ")}`);
}
check(!errors.length, `no errors ${errors.slice(0, 3).join(" | ")}`);
await browser.close(); console.log(bad ? `${bad} FAILED` : "all well"); process.exit(bad ? 1 : 0);
