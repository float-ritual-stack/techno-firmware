// SPDX-License-Identifier: MPL-2.0
// HANDS in a phone-sized browser, with real touches, several at once.   node pocket/tests/hands.mjs URL [shots folder]
import { createRequire } from "node:module";
import { execFileSync, execSync } from "node:child_process";
import { mkdirSync, mkdtempSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
const require = createRequire(import.meta.url);
let pw;
try { pw = require("playwright"); } catch { pw = require(execSync("npm root -g").toString().trim() + "/playwright"); }
const [url, shots] = process.argv.slice(2);
if (shots) mkdirSync(shots, { recursive: true });
let bad = 0;
const check = (ok, t) => { console.log(`${ok ? "ok    " : "FAILED"} ${t}`); bad += !ok; };
const browser = await pw.chromium.launch({ args: ["--autoplay-policy=no-user-gesture-required"] });
const ctx = await browser.newContext({ ...pw.devices["iPhone 13"], defaultBrowserType: undefined }), page = await ctx.newPage(), cdp = await ctx.newCDPSession(page);
page.setDefaultTimeout(4000);
const errors = [];
page.on("pageerror", (e) => errors.push(e.stack));
page.on("console", (m) => m.type() === "error" && errors.push(m.text()));
page.on("response", (r) => r.status() >= 400 && !r.url().endsWith("favicon.ico") && errors.push(`${r.status()} ${r.url()}`));
await page.addInitScript(() => {
  const N = AudioWorkletNode;
  window.AudioWorkletNode = class extends N { constructor(c, ...a) { super(c, ...a); window.port = this.port; window.seen = { rows: [], keeps: 0 };
    this.port.addEventListener("message", ({ data: d }) => { if (d.st) { seen.st = Array.from(d.st); seen.past = [...(seen.past ?? []).slice(-60), [d.q, seen.st]]; } if (d.signs) seen.signs = d.signs; if (d.rows) seen.rows = d.rows.map((r) => ({ ...r, line: r.line && Array.from(r.line) })); if (d.store) seen.keeps++; });
    const an = new AnalyserNode(c, { fftSize: 32768 }); this.connect(an); window.level = () => { const b = new Float32Array(32768); an.getFloatTimeDomainData(b); return [Math.sqrt(b.reduce((s, x) => s + x * x, 0) / b.length), b.reduce((s, x) => Math.max(s, Math.abs(x)), 0)]; }; } };
});
const wait = (ms) => page.waitForTimeout(ms), shot = (n) => shots && page.screenshot({ path: `${shots}/${n}.png` });
const go = async () => { await page.tap("#start"); await page.waitForFunction(() => window.seen?.st && document.getElementById("start").hidden, null, { timeout: 15000 }); await wait(400); };
const S = () => page.evaluate(() => seen.st), R = () => page.evaluate(() => seen.rows), loop = (s, k, i = s[5]) => s[50 + 18 * i + k];
const until = async (f, ms = 12000) => { const t = Date.now(); while (Date.now() - t < ms) { const s = await S(); if (f(s)) return s; await wait(40); } return null; };
const touch = (type, pts) => cdp.send("Input.dispatchTouchEvent", { type, touchPoints: pts.map((p, id) => ({ x: p.x, y: p.y, id: p.id ?? id })) });
const at = async (q, x = .5, y = .5, id = 0) => { const b = await page.locator(q).first().boundingBox(); return { x: b.x + x * b.width, y: b.y + y * b.height, id }; };
const drag = async (q, a, b, ms = 400, n = 12) => { const p = await at(q, ...a), z = await at(q, ...b); await touch("touchStart", [p]); for (let k = 1; k <= n; k++) { await touch("touchMove", [{ x: p.x + (z.x - p.x) * k / n, y: p.y + (z.y - p.y) * k / n }]); await wait(ms / n); } await touch("touchEnd", []); };
const hold = async (q, ms) => { await touch("touchStart", [await at(q)]); await wait(ms); await touch("touchEnd", []); };
const about = async (k, words) => { await page.tap(`#about button:nth-child(${k})`); await page.tap(`#pick .key:text-is("${words}")`); await wait(120); await page.tap(`#about button:nth-child(${k})`); };
const has = (r, lane, f) => r.find((q) => q.lane === lane && (f === undefined || q.f === f)), moves = (r) => r?.line?.filter((v) => Math.abs(v) > 2).length ?? 0;
await page.goto(url);
await page.waitForFunction(() => document.querySelector("#keys button"));
check(await page.isHidden("#anew"), "nothing kept: no button to start clean");
await go();
let s = await S(), r;
check(s[5] === 0 && !loop(s, 6), "loop 1 is open and empty");
await shot("1-play");

// record: one bar, a pad, a key and a sound's dial, layer over layer
await about(1, "1"); s = await S(); check(loop(s, 1) === 1, "its length by a tap: 1 bar");
{ // a new loop stands at its start, and Rec has it begin there, on the bar
  const q = []; for (let k = 0; k < 8; k++) { q.push(loop(await S(), 10)); await wait(90); } check(q.every((v) => v === 0), "empty: it stands at its start");
  await until((v) => v[1] % 16 > 3 && v[1] % 16 < 8); await page.tap("#rec"); await wait(60); const a = await S(), words = await page.textContent("#rec"); await shot("1-waits"); check(a[7] > 1 && loop(a, 10) === 0 && /● in [1-4]/.test(words), `Rec on it: ${words}`);
  const cut = await page.evaluate(() => { const b = document.querySelector("#rec"); return b.scrollWidth > b.clientWidth + 1; }), b = await until((v) => v[7] === 1); check(!cut && b && b[1] % 16 < 2 && loop(b, 10) < .13 && /Rec/.test(await page.textContent("#rec")), `it begins on the bar, at its start (step ${b?.[1] % 16}, ${loop(b, 10).toFixed(2)} round)`); }
await drag("#pads .pad:nth-child(1)", [.2, .8], [.9, .1], 1100); await wait(500);
r = await R(); check(moves(has(r, 6, 0)) > 5 && moves(has(r, 6, 1)) > 5, `a finger in a pad is two layers (${r.length} rows)`);
const first = has(r, 6, 0).line;
await until((q) => loop(q, 10) > .1 && loop(q, 10) < .3); await hold("#keys button:nth-child(1)", 450); await wait(400);
r = await R(); check(has(r, 7, 0)?.taps.length === 1, "a held key is a press in a row of its own");
{ // a sound's dials: each handle where its number is (2026-12-30 to 31 the page read them from the wrong places), and what a gray one waits for, said before a hand is there
  const dials = () => page.evaluate(() => [...document.querySelectorAll("#dials .dial")].map((d) => ({ n: d.querySelector("span").textContent, t: d.querySelector("b").textContent, at: parseFloat(d.style.getPropertyValue("--at")), v: +d.ariaValueNow, lo: +d.ariaValueMin, hi: +d.ariaValueMax, waits: d.classList.contains("waits") }))), all = [], whys = [];
  await page.tap("#lanes button:nth-child(2)");
  for (const k of [1, 2, 3]) { await page.tap(`#secs button:nth-child(${k})`); await wait(900); all.push(...await dials()); whys.push(await page.evaluate(() => document.getElementById("dials").dataset.why ?? "")); await shot(`1-dials-${k}`); }
  const wrong = all.filter((d) => !(d.hi > d.lo && d.v >= d.lo && d.v <= d.hi) || /^\d+%$/.test(d.t) && (parseFloat(d.t) !== d.v || d.lo === 0 && d.hi === 100 && Math.abs(d.at - d.v) > 1));
  check(all.length === 20 && !wrong.length, `every handle stands at its number (${wrong.map((d) => `${d.n} ${d.t} at ${d.at}`).join(", ") || all.slice(8, 13).map((d) => `${d.n} ${d.t} at ${d.at}`).join(", ")})`);
  check(whys[1] === "Turn down Sustain to hear Hold and Decay" && whys[2] === "Turn up Depth to hear Rate, Shape and Moves", `gray dials say why ("${whys[1]}", "${whys[2]}")`);
  await page.tap("#secs button:nth-child(1)");
}
await page.tap("#lanes button:nth-child(5)"); await wait(200); await drag("#dials .dial:nth-child(2)", [.5, .5], [.95, .5], 700); await wait(400);
r = await R(); check(has(r, 3) && JSON.stringify(has(r, 6, 0).line) === JSON.stringify(first), "a sound's dial is another layer, and the first is as it was");
await shot("2-recorded"); await page.tap("#rec"); await wait(100);
{ const a = []; for (let k = 0; k < 24; k++) { a.push((await S())[25]); await wait(90); } check(Math.max(...a) - Math.min(...a) > 12, `let go, and the loop moves the big dial (${Math.round(Math.min(...a))} to ${Math.round(Math.max(...a))})`); }
check(await until((q) => q[14] & 1 && !(q[15] & 1), 4000), "and holds the key by itself");

// a hand wins, and only what is touched is replaced
await page.tap("#rec"); await page.tap("#lanes button:nth-child(1)"); await wait(150);
{ await touch("touchStart", [await at("#pads .pad:nth-child(1)", .1, .5)]); await wait(700); const v = (await S())[25]; await touch("touchEnd", []); check(v < 25, `a hand on it wins (${Math.round(v)})`); await wait(400); }
r = await R(); check(JSON.stringify(has(r, 6, 0).line) !== JSON.stringify(first) && has(r, 7, 0).taps.length === 1, "what it played over is replaced, the rest stays");
await page.tap("#rec"); await page.tap("#undo"); await wait(500);
r = await R(); check(JSON.stringify(has(r, 6, 0).line) === JSON.stringify(first), "undo: as it was before that hand");

// the open loop
await page.tap("#open"); await wait(500); await shot("3-open");
const n0 = (await R()).length; check(await page.locator(".ribbon").count() === n0 && await page.isHidden("#play"), `opened: a row for each (${n0})`);
{ const b = await page.locator(".ribbon canvas").nth(1).boundingBox(), y = b.y + 20; await touch("touchStart", [{ x: b.x + 200, y }]); for (let k = 1; k < 9; k++) { await touch("touchMove", [{ x: b.x + 200 - 20 * k, y }]); await wait(20); } await touch("touchEnd", []); await wait(500); }
check((await R()).length === n0 - 1 && await page.locator(".ribbon").count() === n0 - 1, "a swipe to the left: gone");
await page.tap("#undo"); await wait(500); check(await page.locator(".ribbon").count() === n0, "and undo brings it back");
await page.locator(".ribbon .x").nth(2).tap(); await wait(400); check((await R()).length === n0 - 1, "the cross does it too"); await page.tap("#undo"); await wait(400);
{ const id = await page.locator(".ribbon").nth(1).getAttribute("data-id"), q = `.ribbon[data-id="${id}"]`, me = async () => (await R()).find((x) => x.id === +id);
  await page.tap(`${q} .who`); await wait(300); check(await page.isVisible(`${q} .edit`), "a tap on a row: large"); await shot("4-row");
  await drag(`${q} canvas`, [.1, .9], [.9, .9]); await wait(400); let l = (await me()).line; check(l[16] < -90, `a finger draws in it (${l[16]})`);
  await page.tap(`${q} .edit .key:text-is("Wipe")`); await drag(`${q} canvas`, [.4, .5], [.7, .5]); await wait(400); l = (await me()).line; check(l[16] === 0 && l[5] < -90, `and wipes a part (${l})`); await page.tap(`${q} .edit .key:text-is("Wipe")`);
  await drag(`${q} .dial:nth-child(1)`, [.5, .5], [.3, .5]); await wait(400); check((await me()).amount < 70, `its amount (${(await me()).amount}%)`);
  await drag(`${q} .dial:nth-child(2)`, [.5, .5], [.7, .5]); await wait(400); check((await me()).shift > 0, "later");
  await drag(`${q} .dial:nth-child(3)`, [.2, .5], [.7, .5]); await wait(400); check((await me()).smooth > 0, "smoother");
  await page.tap(`${q} .edit .key:text-is("Lock")`); await wait(300); check((await me()).lock === 1, "locked against Mutate");
  await page.tap(`${q} .edit .key:text-is("Off")`); await wait(300); check((await me()).rest === 1, "off for now"); await page.tap(`${q} .edit .key:text-is("Off")`);
  await page.tap(`${q} .edit .key:text-is("Lift")`); await wait(400); s = await S(); const up = [...Array(16).keys()].find((i) => loop(s, 0, i) === 2); check(up > 0 && loop(s, 6, up) === 1, `lifted into a loop of its own that comes once (${up + 1})`);
  check(!(await me()), "and it is gone from this one");
  await page.tap(`#slots button:nth-child(${up + 1})`); check(await until((q) => loop(q, 7, up)), "its number: it comes on a bar"); check(await until((q) => !loop(q, 7, up)), "and leaves by itself"); await page.tap("#slots button:nth-child(1)"); await wait(300); }
{ const id = (await R()).find((q) => q.lane === 7).id, q = `.ribbon[data-id="${id}"]`, me = async () => (await R()).find((x) => x.id === id); await page.tap(`${q} .who`); await wait(300); const k = (await me()).taps.length;
  await drag(`${q} canvas`, [.8, .5], [.95, .5]); await wait(400); check((await me()).taps.length === k + 1, "a press drawn into the keys' row"); await shot("5-keys");
  await touch("touchStart", [await at(`${q} canvas`, .87)]); await touch("touchEnd", []); await wait(400); check((await me()).taps.length === k, "and a tap on it takes it out"); await page.tap(`${q} .who`); }

// find
await page.tap("#find"); await wait(200); check(await page.isVisible("#play"), "find goes to the dials"); await page.tap("#keys button:nth-child(2)"); await wait(400);
check(await page.isVisible("#roll") && await page.locator(".ribbon.wide").count() === 1 && !((await S())[15]), "touch a key: its row, and the key isn't played"); await page.tap("#open");

// speed, mutate, keep, catch last
await about(2, "1/4"); s = await S(); check(loop(s, 11) === 128, "at a quarter: 1 bar takes 4"); await shot("6-slow"); await about(2, "2x");
await page.tap("#about button:nth-child(6)"); await drag("#pick .dial", [.02, .5], [.6, .5]); await wait(300); s = await S(); check(loop(s, 3) > 40, `mutate (${loop(s, 3)}%)`); await shot("7-mutate");
{ const a = JSON.stringify((await R()).map((q) => q.line)); await wait(2500); check(JSON.stringify((await R()).map((q) => q.line)) === a, "what you made doesn't move with it"); await page.tap('#pick .key:text-is("Keep it")'); await wait(600); check(JSON.stringify((await R()).map((q) => q.line)) !== a, "keep: now it has"); await page.tap("#undo"); await wait(500); check(JSON.stringify((await R()).map((q) => q.line)) === a, "undo: not after all"); }
await page.tap("#about button:nth-child(6)");
{ const n = (q) => [...Array(16).keys()].filter((i) => loop(q, 6, i)).length, was = n(await S()); await page.tap("#last"); await wait(500); check(n(await S()) === was + 1, "catch last: another loop"); }

// a nudge: steps skipped, how much of it, how often; and the dots put for the whole loop, or home
{ await page.tap("#open"); await wait(300); await page.tap(".steps .cells button:nth-child(3)"); await drag(".steps .cells", [.55, .5], [.72, .5], 300); await wait(300); let h = await page.evaluate(() => [...document.querySelectorAll(".steps .cells button")].map((b) => +b.classList.contains("out"))); check(h.length === 16 && h[2] && h[8] && h[11] && !h[0] && !h[13], `steps skipped by a tap and a sweep (${h.join("")})`); await shot("nudge-steps");
  await page.tap(".steps .x"); await wait(200); h = await page.locator(".steps .cells .out").count(); await page.tap("#undo"); await wait(400); const back = await page.locator(".steps .cells .out").count(); check(!h && back > 3, `the cross: all play; Undo: ${back} skipped again`); await page.tap(".steps .x");
  const most = async (n = 30) => { let a = 1e9, b = -1e9; for (let k = 0; k < n; k++) { const v = (await S())[26]; a = Math.min(a, v); b = Math.max(b, v); await wait(60); } return b - a; }, full = await most();
  await page.tap("#about button:nth-child(3)"); await drag("#pick .dial:nth-child(1)", [.98, .5], [.25, .5]); await wait(500); const q = await S(), some = await most(); check(loop(q, 14) > 10 && loop(q, 14) < 40 && some < full * .6, `Amount ${loop(q, 14)}%: it moves the dial by ${some.toFixed(1)}, not ${full.toFixed(1)}`);
  await drag("#pick .dial:nth-child(2)", [.98, .5], [.5, .5]); await wait(300); await page.tap('#pick .key:text-is("Each beat")'); await wait(300); const z = await S(); check(loop(z, 15) > 35 && loop(z, 15) < 65 && loop(z, 16) === 1, `Chance ${loop(z, 15)}%, each beat`); check((await page.locator("#about button:nth-child(3)").innerText()).includes(`${loop(z, 14)}%, ${loop(z, 15)}%`), "and its button says so"); await shot("nudge-much");
  await page.tap("#undo"); await page.tap("#undo"); await page.tap("#undo"); await wait(400); check(loop(await S(), 14) === 100 && loop(await S(), 15) === 100, "Undo: all of it, always"); await page.tap("#about button:nth-child(3)"); await page.tap("#open"); await wait(300);
  await page.evaluate(() => port.postMessage([["pg_set", 1, 0]])); await page.tap(".spots button:nth-child(2)"); await wait(2500); const still = await most(); check(still < 1, `Whole loop: it stays for all of it (${still.toFixed(2)})`);
  await page.tap(".spots button:nth-child(3)"); await wait(1200); const h2 = await S(), rows = await R(); check([0, 1, 2, 3].every((k) => Math.abs(h2[25 + k] - h2[40 + k]) < 1 && h2[21 + k] === h2[40 + k]) && !has(rows, 6), `Reset both: ${[0, 1, 2, 3].map((k) => Math.round(h2[25 + k]))}, the preset's`); await shot("nudge-home");
  await page.tap("#undo"); await wait(500); check(has(await R(), 6), "Undo brings the loop's part back"); await page.tap("#undo"); await wait(400); }

// hands caught without recording; under the rest
await page.tap("#slots button:nth-child(8)"); await until((q) => q[4] === 7, 5000); s = await S(); check(s[4] === 7, "an empty one takes its turn");
await page.tap("#lanes button:nth-child(3)"); await wait(150); await drag("#dials .dial:nth-child(3)", [.2, .5], [.8, .5], 900); await wait(200); 
{ const text = (q) => page.evaluate((x) => document.querySelector(x).innerText.replace(/\s+/g, " "), q), i = (await S())[5], was = loop(await S(), 1);
  await page.tap("#more"); await wait(150); check(await text("#grab") === "Catch the last 8 bars" && loop(await S(), 1) === was, `+ is Catch's own (${await text("#grab")}), the open loop stays ${was}`);
  for (let k = 0; k < 3; k++) await page.tap("#more"); await wait(150); check(await text("#grab") === "Catch the last 16 bars", "and stops at 16"); await page.tap("#less"); await page.tap("#less"); await wait(150);
  await page.tap("#slots button:nth-child(8)"); await wait(200); const e = !loop(await S(), 6); await about(1, "16"); await wait(150);
  check(e && loop(await S(), 1) === 16 && await text("#slots button:nth-child(8)") === "8 16 bars" && await text("#about button:nth-child(1)") === "Loop 8 16 bars", `an empty loop's length by taps, and it says whose (${await text("#about button:nth-child(1)")}, ${await text("#slots button:nth-child(8)")})`);
  const out = await page.evaluate(() => [...document.querySelectorAll("#play .key, #slots button, #about .key, #go .key")].filter((b) => b.scrollWidth > b.clientWidth || [...b.children].some((c) => c.scrollWidth > b.clientWidth)).map((b) => b.innerText)); check(!out.length, `every word fits its button ${out}`); await shot("bars");
  await about(1, "4"); await page.tap(`#slots button:nth-child(${i + 1})`); await wait(200); }
await page.tap("#grab"); await wait(600); s = await S(); r = await R(); check(has(r, 1) && loop(s, 6) && loop(s, 1) === 4, `catch hands (loop ${s[5] + 1}, ${r.length} rows)`);
await about(4, "Under"); s = await S(); check(loop(s, 0) === 1, "under the rest"); await page.tap("#slots button:nth-child(1)"); await until((q) => q[4] === 0, 5000);
s = await S(); check(s[4] === 0 && [...Array(16).keys()].filter((i) => loop(s, 9, i) && loop(s, 6, i)).length === 2, "two go round at once"); await shot("8-two");
await about(5, "In order"); s = await S(); check(s[9] === 1, "in order"); check(await until((q) => q[4] !== 0, 12000), "and the next one comes by itself"); await about(5, "Stay");

// erase, held with another finger
await page.tap("#slots button:nth-child(1)"); await until((q) => q[4] === 0, 5000); await page.tap("#lanes button:nth-child(1)"); await wait(200);
{ const was = moves(has(await R(), 6, 1)), e = await at("#erase", .5, .5, 0), p = await at("#pads .pad:nth-child(1)", .5, .5, 1); await touch("touchStart", [e]); await wait(100); await touch("touchStart", [e, p]); await wait(100); await touch("touchMove", [e, { ...p, x: p.x + 6 }]); await wait(3000); await touch("touchEnd", []); await wait(400); const is = moves(has(await R(), 6, 1)); check(is < was / 3 && !(await S())[8], `erase held with a dial: wiped as it goes by (${was} to ${is} points)`); }

// scenes have loops of their own; it is all there after the page is closed
s = await S(); const loops1 = [...Array(16).keys()].map((i) => loop(s, 6, i)).join();
await page.tap("#scene"); await wait(200); await shot("9-scenes"); await page.locator(".takes").nth(2).locator("button").nth(0).tap(); await until((q) => q[2] === 8, 5000); await wait(500); s = await S();
check(s[2] === 8 && [...Array(16).keys()].every((i) => !loop(s, 6, i)), "another scene: its own loops, none yet");
await page.tap("#rec"); await until((q) => q[7] === 1); await drag("#pads .pad:nth-child(2)", [.2, .2], [.8, .8]); await page.tap("#rec"); await wait(1500);
await page.reload(); await page.waitForFunction(() => document.querySelector("#keys button")); check(await page.isVisible("#anew"), "opened again: a clean start is offered"); await go(); s = await S(); check(s[2] === 8 && loop(s, 6) === 2, "it goes on in that scene, with its loop");
await page.tap("#scene"); await page.locator(".takes").nth(0).locator("button").nth(1).tap(); await until((q) => q[2] === 1, 5000); await wait(500); s = await S(); check([...Array(16).keys()].map((i) => loop(s, 6, i)).join() === loops1, "and the first scene's are there too");
{ const l = await page.evaluate(() => level()); check(l[0] > .01 && l[1] < 1, `it sounds (rms ${l[0].toFixed(3)}, peak ${l[1].toFixed(2)})`); }
{ await page.tap("#stop"); await wait(3500); const l = await page.evaluate(() => level()); s = await S(); check(s[0] === 1 && l[0] < .05, `stop (${s[0]}, ${l[0].toFixed(3)})`); await page.tap("#stop"); }
{ const over = await page.evaluate(() => [...document.querySelectorAll("button")].filter((b) => b.offsetParent && b.scrollWidth > b.clientWidth + 1).map((b) => b.textContent)); check(!over.length, `no word is cut off ${over}`); }
{ // the session, played again by tools/session.mjs to the same numbers
  await page.evaluate(() => { navigator.canShare = () => true; navigator.share = async ({ files }) => { window.shared = [files[0].name, await files[0].text()]; }; });
  await page.tap("#scene"); await wait(200); const b = page.locator('#sheet button:text-is("Share this session")'); await b.scrollIntoViewIfNeeded(); await wait(200); const [q, had] = await page.evaluate(() => seen.past.at(-2)); await b.tap(); await wait(300); await page.tap("#sheet header button");
  const [name, t] = await page.evaluate(() => window.shared), file = join(mkdtempSync(join(tmpdir(), "hands-")), name); writeFileSync(file, t); if (shots) writeFileSync(`${shots}/session.txt`, t);
  const got = JSON.parse(execFileSync("node", ["tools/session.mjs", file, "--site", process.env.SITE ?? "build/pocket/site", "--state", String(q)], { maxBuffer: 1 << 28 })), off = had.filter((v, k) => Math.abs(v - got[k]) > 1e-6 * Math.max(1, Math.abs(v))).length;
  check(/^hands-session-/.test(name) && !off && had.length === got.length, `the session, ${Math.round(t.length / 1024)} KB, plays again the same: ${off} of ${had.length} numbers differ after ${q} blocks`); }
await page.reload(); await page.waitForFunction(() => !document.querySelector("#anew").hidden); await page.tap("#anew"); await page.waitForFunction(() => document.getElementById("start").hidden); await wait(400); s = await S(); check(s[2] === 0 && !loop(s, 6), "start clean: empty");
{ // presets while it records: each holds from where it was picked to the next
  const M = () => page.evaluate(() => seen.signs ?? []), name = () => page.textContent("#flip b");
  await about(1, "2"); await page.tap("#lanes button:nth-child(5)"); await wait(150); const was = await name(); await page.tap("#rec"); await until((q) => q[7] === 1); await until((q) => loop(q, 10) > .1 && loop(q, 10) < .2); await page.tap("#pnext"); await wait(300); const one = await name();
  await until((q) => loop(q, 10) > .55 && loop(q, 10) < .7); await page.tap("#pnext"); await wait(300); const two = await name(); await page.tap("#rec"); await wait(300);
  let m = await M(); check(m.length === 2 && m[0].at < m[1].at && was !== one && one !== two, `two presets, two places (${m.map((q) => `${q.name} at ${q.at}`)})`);
  const heard = []; for (let k = 0; k < 40; k++) { heard.push([loop(await S(), 10), await name()]); await wait(110); }
  const off = heard.filter(([x, n]) => { const p = 64 * x, by = p >= m[1].at || p < m[0].at ? two : one, near = Math.min(...m.map((q) => Math.abs(p - q.at)), 64 - p + 0, p); return near > 6 && n !== by; }); check(!off.length && new Set(heard.map((q) => q[1])).size === 2, `they stick: every round, each in its place, and the last over the end (${off.length} of ${heard.length} wrong; ${[...new Set(heard.map((q) => q[1]))]})`);
  await page.tap("#secs button:nth-child(3)"); await page.tap("#rec"); await page.tap("#pnext"); await wait(300); await page.tap("#rec"); await wait(200); check((await M()).length === 3, "an LFO's too");
  await page.tap("#open"); await wait(400); check((await page.locator(".presets .who div").allTextContents()).join() === "Voice,LFO" && loop(await S(), 13) === 0, "opened: a row for each part, and they cut"); await shot("p1-presets"); await page.tap(".presets .who"); await wait(300); await shot("p2-presets-open");
  await page.tap('.presets .key:text-is("1 bar")'); await wait(300); check(loop(await S(), 13) === 2 && /takes a bar/.test(await page.textContent(".presets .edit")), "or it glides, a bar long"); await page.tap("#undo"); await wait(300); check(loop(await S(), 13) === 0, "undo: a cut");
  await page.tap('.presets .bar .key:text-is("Delete")'); await wait(400); check((await M()).length === 2, "one deleted"); await page.locator(".presets .x").nth(0).tap(); await wait(300); await page.tap(".presets .x"); await wait(400); check((await M()).length === 0 && await page.locator(".presets").count() === 0, "all deleted"); await page.tap("#undo"); await wait(300); await page.tap("#undo"); await wait(400); check((await M()).length === 2, "undo, twice: back"); 
  await page.tap("#about button:nth-child(2)"); await page.tap('#pick .key:text-is("1/4")'); await page.tap('#pick .key:text-is("All")'); await wait(300); s = await S(); check([...Array(16).keys()].every((i) => loop(s, 2, i) === 0), "all eight at 1/4 at once"); await page.tap('#pick .key:text-is("2x")'); await wait(300); await shot("p3-speeds"); s = await S(); check([...Array(16).keys()].every((i) => loop(s, 2, i) === 3), "and on to 2x together");
  await page.tap("#undo"); await wait(300); s = await S(); check([...Array(16).keys()].every((i) => loop(s, 2, i) === 0), "one undo for all of them"); await page.tap("#open"); await shot("p4-play"); }
check(!errors.length, `no errors ${errors.slice(0, 4).join("\n")}`);
await browser.close();
console.log(bad ? `${bad} FAILED` : "all well");
process.exit(bad ? 1 : 0);
