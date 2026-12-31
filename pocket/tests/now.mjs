// SPDX-License-Identifier: MPL-2.0
// Change now and FROM under real touches: what is said is what happens, and all of it is said on the quiet line the dials use.
//   node pocket/tests/now.mjs URL [shots folder]      (a minute)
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
const ctx = await browser.newContext({ ...pw.devices["iPhone 13"], defaultBrowserType: undefined }), page = await ctx.newPage(), errors = [];
page.on("pageerror", (e) => errors.push(e.message)); page.on("console", (m) => m.type() === "error" && errors.push(m.text()));
await page.addInitScript(() => {
  const N = AudioWorkletNode;
  window.AudioWorkletNode = class extends N { constructor(c, ...a) { super(c, ...a); window.port = this.port; window.seen = {}; this.port.addEventListener("message", ({ data: d }) => { if (d.st) seen.st = Array.from(d.st); }); } };
});
const wait = (ms) => page.waitForTimeout(ms), shot = (n) => shots && page.screenshot({ path: `${shots}/${n}.png` });
const ABOUT = 87, EACH = 58, S = () => page.evaluate(() => seen.st), send = (...m) => page.evaluate((m) => port.postMessage(m), m);
const line = () => page.evaluate(() => ({ t: document.querySelector("#gen .dials").dataset.tip ?? "", box: document.querySelector("#word").className, fits: (() => { const d = document.querySelector("#gen .dials"), c = document.createElement("canvas").getContext("2d"), s = getComputedStyle(d, "::before"); c.font = `${s.fontWeight} ${s.fontSize} ${s.fontFamily}`; return c.measureText(d.dataset.tip ?? "").width <= d.clientWidth - 2 * parseFloat(getComputedStyle(d).paddingLeft); })() }));
const strays = async () => { const s = await S(); return [0, 1, 2, 3, 4, 5].filter((l) => s[ABOUT + EACH * l + 34] >= 0 && s[ABOUT + EACH * l + 4] > .02).length; }, froms = page.locator("#from button");
await page.goto(url); await page.waitForFunction(() => document.querySelector("#title")?.textContent && !document.querySelector("#start").hidden); await page.tap("#start"); await page.waitForFunction(() => window.seen?.st, null, { timeout: 20000 }); await wait(500);
const said = async (ms = 7000) => { for (const t0 = Date.now(); Date.now() - t0 < ms; await wait(80)) { const l = await line(); if (l.box) return l; if (l.t && !/next bar/.test(l.t)) return l; } return { t: "", box: "" }; };
const off = () => send(["ph_do", 1, 5, 0], ["ph_do", 1, 6, 5]);

/* each light, on and off, on the line and all of it readable */
for (let k = 0; k < 4; k++) for (let i = 0; i < 2; i++) { await froms.nth(k).tap(); await wait(250); const l = await line(); if (k === 2 && !i) await shot("my-loops"); check(l.t && !l.box && l.fits, `${await froms.nth(k).textContent()}: "${l.t}"`); }
/* sounds from everywhere, then only its own loops: a press a leftover, and then small loops */
await send(["ph_do", 1, 7, 3]); await off(); await wait(300);
for (let i = 0; i < 6; i++) { await page.tap("#now"); await wait(2400); }
await send(["ph_do", 1, 7, 10]); await wait(400); let n = await strays(); check(n > 1, `${n} are from elsewhere`);
await froms.nth(1).tap(); await wait(300); check(/first to go|goes now/.test((await line()).t), `the light goes out: "${(await line()).t}"`); check(await strays() === n, "and nothing with it"); await wait(2700);
for (let i = 0; n && i < 6; i++) { await page.tap("#now"); await wait(200); const l = await said(), m = await strays(); check(!l.box && m === n - 1, `Change now, ${n} then ${m}: "${l.t}"`); if (!i) await shot("goes-home"); n = m; await wait(2700); }
for (let i = 0; i < 3; i++) { await page.tap("#now"); await wait(200); const l = await said(), s = await S(), on = [0, 1, 2, 3, 4, 5].some((k) => s[ABOUT + EACH * k + 55]); check(/^A small loop goes over .+, for four bars$/.test(l.t) && on && !l.box && l.fits, `and then: "${l.t}"`); if (!i) await shot("small-loop"); await wait(2700); }
/* OFTEN says what to expect, in minutes */
await send(["ph_do", 1, 7, 15], ["ph_do", 1, 5, 22]); await wait(400); { const d = page.locator("#gen .dials .dial, #gen .dials > *").nth(1), b = await d.boundingBox(); await page.touchscreen.tap(b.x + b.width * .25, b.y + b.height - 6); await wait(250); const l = await line(); check(/about every \d+ minutes\. It moves on to another (scene|preset) in \d+ minutes or so$/.test(l.t) && l.fits && !l.box, `Often: "${l.t}"`); }
/* the other modes, and a sheet */
await page.tap("#cells .cell:nth-child(3)"); await wait(200); { const l = await line(); check(l.t && !l.box, `a tap on a tile: "${l.t}"`); }
await page.tap("#clock"); await page.tap("#song"); await wait(500); await page.evaluate(() => { document.querySelector("#clock").click(); }); await wait(300); await shot("sheet"); check((await page.evaluate(() => getComputedStyle(document.querySelector("#word")).backgroundColor)) !== "rgb(255, 255, 255)", "with a sheet open it is quiet too");
check(!errors.length, `no errors: ${errors.join("; ")}`);
await browser.close(); console.log(bad ? `${bad} FAILED` : "all ok"); process.exit(bad ? 1 : 0);
