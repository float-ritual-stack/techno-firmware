// SPDX-License-Identifier: MPL-2.0
// GENERATIVE's six tiles under real touches: off and back soon, how loud a place is, the name that is a door, and a hand over a catch.
//   node pocket/tests/tiles.mjs URL [shots folder]      (a minute and a half)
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
const ABOUT = 87, EACH = 58, S = () => page.evaluate(() => seen.st), L = (s, l, k) => s[ABOUT + EACH * l + k], trims = async () => { const s = await S(); return [0, 1, 2, 3, 4, 5].map((l) => L(s, l, 57)).join(); };
const send = (...m) => page.evaluate((m) => port.postMessage(m), m), cell = (l) => `#cells .cell:nth-child(${l + 1})`, says = (l) => text(`${cell(l)} .cap`), mode = async () => (await page.locator("#modes button[aria-pressed=true]").textContent()).trim();
const touch = (type, pts) => cdp.send("Input.dispatchTouchEvent", { type, touchPoints: pts.map((p, id) => ({ id, ...p })) });
const at = async (q, x = .5, y = .5) => { const b = await page.locator(q).boundingBox(); return { x: b.x + x * b.width, y: b.y + y * b.height }; };
const swipe = async (q, dy, dx = 0, from = [.5, .5], hold = 0, n = 12) => { const p = await at(q, ...from); await touch("touchStart", [p]); for (let k = 1; k <= n; k++) { await touch("touchMove", [{ x: p.x + dx * k / n, y: p.y + dy * k / n }]); await wait(16); } if (hold) { await wait(hold); await shot("swipe"); } await touch("touchEnd", []); await wait(250); };

