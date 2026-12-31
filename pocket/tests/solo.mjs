// SPDX-License-Identifier: MPL-2.0
// A sound alone in NOODLE (sketches/tenement/who.h): it holds still under loops that move it, one button lets them go on, and what a finger tunes stays.
//   node pocket/tests/solo.mjs URL [shots folder]      (half a minute)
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
const ctx = await browser.newContext({ ...pw.devices["iPhone 13"], defaultBrowserType: undefined }), page = await ctx.newPage(), cdp = await ctx.newCDPSession(page), errors = [];
page.on("pageerror", (e) => errors.push(e.message)); page.on("console", (m) => m.type() === "error" && errors.push(m.text()));
await page.addInitScript(() => {
  const N = AudioWorkletNode;
  window.AudioWorkletNode = class extends N { constructor(c, ...a) { super(c, ...a); window.port = this.port; window.seen = {}; this.port.addEventListener("message", ({ data: d }) => { if (d.st) seen.st = Array.from(d.st); if (d.lp) { seen.lp = Array.from(d.lp); seen.steps = d.steps; } }); } };
});
const wait = (ms) => page.waitForTimeout(ms), shot = (n) => shots && page.screenshot({ path: `${shots}/${n}.png` }), text = (q) => page.textContent(q);
const go = async (q = "#start") => { await page.goto(url); await page.waitForFunction((q) => document.querySelector("#title")?.textContent && !document.querySelector(q).hidden, q); await page.tap(q); await page.waitForFunction(() => window.seen?.st && document.getElementById("start").hidden, null, { timeout: 20000 }); await wait(500); };
const S = () => page.evaluate(() => seen.st), send = (...m) => page.evaluate((m) => port.postMessage(m), m), F = 10, FADE = 60 + F;   // (F_FADE; as it is heard)
const moves = async (ms = 2600) => { const v = new Set(); for (let k = 0; k < ms / 60; k++) { v.add(Math.round((await S())[FADE])); await wait(60); } return v.size - 1; };
const drag = async (q, dx) => { const b = await page.locator(q).boundingBox(), y = b.y + b.height / 2, x = b.x + b.width / 2, t = (type, pts) => cdp.send("Input.dispatchTouchEvent", { type, touchPoints: pts }); await t("touchStart", [{ x, y }]); for (let k = 1; k <= 14; k++) { await t("touchMove", [{ x: x + dx * k / 14, y }]); await wait(25); } await t("touchEnd", []); await wait(300); };

await go(); await page.tap("#modes button:nth-child(3)"); await wait(300); await page.tap("#lanes button:nth-child(2)"); await wait(200); await page.tap("#secs button:nth-child(2)"); await wait(200);
await page.tap("#one"); await wait(300); check((await S())[5] === 2 && !await page.isVisible("#stand"), "alone, and with no loops there is nothing to hold: no button"); await page.tap("#one"); await wait(200);
await send(["pg_set", 5, 0], ["pg_bars", 1], ["pg_set", 2, 1], ["pg_touch", 1, 1, F]); for (let k = 0; k < 60; k++) { await send(["pg_move", 1, k % 20 < 10 ? 120 : 800]); await wait(50); } await send(["pg_off", 1], ["pg_set", 2, 0]); await wait(300);
check(await moves() > 1, "a loop moves the low sound's FADE");
await page.tap("#one"); await wait(500); check(await page.isVisible("#stand") && await text("#stand") === "Hold" && await page.getAttribute("#stand", "aria-pressed") === "true" && await moves() === 0, "alone: it holds, and says so"); await shot("hold");
await page.tap("#stand"); await wait(700); check(await text("#stand") === "Live" && await page.getAttribute("#stand", "aria-pressed") === "false" && await moves() > 1, "Live: the loop goes on under it"); await shot("live");
await page.tap("#stand"); await wait(700); check(await text("#stand") === "Hold" && await moves() === 0, "and holds again");
const line = () => page.evaluate(() => document.querySelector("#panel .dials").dataset.tip ?? ""), said = [];
const knob = "#panel .dial:nth-of-type(3)", was = (await S())[FADE]; await drag(knob, 60); const tuned = (await S())[FADE]; check(tuned !== was && await moves() === 0, `a finger tunes it, and it stays: ${was} to ${tuned}`); await shot("tuned");
await page.tap("#undo"); await wait(1600);   /* (it glides back, half a bar at most) */ const back = (await S())[FADE]; check(Math.abs(back - was) < 2 && await moves() === 0, `Undo: ${back}, and it still holds`);
{ const b = await page.locator(knob).boundingBox(), t = (type, touchPoints) => cdp.send("Input.dispatchTouchEvent", { type, touchPoints }), at = { x: b.x + b.width / 2, y: b.y + b.height / 2, id: 1 };
  const fog = (await S())[21]; await send(["ph_do", 1, 3, 100]); await wait(300); await t("touchStart", [at]); await wait(900); said.push(await line()); await shot("why"); await t("touchEnd", []); await wait(4500); said.push(await line()); await send(["ph_do", 1, 3, fog]); await wait(300); }
check(/^Set to .+ \u00b7 .+ [+\u2212]\d+ \u00b7 Playing .+/.test(said[0]) && !said[1], `a finger on it, and it says why it is there, then goes: "${said[0]}"`);
await page.tap("#one"); await wait(800); check(!await page.isVisible("#stand") && await moves() > 1, "all six again: the loop goes on");
const wide = await page.evaluate(() => { const u = document.querySelector("#under"); return u.scrollWidth <= u.clientWidth + 1; }); check(wide, "the row fits");
check(!errors.length, `no errors ${errors.slice(0, 3).join("; ")}`);
await browser.close(); console.log(bad ? `${bad} FAILED` : "all of it"); process.exit(bad ? 1 : 0);
