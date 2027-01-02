// SPDX-License-Identifier: MPL-2.0
// TENEMENT's phone page in a phone-sized browser, with real touches, several at once.   node pocket/tests/tenement.mjs URL [shots folder]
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
const errors = [];
page.on("pageerror", (e) => errors.push(e.message));
page.on("console", (m) => m.type() === "error" && errors.push(m.text()));
page.on("response", (r) => r.status() >= 400 && !r.url().endsWith("favicon.ico") && errors.push(`${r.status()} ${r.url()}`));
await page.addInitScript(() => {
  const N = AudioWorkletNode;
  window.AudioWorkletNode = class extends N { constructor(c, ...a) { super(c, ...a); window.port = this.port; window.seen = { st: null, keeps: 0 };
    this.port.addEventListener("message", ({ data: d }) => { if (d.st) seen.st = Array.from(d.st); if (d.names) seen.names = d.names; if (d.lp) { seen.lp = Array.from(d.lp); seen.steps = d.steps; } if (d.signs) seen.signs = d.signs; if (d.rows) seen.rows = d.rows.map((r) => ({ ...r, line: r.line && Array.from(r.line) })); if (d.q && d.st) { seen.q = d.q; seen.past = [...(seen.past ?? []).slice(-60), [d.q, Array.from(d.st)]]; } if (d.store) seen.keeps++; });
    const an = new AnalyserNode(c, { fftSize: 32768 }); this.connect(an); window.level = () => { const b = new Float32Array(32768); an.getFloatTimeDomainData(b); return [Math.sqrt(b.reduce((s, x) => s + x * x, 0) / b.length), Math.max(...b.map(Math.abs))]; }; } };
});
const wait = (ms) => page.waitForTimeout(ms), shot = (n) => shots && page.screenshot({ path: `${shots}/${n}.png` });
const go = async () => { await page.tap("#start"); await page.waitForFunction(() => window.seen?.st && document.getElementById("start").hidden, null, { timeout: 15000 }); await wait(500); };
await page.goto(url);
await page.waitForFunction(() => document.querySelector("#title")?.textContent);
const early = await page.evaluate(() => { const b = document.querySelector("#fm").getBoundingClientRect(); return document.elementFromPoint(b.x + b.width / 2, b.y + b.height / 2)?.id; });
await go(); await page.tap("#fold");          // (the scene's drawer, open from here on: drawer.mjs has it shut)
check(early === "fm", "the FM-1 link can be tapped before the start");
const ABOUT = 87, EACH = 58, FIELD = ABOUT + 6 * EACH;                  // web.c's (60 + F_N): checked below
const S = () => page.evaluate(() => seen.st), L = (s, l, k) => s[ABOUT + EACH * l + k], text = (q) => page.textContent(q);
const touch = (type, pts) => cdp.send("Input.dispatchTouchEvent", { type, touchPoints: pts.map((p, id) => ({ x: p.x, y: p.y, id: p.id ?? id })) });
const at = async (q, x = .5, y = .5, id) => { const b = await page.locator(q).boundingBox(); return { x: b.x + x * b.width, y: b.y + y * b.height, id }; };
const drag = async (q, a, b, n = 12) => { const p = await at(q, ...a), z = await at(q, ...b); await touch("touchStart", [p]); for (let k = 1; k <= n; k++) { await touch("touchMove", [{ x: p.x + (z.x - p.x) * k / n, y: p.y + (z.y - p.y) * k / n }]); await wait(16); } await touch("touchEnd", []); await wait(200); };
const mode = async (m) => { await page.tap(`#modes button:nth-child(${m + 1})`); await wait(300); };
const where = () => text("#state span");

let s = await S();
const opened = Math.round(s[48]);
check(await where() === "Roams", `it opens in Generative, moving by itself (${await where()})`);
{ // a tap on a sound: out for now; again while the note is up: off; and a tap brings it back from either
  const tap = async () => { await page.tap("#cells .cell:nth-child(2)"); await wait(250); const s = await S(), says = (await text("#cells .cell:nth-child(2)")).match(/back soon|off/i); return `${s[4]} ${L(s, 1, 35)} ${says ? says[0].toLowerCase() : "on"}`; };
  const one = await tap(); await shot("0-out-for-now"); const two = await tap(); await shot("0-off"); const three = await tap();
  check(one === "0 2 back soon" && /^2 .* off$/.test(two) && three === "0 0 on", `a tap: out for now; again: off; again: back (${[one, two, three].join(", ")})`);
  const four = await tap(); await wait(3200); const five = await tap(); check(four === one && five === "0 0 on", `a tap once the note has gone brings it back (${five})`); await wait(3000); }
{ await touch("touchStart", [await at("#cells .cell:nth-child(5)")]); await wait(600); await touch("touchEnd", []); await wait(200); const a = await S(), seenIt = await text("#solo"); await page.tap("#cells .cell:nth-child(2)"); await wait(200); const b = await S(); check(a[5] === 5 && /metal/i.test(seenIt) && b[5] === 0 && b[4] === 0, `press and stay: solo, and it stays (${seenIt}); a tap: all back, none of them off`); }
{ await drag("#gen .dial:nth-child(1)", [.5, .5], [.95, .5]); const b = await S(); check(b[26] > s[26] + 20, `how far from home, by a drag (${s[26]} to ${b[26]})`); }
{ // lf1m, 2026-12-29: "would a multi select or checkboxes or something make more sense than a slider?"
  const chip = async (k) => { await page.tap(`#from button:nth-child(${k})`); await wait(250); return (await S())[29]; }, lit = () => page.evaluate(() => [...document.querySelectorAll("#from button")].map((b) => b.getAttribute("aria-pressed") === "true" ? 1 : 0).join(""));
  const was = (await S())[29], first = await lit(), others = await chip(2), four = await lit(); await shot("from"); const a = await chip(3), b = await chip(4), name = await text("#gen .dial:nth-child(1) .name, #gen .dial:nth-child(1)"); await shot("from-sounds");
  check(was === 13 && first === "1011" && others === 15 && four === "1111" && a === 11 && b === 3 && /lean/i.test(name), `what comes by itself, four of them, on and off (${[was, others, a, b]}); without small loops the dial is LEAN again (${name.trim()})`);
  await chip(1); const none = await chip(2); await shot("from-nothing"); check(none === 0 && await lit() === "0000", "none lit: just the preset"); await chip(1); await chip(3); check(await chip(4) === 13, "and back"); await wait(2800); }
{ await page.tap("#now"); await wait(5000); await shot("1-generative"); const n = await S(); let moved = 0; for (let l = 0; l < 6; l++) for (let k = 8; k < 16; k++) moved += Math.abs(L(n, l, k) - L(s, l, k)) > 1; check(moved > 3, `left alone, the sounds move: ${moved} of 48 values`); }
{ // stay, back, ahead, again
  const H = async () => { const s = await S(); return [0, 1, 2, 3].map((l) => L(s, l, 45)); };
  await page.tap("#gen .stay"); await wait(400); check((await H())[0] === 1 && await where() === "Stays" && await page.isVisible("#gen"), "stay like this: it stays, and in Generative"); await shot("stays");
  const a = await S(); await wait(2500); const b = await S(); let moved = 0; for (let l = 0; l < 6; l++) moved += L(a, l, 1) !== L(b, l, 1) || Math.abs(L(a, l, 3) - L(b, l, 3)) > .001; check(!moved, "and nothing changes by itself now");
  await page.tap("#gen .stay"); await wait(300); check((await H())[0] === 0, "and again: it may");
  await page.tap("#modes button:nth-child(2)"); await wait(300); const name = (await S())[8]; await page.tap("#takes button:nth-child(3)"); await wait(1500); const took = (await S())[8];
  await page.tap("#undo"); await wait(1200); const back = await S(), h = await H(); check(took !== name && back[8] === name && h[2] === 2 && h[0] === 1 && await text("#undo") === "BACK" && await text("#fresh") === "AHEAD", `another take, and back: what was there (${await where()})`); await shot("back");
  await page.tap("#fresh"); await wait(1200); const on = await H(); check((await S())[8] === took && on[2] === 0 && on[0] === 0, "ahead: where you were");
  await page.tap("#tab .again"); await wait(400); check((await H())[1] > 0 && await where() === "8 bars again", "the last 8 bars go round"); await shot("again"); await page.tap("#tab .again"); await wait(300); check((await H())[1] === 0, "and on from there");
  await page.tap("#undo"); await wait(1200); await page.tap("#tab .stay"); await wait(300); }
