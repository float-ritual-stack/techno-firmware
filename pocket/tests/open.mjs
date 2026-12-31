// SPDX-License-Identifier: MPL-2.0
// A set made in HANDS, opened in TENEMENT and played on there, with the loops that were there kept.   node pocket/tests/open.mjs SITE_URL [shots folder]
// SITE_URL has hands/ and tenement/ in it, as build/pocket/site has.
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
const ctx = await browser.newContext({ ...pw.devices["iPhone 13"], defaultBrowserType: undefined }), page = await ctx.newPage(), errors = [];
page.on("pageerror", (e) => errors.push(e.message)); page.on("console", (m) => m.type() === "error" && errors.push(m.text()));
await page.addInitScript(() => {
  const N = AudioWorkletNode;
  window.AudioWorkletNode = class extends N { constructor(c, ...a) { super(c, ...a); window.port = this.port; window.seen = {}; this.port.addEventListener("message", ({ data: d }) => { if (d.st) seen.st = Array.from(d.st); if (d.lp) seen.lp = Array.from(d.lp); }); } };
  navigator.canShare = () => true; navigator.share = async ({ files }) => { window.shared = [files[0].name, await files[0].text()]; };
});
const wait = (ms) => page.waitForTimeout(ms), shot = (n) => shots && page.screenshot({ path: `${shots}/${n}.png` });
const up = () => page.waitForFunction(() => window.seen?.st && document.getElementById("start").hidden, null, { timeout: 20000 });
const go = async (q = "#start") => { await page.waitForFunction((n) => !document.querySelector(n).hidden, q); await page.waitForFunction(() => document.querySelector("#title")?.textContent || document.querySelector("#keys button")); await wait(400); await page.tap(q); await up(); await wait(500); };
const send = (...m) => page.evaluate((m) => port.postMessage(m), m), kept = (k) => page.evaluate((k) => JSON.parse(localStorage.getItem(k)), k), T = "tenement-pocket", H = "tenement-hands";
const LP = () => page.evaluate(() => seen.lp ?? seen.st), HEAD = 50, LOOP = 18, rowsIn = (s, i = 0) => s[HEAD + LOOP * i + 6];
/* a loop of a few rows, in the scene that plays */
const loop = async (big, v) => { await send(["mark"], ["pg_set", 2, 1]); await wait(200); await send(["pg_touch", 5, 6, big]); for (let k = 0; k < 8; k++) { await send(["pg_move", 5, v + 3 * k]); await wait(60); } await send(["pg_off", 5]); await wait(200); await send(["pg_set", 2, 0]); };
const sheet = async (t) => { await page.tap("#song"); await wait(300); const b = page.locator(`#sheet button:text-is("${t}")`); await b.scrollIntoViewIfNeeded(); await wait(150); return b; };
const press = async (t) => { await (await sheet(t)).tap(); await wait(1500); };
const file = async (name, text) => { await sheet("Open a file"); await page.setInputFiles("#sheet input[type=file]", { name, mimeType: "text/plain", buffer: Buffer.from(text) }); await wait(1800); };
const close = async () => { if (await page.locator("#sheet header button").isVisible()) await page.tap("#sheet header button"); await wait(200); };
const loops = (o) => JSON.stringify(o);

// their own, in TENEMENT
await page.goto(`${base}tenement/`); await go();
await send(["ph_do", 2, 5, 1]); await wait(1500); await loop(1, 20); await send(["ph_do", 1, 28, 80], ["keep"]); await wait(1500);
const own = await kept(T); check(Object.keys(own.sets).join() === "1" && rowsIn(await LP()) === 1, "a loop of their own, in the second scene");
await sheet("Open a file"); check(await page.locator('#sheet button:text-is("Open what is in HANDS")').count() === 0, "nothing in HANDS: no button for it"); await close();

