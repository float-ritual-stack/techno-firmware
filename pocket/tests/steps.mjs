// SPDX-License-Identifier: MPL-2.0
// TENEMENT's Pattern tab, its four rows (Steps, Hit, Pitch, Slide) in a phone-sized browser, with real touches.   node pocket/tests/steps.mjs URL [shots folder]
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
page.setDefaultTimeout(8000);
page.on("pageerror", (e) => errors.push(e.message)); page.on("console", (m) => m.type() === "error" && !/favicon|404/.test(m.text()) && errors.push(m.text()));
await page.addInitScript(() => {
  const N = AudioWorkletNode; window.keeps = 0;
  window.AudioWorkletNode = class extends N { constructor(c, ...a) { super(c, ...a); window.port = this.port; this.port.addEventListener("message", ({ data: d }) => { if (d.st) window.st_ = Array.from(d.st); if (d.grid) window.grid_ = Array.from(d.grid); if (d.lp) window.lp_ = Array.from(d.lp); if (d.store) window.keeps++; }); } };
});
const wait = (ms) => page.waitForTimeout(ms), shot = (n) => shots && page.screenshot({ path: `${shots}/${n}.png` }), text = (q) => page.textContent(q);
const go = async () => { await page.goto(url); await page.waitForFunction(() => document.querySelector("#title")?.textContent); await page.tap("#start"); await page.waitForFunction(() => window.grid_ && document.getElementById("start").hidden); await wait(400); await page.tap("#modes button:nth-child(3)"); await wait(250); await page.tap("#secs button:nth-child(4)"); await wait(250); };
const G = () => page.evaluate(() => { const g = window.grid_, col = (r) => Array.from({ length: 32 }, (_, k) => g[4 + 4 * k + r]); return { can: g[0], pitchN: g[1], hitN: g[2], written: col(0), hit: col(1), pitch: col(2), slide: col(3) }; }), S = () => page.evaluate(() => window.st_);
const send = (...m) => page.evaluate((m) => window.port.postMessage([m]), m);
const touch = (type, pts) => cdp.send("Input.dispatchTouchEvent", { type, touchPoints: pts });
/* along the row: [step, how high of 1], a finger from each to the next */
const draw = async (...pts) => { const P = await page.evaluate((pts) => pts.map(([k, y]) => { const b = document.querySelectorAll("#grid button")[k].getBoundingClientRect(); return { x: b.x + b.width / 2, y: b.bottom - y * b.height }; }), pts); await touch("touchStart", [P[0]]); for (const p of P.slice(1)) await touch("touchMove", [p]); await touch("touchEnd", []); await wait(200); };
const row = async (k) => { await page.tap(`#drawn button:nth-child(${k + 1})`); await wait(200); }, lane = async (k) => { await page.tap(`#lanes button:nth-child(${k + 1})`); await wait(300); };
const same = (a, b) => a.join() === b.join(), none = (a) => a.every((v) => !v);

await go(); await lane(3);
const first = await G(), bits = (await S())[14];
check(none(first.hit) && none(first.pitch) && none(first.slide) && !first.pitchN && !first.hitN, "nothing is drawn to begin with");
check(await page.locator("#grid.tall").count() === 0 && await page.locator("#panel .dial").count() === 4 && await page.locator("#drawn .drawn").count() === 0, "it opens on the plain steps, with their four dials");
await shot("steps"); await row(1);
const shown = await page.evaluate(() => [...document.querySelectorAll("#grid button")].map((b) => +b.ariaValueNow));
check(same(shown, first.written) && shown.some((v) => v), `Hit starts out as the preset has it written (${shown.slice(0, 16)})`); await shot("hit-as-written");
await draw([0, .95], [10, .1]); const hit = await G();
check(hit.hit.slice(0, 11).every((v, k, a) => v > 0 && (!k || v < a[k - 1])) && none(hit.hit.slice(11)), `one quick finger from the first step to the eleventh leaves none out (${hit.hit.slice(0, 11)})`);
check((await S())[14] === bits && same(hit.pitch, first.pitch), "and moves nothing else: the steps are as they were"); check(/Step 11 hits at/.test(await page.getAttribute("#panel .dials", "data-tip")), "it says which step, and what"); await shot("hit");
await page.tap("#undo"); await wait(300); check(none((await G()).hit), "one Undo has the whole stroke back"); await page.tap("#undo"); await wait(300); check(same((await G()).hit, hit.hit), "and once more puts it back");
await row(2); await draw([0, .02], [10, .98]); const high = await G(); check(high.pitch[0] === -12 && high.pitch[10] === 12 && high.pitch[5] === 0 && same(high.hit, hit.hit), `Pitch: from an octave down to an octave up (${high.pitch.slice(0, 11)})`);
{ const b = await page.locator("#panel .dial").boundingBox(), y = b.y + b.height / 2, long = (await S())[17], each = b.width / 31; await touch("touchStart", [{ x: b.x + 60, y }]); for (let k = 1; k <= 6; k++) await touch("touchMove", [{ x: b.x + 60 - k * each, y }]); await touch("touchEnd", []); await wait(300);
  const g = await G(); check(g.pitchN === long - 6 && !g.hitN && (await S())[17] === long, `the row of pitches gets a length of its own (${g.pitchN}); the pattern's stays (${long}), and the hits'`);
  const seen = await page.evaluate(() => new Promise((ok) => { const s = new Set(), end = performance.now() + 2500, look = () => { const g = [...document.querySelectorAll("#grid button")], n = g.findIndex((b) => b.classList.contains("now")); if (n >= 0) s.add(n); performance.now() < end ? requestAnimationFrame(look) : ok([...s].sort((a, b) => a - b)); }; look(); }));
  check(Math.max(...seen) === g.pitchN - 1 && seen.length >= g.pitchN - 1, `and a mark of its own that goes round it (${seen})`); await shot("pitch"); }
