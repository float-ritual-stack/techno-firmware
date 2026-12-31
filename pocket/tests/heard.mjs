// SPDX-License-Identifier: MPL-2.0
// CATCH where the hands play, on TENEMENT's page and on HANDS': what the hands did; and when they did nothing, or threw a sound, all of what was heard.
//   node pocket/tests/heard.mjs FOLDER_URL [shots folder]        (the folder that has tenement/ and hands/)
import { createRequire } from "node:module";
import { execSync } from "node:child_process";
import { mkdirSync } from "node:fs";
const require = createRequire(import.meta.url);
let pw;
try { pw = require("playwright"); } catch { pw = require(execSync("npm root -g").toString().trim() + "/playwright"); }
const [url, shots] = process.argv.slice(2), HEAD = 50, LOOP = 18, CUR = 5, CAUGHT = 47, LED = 44, SEEN = 45;
if (shots) mkdirSync(shots, { recursive: true });
let bad = 0;
const check = (ok, t) => { console.log(`${ok ? "ok    " : "FAILED"} ${t}`); bad += !ok; }, errors = [];
const browser = await pw.chromium.launch({ args: ["--autoplay-policy=no-user-gesture-required"] });
for (const [name, where, how] of [["phone", "tenement", pw.devices["iPhone 13"]], ["desk", "tenement", { viewport: { width: 1440, height: 860 } }], ["hands", "hands", pw.devices["iPhone 13"]]]) {
  const hands = where === "hands", ctx = await browser.newContext({ ...how, defaultBrowserType: undefined }), page = await ctx.newPage(); page.setDefaultTimeout(5000);
  page.on("pageerror", (e) => errors.push(e.stack));
  await page.addInitScript(() => { const N = AudioWorkletNode; window.AudioWorkletNode = class extends N { constructor(...a) { super(...a); window.port = this.port; window.seen = {}; this.port.addEventListener("message", ({ data: d }) => { const s = d.lp ?? d.st; if (s) seen.s = Array.from(s); if (d.did) seen.did = d; }); } }; });
  const wait = (ms) => page.waitForTimeout(ms), S = () => page.evaluate(() => seen.s), solo = () => page.evaluate(() => +(document.querySelector("#one")?.getAttribute("aria-pressed") === "true")), used = (s) => [...Array(16).keys()].filter((k) => s[HEAD + LOOP * k + 6]).length;
  const shot = async (n) => shots && page.screenshot({ path: `${shots}/${name}-${n}.png` }), tap = (q) => page.click(q), word = (q) => page.evaluate((q) => document.querySelector(q).innerText.replace(/\s+/g, " ").trim(), q);
  const said = () => page.evaluate(() => [...document.querySelectorAll("#word.on, #tip, #ltip")].map((e) => e.textContent).concat([...document.querySelectorAll("[data-tip]")].map((e) => e.dataset.tip)).filter(Boolean).join(" | "));
  const caught = async () => { await page.evaluate(() => { seen.did = null; }); await tap("#grab"); await page.waitForFunction(() => seen.did); await wait(400); return page.evaluate(() => seen.did); };
  await page.goto(`${url}/${where}/`); await page.waitForFunction(() => document.querySelector(".slots button")); await tap("#start"); await page.waitForFunction(() => window.seen?.s && document.getElementById("start").hidden, null, { timeout: 15000 });
  if (!hands) { await tap("#modes button:nth-child(3)"); await wait(400); }
  await page.waitForFunction((k) => seen.s[k] >= 4, SEEN, { timeout: 30000 });
  check(/^Catch the last \d+ bars$/.test(await word("#grab")) && !await page.evaluate(() => document.querySelector("#grab").classList.contains("off")), `${name}: ${await word("#grab")}, and it can be pressed though no hand did a thing`);
  let d = await caught(), s = await S(), t = await said(); await shot("1-still");
  check(d.got >= 0 && d.heard && used(s) === 1 && s[LED] === 63 && /as you heard it/.test(t), `${name}: hands still: loop ${d.got + 1}, all six sounds (${s[LED]}); ${t}`);
  await tap(hands ? "#undo" : "#undo"); await wait(700); s = await S(); check(!used(s) && !s[LED], `${name}: Undo: none`);
  if (!hands) {
    await tap("#one"); await wait(7500); await tap("#throw"); await wait(1500); await tap("#throw"); await wait(1200); const alone = await solo();
    d = await caught(); s = await S(); await shot("2-thrown"); check(alone > 0 && d.got >= 0 && d.heard && await solo() === alone, `${name}: Throw it, in a solo: caught in loop ${d.got + 1}, and it is a solo yet (${await solo()}); ${await said()}`);
    await tap("#undo"); await wait(700); s = await S(); check(!used(s) && await solo() === alone, `${name}: Undo: no loop, and the solo is still there`); await tap("#one"); await tap("#modes button:nth-child(4)"); await wait(6500);
  } else await wait(8500);
  const b = await page.locator("#pads .pad").first().boundingBox(); await page.mouse.move(b.x + 40, b.y + 40); await page.mouse.down(); for (let k = 0; k < 20; k++) { await page.mouse.move(b.x + 40 + 5 * k, b.y + 40 + 4 * k); await wait(60); } await page.mouse.up();
  for (let k = 0; k < 2; k++) await tap("#less"); check(await word("#grab") === "Catch the last 1 bar", `${name}: ${await word("#grab")}`);
  d = await caught(); s = await S(); t = await said(); await shot("3-hands"); check(d.got >= 0 && !d.heard && !(s[CAUGHT] >> d.got & 1) && !s[LED] && /your hands/.test(t), `${name}: a pad: just that, in loop ${d.got + 1}; ${t}`);
  const out = await page.evaluate(() => [...document.querySelectorAll("#loopline .key, #catch .key, #foot .key")].filter((b) => b.offsetParent && (b.scrollWidth > b.clientWidth || [...b.children].some((c) => c.scrollWidth > c.clientWidth + 1))).map((b) => b.innerText)); check(!out.length, `${name}: every word fits its button ${out}`);
  await ctx.close();
}
await browser.close();
check(!errors.length, `no errors ${errors.join("\n")}`);
console.log(bad ? `${bad} failed` : "all well"); process.exit(bad ? 1 : 0);