// a set in HANDS, two scenes of it
await page.goto(`${base}hands/`); await go();
await send(["pg_do", 2, 8, 1]); await wait(1500); await loop(0, 30); await wait(600);
await send(["pg_do", 2, 14, 1]); await wait(1500); await loop(2, 40); await send(["pg_set", 13, 40], ["pg_set", 14, 55], ["pg_do", 23, 1, 0]); await wait(1200);
const made = await kept(H), stood = await LP(); check(made.scene === 3 && ["2", "3"].every((k) => made.sets[k]), `HANDS has loops in two scenes (${Object.keys(made.sets)})`);
await page.tap("#scene"); await wait(200); const link = page.locator('#sheet a:text-is("Play this on in TENEMENT")'); await link.scrollIntoViewIfNeeded(); await wait(200); await shot("1-hands");
await page.locator('#sheet button:text-is("Share this session")').tap(); await wait(400); const [, text] = await page.evaluate(() => window.shared);
await link.tap(); await page.waitForURL(/tenement/); await go(); await wait(1800); await shot("2-opened");
let s = await LP(), k = await kept(T);
check(s[2] === 14 && rowsIn(s) === 1 && s[HEAD + 14] === 40 && s[HEAD + 15] === 55 && s[11] === 0 && s[12] === 1, `opened in TENEMENT from HANDS' link: the take ${s[2]}, its loop, Amount ${s[HEAD + 14]}%, Chance ${s[HEAD + 15]}%, playing`);
check([21, 22, 23, 24].every((q) => Math.abs(s[q] - stood[q]) < 1.01), `the four dials where they stood (${s.slice(21, 25)}; ${stood.slice(21, 25)})`);
check(loops(k.other?.sets) === loops(own.sets) && k.guest === "HANDS", "their own loops wait, to the byte");
const from = () => page.evaluate(() => seen.st[29]);          // what may come by itself in GENERATIVE: its buttons, a bit each
check(await from() === 13, `in GENERATIVE its loops pass by, softer (${await from()})`);
check(loops((await kept(H)).sets) === loops(made.sets) && !/#/.test(page.url()), "and HANDS still has its own");
await page.tap("#undo"); await wait(1500); k = await kept(T); s = await LP();
check(loops(k.sets) === loops(own.sets) && !k.guest && k.other.from === "HANDS", "Undo: their own again, to the byte");
await press("The one you opened"); s = await LP(); check(s[2] === 14 && rowsIn(s) === 1 && s[11] === 0, "and the opened one again, where it was");

// played on, and still there after a reload
await send(["pg_set", 13, 70]); await wait(1200); await send(["ph_do", 2, 9, 1]); await wait(1800); s = await LP(); check(s[2] === 9 && rowsIn(s) === 1, "the other scene has the loop made there");
await send(["ph_do", 2, 14, 1]); await wait(1800); await send(["keep"]); await wait(500);
await page.reload(); await go("#anew"); s = await LP(); k = await kept(T); check(k.guest === "HANDS" && s[HEAD + 14] === 70 && loops(k.other.sets) === loops(own.sets), `after a reload it goes on where it was left (Amount ${s[HEAD + 14]}%), and their own still wait`);
await sheet("Back to your own"); await shot("3-sheet"); await page.locator('#sheet button:text-is("Back to your own")').tap(); await wait(1500); k = await kept(T); await send(["ph_do", 2, 5, 1]); await wait(1600); s = await LP();
check(loops(k.sets) === loops(own.sets) && rowsIn(s) === 1, "back to their own, from the sheet, and the loop plays there");

// as a file: from HANDS, from TENEMENT itself, and some that can't be opened
await file("hands.txt", text); s = await LP(); check(s[2] === 14 && s[HEAD + 14] === 40 && (await kept(T)).guest === "HANDS", "the shared file opens the same");
await press("Back to your own"); const before = loops(await kept(T).then((q) => q.sets));
await file("old.txt", text.replace(/^#ended .*\n/m, "")); const said = await page.textContent("#word"); check(/how its session ended/.test(said) && loops((await kept(T)).sets) === before, `an older file says why not (${said})`); await close();
const broken = text.replace(/^(#ended .{200}).*$/m, "$1"); await file("cut.txt", broken); check(loops((await kept(T)).sets) === before && !(await kept(T)).guest, "half a file: nothing changes"); await close();
{ // the scene that plays is fine and another one isn't
  const line = text.match(/^#ended j(.*)$/m)[1], v = JSON.parse(decodeURIComponent(line)), other = Object.keys(v.sets).find((q) => +q !== v.scene), raw = [...atob(v.sets[other].z)]; raw[0] = String.fromCharCode(raw[0].charCodeAt(0) ^ 85 || 1); v.sets[other].z = btoa(raw.join(""));
  await file("other.txt", text.replace(line, () => encodeURIComponent(JSON.stringify(v)))); check(loops((await kept(T)).sets) === before && !(await kept(T)).guest, `one bad scene that isn't playing: nothing changes (${await page.textContent("#word")})`); await close(); }
{ // a loop's button is no dial and asks for no keep: it is in what is shared all the same
  await send(["pg_set", 13, 35]); await wait(2500); const b = await sheet("Share this session"); await b.tap(); await wait(400); await close(); const [, t] = await page.evaluate(() => window.shared);
  await send(["pg_set", 13, 80]); await wait(2500); await file("late.txt", t); s = await LP(); check(s[HEAD + 14] === 35, `what was just changed in a loop is shared (Amount ${s[HEAD + 14]}%)`); await press("Back to your own"); }
{ // one from TENEMENT: another mode, a sound off, dials turned
  await send(["ph_do", 0, 3, 0]); await wait(300); await send(["ph_do", 28, 3, 2], ["ph_do", 1, 28, 15], ["ph_do", 1, 12, 64], ["ph_do", 1, 7, 6], ["keep"]); await wait(1500);
  const was = await page.evaluate(() => seen.st), b = await sheet("Share this session"); await b.tap(); await wait(400); await close(); const [, t] = await page.evaluate(() => window.shared);
  await send(["ph_do", 0, 1, 0], ["ph_do", 13, 0, 0], ["ph_do", 1, 28, 90], ["ph_do", 1, 12, 5], ["ph_do", 1, 7, 1]); await wait(1200); const there = await page.evaluate(() => seen.st);
  await file("tenement.txt", t); const now = await page.evaluate(() => seen.st); await shot("4-from-tenement");
  check(was[4] !== there[4] && now[4] === was[4] && now[47] === was[47] && was[29] === 6 && there[29] === 1 && now[29] === 6 && [5, 6].includes(now[0]) /* NOODLE */, `one from TENEMENT: another mode, the sound that was off, the mixer's dial, what comes by itself (off ${now[4]}, Jobs ${now[47]}, state ${now[0]})`);
  await page.tap("#undo"); await wait(1500); const back = await page.evaluate(() => seen.st); check(back[47] === 90 && !(await kept(T)).guest, `Undo: back to before it was opened (Jobs ${back[47]})`); }
{ await sheet("Open a file"); const over = await page.evaluate(() => [...document.querySelectorAll("button")].filter((b) => b.offsetParent && b.scrollWidth > b.clientWidth + 1).map((b) => b.textContent)); check(!over.length, `no word is cut off ${over}`); }
check(!errors.length, `no errors ${errors.slice(0, 3)}`);
await browser.close(); process.exit(bad ? 1 : 0);
