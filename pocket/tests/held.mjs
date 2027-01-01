// SPDX-License-Identifier: MPL-2.0
// A finger held on a pad that the phone keeps losing and giving back (fingers.js) is one touch to the engine, and quick taps stay as many as they are.
// A few seconds.   node pocket/tests/held.mjs URL     (HANDS or TENEMENT)
import { createRequire } from "node:module";
import { execSync } from "node:child_process";
const require = createRequire(import.meta.url);
let pw;
try { pw = require("playwright"); } catch { pw = require(execSync("npm root -g").toString().trim() + "/playwright"); }
const url = process.argv[2], pads = "#pads .pad";
let bad = 0;
const check = (ok, t) => { console.log(`${ok ? "ok    " : "FAILED"} ${t}`); bad += !ok; };
const browser = await pw.chromium.launch({ args: ["--autoplay-policy=no-user-gesture-required"] });
const page = await (await browser.newContext({ ...pw.devices["iPhone 13"], defaultBrowserType: undefined })).newPage(), errors = [];
page.on("pageerror", (e) => errors.push(e.stack));
await page.addInitScript(() => {
  window.told = [];
  const N = AudioWorkletNode;
  window.AudioWorkletNode = class extends N { constructor(...a) { super(...a); const p = this.port, post = p.postMessage.bind(p); p.postMessage = (m, ...o) => { told.push(JSON.stringify(m)); post(m, ...o); }; } };
});
await page.goto(url);
await page.waitForFunction(() => document.querySelector("#keys button"));
await page.tap("#start"); await page.waitForFunction(() => document.getElementById("start").hidden, null, { timeout: 15000 }); await page.waitForTimeout(600);
if (url.includes("tenement")) { await page.locator("#modes button", { hasText: /perform/i }).first().tap(); await page.waitForTimeout(500); }
/** fingers on a pad: [what, pointer, x, y, ms to wait after]; answers how many touches and lifts the engine was told of */
const play = (k, steps) => page.evaluate(async ([pads, k, steps]) => {
  const pad = document.querySelectorAll(pads)[k], b = pad.getBoundingClientRect(), wait = (ms) => new Promise((r) => setTimeout(r, ms));
  told.length = 0;
  for (const [type, pointerId, x, y, ms] of steps) { pad.dispatchEvent(new PointerEvent(`pointer${type}`, { pointerId, pointerType: "touch", clientX: b.left + x * b.width, clientY: b.top + y * b.height, bubbles: true, cancelable: true })); if (ms) await wait(ms); }
  await wait(250);
  const all = told.join(), n = (w) => all.split(w).length - 1;
  return { on: n('"pg_touch"'), off: n('"pg_off"'), marks: n('"mark"') };
}, [pads, k, steps]);
const is = (r, touches) => r.on === 2 * touches && r.off === 2 * touches, said = (r) => `(${r.on / 2} on, ${r.off / 2} off, ${r.marks} to undo)`;
const broken = (x, y, type, first) => Array.from({ length: 20 }, (_, k) => [["down", first + k, x, y, 12], [type, first + k, x, y, 17]]).flat();
for (const type of ["cancel", "up"]) { const r = await play(0, [["down", 90, .5, .5, 300], [type, 90, .5, .5, 17], ...broken(.5, .5, type, 100)]); check(is(r, 1), `a held finger the phone loses 21 times (pointer${type}) is one touch ${said(r)}`); }
{ const r = await play(0, [["down", 1, .2, .5, 20], ["down", 2, .8, .5, 300], ...Array.from({ length: 10 }, (_, k) => [["cancel", 2 * k + 1, .2, .5, 0], ["cancel", 2 * k + 2, .8, .5, 17], ["down", 2 * k + 3, .2, .5, 0], ["down", 2 * k + 4, .8, .5, 12]]).flat(), ["up", 21, .2, .5, 0], ["up", 22, .8, .5, 0]]);
  check(url.includes("tenement") ? is(r, 1) : is(r, 2), `two fingers lost together, ten times ${said(r)}`); }
{ const r = await play(0, [["down", 1, .5, .5, 50], ["up", 1, .5, .5, 70], ["down", 2, .5, .5, 50], ["up", 2, .5, .5, 0]]); check(is(r, 2), `two quick taps are two ${said(r)}`); }
{ const r = await play(0, [["down", 1, .2, .2, 250], ["up", 1, .2, .2, 20], ["down", 2, .8, .8, 250], ["up", 2, .8, .8, 0]]); check(is(r, 2), `a finger that lands elsewhere is another one ${said(r)}`); }
check(!errors.length, `no errors ${errors.join("\n")}`);
await browser.close();
console.log(bad ? `${bad} FAILED` : "all well");
process.exit(bad ? 1 : 0);