let starts = (await S()).slice(48, 52).map(Math.round);
/* away from the end it is near: its own small loops may have it anywhere */ for (let k = 0; k < 4; k++) { const a = await S(); await drag(`#tab .band:nth-child(${k + 2})`, [.5, .5], [a[18 + k] > 60 || (k & 1 && a[18 + k] > 40) ? .2 : .8, .5]); const b = await S(); check(Math.abs(b[18 + k] - a[18 + k]) > 15, `big dial ${k + 1} (${Math.round(a[18 + k])} to ${Math.round(b[18 + k])})`); }
await shot("2-coffee-table");
{ const a = await S(); await drag("#tab .far .dial", [.8, .5], [.35, .5]); const b = await S(); check(Math.abs(b[26] - a[26]) > 15 && [0, 1, 2, 3].every((k) => b[48 + k] === a[48 + k]), `how far from home (${a[26]} to ${b[26]}), and the four stay set where they are`); await shot("2-how-far"); await drag("#tab .far .dial", [.35, .5], [.6, .5]); }
{ const p = await at("#tab .band:nth-child(2)"); for (let k = 0; k < 2; k++) { await touch("touchStart", [p]); await wait(40); await touch("touchEnd", []); await wait(80); } await wait(400); check(Math.abs((await S())[48] - opened) < 1, `two taps: back where it starts (${opened})`); }
{ const a = await S(); await drag("#grip", [.7, .7], [.4, .3]); const b = await S(), went = [0, 1, 2, 3].filter((k) => Math.abs(b[48 + k] - a[48 + k]) > 10); check(went.length === 2, `a finger on the place itself turns two of them (${went.map((k) => k + 1).join(" and ")})`); }
{ const names = new Set(), looks = new Set(), first = (await S())[8] >> 2;
  for (let s = 0; s < 9; s++) {
    for (const n of (await page.locator("#tab .band .big").allTextContents())) names.add(n);
    looks.add(await page.evaluate(() => { const c = document.getElementById("c"), t = document.createElement("canvas"); t.width = t.height = 6; const g = t.getContext("2d", { willReadFrequently: true }); g.drawImage(c, 0, 0, c.width, c.height * .5, 0, 0, 6, 6); return [...g.getImageData(0, 0, 6, 6).data].map((v) => v >> 4).join(); }));
    await shot(`2-place-${s + 1}`); await page.tap("#snext"); await wait(2600);
  }
  check(names.size === 36 && looks.size === 9 && (await S())[8] >> 2 === first, `nine places: ${names.size} dials with names of their own, ${looks.size} pictures`); starts = (await S()).slice(48, 52).map(Math.round); }
{ // the scenes with a picture from lf1m's SVG generator: it moves, each big dial bends it, and its name goes to the other one and back. Two open on it; the others open on their place
  // (only the picture, above the dials: their lines are on the same canvas, and once made up most of the score. Its own movement is as large as what a dial does,
  // so each dial is tried on a picture held still, drawn beside the page: there one that does nothing makes 0. On the page itself, all four at once)
  const high = await page.evaluate(() => document.getElementById("grip").clientHeight), W = 65, H = 24;
  const look = () => page.evaluate(([high, W, H]) => { const c = document.getElementById("c"), t = document.createElement("canvas"); t.width = W; t.height = H; const g = t.getContext("2d", { willReadFrequently: true }); g.imageSmoothingQuality = "high"; g.drawImage(c, 0, 0, c.width, high * c.height / c.clientHeight, 0, 0, W, H); return Array.from(g.getImageData(0, 0, W, H).data); }, [high, W, H]);
  const held = (scene, dials) => page.evaluate(async ([scene, dials, high, W, H]) => {
    const of = document.getElementById("c"), c = document.createElement("canvas"), t = document.createElement("canvas"); c.width = of.clientWidth; c.height = of.clientHeight; t.width = W; t.height = H;
    const g = c.getContext("2d"), s = t.getContext("2d", { willReadFrequently: true }); s.imageSmoothingQuality = "high";
    const seen = []; for (const v of dials) {                 // (each from the same start, and two seconds of it: some dials are a speed)
      const { shaped } = await import(`./shapes.js?held=${Math.random()}`); for (let now = 5000; now <= 7000; now += 50) shaped(g, scene, { v, lit: [.6, .6, .6, .6, .6, .6], step: 3, now, x: 0, y: 0, w: c.width, h: c.height, u: 1, a: [230, 120, 80], clear: high / c.height, fine: 1 });
      s.drawImage(c, 0, 0, c.width, high, 0, 0, W, H); seen.push(Array.from(s.getImageData(0, 0, W, H).data)); }
    return seen;
  }, [scene, dials, high, W, H]);
  const apart = (a, b) => a.reduce((s, v, i) => s + Math.abs(v - b[i]), 0) / a.length, still = async () => { const n = []; for (let k = 0; k < 4; k++) { n.push(await look()); await wait(130); } return n[0].map((_, i) => n.reduce((s, a) => s + a[i], 0) / 4); };
  const to = async (n) => { for (let k = 0; k < 9 && (await S())[8] >> 2 !== n; k++) { await page.tap("#snext"); await wait(2600); } }, first = (await S())[8] >> 2;
  for (const n of [0, 1, 3, 4, 5, 6, 7]) {
    await to(n); const opens = await text("#swap"), place = await still(); if (n > 1) { await page.tap("#swap"); await wait(200); } const name = await text("#swap"), at0 = await S(), a = await look(); await wait(700); const moves = apart(a, await look()), bends = [];
    for (let k = 0; k < 4; k++) { const [lo, hi] = await held(n, [4, 96].map((v) => at0.slice(48, 52).map((d, i) => (i === k ? v : d) / 100))); bends.push(apart(lo, hi)); }
    const turn = (all) => page.evaluate((all) => port.postMessage(all.map((v, k) => ["ph_do", 1, k, v])), all), ends = []; for (const v of [4, 96]) { await turn([v, v, v, v]); await wait(500); ends.push(await still()); } await turn(at0.slice(48, 52).map(Math.round)); const live = apart(...ends);
    check((n > 1 ? opens === `SEE ${name}` && apart(place, await still()) > 3 : opens === name) && /^\d\d \/ /.test(name) && moves > .5 && Math.min(...bends) > .5 && live > 5, `${name}: it moves (${moves.toFixed(1)}), and each dial bends it (${bends.map((b) => b.toFixed(1)).join(", ")}; on the page, all four: ${live.toFixed(1)})`);
    const mine = await still(); await page.tap("#swap"); await wait(200); const plain = await text("#swap"), other = await still(); await page.tap("#swap"); await wait(200);
    check(plain === (n > 1 ? opens : "AS IT WAS") && apart(mine, other) > 3 && await text("#swap") === name, "a tap on its name: the other picture, and back"); await shot(`2-yours-${n + 1}`); if (n > 1) await page.tap("#swap");
  }
  await to(2); check(!await page.isVisible("#swap"), "a scene without one has no name there"); await to(first); starts = (await S()).slice(48, 52).map(Math.round);
}
{ // DEPARTURES, the ninth: a board, and every sound but the kick is a train you send off, call back, make late, put far off, get stuck, or give another name
  const first = (await S())[8] >> 2, there = async () => { for (let k = 0; k < 9 && (await S())[8] >> 2 !== 8; k++) { await page.tap("#snext"); await wait(1300); } await wait(2600); };
  await mode(0); await there(); await shot("10-board");
  const row = (l) => page.locator(`#cells .cell:nth-child(${l + 1})`).textContent().then((t) => t.replace(/ *›/, "")), one = await row(1);
  check(await page.locator("#cells.board").count() === 1 && /BPM/.test(await row(0)) && /^[A-Z ]+, (ON TIME|LATE \d+|FAR OFF)$/.test(one), `the board: ${await row(0)}; ${one}`);
  await page.tap("#cells .cell:nth-child(2)"); await wait(150); const going = await row(1); for (let k = 0; k < 24 && !/NOT YET/.test(await row(1)); k++) await wait(400); const went = await row(1), a = await S(); await page.tap("#cells .cell:nth-child(2)"); await wait(2600); const b = await S();
  check(/LEAVING/.test(going) && /NOT YET/.test(went) && a[4] === 0 && L(a, 1, 35) === 2 && L(a, 1, 42) < .05 && b[4] === 0 && L(b, 1, 42) > .9, `a tap on a train: it leaves its row, for now (${going}; ${went}), and another brings it back (${await row(1)})`);
  await mode(1); await shot("10-board-table"); { const p = await S(); await drag("#grip", [.3, .7], [.6, .4]); const q = await S(), n = [0, 1, 2, 3].filter((k) => Math.abs(q[48 + k] - p[48 + k]) > 10); check(n.join() === "0,1", `a finger over the board: TRAFFIC and DELAYS (${n})`); }
  await mode(2); await page.tap("#lanes button:nth-child(2)"); await wait(300);
  const dials = await page.locator("#panel .dial").count(); check(dials === 4 && await page.isVisible("#secs button:nth-child(5)"), "Noodle: a train has a tab of its own, with four dials"); await shot("10-train");
  for (let k = 0; k < 4; k++) { const p = await S(), f = FIELD + 3 * (20 + k), up = p[f] < (p[f + 1] + p[f + 2]) / 2; await drag(`#panel .dial:nth-child(${k + 1})`, [.5, .5], [up ? .9 : .1, .5]); await wait(200); const q = await S(); check(q[f] !== p[f], `its ${["NEAR", "LATE", "NAME", "STUCK"][k]}: ${p[f]} to ${q[f]}`); }
  { const p = await text("#name .big"); await page.tap("#next"); await wait(250); check(p !== await text("#name .big"), `the arrow: another name (${p} to ${await text("#name .big")})`); }
  { const p = await S(); await page.tap("#lanes button:nth-child(2)"); await wait(250); const q = await S(); await page.tap("#kind"); await wait(250); const r = await S(); await touch("touchStart", [await at("#lanes button:nth-child(2)")]); await wait(600); await touch("touchEnd", []); await wait(200); const t = await S(); await page.tap("#solo"); await wait(200);
    check(!(p[4] & 2) && q[4] & 2 && q[5] === 0 && !(r[4] & 2) && t[5] === 2, "a second tap on its label sends it off, the button calls it back, a press that stays plays it alone"); }
  { // Pattern on a sound that spells a name: the page stopped drawing here, at the line that says whose pattern it is (until 2026-12-31). It is said now and then, so this waits for it
    await page.tap("#lanes button:nth-child(4)"); await page.tap("#secs button:nth-child(4)"); await wait(300); const at_ = new Set(); let fits = true, live = 0;
    for (let k = 0; k < 600 && at_.size < 4; k++) { const [n, m] = await page.evaluate(() => { const g = [...document.querySelectorAll("#grid button")]; return [g.findIndex((b) => b.classList.contains("now")), g.filter((b) => !b.classList.contains("out")).length]; }); live = m; if (n >= 0) at_.add(n); fits &&= n < m; await wait(70); }
    check(at_.size >= 4 && fits && /name/i.test(await text("#kind")), `its pattern is its name, and the grid goes along (${live} steps, the mark on ${[...at_].join(", ")}; ${await text("#kind")})`); await shot("5-grid-name"); await page.tap("#secs button:nth-child(1)"); await wait(200);
  }
  await page.tap("#lanes button:nth-child(1)"); await wait(250); check(!await page.isVisible("#secs button:nth-child(5)") && await page.locator("#panel .dial").count() === 8, "the kick is the clock and no train: it has its voice");
  await mode(1); for (let k = 0; k < 9 && (await S())[8] >> 2 !== first; k++) { await page.tap("#snext"); await wait(1300); } check(!await page.locator("#cells.board").count(), "another scene: its own cells again");
  const [n, m, fields] = await page.evaluate(async () => { const w = await import("./worlds.js"), q = await WebAssembly.compile(await (await fetch("app.wasm")).arrayBuffer()), s = new Proxy({}, { get: () => () => 0 }), x = new WebAssembly.Instance(q, { wasi_snapshot_preview1: s, env: s }).exports; return [x.ph_count(3), w.GRIP.length, x.ph_count(13)]; });
  check(n === m && fields === ABOUT, `every scene the firmware has (${n}) has its place on the page (${m})`); starts = (await S()).slice(48, 52).map(Math.round);
}
await mode(2); check(await where() === "Listens", "Noodle");
await page.tap("#lanes button:nth-child(4)"); await wait(250);
check((await S())[2] === 3, "a sound picked");
{ await page.tap("#lanes button:nth-child(1)"); await wait(200); await page.tap("#lanes button:nth-child(1)"); await wait(200); const a = await S(); await shot("3-solo"); await page.tap("#lanes button:nth-child(4)"); await wait(200); const b = await S(); await mode(3); const c = await S(); await page.tap("#solo"); await wait(200); const d = await S(); await mode(2); await page.tap("#one"); await wait(200); const e = await S(); await page.tap("#one"); await wait(200);
  check(a[5] === 1 && b[5] === 4 && c[5] === 4 && d[5] === 0 && e[5] === 4 && (await S())[5] === 0, "solo: a second tap on a sound; it goes along to the next one, and to another mode; its label ends it, and so does the button"); }
{ await page.tap("#lanes button:nth-child(1)"); await page.tap("#secs button:nth-child(2)"); await wait(200); const a = await S(); await drag("#panel .dial:nth-child(3)", [.4, .5], [.7, .5]); const b = await S(), F = FIELD + 3 * 11; check(a[F] === 100 && b[F] === 100 && b[FIELD + 3 * 10] !== a[FIELD + 3 * 10], "Decay turned on an envelope that is off: Decay moves, and Sustain stays"); await page.tap("#secs button:nth-child(1)"); await page.tap("#lanes button:nth-child(4)"); await wait(200); }
const secs = ["voice", "envelope", "LFO", "pattern"];
for (let k = 0; k < 4; k++) {
  await page.tap(`#secs button:nth-child(${k + 1})`); await wait(200);
  const names = new Set(), n = (await S())[38 + 2 * k]; for (let i = 0; i < 4; i++) { await page.tap("#next"); await wait(180); names.add(await text("#name .big")); }
  const kind = await text("#kind"); await page.tap("#kind"); await wait(250); const other = await text("#kind"), its = (await S())[38 + 2 * k];
  check(n >= 4 && its >= 4 && names.size === 4 && kind !== other, `its ${secs[k]}: ${[...names].join(", ")}; then another kind (${kind.slice(2)} to ${other.slice(2)})`);
  await shot(`3-noodle-${k + 1}`);
}
{ await page.tap("#secs button:nth-child(2)"); await wait(200); await drag("#panel .dial:nth-child(3)", [.5, .5], [.63, .5]); await wait(200); const a = await text("#name .big"); await page.tap("#mine"); await wait(400); const b = await text("#name .big"); check(a !== b && /yours/i.test(b), `made mine, it has a name at once (${a}, then ${b})`); await page.tap("#secs button:nth-child(4)"); await wait(200); }
await mode(1); await mode(2);
{ const a = await S(), i = await page.locator("#grid button").first().boundingBox(); await touch("touchStart", [{ x: i.x + 5, y: i.y + 5 }]); await touch("touchEnd", []); await wait(250); const b = await S(); check((a[14] ^ b[14]) === 1, "a step, by a tap"); await page.tap("#undo"); await wait(250); check((await S())[14] === a[14], "Undo takes it back"); }
{ // the grid is what plays: as long as LENGTH says and from where START says, and a name goes a letter at a time (it had only the pattern as written, until 2026-12-31)
  await page.tap("#secs button:nth-child(4)"); await wait(100); const was0 = (await S())[2]; await page.tap("#lanes button:nth-child(1)"); await wait(200); const was = await S(), TURN = 17, LONG = 18;
  const set = async (...m) => { await page.evaluate((m) => port.postMessage(m.map(([f, v]) => ["ph_do", 4, f, v])), m); await wait(250); };
  const watch = (ms) => page.evaluate((ms) => new Promise((ok) => { const seen_ = [], end = performance.now() + ms, look = () => { const g = [...document.querySelectorAll("#grid button")], n = g.findIndex((b) => b.classList.contains("now")), step = seen.st[6]; if (n >= 0 || seen_.length === 0) seen_.push([step, n]); performance.now() < end ? requestAnimationFrame(look) : ok({ live: g.filter((b) => !b.classList.contains("out")).length, at: seen_ }); }; look(); }), ms);
  // (the picture may be a frame behind the numbers, never more than a step)
  const fits = (r, place) => r.at.filter(([s, n]) => n === place(s) || n === place(s - 1)).length / r.at.length, all = (r) => new Set(r.at.map(([, n]) => n)).size, say = (r) => `${r.live} lit, the mark on ${all(r)} of them`;
  await set([LONG, 32], [TURN, 0]); const long = await watch(5000); check(long.live === 32 && all(long) >= 30, `LENGTH 32: both rows play (${say(long)})`); await shot("5-grid-32");
  await set([LONG, 12]); const short = await watch(2500); check(short.live === 12 && all(short) === 12 && short.at.every(([, n]) => n < 12), `LENGTH 12: the last four of the first row rest (${say(short)})`); await shot("5-grid-12");
  await set([LONG, 0], [TURN, 3]); const from = await watch(2500), way = fits(from, (s) => (s + 3) % 16); check(from.live === 16 && way > .95, `START 3: the mark is three on (${Math.round(100 * way)}%)`);
  check(/Step 4/.test(await text("#panel")) && await page.locator("#grid .first").count() === 1, "and it says so: Starts on Step 4, with a mark over it");
  await set([TURN, 0]); { const words = await text("#panel"), row = async () => (await page.locator("#grid").boundingBox()).height, d = "#panel .dial:nth-child(1)", tall = await row(), n = async () => (await S())[17]; check(/Length/.test(words) && /16 Steps/i.test(words) && !/\bLoop\b|\/16/.test(words), `a sequencer's words: Length, in steps; a loop is what you record (${words.replace(/\s+/g, " ")})`);
    check(await page.locator("#grid button:visible").count() === 16, "one row, as long as 16 steps do"); await drag(d, [.5, .5], [.8, .5]); await wait(200); const more = await n(), rows = await page.locator("#grid button:visible").count(), same = Math.abs(await row() - tall) < 1; await drag(d, [.5, .5], [-.9, .5]); await wait(200); check(more > 16 && rows === 32 && same && await n() === 1, `Length from ${more}, with the second row, down to 1: nothing under it moves`);
    await set([LONG, 2]); const two = await watch(1500); check(two.live === 2 && all(two) === 2, `LENGTH 2: ${say(two)}`); await shot("5-grid-2"); const b = (await S())[14]; await page.tap("#grid button:nth-child(7)", { force: true }); await wait(200); check((await S())[14] === b, "a step past the end isn't one: a tap says how to reach it"); await page.tap("#grid button:nth-child(2)"); await wait(200); check((await S())[14] === (b ^ 2), "one that plays is"); await page.tap("#grid button:nth-child(2)"); await wait(200); }
  { // a dial that says another thing at each place: what it says is of the place it is at, all along one drag (it kept the first, until 2026-12-31), and stays while the finger does
    const d = "#panel .dial:nth-child(4)", TELLS = { "As written": /every hit as/i, "Echo takes it": /echo plays a hit/i, Throw: /one hit in eight/i, "Next door": /every fifth/i, "Third of 8": /third time round/i, "Walks in": /when it comes in/i, "Sits out": /it is quiet/i, "Four hands": /take turns/i }, seen_ = [];
    const p = await at(d, .03), z = await at(d, .99); await touch("touchStart", [p]); for (let k = 1; k <= 30; k++) { await touch("touchMove", [{ x: p.x + (z.x - p.x) * k / 30, y: p.y }]); await wait(110); seen_.push(await page.evaluate((d) => [document.querySelector(d + " b").textContent, document.querySelector("#panel .dials").dataset.tip], d)); }
    await wait(3200); const stays = await page.evaluate(() => document.querySelector("#panel .dials").dataset.tip); await touch("touchEnd", []);
    check(new Set(seen_.map(([n]) => n)).size === 8 && seen_.every(([n, t]) => TELLS[n]?.test(t)) && /take turns/i.test(stays), `Habit: all eight explained as they go by, in one drag (${seen_.filter(([n, t]) => !TELLS[n]?.test(t)).slice(0, 3).join("; ") || "each its own"})`); await set([24, was[FIELD + 72]]);
  }
  await set([LONG, 31], [TURN, 31]); await page.evaluate(() => port.postMessage([["ph_do", 9, 18, 1], ["ph_do", 9, 22, 1]])); const theirs = await watch(5000); check(theirs.live === 31 && all(theirs) >= 29 && await page.locator("#grid .on:not(.out)").count() === 6, `lf1m's own: START 31, LENGTH 31 and two hits in the second row, lit (${say(theirs)})`); await shot("5-grid-31");
  await page.evaluate(() => port.postMessage([["ph_do", 9, 18, 0], ["ph_do", 9, 22, 0]])); await set([TURN, was[FIELD + 3 * TURN]], [LONG, was[FIELD + 3 * LONG]]);
  await page.tap(`#lanes button:nth-child(${was0 + 1})`); await page.tap("#secs button:nth-child(4)"); await wait(200);
}
await page.tap("#secs button:nth-child(1)"); await wait(200);
{ const a = await S(); await drag("#panel .dial:nth-child(3)", [.5, .5], [.8, .5]); const b = await S(); let n = 0; for (let k = 0; k < 8; k++) n += b[FIELD + 3 * k] !== a[FIELD + 3 * k]; check(n === 1, "a value of the voice, by its slider: that one and no other"); await page.tap("#mine"); await wait(300); check((await text("#name .big")) !== "BENT BY HAND", `made mine: ${await text("#name .big")}`); }
{ // the figure's dot, on each of the four: it goes where the finger is, and two of the dials under it with it. The first time and the next
  const F = (b, k) => b[FIELD + 3 * k], fig = await page.locator("#figure").boundingBox(), q = { x: 24 / fig.width, y: 11 / fig.height, w: 1 - 48 / fig.width, h: 1 - 35 / fig.height }, names = ["voice", "envelope", "LFO", "pattern"];
  for (let k = 0; k < 4; k++) {
    await page.tap(`#secs button:nth-child(${k + 1})`); await wait(150); if (k === 1 || k === 2) { await page.evaluate((q) => port.postMessage([["ph_do", q, 0, 0]]), k === 1 ? 6 : 7); await wait(200); }
    for (const to of [[.75, .35], [.4, .6]]) {
      const a = await S(), from = (await page.getAttribute("#figure", "data-dot")).split(",").map(Number); await drag("#figure", [q.x + q.w * from[0], q.y + q.h * (1 - from[1])], to); await wait(250);
      const b = await S(), p = await page.evaluate(() => { const [x, y] = document.querySelector("#figure").dataset.dot.split(",").map(Number), q = { x, y }, d = document.querySelectorAll("#panel .dial span"); return { x: q.x, y: q.y, both: [...d].map((e) => e.textContent), says: document.querySelector("#figure").textContent }; });
      const moved = Array.from({ length: 27 }, (_, i) => i).filter((i) => F(a, i) !== F(b, i)), seen_ = p.says.match(/[\u2191\u2192] [A-Za-z ]+/g).map((t) => t.slice(2).trim());
      check(moved.length === 2 && Math.abs(q.x + q.w * p.x - to[0]) < .08 && Math.abs(q.y + q.h * (1 - p.y) - to[1]) < .12 && seen_.every((t) => p.both.some((d) => t.startsWith(d))), `the dot on its ${names[k]}: ${p.says}`);
    }
    await shot(`3-dot-${k + 1}`);
  }
  { // with an attack and Sustain at the top: under the finger, and the attack stays. And a tab tapped by another finger ends the drag
    await page.tap("#secs button:nth-child(2)"); await page.evaluate(() => port.postMessage([["ph_do", 6, 0, 0], ["ph_do", 4, 8, 400], ["ph_do", 4, 11, 100]])); await wait(250);
    const dot = async () => (await page.getAttribute("#figure", "data-dot")).split(",").map(Number), was = await dot(); await drag("#figure", [.5, .4], [.7, .5]); await wait(250); const p = await dot(), a = await S();
    check(was[1] === 1 && F(a, 8) === 400 && Math.abs(q.x + q.w * p[0] - .7) < .04, `an attack, and all of it kept: the dot stays under the finger (attack ${F(a, 8)}, ${(q.x + q.w * p[0]).toFixed(2)} of .70)`);
    const one = await at("#figure", .7, .5, 0), up = await at("#figure", .4, .3, 0); await touch("touchStart", [one]); await touch("touchMove", [{ ...one, x: one.x - 20 }]); await wait(60);
    await page.evaluate(() => document.querySelector("#secs button:nth-child(3)").click()); await wait(100); const b = await S(); await touch("touchMove", [up]); await wait(150); const c = await S(); await touch("touchEnd", []);
    check([8, 9, 10, 11, 12, 13].every((k) => F(b, k) === F(c, k)), "another tab in the middle of a drag: the drag ends");
  }
  { // the envelope's other dot is its attack, on every sound: there it goes where the finger is and nothing else moves; with the slider it goes from one end of its part to the other
    await page.tap("#secs button:nth-child(2)"); const F = (b, k) => b[FIELD + 3 * k], peak = async () => Number(await page.getAttribute("#figure", "data-peak")), all = [], was = (await S())[2];
    for (let l = 0; l < 6; l++) {
      if ((await S())[2] !== l) await page.tap(`#lanes button:nth-child(${l + 1})`); await page.evaluate(() => port.postMessage([["ph_do", 6, 0, 0]])); await wait(200);   // (from AS MADE)
      const a = await S(), y = q.y + .01, x = async () => q.x + q.w * await peak(); let ok = F(a, 11) === 100 && await peak() === 0;
      for (const to of [.3, .1, .2]) { const w = await S(); await drag("#figure", [await x(), y], [q.x + q.w * to, y + .2]); await wait(250); const b = await S(); ok &&= Math.abs(await peak() - to) < .02 && F(b, 8) !== F(w, 8) && [9, 10, 11].every((k) => F(b, k) === F(w, k)); }
      const ends = []; for (const [from, to] of [[.4, -.3], [.1, 1.3]]) { await drag("#panel .dial:nth-child(1)", [from, .5], [to, .5]); await wait(250); ends.push([F(await S(), 8), await peak()]); }
      all.push(`${ends[1][0]} ms`); check(ok && ends[0][0] === 0 && ends[0][1] === 0 && ends[1][0] === (await S())[FIELD + 26] && ends[1][1] === .4, `sound ${l + 1}: the attack by its dot and by its slider (${JSON.stringify(ends)})`);
    }
    if ((await S())[2] !== was) await page.tap(`#lanes button:nth-child(${was + 1})`); await wait(200); await shot("3-attack");
  }
  await page.tap("#secs button:nth-child(2)"); await wait(150); const p = await at("#panel .dial:nth-child(2)", .3), z = await at("#panel .dial:nth-child(2)", .6); await touch("touchStart", [p]); for (let k = 1; k < 9; k++) { await touch("touchMove", [{ x: p.x + (z.x - p.x) * k / 8, y: p.y }]); await wait(16); } await wait(300);
  const t = await page.evaluate(() => ({ tip: document.querySelector("#panel .dials").dataset.tip, box: document.getElementById("word").classList.contains("on") })); await shot("3-tip"); await touch("touchEnd", []); check(/full|turn down sustain/i.test(t.tip) && !t.box, `what a dial is for: a line over the dials, no box (${t.tip})`);
  await page.tap("#secs button:nth-child(1)"); await wait(150);
}
{ // an LFO on the kick's first dial: a thin outline on that dial, that goes to and fro while its handle stays
  await page.tap("#lanes button:nth-child(1)"); await page.evaluate(() => port.postMessage([["ph_do", 13, 0, 0], ["ph_do", 4, 12, 5], ["ph_do", 4, 13, 80], ["ph_do", 4, 15, 0]])); await wait(900);
  const look = () => page.evaluate(() => { const d = document.querySelector("#panel .dial"), v = (k) => parseFloat(d.style.getPropertyValue(k)); return { on: d.classList.contains("moved"), at: v("--at"), now: v("--now"), others: document.querySelectorAll("#panel .dial.moved").length }; }), seen_ = [];
  for (let k = 0; k < 24; k++) { seen_.push(await look()); if (k === 12) await shot("3-outline"); await wait(110); }
  const now = seen_.map((e) => e.now); check(seen_.every((e) => e.on && e.at === seen_[0].at) && Math.max(...now) - Math.min(...now) > 15, `an LFO on a dial: an outline goes ${Math.min(...now)} to ${Math.max(...now)}, the handle stays at ${seen_[0].at.toFixed(1)}`);
  await page.evaluate(() => port.postMessage([["ph_do", 4, 13, 0]])); await wait(4000); const rest = []; for (let k = 0; k < 8; k++) { rest.push((await look()).now); await wait(250); } check(Math.max(...rest) - Math.min(...rest) < 1.5, `the LFO off: it rests where the big dials have it (${rest[0]})`); }
