// SPDX-License-Identifier: MPL-2.0
// All the loops in use, on TENEMENT's page and on HANDS': CATCH keeps what was heard and asks which makes way, and what it says about it goes away again.
//   node pocket/tests/full.mjs FOLDER_URL [shots folder]        (the folder that has tenement/ and hands/)
import { createRequire } from "node:module";
import { execSync } from "node:child_process";
import { mkdirSync } from "node:fs";
const require = createRequire(import.meta.url);
let pw;
try { pw = require("playwright"); } catch { pw = require(execSync("npm root -g").toString().trim() + "/playwright"); }
const [url, shots] = process.argv.slice(2), HEAD = 50, LOOP = 18;
if (shots) mkdirSync(shots, { recursive: true });
let bad = 0;
const check = (ok, t) => { console.log(`${ok ? "ok    " : "FAILED"} ${t}`); bad += !ok; }, errors = [];
const browser = await pw.chromium.launch({ args: ["--autoplay-policy=no-user-gesture-required"] });
for (const [name, where, how] of [["phone", "tenement", pw.devices["iPhone 13"]], ["desk", "tenement", { viewport: { width: 1440, height: 860 } }], ["hands", "hands", pw.devices["iPhone 13"]]]) {
  const hands = where === "hands", ctx = await browser.newContext({ ...how, defaultBrowserType: undefined }), page = await ctx.newPage(); page.setDefaultTimeout(5000);
  page.on("pageerror", (e) => errors.push(e.stack));
  await page.addInitScript(() => { const N = AudioWorkletNode; window.AudioWorkletNode = class extends N { constructor(...a) { super(...a); window.port = this.port; window.seen = {}; this.port.addEventListener("message", ({ data: d }) => { const s = d.lp ?? d.st; if (s) seen.s = Array.from(s); }); } }; });
  const wait = (ms) => page.waitForTimeout(ms), S = () => page.evaluate(() => seen.s), any = (s, k) => s[HEAD + LOOP * k + 6], used = (s) => [...Array(16).keys()].filter((k) => any(s, k)).length;
  const shot = async (n) => shots && page.screenshot({ path: `${shots}/${name}-${n}.png` }), tap = (q) => page.click(q), post = (...m) => page.evaluate((m) => port.postMessage(m), m), word = (q) => page.evaluate((q) => { const e = document.querySelector(q); return e?.offsetParent ? e.innerText.replace(/\s+/g, " ").trim() : null; }, q);
  const said = () => page.evaluate(() => [...document.querySelectorAll("#word.on, #tip, #ltip")].filter((e) => e.offsetParent || e.id === "word").map((e) => e.textContent).concat([...document.querySelectorAll("[data-tip]")].filter((e) => e.offsetParent).map((e) => e.dataset.tip)).filter(Boolean).join(" | "));
  const clear = (q) => page.evaluate((q) => { const r = document.querySelector(q), b = r.getBoundingClientRect(), all = [...r.querySelectorAll("button")].filter((e) => e.offsetParent); return b.right <= innerWidth && b.bottom <= innerHeight && all.length > 0 && all.every((e) => { const c = e.getBoundingClientRect(); return e.contains(document.elementFromPoint(c.x + c.width / 2, c.y + c.height / 2)) && e.scrollWidth <= e.clientWidth + 1; }) && [...r.querySelectorAll("p")].every((e) => e.scrollWidth <= e.clientWidth + 1); }, q);
  await page.goto(`${url}/${where}/`); await page.waitForFunction(() => document.querySelector(".slots button")); await tap("#start"); await page.waitForFunction(() => window.seen?.s && document.getElementById("start").hidden, null, { timeout: 15000 });
  const mode = async (m) => { if (!hands) { await tap(`#modes button:nth-child(${m + 1})`); await wait(400); } };
  const strip = hands ? "#slots" : "#per > .slots", rows = () => page.locator(`${strip} button:visible`).count();
  await mode(3); check(await rows() === 8, `${name}: eight loops to begin with`);
  const fill = async (from, to) => { for (let k = from; k < to; k++) await post(["pg_pick", k], ["pg_here", 1, 30 + k]); await post(["pg_pick", 0]); await wait(400); };
  await fill(0, 8); check(await rows() === 16, `${name}: they are used up, and there are eight more`); await shot("1-second-row");
  await fill(8, 16); let s = await S(); check(used(s) === 16, `${name}: all sixteen are used (${used(s)})`);
  const play = async () => { const b = await page.locator("#pads .pad").first().boundingBox(); await page.mouse.move(b.x + 40, b.y + 40); await page.mouse.down(); for (let k = 0; k < 20; k++) { await page.mouse.move(b.x + 40 + 5 * k, b.y + 40 + 4 * k); await wait(60); } await page.mouse.up(); await wait(1500); };
  if (hands) await play(); else { await mode(0); await wait(5200); }
  check(/^All 16 used/.test(await word("#grab")), `${name}: it says so before it is pressed: ${await word("#grab")}`); await shot("2-before");
  const was = await S(); await tap("#grab"); await wait(400); s = await S();
  check(s[48] > 0 && used(s) === 16 && [...Array(16).keys()].every((k) => any(s, k) === any(was, k)), `${name}: pressed: nothing is lost, and it is kept`);
  check(await page.isVisible(".makes") && await clear(".makes") && await page.locator(".makes .slots button:visible").count() === 16 && /^Kept safe/.test(await word(".makes p")), `${name}: which loop makes way: ${await word(".makes p")}`); await shot("3-which");
  await tap(".makes .go button:nth-child(1)"); await wait(200); check(!await page.isVisible(".makes") && /^Kept safe Pick a loop/.test(await word("#grab")), `${name}: later: ${await word("#grab")}`); await shot("4-later");
  if (!hands) {   // it opens over a pattern too, and what is under it stays to be seen
    for (const [m, q, n] of [[2, "#figure", "noodle"], [3, "#pads", "performance"], [0, "#cells", "generative"]]) { await mode(m); await tap("#grab"); await wait(300); const high = (await page.locator(q).boundingBox()).height; check(high > 70 && await clear(".makes") && await page.evaluate(() => { const b = document.querySelector("#panel"); return !b.offsetParent || b.getBoundingClientRect().bottom <= Math.max(innerHeight - 1, document.querySelector("#stage").getBoundingClientRect().bottom + 1) && b.getBoundingClientRect().bottom <= document.querySelector("#stage").getBoundingClientRect().bottom + 1; }), `${name}, ${n}: ${q} is ${Math.round(high)} high beside it`); await shot(`8-${n}`); await tap(".makes .go button:nth-child(1)"); }
  }
  if (!hands) { await mode(3); check(!await page.isVisible(".makes") && !/safe|full|room/i.test(await said()), `${name}: another screen says nothing of it (${await said()})`); await mode(0); }
  if (!hands) {   // one waits in each scene, and neither is lost to the other
    if (await page.isVisible("#fold")) await tap("#fold"); await tap("#snext"); await wait(900); s = await S(); check(!s[48], `${name}: nothing waits in the next scene`); await fill(0, 16); await mode(0); await wait(5200); await tap("#grab"); await wait(400); s = await S(); check(s[48] > 0 && used(s) === 16, `${name}: a catch waits there too`);
    await tap(".makes .go button:nth-child(1)"); await tap("#sprev"); await wait(900); s = await S(); check(s[48] > 0 && /^Kept safe/.test(await word("#grab")), `${name}: and the first is still there: ${await word("#grab")}`);
  }
  await wait(1500); await tap("#grab"); await wait(200); await tap(".makes .slots button:nth-child(6)"); await wait(500); s = await S();
  check(!s[48] && s[5] === 5 && !await page.isVisible(".makes") && /loop 6/.test(await said()), `${name}: into loop 6: ${await said()}`); check(used(s) === 16, `${name}: and only that one made way`); await shot("5-in");
  await post("undo"); await wait(400);
  if (hands) await play();   // (those that were caught are caught)
  await wait(1500); await tap("#grab"); await wait(300); await tap(".makes .go button:nth-child(2)"); await wait(300); s = await S(); check(!s[48] && used(s) === 16 && !await page.isVisible(".makes"), `${name}: or it is let go`);
  // recording with no room left
  await mode(3); await wait(3000);
  await post(["pg_set", 2, 1]); for (let l = 0; l < 16; l++) { await post(["pg_pick", l]); for (let q = 0; q < 6; q++) for (let f = 0; f < 5; f++) { const id = 90 + f; await post(["pg_touch", id, q, f + 8], ["pg_move", id, 90], ["pg_move", id, 20]); await wait(25); await post(["pg_off", id]); } if ((await S())[13]) break; }
  await post(["pg_touch", 99, 2, 20], ["pg_move", 99, 90], ["pg_move", 99, 10]); await wait(300); s = await S();
  const here = hands ? "#grab" : "#which", first = await said(); check(s[13] && s[7] && /^Full Make room/.test(await word(here)) && /No room/.test(first), `${name}: no room as it records: ${await word(here)}; ${first}`); await shot("6-full");
  await wait(4200); check(!/No room/.test(await said()), `${name}: the words go by themselves (${await said()})`);
  await tap(here); await wait(300); check(/empty it/.test(await word(".makes p")) && await clear(".makes"), `${name}: and that is where there is room to be made: ${await word(".makes p")}`); await shot("7-empty");
  let more = 0; for (let k = 5; k < 16 && await page.isVisible(".makes"); k++) { more += !(await S())[49]; await tap(`.makes .slots button:nth-child(${k})`); await wait(250); } s = await S(); check(!more, `${name}: no loop is asked for once there is room`); check(!s[49] && !s[13] && !await page.isVisible(".makes"), `${name}: room again after ${16 - used(s)}, and it is over`);
  await post(["pg_off", 99], ["pg_set", 2, 0]); await wait(1800); await page.reload(); await page.waitForFunction(() => document.querySelector(".slots button")); await tap("#start"); await page.waitForFunction(() => window.seen?.s, null, { timeout: 15000 }); await wait(500);
  const back = await S(), size = await page.evaluate(() => Math.round(Object.values({ ...localStorage }).reduce((n, v) => n + v.length, 0) / 1024)); check(used(back) === used(s), `${name}: kept over a reload: ${used(back)} loops (${size} KB in the browser)`);
  await ctx.close();
}
check(!errors.length, `no errors ${errors[0] ?? ""}`);
await browser.close();
console.log(bad ? `${bad} FAILED` : "all well");
process.exit(bad ? 1 : 0);