await row(3); await draw([3, .5], [5, .5]); const slid = await G(); check(slid.slide[3] && slid.slide[4] && slid.slide[5] && slid.slide.filter((v) => v).length === 3, "Slide: a finger across lights them, like steps"); await shot("slide");
check(await page.locator("#drawn .drawn").count() === 3, "each row that has something in it is marked"); await row(0); check(await page.locator("#panel .dial").count() === 4 && (await S())[14] === bits, "Steps are still the plain steps");
// a voice with no pitch
await lane(1); const low = await G(); check(low.can === 0 ? !await page.isVisible("#drawn button:nth-child(3)") && !await page.isVisible("#drawn button:nth-child(4)") && await page.isVisible("#drawn button:nth-child(2)") : true, `a rumble has no Pitch and no Slide to draw (${low.can})`);
await lane(3); await row(2); await lane(1); check(low.can !== 0 || await page.locator("#grid.pitch").count() === 0, "going there from Pitch shows its steps"); await lane(3); check(same((await G()).pitch, high.pitch), "and the first one still has its own");
// kept, then the page closed and opened again
await page.tap("#keepit"); await wait(1600); await go(); await page.tap("#takes button:nth-child(2)"); await wait(2600); await page.tap("#takes button:nth-child(1)"); await wait(2600); await lane(3); const again = await G(); check(["hit", "pitch", "slide"].every((r) => same(again[r], slid[r])) && again.pitchN === slid.pitchN, `kept, closed, opened again and picked, all three rows are there (${[again.pitchN, again.hit.slice(0, 6), again.pitch.slice(0, 6), again.slide.slice(0, 6)].join(" / ")})`);
// two lines
await send("ph_do", 4, 18, 32); await wait(500); await row(1); check(await page.locator("#grid button:visible").count() === 32, "over 16 steps, two lines"); await draw([16, .5], [20, .5]); const two = await G(); check(two.hit[18] > 40 && two.hit[18] < 60 && same(two.hit.slice(0, 11), hit.hit.slice(0, 11)), `the second line is steps 17 on (${two.hit.slice(16, 21)})`); await shot("two");
// keys
await page.focus("#grid button:nth-child(17)"); await page.keyboard.press("ArrowUp"); await wait(200); check((await G()).hit[16] === two.hit[16] + 4, "a keyboard's arrows move a step too");
for (const [k, r] of [[1, "hit"], [2, "pitch"], [3, "slide"]]) { await row(k); await page.tap("#panel .key"); await wait(250); const g = await G(); check(none(g[r]) && await page.isDisabled("#panel .key"), `Clear takes the ${r}s away`); }
check(!(await G()).pitchN, "and the row's own length with them");
// into a loop
await row(1); await page.tap("#loopline .rec"); await page.waitForFunction(() => window.lp_?.[2] === 1 || window.lp_?.[3] === 1, null, { timeout: 3000 }).catch(() => {}); await wait(2600); await draw([0, .3], [3, .3]); check((await G()).hit[1] > 0, "with Rec on it can be drawn too"); await page.tap("#loopline .rec"); await wait(300);
// the smallest phone: nothing over anything else
await page.setViewportSize({ width: 320, height: 568 }); await wait(400); const boxes = await page.evaluate(() => ["#figure", "#secs", "#drawn", "#grid", "#panel .dials", "#scene"].map((q) => { const b = document.querySelector(q).getBoundingClientRect(); return [b.top, b.bottom]; })); check(boxes.every((b, k) => !k || b[0] >= boxes[k - 1][1] - 1) && boxes[0][1] - boxes[0][0] >= 20, `on the smallest phone nothing lies over anything (${boxes.map((b) => b.map(Math.round).join("-")).join(" ")})`); await shot("small");
check(!errors.length, `no errors ${errors.slice(0, 3).join(" | ")}`);
await browser.close(); console.log(bad ? `${bad} FAILED` : "all well"); process.exit(bad ? 1 : 0);