await mode(3); check(await where() === "Open", "Performance");
const LP = () => page.evaluate(() => seen.lp), R = () => page.evaluate(() => seen.rows), loopOf = (s, k, i = s[5]) => s[50 + 18 * i + k], hasRow = (r, lane, f) => r.find((q) => q.lane === lane && (f === undefined || q.f === f)), way = (r) => r?.line?.filter((v) => Math.abs(v) > 2).length ?? 0;
const goes = async (k, n = 85) => { const v = []; for (let i = 0; i < n; i++) { v.push((await S())[k]); await wait(110); } return Math.max(...v) - Math.min(...v); }, chip = page.locator("#loops");
{ // lf1m, 2026-12-31: "i touch attack, and put it back to 0 [...] so that curve should look the same". On every sound: the same numbers, the same line. And Attack in a loop moves Attack, no other
  const pose = () => page.evaluate(() => ({ dot: document.getElementById("figure").dataset.dot, dials: [...document.querySelectorAll("#panel .dial")].slice(0, 4).map((d) => [d.querySelector("b").textContent, d.style.getPropertyValue("--at"), d.classList.contains("waits")]) })), was = (await S())[2];
  const env = (b) => [8, 9, 10, 11].map((k) => b[FIELD + 3 * k]).join(), first = "#panel .dial:nth-child(1)";
  await mode(2); await page.tap("#secs button:nth-child(2)"); await wait(200);
  for (let l = 0; l < 6; l++) {
    if ((await S())[2] !== l) await page.tap(`#lanes button:nth-child(${l + 1})`); await page.evaluate(() => port.postMessage([["ph_do", 6, 0, 0]])); await wait(250);
    const a = env(await S()), x = JSON.stringify(await pose()); await drag(first, [.1, .5], [.6, .5]); await wait(200); const b = env(await S()); await drag(first, [.6, .5], [-.4, .5]); await wait(300); const c = env(await S()), y = JSON.stringify(await pose());
    check(b !== a && b.split(",").slice(1).join() === a.split(",").slice(1).join() && c === a && x === y, `sound ${l + 1}: Attack turned up and back to 0, and all is as it was (${a}, then ${b}, then ${c})`);
    await page.tap("#loopline .rec"); for (let k = 0; k < 80 && (await LP())[7] !== 1; k++) await wait(50); await wait(150); await drag(first, [.1, .5], [.6, .5], 20); await wait(150);
    const z = await pose(); await page.tap("#loopline .rec"); await wait(150); check(env(await S()) === a && z.dials[3][0] === "100%", `and in a loop it moves itself alone (${z.dials.map((d) => d[0])})`);
    await page.tap("#which"); await wait(500); await page.tap("#lundo"); await wait(300); await page.tap("#shut"); await wait(300);
  }
  // a dial that does nothing as things are is dim and says why; once it does something, it isn't
  const low = async () => (await pose()).dials.map((d) => +d[2]).join(""), tip = () => page.evaluate(() => document.querySelector("#panel .dials").dataset.tip); const why_ = () => page.evaluate(() => { const g = document.querySelector("#panel .dials"); return g.dataset.why ?? ""; }); await wait(800); const w = await low(), x0 = await why_(); await drag("#panel .dial:nth-child(3)", [.3, .5], [.6, .5]); const t = await tip();
  await page.evaluate(() => port.postMessage([["ph_do", 4, 11, 40]])); await wait(300); const o = await low(), y0 = await why_(); await page.tap("#secs button:nth-child(3)"); await wait(200); await page.evaluate(() => port.postMessage([["ph_do", 7, 0, 0]])); await wait(300); await wait(700); const d = await low(), x1 = await why_(); await shot("3-why"); await drag("#panel .dial:nth-child(1)", [.3, .5], [.6, .5]); const t2 = await tip();
  check(w === "0110" && o === "0000" && d === "1011" && /^turn down sustain to hear hold and decay$/i.test(t) && /^turn up depth to hear rate, shape and moves$/i.test(t2), `dials that wait are dim and say for what (${w}, ${o}; ${d}: "${t}", "${t2}")`);
  check(x0 === "Turn down Sustain to hear Hold and Decay" && y0 === "" && x1 === "Turn up Depth to hear Rate, Shape and Moves", `and it is said over them before a hand is there, and gone once they are heard ("${x0}", "${y0}", "${x1}")`);
  await page.evaluate(() => port.postMessage([["ph_do", 6, 0, 0], ["ph_do", 7, 0, 0]])); await wait(200);
  if ((await S())[2] !== was) await page.tap(`#lanes button:nth-child(${was + 1})`); await page.tap("#secs button:nth-child(1)"); await wait(200); await mode(3);
}
{ // one loop, layer over layer: both pads, one after the other, then a key
  check(await page.locator("#per > .slots button").count() === 16 && await page.locator("#per > .slots button:visible").count() === 8 && !(await chip.isVisible()), "eight empty loops in Performance, and no button for them at the top");
  await page.tap("#loopline .rec"); await wait(250); const over = await page.evaluate(() => { const y = (q) => document.querySelector(q).getBoundingClientRect(); return y("#loopline").bottom <= y("#pads").top && y("#per .slots").bottom <= y("#pads").top; });
  for (let k = 0; k < 80 && (await LP())[7] !== 1; k++) await wait(50); const top = await LP(); check(top[1] % 16 < 3 && loopOf(top, 10) < .1, `a new loop begins on the bar, at its start (step ${top[1] % 16}, ${loopOf(top, 10).toFixed(2)} round)`);
  check(top[7] === 1 && over && await page.locator("#per .slots button.rec").count() === 1 && !(await chip.isVisible()), "Rec: loop 1 is written; its own box says so, over the pads, and nothing at the top says it twice");
  await mode(0); await wait(300); check(await chip.isVisible() && /Loop 1/.test(await chip.textContent()), "in Generative the top of the page says it"); await mode(3);
  for (const p of [1, 2]) {
    const c = (k) => at(`.pad:nth-child(${p})`, .5 + .3 * Math.cos(k), .5 + .3 * Math.sin(k)); await touch("touchStart", [await c(0)]); for (let k = 1; k <= 45; k++) { await touch("touchMove", [await c(k * .14)]); await wait(14); } if (p === 1) await shot("4-drawing"); await touch("touchEnd", []); await wait(300);
  }
  await touch("touchStart", [await at("#keys button:nth-child(1)")]); await wait(400); await touch("touchEnd", []); await wait(500);
  const r = await R(); check([0, 1, 2, 3].every((f) => way(hasRow(r, 6, f)) > 5) && hasRow(r, 7, 0)?.taps.length === 1, `two pads and a key are ${r.length} layers of it`);
  await page.tap("#loopline .rec"); await wait(300); const far = [await goes(18, 30), await goes(20, 30)]; check((await LP())[7] === 0 && far.every((d) => d > 25), `let go, it goes round (${far.map(Math.round)})`); await shot("5-loops");
}
{ // Noodle's envelope and LFO, their presets and what the LFO moves
  await mode(2); await page.tap("#lanes button:nth-child(2)"); await wait(300); await page.tap("#secs button:nth-child(2)"); await wait(300); await page.tap("#loopline .rec"); await wait(200);
  await drag("#panel .dial:nth-child(3)", [.3, .5], [.9, .5]); const u = await S(); await wait(200); await page.tap("#secs button:nth-child(3)"); await wait(300); const name = await text("#name"); await page.tap("#next"); let next = name; for (let k = 0; k < 30 && next === name; k++) { await wait(50); next = await text("#name"); }
  await wait(400); await drag("#panel .dial:nth-child(1)", [.5, .5], [.8, .5]); await page.tap("#kind"); await wait(300); const aims = async () => (await text("#kind")).replace(/\s\S+$/, ""), to = await aims(); await wait(400); await shot("5-noodle-rec"); const r = await R();
  check(way(hasRow(r, 1, 10)) > 3, "the envelope's Decay is a layer"); check(way(hasRow(r, 1, 12)) > 3, "the LFO's Rate is a layer"); const all = []; for (let k = 0; k < 100; k++) { all.push(await aims()); await wait(100); } check(!hasRow(r, 1, 15) && all.every((t) => t === to), `what the LFO moves stays as it was picked, all round the loop (${to}; ${[...new Set(all)]})`); check(hasRow(r, 6, 0), `over the pads, which are as they were (${r.length} rows)`); check(next !== name, `the next preset is heard at once (${name} to ${next})`);
  await page.tap("#loopline .rec"); await wait(200); await page.tap("#which"); await wait(700); check(await page.isVisible("#roll") && !(await page.evaluate(() => { const b = document.querySelector("#fm"); return getComputedStyle(b).visibility !== "hidden"; })), "the open loop, with nothing over it"); await shot("5-open");
  const n = (await R()).length; await page.locator("#rows .ribbon button").last().scrollIntoViewIfNeeded(); await page.locator('#rows .ribbon button:text-is("\u00d7")').last().tap(); await wait(400); check((await R()).length === n - 1, "a tap on its cross: a row is gone"); await page.tap("#lundo"); await wait(400); check((await R()).length === n, "Undo: it is back"); await page.tap("#shut"); await wait(300); await mode(3);
}
{ const two = [await at("#keys button:nth-child(1)", .5, .5, 0), await at("#keys button:nth-child(4)", .5, .5, 1)]; await touch("touchStart", [two[0]]); await wait(80); await touch("touchStart", two); await wait(200); const a = await LP(); await shot("6-two-held"); await touch("touchEnd", [two[1]]); await wait(200); const b = await LP(); await touch("touchEnd", []); await wait(200); const c = await LP(); check(a[15] === 9 && (b[15] === 1 || b[15] === 8) && c[15] === 0, `two keys held at once, let go one by one (${a[15]}, ${b[15]}, ${c[15]})`); }
{ await touch("touchStart", [await at("#keys button:nth-child(3)")]); await wait(200); const a = await LP(); await touch("touchCancel", []); await wait(300); check(a[15] === 4 && (await LP())[15] === 0, "a finger the phone takes away: its key is let go"); }
{ await page.evaluate(() => port.postMessage([["pg_key", 2, 1]])); await wait(1500); check((await LP())[15] === 0, "a key held by no finger lets go by itself"); }
{ await page.focus("#keys button:nth-child(2)"); await page.keyboard.down("Enter"); await wait(1500); const a = await LP(); await page.focus("#keys button:nth-child(5)"); await page.keyboard.up("Enter"); await wait(300); check(a[15] === 2 && (await LP())[15] === 0, "a key held from a keyboard stays held, and lets go wherever the focus is"); await page.evaluate(() => document.activeElement.blur()); }
{ // the loops go on in the other modes, and the button at the top makes them wait
  for (const m of [0, 1, 2]) { await mode(m); await wait(300); const far = await goes(20); check(await chip.isVisible() && await chip.textContent() === "Loops on" && far > 15, `mode ${m}: the loop goes on (by ${Math.round(far)})`); await shot(`6-loops-in-${m}`); }
  await mode(1); await drag(".band:nth-of-type(4)", [.6, .5], [.4, .5]); await wait(300); check(loopOf(await LP(), 9, 0) === 1 && hasRow(await R(), 6, 2), "a hand on a dial that goes round: its loop stays");
  await mode(2); await page.tap("#loops"); await wait(2500); const still = await goes(20);   // (in Noodle: Coffee table's own small loops may pass over the same dial)
  check(await chip.textContent() === "Loops wait" && still < 1, `the button: they wait (${still.toFixed(1)})`); await shot("6-loops-wait");
  await page.tap("#loops"); await wait(400); check(await goes(20) > 10, "and again: they go on"); await mode(3); }
{ // the loop as a nudge, and the dots home
  await page.tap("#which"); await wait(400); await page.tap(".steps .cells button:nth-child(2)"); await drag(".steps .cells", [.55, .5], [.72, .5]); await wait(300); const cells = await page.locator(".steps .cells button").count(), swept = 1 + Math.floor(.72 * cells) - Math.floor(.55 * cells), out = () => page.locator(".steps .cells .out").count(); check(await out() === 1 + swept, `steps skipped by a tap and a sweep (${await out()} of ${cells})`); await shot("6-steps"); await page.tap(".steps .x"); await wait(200); check(!(await out()), "the cross: all play");
  const all = await goes(18, 60); await page.tap("#about button:nth-child(3)"); await wait(200); await drag("#pick .dial:nth-child(1)", [.98, .5], [.25, .5]); await wait(600); const some = await goes(18, 60), q = await LP(); check(loopOf(q, 14) > 10 && loopOf(q, 14) < 40 && some < all * .6, `Amount ${loopOf(q, 14)}%: the dial goes ${some.toFixed(1)}, not ${all.toFixed(1)}`);
  await drag("#pick .dial:nth-child(2)", [.98, .5], [.5, .5]); await wait(300); check(loopOf(await LP(), 15) > 35 && loopOf(await LP(), 15) < 65, `Chance ${loopOf(await LP(), 15)}%`); await shot("6-much"); await page.tap("#lundo"); await page.tap("#lundo"); await wait(400); check(loopOf(await LP(), 14) === 100 && loopOf(await LP(), 15) === 100, "Undo: all of it, always"); await page.tap("#about button:nth-child(3)"); await page.tap("#shut"); await wait(300);
  await page.tap(".spots button:nth-child(2)"); await wait(1200); const still = await goes(18, 60); check(still < 1, `Whole loop: it stays (${still.toFixed(2)})`);
  await page.tap(".spots button:nth-child(3)"); await wait(1500); const s = await LP(); check([0, 1, 2, 3].every((k) => Math.abs(s[25 + k] - s[40 + k]) < 1 && s[21 + k] === s[40 + k]) && !hasRow(await R(), 6), `Reset both: ${[0, 1, 2, 3].map((k) => Math.round(s[25 + k]))}, the preset's`); await shot("6-home");
  await page.tap("#undo"); await wait(500); check(hasRow(await R(), 6), "Undo brings the loop's part back"); }
{ // presets while it records: each one stays from where it was picked to the next
  const M = () => page.evaluate(() => seen.signs ?? []), name = () => text("#name .big"), pos = async () => loopOf(await LP(), 10), till = async (f) => { for (let k = 0; k < 300 && !f(await pos()); k++) await wait(50); };
  await page.tap("#per .slots button:nth-child(4)"); for (let k = 0; k < 300 && (await LP())[4] !== 3; k++) await wait(50); await mode(2); await page.tap("#lanes button:nth-child(4)"); await wait(200); await page.tap("#secs button:nth-child(1)"); await wait(200); const was = await name();
  await page.tap("#loopline .rec"); for (let k = 0; k < 80 && (await LP())[7] !== 1; k++) await wait(50); await till((p) => p > .1 && p < .2); await page.tap("#next"); await wait(400); const one = await name(); await till((p) => p > .5 && p < .6); await page.tap("#next"); await wait(400); const two = await name(); await page.tap("#loopline .rec"); await wait(300);
  const m = await M(), all = 32 * loopOf(await LP(), 1); check(m.length === 2 && m[0].at < m[1].at && new Set([was, one, two]).size === 3, `two presets picked while it records (${was}; ${m.map((q) => `${q.name} at ${q.at} of ${all}`)})`); await shot("7-preset-in-a-loop");
  const heard = []; for (let k = 0; k < 90; k++) { heard.push([all * await pos(), await name()]); await wait(110); }
  const off = heard.filter(([p, n]) => { const by = p >= m[1].at || p < m[0].at ? two : one, near = Math.min(p, all - p, ...m.map((q) => Math.abs(p - q.at))); return near > 6 && n !== by; }); check(!off.length && new Set(heard.map((q) => q[1])).size === 2, `they stay: each in its place every round, the last over the end (${off.length} of ${heard.length} wrong; ${[...new Set(heard.map((q) => q[1]))]})`);
  await page.tap("#which"); await wait(500); check(await page.locator(".presets").count() === 1, "opened: a row for its voices"); await shot("7-presets"); await page.tap(".presets .who"); await wait(300); await page.tap('.presets .key:text-is("All the way")'); await wait(300); check(loopOf(await LP(), 13) === 3, "they can glide"); await shot("7-presets-open"); await page.tap("#lundo"); await wait(300); check(loopOf(await LP(), 13) === 0, "Undo: they cut");
  await page.tap('.presets .bar .key:text-is("Delete")'); await wait(400); check((await M()).length === 1, "one deleted"); await page.tap("#lundo"); await wait(400); check((await M()).length === 2, "Undo: back"); await page.tap("#shut"); await wait(300);
  // a sound that is off comes back by a hand, not by a loop
  const muted = async () => !!((await S())[4] & 8); if (!await muted()) await page.evaluate(() => port.postMessage([["ph_do", 11, 3, 0]])); await wait(1500); const still = await muted(); await shot("7-off"); await drag("#panel .dial:nth-child(1)", [.4, .5], [.7, .5]); await wait(400); check(still && !(await muted()), `off, and a hand on its dial brings it back (${(await text("#word").catch(() => "")).trim()})`); await shot("7-on"); await page.tap("#undo"); await wait(400); check(await muted(), "Undo: off again"); await page.evaluate(() => port.postMessage([["ph_do", 11, 3, 0]])); await wait(300);
  await mode(3); }
{ // what just played, caught after the fact: GENERATIVE's own moves, and a sound put out by hand in it
  await mode(0); const led = async () => (await LP())[44], bars = async () => (await LP())[45]; const had = await LP();
  check(await page.isVisible("#grab") && !await led() && await page.getAttribute("#roam", "aria-pressed") === "true" && /No catch/.test(await text("#hold")), "GENERATIVE can catch what just played; it wanders, and nothing is caught yet"); const places = () => page.evaluate(() => ["roam", "hold", "grab", "less", "more"].map((i) => { const r = document.getElementById(i).getBoundingClientRect(); return [r.x, r.y, r.width].map(Math.round).join(); }).join(" ")), before = await places(); await page.tap("#hold"); await wait(300); check(!await led() && await page.getAttribute("#roam", "aria-pressed") === "true", "Hold with nothing caught: nothing happens"); await shot("7-wanders");
  await page.waitForFunction(() => seen.lp[45] >= 3, null, { timeout: 30000 }); await page.tap("#cells .cell:nth-child(3)"); await wait(1200); await page.tap("#cells .cell:nth-child(3)"); await wait(600);
  await page.tap("#grab"); await wait(600); check(await led() === 63, `caught: a loop has all six sounds (${await led()}; ${await bars()} bars to catch)`); check((await text("#undo")).trim() === "UNDO" && await page.getAttribute("#hold", "aria-pressed") === "true" && /^Holding/.test(await text("#hold")) && await text("#roam") === "Wander", "with a way back, and it says that it holds"); check(await places() === before && await page.isHidden("#loops"), `nothing on that line has moved (${before})`); await shot("7-caught");
  const outs = new Set(); for (let k = 0; k < 90; k++) { outs.add(await page.evaluate(() => document.querySelector("#cells .cell:nth-child(3)").textContent.includes("has it out"))); await wait(100); } check(outs.size === 2, "the sound put out by hand goes out and comes back by itself in it");
  await page.tap("#hold"); await wait(700); check(await page.locator(".presets").count() === 6, "opened: one line for each of its sounds"); await shot("7-caught-open"); await page.tap("#shut"); await wait(400);
  await page.tap("#roam"); await wait(500); check(!await led() && await text("#roam") === "Wandering" && /^Hold *loop/.test(await text("#hold")) && await places() === before, "Wander: it goes on by itself, and both stay where they were"); await shot("7-let-go"); await page.tap("#hold"); await wait(500); check(await led() === 63 && await page.isHidden("#roll"), "Hold: the loop is back");
  await page.tap("#undo"); await wait(700); const back = await LP(); check(!await led() && back[11] === had[11], "UNDO: as before it was caught"); await page.waitForFunction(() => seen.lp[45] >= 2, null, { timeout: 30000 }); await page.tap("#grab"); await wait(1500); check(await led() === 63, "caught again, for the session below to play");
  /* what it says holds still, whatever CHANCE does (lf1m, 2026-12-30: "without touching anything in the ui this flipped between roams / in a loop several times") */
  const told = (ms) => page.evaluate((ms) => new Promise((ok) => { const was = new Set(), end = performance.now() + ms, look = () => { was.add(["state", "roam", "hold"].map((i) => document.getElementById(i).textContent).join(" | ") + " | " + [...document.querySelectorAll("#cells button, .cell")].map((c) => /Loops? [\d, ]+/.exec(c.textContent)?.[0].trim() ?? "-").join()); performance.now() < end ? setTimeout(look, 40) : ok([...was]); }; look(); }), ms), raw = (...m) => page.evaluate((m) => port.postMessage(m), m);
  await raw(["pg_set", 14, 50], ["pg_set", 15, 1]); await wait(400); let words = await told(8000); check(words.length === 1 && /Holding/.test(words[0]) && await led() === 63, `CHANCE by the beat: 8 s, and it says one thing (${words.join(" // ")})`); await shot("7-chance"); await raw(["pg_set", 14, 100], ["pg_set", 15, 0]);
  await page.tap("#grab"); await wait(1200); await raw(["pg_set", 3, 1]); await wait(500); words = [...new Set((await told(8000)).map((t) => t.split(" | ").slice(0, 3).join(" | ")))]; check(words.length === 1 && /in turn/.test(words[0]), `loops in turn: one thing too (${words.join(" // ")})`); await shot("7-in-turn"); await page.tap("#roam"); await wait(500); check(!await led() && await text("#roam") === "Wandering", "and Wander stops them all"); await raw(["pg_set", 3, 0], ["pg_set", 5, 0]); await page.tap("#undo"); await wait(700);
  await page.tap("#undo"); await wait(700);
  if ((await S())[4] & 4) await page.evaluate(() => port.postMessage([["ph_do", 11, 2, 0]])); await wait(500); check(!((await S())[4] & 4), "the sound tapped here plays again, as it was found"); await mode(3); }
{ // the session: shared as a file, and played again by tools/session.mjs to the same numbers
  await page.evaluate(() => { navigator.canShare = () => true; navigator.share = async ({ files }) => { window.shared = [files[0].name, await files[0].text()]; }; });
  await page.tap("#song"); await wait(200); const b = page.locator('#sheet button:text-is("Share this session")'); await b.scrollIntoViewIfNeeded(); await wait(200); await shot("6-session"); const [q, had] = await page.evaluate(() => seen.past.at(-2)); await b.tap(); await wait(300); await page.tap("#sheet header button");
  const [name, t] = await page.evaluate(() => window.shared), file = join(mkdtempSync(join(tmpdir(), "tenement-")), name); writeFileSync(file, t); if (shots) writeFileSync(`${shots}/session.txt`, t);
  const site = process.env.SITE ?? "build/pocket/site", got = JSON.parse(execFileSync("node", ["tools/session.mjs", file, "--site", site, "--state", String(q)], { maxBuffer: 1 << 28 })); const off = had.filter((v, k) => Math.abs(v - got[k]) > 1e-6 * Math.max(1, Math.abs(v))).length;
  check(/^tenement-session-.*\.txt$/.test(name) && !off && had.length === got.length, `the session, ${Math.round(t.length / 1024)} KB, plays again the same: ${off} of ${had.length} numbers differ after ${q} blocks`); }
{ const n = (await LP())[5]; await page.tap("#song"); await wait(200); const e = page.locator('#sheet button:text-is("Empty every loop")'); await e.scrollIntoViewIfNeeded(); await e.tap(); await wait(500); check(!loopOf(await LP(), 6, n), "every loop emptied"); if (await page.locator("#sheet header button").isVisible()) await page.tap("#sheet header button"); await wait(200); }
{ const was = await text("#title"); await page.tap("#snext"); await wait(1500); const a = await S(), t = await text("#title"); await page.tap("#takes button:nth-child(3)"); await wait(1500); const b = await S(); check(t !== was && b[8] === a[8] + 2, `the next scene, ${t}, and its third take`); }
await page.tap("#title"); await wait(200); check(await page.locator(".room button").count() === 36, "all 36 takes on one sheet"); await shot("7-scenes"); await page.tap("#sheet header button");
await page.tap("#state"); await wait(200); const been = await page.locator(".was li").count(); check(been >= 5, `where it has been: ${been} moves`); await shot("8-where"); await page.tap("#sheet header button");
await page.tap("#song"); await wait(200); { await page.locator("#sheet .dials:nth-of-type(5) .dial:nth-child(1)").scrollIntoViewIfNeeded(); const a = await S(); await drag("#sheet .dials:nth-of-type(5) .dial:nth-child(1)", [.5, .5], [.8, .5]); const b = await S(); check(b[13] > a[13], `the tempo (${Math.round(a[13])} to ${Math.round(b[13])})`); } await shot("9-sound"); await page.tap("#sheet header button");
// the mixer, in every scene; its three dials turn, and the one put alone is in front, and stays there
{ const mixer = page.locator("#sheet h3", { hasText: "Mixer" }); await page.tap("#song"); await wait(200); check(await mixer.isVisible(), "a mixer in the first scene"); await page.tap("#sheet header button");
  await page.tap("#title"); await page.tap(".room:nth-of-type(5) button:nth-child(2)"); await wait(200); if (await page.locator("#sheet header button").isVisible()) await page.tap("#sheet header button"); await page.waitForFunction(() => window.seen.st[8] === 17, null, { timeout: 12000 });
  await page.tap("#song"); await wait(200); check(await mixer.isVisible(), "and in BUNKER"); const three = "#sheet h3:text-is(\"Mixer\") + div .dial:nth-child"; const a = await S();
  for (const k of [1, 2, 3]) await drag(`${three}(${k})`, [.5, .5], [.8, .5]); const b = await S(); check([0, 1, 2].every((k) => b[ABOUT + EACH * k + 39] > a[ABOUT + EACH * k + 39] + 10), "SPACE, WEIGHT and DEPTH turn");
  await page.tap("#sheet .six button:nth-child(5)"); await wait(300); await page.tap("#sheet .six button:nth-child(5)"); await wait(1500); const c = await S(); check(c[5] === 0 && c[ABOUT + EACH * 4 + 38] === 2, "the one that was alone is still in front when the rest is back"); await shot("9-mixer"); await page.tap("#sheet header button"); }
