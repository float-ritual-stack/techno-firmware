// SPDX-License-Identifier: MPL-2.0
// TENEMENT's Throw it, in a phone-sized browser: on each of a sound's tabs it throws what that tab has, says what it did, and one Undo has it back.   node pocket/tests/throw.mjs URL [shots folder]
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
await page.addInitScript(() => {
  const N = AudioWorkletNode; window.threw_ = [];
  window.AudioWorkletNode = class extends N { constructor(c, ...a) { super(c, ...a); window.port = this.port; this.port.addEventListener("message", ({ data: d }) => { if (d.st) window.st_ = Array.from(d.st); if (d.grid) window.grid_ = Array.from(d.grid); if (d.lp) window.lp_ = Array.from(d.lp); if (d.steps !== undefined) window.steps_ = d.steps; if (d.threw) window.threw_.push(d); }); } };
});
const wait = (ms) => page.waitForTimeout(ms), shot = (n) => shots && page.screenshot({ path: `${shots}/${n}.png` }), tab = async (k) => { await page.tap(`#secs button:nth-child(${k + 1})`); await wait(250); }, lane = async (k) => { await page.tap(`#lanes button:nth-child(${k + 1})`); await wait(300); };
const is = () => page.evaluate(() => { const g = window.grid_, dials = [...document.querySelectorAll("#panel .dial")].map((d) => d.textContent); return JSON.stringify([window.st_[14], Array.from({ length: 32 }, (_, k) => [g[7 + 6 * k], g[8 + 6 * k], g[9 + 6 * k]]), dials]); });
const said = () => page.evaluate(() => [...document.querySelectorAll("[data-tip]")].map((e) => e.dataset.tip).filter(Boolean).join(" | ") || document.querySelector("#word")?.textContent || ""), last = () => page.evaluate(() => window.threw_.at(-1));
const again = async (n) => { const seen = [], words = []; for (let k = 0; k < n; k++) { await page.tap("#throw"); await wait(350); seen.push(await is()); words.push(await said()); } return { seen, words }; };
await page.goto(url); await page.waitForFunction(() => document.querySelector("#title")?.textContent); await page.tap("#start"); await page.waitForFunction(() => window.grid_ && document.getElementById("start").hidden); await wait(400); await page.tap("#modes button:nth-child(3)"); await wait(250);
for (const [l, name] of [[0, "the kick"], [2, "the third sound"], [3, "the fourth sound"]]) {
  await lane(l); await tab(3); const seed = await is(); if (l === 2) await shot("as-it-is"); const { seen, words } = await again(4); if (l === 2) await shot("thrown");
  check(new Set([seed, ...seen]).size > 3 && !seen.includes(seed), `${name}: four throws of its pattern, none of them as it was`);
  check(words.every((w) => /Undo: as it was/.test(w) && w.length < 62), `it says what it did (${words.map((w) => w.replace(". Undo: as it was", "")).join(" / ")})`);
  check((await last()).threw[1] === 1, "all of them of the same seed"); await page.tap("#undo"); await wait(400); check(await is() === seed, "one Undo, and it is as it was");
}
for (const [k, name] of [[1, "the envelope"], [2, "the LFO"]]) { await tab(k); const seed = await is(), { seen, words } = await again(3); await shot(name.slice(4)); check(!seen.includes(seed) && words.every((w) => /Undo: as it was/.test(w) && w.length < 62), `${name} (${words.join(" / ")})`); await page.tap("#undo"); await wait(700); check(await is() === seed, "and back"); }
{ await tab(0); const n = await page.evaluate(() => window.threw_.length); await page.tap("#throw"); await wait(300); check(/Another of its kind/.test(await said()) && await page.evaluate(() => window.threw_.length) === n, "on Voice it is another of its kind, as ever"); await page.tap("#undo"); await wait(300); }
// into a loop: two throws are one step back
await tab(3); await page.tap("#loopline .rec"); await wait(3200); const seed = await is(), n = await page.evaluate(() => window.steps_ ?? 0); await again(3); const m = await page.evaluate(() => window.steps_ ?? 0);
check(m <= n + 1 && (await is()) !== seed, `with Rec on, three throws are one step (${n}, ${m})`); await page.tap("#undo"); await wait(500); check(await is() === seed, "and one Undo has it as it was"); await page.tap("#loopline .rec"); await wait(200);
check(!errors.length, `no errors ${errors.slice(0, 3).join(" | ")}`);
await browser.close(); console.log(bad ? `${bad} FAILED` : "all well"); process.exit(bad ? 1 : 0);