await go();
await send(["ph_do", 1, 7, 0]); await wait(300);            // (nothing comes by itself, or what is out might come back in the middle of it)
{ // off, and off for now, say which
  await page.tap(cell(1)); await wait(300); const now = await says(1); await shot("back-soon"); await page.tap(cell(1)); await wait(300); const good = await says(1), s = await S(); await shot("off"); await page.tap(cell(1)); await wait(400);
  check(now === "Back soon" && good === "Off" && s[4] === 2 && !/Off|Back/.test(await says(1)), `a tap: "${now}"; again: "${good}"; again: "${await says(1)}"`);
  await touch("touchStart", [await at(cell(2))]); await wait(600); await touch("touchEnd", []); await wait(200); const other = await says(1); await page.tap("#solo"); await wait(300); check(other === "Not in the solo" && !(await S())[5], `beside a solo: "${other}"`);
}
{ // up and down is how loud
  const s = await S(); await swipe(cell(2), -90, 6, [.5, .6], shots ? 60 : 0); const up = await trims(); await swipe(cell(2), 52); const down = await trims(), t = await S(); await shot("quieter");
  check(up === "0,0,3,0,0,0" && down !== up && t[4] === s[4] && t[5] === s[5], `a swipe up, then down: ${up}, then ${down}, and nothing went off or solo`);
  await swipe(cell(2), 200); const low = L(await S(), 2, 57); await swipe(cell(2), -90); const mid = L(await S(), 2, 57); check(low === -12 && mid === 0, `all the way down is ${low}, and on the way up it stops at ${mid}`);
  await swipe(cell(3), -11, 0, [.5, .6], 0, 2); check(await trims() === "0,0,0,0,0,0" && await says(3) === "Back soon", `a tap that slips a little is a tap (${await says(3)})`); await page.tap("#clock"); await wait(300);
  await swipe(cell(3), 3, 70); check(await trims() === "0,0,0,0,0,0", "across does nothing");
  await swipe(cell(4), 60, 0, [.2, .08]); const a = await trims(); check(/^0,0,0,0,-\d+,0$/.test(a) && await mode() === "Generative", `from the name it is the same, and no door opens (${a})`);
  await page.focus(`${cell(5)} .tile`); await page.keyboard.press("ArrowDown"); await page.keyboard.press("ArrowDown"); await wait(300); check((await trims()).endsWith(",-2"), "and by the arrow keys");
  await send(...[0, 1, 2, 3].map((l) => ["ph_do", 29, l, -4])); await wait(300); const was = await trims(), all = () => page.evaluate(() => [...document.querySelectorAll("#cells .big")].map((n) => n.textContent)), names = await all(); await send(["ph_do", 1, 7, 3]); for (let k = 0; k < 6; k++) { await page.tap("#now"); await wait(250); } let l = -1; for (let k = 0; k < 150 && l < 0; k++) { await wait(200); l = (await all()).findIndex((n, k) => n !== names[k]); } check(l >= 0 && await trims() === was, `another sound there (${names[l]} to ${(await all())[l]}): as loud as the place was`); await send(["ph_do", 1, 7, 0]);
}
{ // the name is a door, and there is a way back
  await wait(800); const name = await text(`${cell(3)} .big`), p = await at(`${cell(3)} .door`, .4, .5); await touch("touchStart", [p]); await wait(50); await touch("touchEnd", []); await wait(400); const s = await S(); await shot("door");
  check(await mode() === "Noodle" && s[2] === 3 && await page.isVisible("#home") && (await text("#name .big")).toUpperCase() === name.toUpperCase(), `its name opens it in Noodle: ${name}, ${await text("#name .big")}`);
  await page.tap("#next"); await wait(400); const now = await text("#name .big"); await page.tap("#home"); await wait(500); check(await mode() === "Generative" && (await text(`${cell(3)} .big`)).toUpperCase() === now.toUpperCase(), `another there, and back: ${now} is in Generative`); await shot("back");
  await page.tap("#modes button:nth-child(3)"); await wait(300); check(!await page.isVisible("#home"), "by the tab there is no such button"); await page.tap("#modes button:nth-child(1)"); await wait(900);
  await page.tap("#clock"); await wait(400);
  await page.tap(cell(0)); await wait(120); await touch("touchStart", [await at(`${cell(1)} .door`, .4, .5)]); await wait(40); await touch("touchEnd", []); await wait(300); check(await mode() === "Generative" && /Back soon/.test(await says(1)), `while the tiles are being played a name is a part of its tile (${await mode()}, ${await says(1)})`); await page.tap("#clock"); await wait(400);
}
{ // it is kept; a clean slate has all in the middle; undo brings it back
  await wait(1200); const was = await trims(); await go("#anew"); await wait(600); check(await trims() === was, `after a reload, picked up where it was: ${await trims()}`);
  await page.tap("#fresh"); await wait(1500); const none = await trims(); await page.tap("#undo"); await wait(1500); check(none === "0,0,0,0,0,0" && await trims() === was, `Fresh: ${none}; Undo: ${await trims()}`);
}
{ // over a catch the hand wins, and undo has the catch as it was
  await send(["ph_do", 13, 0, 0], ["ph_do", 1, 7, 0]); await wait(300); await page.waitForFunction(() => seen.lp[45] >= 2, null, { timeout: 40000 }); await page.tap(cell(2)); await wait(1600); await page.tap(cell(2)); await wait(300); if ((await S())[4]) await page.tap(cell(2)); await wait(1500);
  await page.tap("#grab"); await wait(700); const out = () => page.waitForFunction((q) => /has it out/.test(document.querySelector(q).textContent), `${cell(2)} .cap`, { timeout: 40000 }), rests = async (ms) => { let n = 0, was = false; for (let k = 0; k < ms / 50; k++) { const o = /has it out/.test(await says(2)); n += o && !was; was = o; await wait(50); } return n; };
  check((await page.evaluate(() => seen.lp[44])) === 63, "caught"); await out(); await shot("loop-has-it-out"); const steps = await page.evaluate(() => seen.steps);
  await page.tap(cell(2)); await wait(400); const back = await says(2), n = await page.evaluate(() => seen.steps); check(!/has it out|Off/.test(back) && n === steps + 1 && (await text("#undo")).trim() === "UNDO", `the loop has it out, a tap: "${back}", a step more to undo`);
  const sweep = Math.min(16000, 2300 * (await page.evaluate(() => seen.lp[45])) + 1500), gone = await rests(sweep); await page.tap("#undo"); await wait(300); const again = await rests(sweep); check(again > gone, `out ${gone} times in the next round, and ${again} after Undo`);
  const name = await text(`${cell(4)} .big`); await wait(800); await touch("touchStart", [await at(`${cell(4)} .door`, .4, .5)]); await wait(40); await touch("touchEnd", []); await wait(400); await page.tap("#next"); await wait(500); const other = await text("#name .big"); await page.tap("#home"); await wait(400); const there = await text(`${cell(4)} .big`); await shot("in-the-catch"); await wait(sweep / 2); const still = await text(`${cell(4)} .big`);
  await page.tap("#undo"); await wait(500); check(there.toUpperCase() === other.toUpperCase() && still === there && there !== name && await text(`${cell(4)} .big`) === name, `another sound in it, by the door: ${name} to ${there}, still ${still} later; Undo: ${await text(`${cell(4)} .big`)}`);
}
{ // the station's board: a row a sound, its door at the right
  const n = await page.evaluate(() => document.querySelectorAll("#cells .cell").length); await page.evaluate(() => port.postMessage([["ph_do", 13, 0, 0]])); await page.tap("#fold"); await wait(200); for (let k = 0; k < 9 && !await page.locator("#cells.board").count(); k++) { await page.tap("#snext"); await wait(1800); }
  await wait(1500); await shot("board"); await swipe(cell(2), 60, 0, [.4, .5]); const t = L(await S(), 2, 57); await wait(800); await touch("touchStart", [await at(`${cell(2)} .door`)]); await wait(40); await touch("touchEnd", []); await wait(400); check(n === 6 && t < 0 && await mode() === "Noodle" && (await S())[2] === 2, `DEPARTURES: a swipe (${t} dB), and the door`); await shot("board-door"); await page.tap("#home"); await wait(400); check(await mode() === "Generative", "and back"); await shot("board-quieter");
}
{ // Noodle says how loud Generative has a place, and puts it back; a wide window: another mode takes the open loop away, and Rec goes on
  await go(); await send(["ph_do", 29, 3, -12]); await page.locator("#modes button").nth(2).tap(); for (const l of [3, 1, 3]) { await send(["ph_do", 3, l, 0]); await wait(400); const on = await page.locator("#set").isVisible(); check(on === (l === 3), `sound ${l + 1}: ${on ? await text("#set") : "nothing to say"}`); }
  await shot("set"); const x = (await S())[2]; await page.tap("#set"); await wait(500); check(await trims() === "0,0,0,0,0,0" && !await page.locator("#set").isVisible() && (await S())[2] === x, "a tap on it, and it is back"); await shot("set-back");
  await page.setViewportSize({ width: 1440, height: 900 }); await wait(400);
  const open = () => page.locator("#roll").isVisible(), rec = () => page.evaluate(() => seen.lp[7]);
  for (const [by, m] of [["tap", "Performance"], ["key", "Generative"]]) {
    await page.keyboard.press("3"); await wait(400); await page.tap("#which"); await wait(400); if (!await rec()) await page.tap("#lrec"); await wait(3000); const was = await open(), on = await rec(); await shot(`wide-${by}-open`);
    if (by === "tap") await page.locator("#modes button").nth(3).tap(); else await page.keyboard.press("1"); await wait(600); await shot(`wide-${by}`);
    check(was && on && await rec() && !await open() && await mode() === m, `by ${by}, with Rec on: the loop goes, ${m} is there, and Rec is still on`);
  }
}
check(!errors.length, `no errors ${errors.slice(0, 3).join("; ")}`);
await browser.close(); console.log(bad ? `${bad} FAILED` : "all of it"); process.exit(bad ? 1 : 0);