// what they do by themselves: WANDER sends the patterns out, and at 0 every one is home again
{ await page.tap("#song"); await wait(200); const d = (k) => page.locator("#sheet h3", { hasText: "Habits" }).locator("xpath=following-sibling::div[1]").locator(`.dial:nth-child(${k})`), pull = async (k, by) => { await d(k).scrollIntoViewIfNeeded(); const b = await d(k).boundingBox(), x = b.x + b.width / 2, y = b.y + b.height / 2; await touch("touchStart", [{ x, y }]); for (let i = 1; i <= 12; i++) { await touch("touchMove", [{ x: x + by * i / 12, y }]); await wait(16); } await touch("touchEnd", []); await wait(200); };
  const a = await S(), gone = (s) => [0, 1, 2, 3, 4, 5].reduce((n, l) => n + L(s, l, 44), 0), dial = (s, l) => L(s, l, 39);
  const lin = await d(2).innerText(); check(/7-13 bars/i.test(lin), `LINGER says how many bars (${lin.replace(/\n/g, " ")})`); await pull(1, 170); await pull(2, -170); await pull(3, 170); const b = await S(); check(!dial(a, 4) && !dial(a, 3) && dial(b, 4) > 60 && dial(b, 5) < 20 && dial(b, 3) > 60, `WANDER, LINGER and REACT are off as they come, and turn (${dial(b, 4)}, ${dial(b, 5)}, ${dial(b, 3)})`);
  let far = 0; for (let k = 0; k < 40 && !far; k++) { await wait(500); far = gone(await S()); } await d(1).scrollIntoViewIfNeeded(); await shot("9-habits"); await pull(1, -340); await wait(4500); const c = await S(); check(far > 0 && gone(c) === 0, `patterns stray (${far}) and come home`); await pull(3, -340);
  await pull(4, 340); const e = await S(); let t = 0; for (let k = 0; k < 60 && t > -.5; k++) { await wait(500); t = L(await S(), 5, 45); } await d(4).scrollIntoViewIfNeeded(); await shot("9-two-minds"); const over = await text("#sheet");
  await pull(4, -340); await wait(400); const h = await S(); check(!L(b, 4, 45) && L(e, 4, 45) > 90 && t <= -.5 && /other state: thinner/.test(over) && /stays \d+ bars/.test(over) && L(h, 5, 45) === 0, `TWO MINDS is off as it comes, drifts to its thinner state (${t}), and off again it is home`); await page.tap("#sheet header button"); }
{ await wait(800); const [rms, peak] = await page.evaluate(() => level()); check(rms > .01 && peak <= 1, `it sounds (rms ${rms.toFixed(3)}, peak ${peak.toFixed(2)})`); }
{ await page.tap("#stop"); await wait(3500); const [r] = await page.evaluate(() => level()); await wait(3500); const [q] = await page.evaluate(() => level()); check(r < .008 && q < .001, `pause: quiet: the room rings out (${r.toFixed(5)}, then ${q.toFixed(5)})`); await page.tap("#stop"); await wait(300); }
{ await wait(1300); const a = await S(); await page.reload(); await page.waitForFunction(() => document.querySelector("#title")?.textContent); await wait(300); const said = await text("#anew"); await shot("0-start"); await go(); const z = await S(), at_ = await where(); check(z[8] === 0 && Math.round(z[48]) === opened && at_ === "Roams" && z[40] === a[40], `a reload opens clean, in Generative, with what was kept (${a[40]} envelopes, ${z[40]})`);
  await page.reload(); await page.waitForFunction(() => document.querySelector("#title")?.textContent); await wait(300); await page.tap("#anew"); await page.waitForFunction(() => window.seen?.st && document.getElementById("start").hidden, null, { timeout: 15000 }); await wait(500); const b = await S(); check(/left off/.test(said) && a[8] === b[8] && a[13] === b[13] && a[48] === b[48], `or where it was left: "${said}"`);
  await page.tap("#fresh"); await wait(1200); const c = await S(); check(c[8] === 0 && Math.round(c[48]) === opened && c[40] === a[40], "Fresh: a clean slate, and what was kept is still there"); await page.tap("#undo"); await wait(1200); const d = await S(); check(d[8] === a[8] && Math.round(d[18]) === Math.round(a[18]), "Undo brings yours back"); }
{ let n = 0; for (const m of [0, 1, 2, 3]) { await mode(m); n += await page.evaluate(() => [...document.querySelectorAll("button, .dial b")].filter((b) => b.offsetParent && b.scrollWidth > b.clientWidth + 1).length); } check(!n, `no word is cut (${n})`); }
{ // VECTOR, and the pictures as they were: a tap on the word, and nothing that sounds moves with it
  await mode(2); await page.tap("#secs button:nth-child(1)"); await wait(300);
  const see = () => page.evaluate(() => [document.getElementById("art").textContent, document.documentElement.classList.contains("vector"), JSON.parse(localStorage.getItem("tenement-pocket")).asBefore ?? false, getComputedStyle(document.documentElement).getPropertyValue("--ac")].join()), dials = async () => { const s = await S(); return Array.from({ length: 16 }, (_, k) => s[FIELD + 3 * k]).join(); };   // (as the hand has them: what is heard moves by itself)
  const a = await see(), x = await dials(); await page.tap("#art"); await wait(300); const b = await see(); await shot("as-it-was"); await page.tap("#art"); await wait(300); const c = await see(), y = await dials(); await shot("vector");
  check(a.startsWith("VECTOR,true,false") && b.startsWith("AS IT WAS,false,true") && a === c && x === y, `the pictures: VECTOR, as they were, and VECTOR again (${a}; ${b}; ${c}), and no dial moved (${x}; ${y})`);
  await page.tap("#secs button:nth-child(2)"); await wait(200); check(await page.isHidden("#art"), "the word is out of the envelope's way");
}
{ // just the picture
  await mode(0); await page.tap("#look"); await wait(600);
  const seenNow = await page.evaluate(() => [...document.querySelectorAll("body *")].filter((e) => e.checkVisibility() && !["CANVAS", "MAIN", "SCRIPT"].includes(e.tagName) && e.id !== "back").length), box = await page.locator("#c").boundingBox(), v = page.viewportSize();
  const ink = await page.evaluate(() => { const c = document.getElementById("c"), d = c.getContext("2d").getImageData(0, 0, c.width, c.height).data; let n = 0; for (let k = 3; k < d.length; k += 4) n += d[k] > 40; return n / (d.length / 4); });
  check(!seenNow && Math.abs(box.width - v.width) < 2 && Math.abs(box.height - v.height) < 2 && ink > .02, `just the picture: nothing else on the screen (${seenNow}), all of it drawn on (${Math.round(ink * 100)}% inked)`); await shot("9-picture");
  await touch("touchStart", [{ x: 200, y: 300 }]); await touch("touchEnd", []); await wait(300); check(await page.isVisible("#modes") && await page.isHidden("#back"), "a tap anywhere: the rest is back"); await shot("9-back");
  await touch("touchStart", [await at("#cells .cell:nth-child(1)")]); await wait(600); await touch("touchEnd", []); await wait(200); await page.tap("#look"); await wait(500); await shot("9-picture-solo"); await touch("touchStart", [{ x: 200, y: 300 }]); await touch("touchEnd", []); await wait(300); check((await S())[5] === 1, "one alone has all of it; the tap that ends the picture touches nothing else"); await page.tap("#solo"); await wait(200);
}
{ // the other dials: each to be seen in every sound's picture, and none can break one, whatever it reads (a value under its lowest lost METAL its picture for good, 2026-12-29)
  const r = await page.evaluate(async () => {
    const [{ figure }, { Look }] = await Promise.all([import("./figures.js"), import("./look.js")]), c = document.createElement("canvas"); c.width = c.height = 160; const g = c.getContext("2d", { willReadFrequently: true }), at = [.4, .6, .5, .4, .5, .3, .6, .4];
    const draw = (l, to) => { const look = new Look(); look.ease({ rate: .3, ...to }, 1); look.went = 40; g.clearRect(0, 0, 160, 160); figure(g, l, { v: at, lit: .3, now: 5000, n: 3, since: 300, rx: 74, ry: 74, big: false, u: 1, look }, 80, 80, [230, 120, 80], 1); return g.getImageData(0, 0, 160, 160).data; };
    const least = {}; for (const [k, a, b] of [["tone", { tone: 0 }, { tone: 1 }], ["level", { level: 0 }, { level: 1 }], ["LFO", { depth: 0 }, { depth: 1 }], ["envelope", { left: 1 }, { left: 0, fade: .8 }]]) least[k] = Math.min(...[0, 1, 2, 3, 4, 5].map((l) => { const x = draw(l, a), y = draw(l, b); let n = 0; for (let i = 0; i < x.length; i += 4) n += Math.abs(x[i] - y[i]) + Math.abs(x[i + 1] - y[i + 1]) + Math.abs(x[i + 2] - y[i + 2]) + Math.abs(x[i + 3] - y[i + 3]) > 24; return n; }));
    const k = new Look(), names = ["tone", "push", "long", "level", "depth", "rate", "shape", "attack", "hold", "fade", "left", "start", "lit"]; let whole = true;
    for (const v of [.5, NaN, -9, undefined, 1e9, -Infinity, .5]) { k.ease(Object.fromEntries(names.map((n) => [n, v])), k.at + 16); whole &&= [...names, "went", "thick", "size", "far", "strong"].every((n) => Number.isFinite(k[n])); }
    return { least, whole };
  });
  check(Object.values(r.least).every((n) => n > 60) && r.whole, `a look's dials are seen in all six (points that change, at least: ${Object.entries(r.least).map((e) => e.join(" ")).join(", ")}), and nothing it is given breaks it`); }
{ // six sounds, six pictures: each its own, each of its eight values to be seen in it, and all six drawn well inside a frame
  const r = await page.evaluate(async () => {
    const { figure } = await import("./figures.js"), c = Object.assign(document.createElement("canvas"), { width: 160, height: 160 }), g = c.getContext("2d", { willReadFrequently: true });
    const draw = (l, v) => { g.clearRect(0, 0, 160, 160); figure(g, l, { v, lit: .3, now: 5000, n: 3, since: 200, rx: 74, ry: 74, big: false, u: 1 }, 80, 80, [230, 120, 80], 1); return g.getImageData(0, 0, 160, 160).data.filter((_, k) => (k & 3) === 3); };
    const far = (a, b) => { let n = 0; for (let k = 0; k < a.length; k++) n += Math.abs(a[k] - b[k]) > 40; return n; }, half = Array(8).fill(.5), base = [0, 1, 2, 3, 4, 5].map((l) => draw(l, half)), dials = [], pairs = [];
    for (let l = 0; l < 6; l++) { for (let k = 0; k < 8; k++) dials.push(far(draw(l, half.map((v, i) => i === k ? .1 : v)), draw(l, half.map((v, i) => i === k ? .9 : v)))); for (let m = 0; m < l; m++) pairs.push(far(base[l], base[m])); }
    const t = performance.now(); for (let k = 0; k < 40; k++) for (let l = 0; l < 6; l++) draw(l, half); return { dials, least: Math.min(...pairs), ms: (performance.now() - t) / 40 };
  });
  check(r.least > 2000 && Math.min(...r.dials) > 60, `six pictures: the two most alike differ in ${r.least} of 25600 points; the dial that shows least moves ${Math.min(...r.dials)}; all six drawn in ${r.ms.toFixed(1)} ms`); if (Math.min(...r.dials) <= 60) console.log(r.dials.join(" ")); }
{ const a = await page.locator("#fm").boundingBox(), to = await page.getAttribute("#fm", "href"); check(a.y < 60 && a.x + a.width < 390 && /sketch\/tenement/.test(to), "a link to the FM-1 version, at the top"); }
check((await S())[16] === 0, "no bad samples"); check(!errors.length, `no errors ${errors.join("; ")}`);
{ // lf1m, 2026-12-29: sounds from anywhere, and Change now: by the sixth press all six cells have had another name, the kick too, and the page says which
  await mode(0); await page.evaluate(() => port.postMessage([["ph_do", 2, 12, 0], ["ph_do", 1, 6, 5]])); await wait(3500); await page.evaluate(() => port.postMessage([["ph_do", 1, 7, 3]])); await wait(300);
  const names = () => page.evaluate(() => [...document.querySelectorAll("#cells .big")].map((n) => n.textContent)), first = await names(), had = new Set(); let each = 0, said = "";
  for (let n = 0; n < 8; n++) { const a = await names(); await page.tap("#now"); let b = a; for (let k = 0; k < 40 && b.join() === a.join(); k++) { await wait(100); b = await names(); } if (b.join() !== a.join()) each++; b.forEach((x, l) => x !== a[l] && had.add(l)); await wait(60); if (n === 1) said = await page.evaluate(() => document.querySelector("#gen .dials").dataset.tip); }
  check(each === 8 && had.has(0), `Change now, eight times, from anywhere: ${each} new names, the kick ${had.has(0) ? "too" : "never"} (${first.join(", ")} to ${(await names()).join(", ")})`); check(/ is .* now$| comes in$/.test(said), `and it says so: ${said}`); await wait(500); await shot("11-from-anywhere");
}
await browser.close();
console.log(bad ? `${bad} FAILED` : "all passed"); process.exit(bad ? 1 : 0);
