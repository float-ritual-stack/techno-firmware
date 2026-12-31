#!/usr/bin/env node
// A dial that does nothing just now is gray, the line over it says why, and what is in its way is blue. One that is heard is none of that, whoever holds it.
//   node pocket/tests/gray.mjs SITE_URL [shots folder]      SITE_URL has hands/ and tenement/ in it, as build/pocket/site has.
// SPDX-License-Identifier: MPL-2.0
import { createRequire } from "node:module";
import { execSync } from "node:child_process";
import { mkdirSync } from "node:fs";
const require = createRequire(import.meta.url);
let pw;
try { pw = require("playwright"); } catch { pw = require(execSync("npm root -g").toString().trim() + "/playwright"); }
const [site, shots] = process.argv.slice(2), base = site.replace(/\/?$/, "/");
if (shots) mkdirSync(shots, { recursive: true });
let bad = 0;
const check = (ok, t) => { console.log(`${ok ? "ok    " : "FAILED"} ${t}`); bad += !ok; };
const browser = await pw.chromium.launch({ args: ["--autoplay-policy=no-user-gesture-required"] });
for (const toy of ["tenement", "hands"]) {
  const ctx = await browser.newContext({ ...pw.devices["iPhone 13"], defaultBrowserType: undefined }), page = await ctx.newPage(), errors = [];
  page.on("pageerror", (e) => errors.push(e.message));
  await page.addInitScript(() => { const N = AudioWorkletNode; window.AudioWorkletNode = class extends N { constructor(...a) { super(...a); window.port = this.port; } }; });
  await page.goto(`${base}${toy}/`); await page.click("#start"); await page.waitForTimeout(1500);
  const wait = (ms) => page.waitForTimeout(ms), send = (...m) => page.evaluate((m) => port.postMessage(m), m), own = toy === "tenement";
  const look = () => page.evaluate(() => { const g = document.querySelector("#panel .dials") ?? document.querySelector("#dials"), of = (c) => [...g.children].filter((d) => d.classList.contains(c)).map((d) => d.querySelector("span").textContent).join(" "); return { gray: of("waits"), blue: of("blocks"), why: g.dataset.why ?? "" }; });
  const say = (l) => `gray: ${l.gray || "none"}; blue: ${l.blue || "none"}; "${l.why}"`, clear = (l) => !l.gray && !l.blue && !l.why;
  if (own) { await page.evaluate(() => [...document.querySelectorAll("button")].find((b) => /noodle/i.test(b.textContent)).click()); await wait(700); }
  await page.click("#lanes button:nth-child(3)"); await page.click("#secs button:nth-child(3)"); await wait(400);
  await send(...own ? [["ph_do", 7, 0, 0]] : [["pg_touch", 1, 2, 13], ["pg_move", 1, 0], ["pg_off", 1]]); await wait(1000);
  let l = await look(); check(l.gray.split(" ").length === 3 && l.blue === "Depth" && l.why === "Turn up Depth to hear Rate, Shape and Moves", `${toy}, Depth at 0: ${say(l)}`);
  if (shots) await page.screenshot({ path: `${shots}/gray-${toy}.png` });
  await send(["pg_set", 5, 0], ["pg_bars", 1], ["pg_set", 2, 1]); await wait(2500); await send(["pg_touch", 2, 2, 13], ["pg_move", 2, 85]); await wait(3000);
  l = await look(); check(clear(l), `${toy}, a hand under Rec holds it at 85: ${say(l)}`);
  await send(["pg_off", 2], ["pg_set", 2, 0]); await wait(1500);
  l = await look(); check(clear(l), `${toy}, and the loop does, over the hand's 0 (lf1m, 2026-12-31: "moves also stays grayed out"): ${say(l)}`);
  if (shots) await page.screenshot({ path: `${shots}/gray-${toy}-loop.png` });
  if (own) {                                                // the dials of the whole: core.c's tn_quiet
    const all = (sel) => page.evaluate((sel) => [...document.querySelectorAll(sel)].filter((g) => g.offsetParent).map((g) => ({ why: g.dataset.why ?? "", gray: [...g.children].filter((d) => d.classList.contains("waits")).map((d) => d.querySelector("span").textContent).join(", "), blue: [...g.children].filter((d) => d.classList.contains("blocks")).map((d) => d.querySelector("span").textContent).join(", ") })), sel);
    const mode = (n) => page.evaluate((n) => [...document.querySelectorAll("#modes button")].find((b) => b.textContent.toLowerCase().includes(n)).click(), n), blue = (sel) => page.evaluate((sel) => document.querySelectorAll(`${sel}.blocks`).length, sel);
    await page.click("#song"); await wait(1500);
    let g = (await all("#sheet .dials")).find((q) => /Linger/.test(q.gray));
    check(g?.why.startsWith("Turn up Wander or Two minds to hear Linger") && /Wander/.test(g.blue) && /Two minds/.test(g.blue), `Linger with nothing to linger over: ${JSON.stringify(g)}`);
    if (shots) { await page.evaluate(() => [...document.querySelectorAll("#sheet .dials")].at(-1).scrollIntoView({ block: "center" })); await page.screenshot({ path: `${shots}/gray-linger.png` }); }
    await send(["ph_do", 1, 12, 60]); await wait(1200); check(!(await all("#sheet .dials")).some((q) => /Linger/.test(q.gray)), "Wander up, and Linger is no longer gray");
    await page.click("#sheet .six button:nth-child(3)"); await wait(1200); g = (await all("#sheet .dials"))[0];
    check(g.gray.split(", ").length === 5 && !/dust/i.test(g.gray) && /solo/.test(g.why) && await blue("#solo") === 1, `five levels in a solo: ${JSON.stringify(g)}`);
    if (shots) { await page.evaluate(() => document.querySelector("#sheet .dials").scrollIntoView({ block: "center" })); await page.screenshot({ path: `${shots}/gray-solo.png` }); }
    await page.click("#sheet .six button:nth-child(3)"); await page.click("#song"); await mode("generative"); await wait(500);
    for (let k = 0; k < 4; k++) await page.evaluate((k) => { const b = document.querySelectorAll("#from button")[k]; if (b.ariaPressed === "true") b.click(); }, k), await wait(250);
    await wait(1200); [g] = await all("#gen .dials"); check(/Light one of the four/.test(g.why) && g.gray.split(", ").length === 2 && await blue("#from button") === 4, `no source lit: ${JSON.stringify(g)}`);
    if (shots) await page.screenshot({ path: `${shots}/gray-from.png` });
    await page.click("#from button"); await wait(1200); [g] = await all("#gen .dials"); check(!g.gray && !g.why && !await blue("#from button"), `one lit: ${JSON.stringify(g)}`);
    await page.click("#gen .stay"); await wait(1200); [g] = await all("#gen .dials"); check(/Stay like this/.test(g.why) && /Often/i.test(g.gray) && await blue("#gen .stay") === 1, `staying: ${JSON.stringify(g)}`);
    if (shots) await page.screenshot({ path: `${shots}/gray-stay.png` });
  }
  check(!errors.length, `${toy}, no errors ${errors}`); await ctx.close();
}
await browser.close(); console.log(bad ? `${bad} FAILED` : "all well"); process.exit(bad ? 1 : 0);
