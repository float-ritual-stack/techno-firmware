// SPDX-License-Identifier: MPL-2.0
// The presets in a loop as blocks, on HANDS' page and TENEMENT's: shoved, stretched, opened, drawn on. Once by finger on a phone, once by mouse on a desk.   node pocket/tests/blocks.mjs URL [shots folder]   (a URL with tenement in it is TENEMENT's)
import { createRequire } from "node:module";
import { execSync } from "node:child_process";
import { mkdirSync } from "node:fs";
const require = createRequire(import.meta.url);
let pw;
try { pw = require("playwright"); } catch { pw = require(execSync("npm root -g").toString().trim() + "/playwright"); }
const [url, shots] = process.argv.slice(2);
if (shots) mkdirSync(shots, { recursive: true });
let bad = 0;
const TEN = /tenement/.test(url), LP = TEN ? "lp" : "st", UNDO = TEN ? "#lundo" : "#undo";
const check = (ok, t) => { console.log(`${ok ? "ok    " : "FAILED"} ${t}`); bad += !ok; };
const browser = await pw.chromium.launch({ args: ["--autoplay-policy=no-user-gesture-required"] });
await Promise.all(["phone", "desk"].map(async (kind) => {
  const phone = kind === "phone", ctx = await browser.newContext(phone ? { ...pw.devices["iPhone 13"], defaultBrowserType: undefined } : { viewport: { width: 1280, height: 800 }, deviceScaleFactor: 2 });
  const page = await ctx.newPage(), cdp = await ctx.newCDPSession(page), errors = [], wait = (ms) => page.waitForTimeout(ms);
  page.setDefaultTimeout(4000); page.on("pageerror", (e) => errors.push(e.stack)); page.on("console", (m) => m.type() === "error" && !/404/.test(m.text()) && errors.push(m.text()));
  await page.addInitScript(() => { const N = AudioWorkletNode; window.seen = {}; window.AudioWorkletNode = class extends N { constructor(...a) { super(...a); window.port = this.port; this.port.addEventListener("message", ({ data: d }) => { if (d.st) seen.st = Array.from(d.st); if (d.lp) seen.lp = Array.from(d.lp); if (d.st && !d.lp && !d.bigs && seen.lp === undefined) seen.hands = 1; if (d.signs) { seen.signs = d.signs; seen.block = d.block; } }); } }; });
  const S = () => page.evaluate((k) => seen[k], LP), M = () => page.evaluate(() => [...seen.signs].sort((a, b) => a.at - b.at)), B = () => page.evaluate(() => seen.block && { ...seen.block, dials: seen.block.dials.map((d) => ({ ...d, line: d.line && Array.from(d.line) })) });
  const at10 = async (x) => { for (let k = 0; k < 300; k++) { const s = await S(), a = s[50 + 18 * s[5] + 10]; if (a > x && a < x + .12) return; await wait(20); } }, tap = (q) => (phone ? page.tap(q) : page.click(q)), shot = (n) => shots && page.screenshot({ path: `${shots}/${kind}-${n}.png` });
  /* a finger or the mouse, from one spot of a thing to another */
  const drag = async (q, a, b, end = true) => {
    const r = await page.locator(q).first().boundingBox(), p = (t) => ({ x: r.x + r.width * (a[0] + (b[0] - a[0]) * t), y: r.y + r.height * (a[1] + (b[1] - a[1]) * t) }), go = (type, t) => cdp.send("Input.dispatchTouchEvent", { type, touchPoints: type === "touchEnd" ? [] : [{ ...p(t), id: 0 }] });
    if (phone) await go("touchStart", 0); else { await page.mouse.move(p(0).x, p(0).y); await page.mouse.down(); }
    for (let k = 1; k <= 10; k++) { if (phone) await go("touchMove", k / 10); else await page.mouse.move(p(k / 10).x, p(k / 10).y); await wait(20); }
    const up = async () => { if (phone) await go("touchEnd", 1); else await page.mouse.up(); await wait(350); };
    if (end) await up(); return up;
  };
  if (TEN) {
    await page.goto(url); await page.waitForFunction(() => document.querySelector("#title")?.textContent); await tap("#start"); await page.waitForFunction(() => seen.lp && document.getElementById("start").hidden, null, { timeout: 15000 }); await wait(400);
    await tap("#modes button:nth-child(3)"); await wait(300); await tap("#lanes button:nth-child(4)"); await wait(200); await tap("#secs button:nth-child(1)"); await wait(200); await tap("#loopline .rec"); await page.waitForFunction(() => seen.lp[7] === 1, null, { timeout: 12000 });
    for (const x of [.1, .4, .7]) { await at10(x); await tap("#next"); await wait(150); }
    for (const k of [2, 3, 4]) { await tap(`#secs button:nth-child(${k})`); await wait(150); await tap("#next"); await wait(250); }
    await tap("#lanes button:nth-child(5)"); await wait(150); await tap("#secs button:nth-child(1)"); await wait(150); await tap("#next"); await wait(250); await tap("#loopline .rec"); await wait(200); await tap("#which"); await wait(600);
  } else {
    await page.goto(url); await page.waitForFunction(() => document.querySelector("#keys button")); await tap("#start"); await page.waitForFunction(() => seen.st && document.getElementById("start").hidden); await wait(300);
    await tap("#about button:nth-child(1)"); await tap('#pick .key:text-is("2")'); await wait(150); await tap("#about button:nth-child(1)");
    await tap("#lanes button:nth-child(5)"); await tap("#rec"); await page.waitForFunction(() => seen.st[7] === 1, null, { timeout: 9000 });
    for (const x of [.1, .4, .7]) { await at10(x); await tap("#pnext"); await wait(150); }
    for (const s of [1, 2]) { await page.evaluate((k) => port.postMessage([["pg_wheel", k, 1]]), s); await wait(250); }   // (HANDS has no button for a pattern)
    await tap("#rec"); await tap("#open"); await wait(500);
  }
  const voices = async () => { return (await M()).filter((q) => q.part === 0 && q.lane === LANE); }, LANE = Math.min(...(await M()).map((q) => q.lane)), V = `[data-row="${LANE}.0"]`, W = `${V} .where`, long = 32 * (await S())[50 + 18 * (await S())[5] + 1], at = (m, k) => m[k].at / long;
  const names = await page.locator(".presets .who div").allTextContents(); let m = await voices();
  check(names.join() === (TEN ? "Voice,Envelope,LFO,Pattern,Voice" : "Voice,Envelope,LFO") && m.length === 3, `${kind}: a row for each part (${names}), three voices in the first`); await shot("1-closed");
  const was = m.map((q) => q.name);
  // along
  let up = await drag(W, [at(m, 0) + .1, .5], [at(m, 1) + .22, .5], false); await wait(150); await shot("2-carried"); await up();
  m = await voices(); check(m[0].name === was[1] && m[1].name === was[0] && m[2].name === was[2], `${kind}: shoved past its neighbour (${was} is ${m.map((q) => q.name)})`);
  await tap(UNDO); await wait(350); m = await voices(); check(m.map((q) => q.name).join() === was.join(), `${kind}: undo puts it back`);
  // an edge
  const a0 = m[1].at; await drag(W, [at(m, 1) + .004, .5], [at(m, 1) + .1, .5]); m = await voices(); check(m[1].at > a0 + 3 && m[1].at < a0 + .16 * long && m[1].name === was[1], `${kind}: its edge pulled, ${a0} to ${m[1].at}`);
  // open
  await page.locator(`${V} .block:not(.tail)`).nth(1).click(); await wait(500); let b = await B();
  check(b && b.id === m[1].id && !b.bent && b.front && await page.locator(".presets .near").isVisible() && await page.locator(".along").count() > 3 && await page.locator(".swaps .key").count() > 2, `${kind}: touched, it opens, in front (${await page.locator(".presets .near").textContent()}): ${b?.name}, ${b?.dials.map((d) => `${d.name} ${d.says}`).join(", ")}`); await shot("3-open");
  const f = b.dials.filter((d) => !d.pick)[0], fold = await page.evaluate(() => { const r = document.querySelector("#rows"); return [r.scrollWidth, r.clientWidth]; }); check(fold[0] <= fold[1], `${kind}: nothing hangs over the side`);
  await drag(".along .in", [.05, .9], [.95, .1]); b = await B(); const L = b.dials.find((d) => d.f === f.f); check(b.bent && L.lined && L.line.at(L.line.length * .1) < 90 && L.line.at(L.line.length * .9) > 180, `${kind}: drawn on, it is bent: ${L.name} is ${L.line.filter((_, i) => i % 4 === 0)}`); await shot("4-bent");
  m = await voices(); check(m[1].bent && !m[0].bent && !m[2].bent && m[1].name === was[1], `${kind}: only this one, and it keeps its name`);
  await page.locator('.presets .bar .key:text-is("As it was")').click(); await wait(350); b = await B(); check(!b.bent && b.dials.every((d) => !d.lined), `${kind}: as it was`);
  await page.locator('.presets .bar .key:text-is("Split")').click(); await wait(350); check((await voices()).length === 4, `${kind}: split, there are four`);
  const other = page.locator('.swaps .key[aria-pressed=false]').first(), to = await other.textContent(); await other.click(); await wait(400); b = await B(); check(b?.name.toLowerCase() === to.toLowerCase(), `${kind}: another in its place, ${to}`);
  await page.locator('.presets .bar .key:text-is("1 bar")').click(); await wait(300); check((await S())[50 + 18 * (await S())[5] + 13] === 2, `${kind}: it glides a bar to the next`);
  await page.locator('.presets .bar .key:text-is("Delete")').click(); await wait(400); check((await voices()).length === 3 && !(await page.locator(".presets.wide").count()), `${kind}: deleted, and it is shut`);
  await page.locator('[data-row$=".2"] .block').first().click(); await wait(450); await page.locator(".presets.wide").scrollIntoViewIfNeeded(); await shot("6-lfo"); b = await B(); check(b.part === 2 && b.dials.some((d) => d.pick), `${kind}: an LFO's: ${b.dials.map((d) => `${d.name} ${d.says}`).join(", ")}`);
  if (TEN) { await page.locator('[data-row$=".3"] .block').first().click(); await wait(450); const { bits } = await B(); await page.locator(".beats button:visible").nth(1).click(); await wait(350); b = await B(); check((b.bits ^ bits) === 2 && b.bent, `${kind}: a step of a pattern (${b.name}, ${b.dials.map((d) => `${d.name} ${d.says}`)})`); await page.locator(".beats").scrollIntoViewIfNeeded(); await shot("5-pattern"); }
  const n = (await M()).length; await page.locator(`${V} .x`).click(); await wait(350); check((await M()).length === n - 3, `${kind}: a row deleted`); await tap(UNDO); await wait(350); check((await M()).length === n, `${kind}: and back`);
  if (TEN) {                                                // caught as it was heard: a line a sound, and a tap unfolds it
    await tap("#shut"); await wait(200); await tap("#modes button:nth-child(1)"); await page.waitForFunction(() => seen.lp[45] >= 1, null, { timeout: 20000 }); await tap("#grab"); await wait(600); await tap("#hold"); await wait(700);
    const k = await page.locator(".presets").count(); await shot("7-caught"); await page.locator(".presets .who").nth(1).click(); await wait(300); check(k === 6 && await page.locator(".presets").count() > 7, `${kind}: caught: ${k} lines, one unfolded: ${await page.locator(".presets").count()}`); await shot("8-unfolded");
  }
  check(!errors.length, `${kind}: no errors ${errors.slice(0, 3).join("\n")}`);
  await ctx.close();
}));
await browser.close();
console.log(bad ? `${bad} FAILED` : "all well");
process.exit(bad ? 1 : 0);
