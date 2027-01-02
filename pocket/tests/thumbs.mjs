// SPDX-License-Identifier: MPL-2.0
// THUMBS played with a real finger (touch events), and pictures of it.   node pocket/tests/thumbs.mjs PAGE_URL [OUTDIR]
import { createRequire } from "node:module";
import { execFileSync } from "node:child_process";
import { writeFileSync } from "node:fs";
const { chromium } = createRequire(import.meta.url)("playwright");
const [url, out = "/tmp"] = process.argv.slice(2), bad = [];
const b = await chromium.launch({ args: ["--autoplay-policy=no-user-gesture-required"] });
const must = (ok, what) => { console.log(ok ? "ok  " : "FAIL", what); if (!ok) process.exitCode = 1; };
async function open(width, height, scale = 2) {
  const c = await b.newContext({ viewport: { width, height }, deviceScaleFactor: scale, hasTouch: true, isMobile: true }), p = await c.newPage(), cdp = await c.newCDPSession(p);
  p.on("pageerror", (e) => bad.push(e.message)); p.on("console", (m) => m.type() === "error" && bad.push(m.text()));
  const touch = (type, x, y) => cdp.send("Input.dispatchTouchEvent", { type, touchPoints: type === "touchEnd" ? [] : [{ x, y }] });
  const S = (f) => p.evaluate(f), wait = (ms) => p.waitForTimeout(ms), shot = (n) => p.screenshot({ path: `${out}/${n}.png` });
  const at = async (col, row) => S(`(() => { const r = cv.getBoundingClientRect(); return [r.left + bx + (${col} + .5) * T, r.top + by + (${row} + .5) * T]; })()`);
  const swipe = async (from, to, steps, ms, rest = 0) => { const [a, d] = [await at(...from), await at(...to)]; await touch("touchStart", ...a); for (let i = 1; i <= steps; i++) { await touch("touchMove", a[0] + (d[0] - a[0]) * i / steps, a[1] + (d[1] - a[1]) * i / steps); await wait(ms); } if (rest) await wait(rest); };
  await p.goto(url); await p.waitForFunction("st && line.length"); await wait(400);
  const on = new Map(), many = (type, ids = [...on.keys()]) => cdp.send("Input.dispatchTouchEvent", { type, touchPoints: ids.map((id) => ({ id, x: on.get(id)[0], y: on.get(id)[1] })) });   // several fingers, each by its number (touchEnd names the ones that go)
  const down = (id, q) => { on.set(id, q); return many("touchStart"); }, move = (id, q) => { on.set(id, q); return many("touchMove"); }, up = async (id) => { await many("touchEnd", [id]); on.delete(id); };
  return { p, S, wait, shot, at, swipe, touch, down, move, up };
}
const turned = "Array.from(st.slice(S.TURN, S.TURN + 12))", cells = "Array.from(st.slice(S.CELL, S.CELL + 96)).join('')", sum = (s) => s.split("").reduce((a, x) => a + Number(x), 0);
async function upright() {
  const o = await open(390, 750), { p, S, wait, shot, at, swipe, touch } = o;
  await shot("1-before"); await p.tap("#start"); await p.waitForFunction("playing"); await wait(600); await shot("2-playing");
  must(await S("ac.state") === "running", "a tap starts it");
  const r = await S("line[face][1][0]"), t0 = await S(turned), c0 = await S(cells);
  await swipe([1, 1], [2.25, 1], 10, 25, 200); await shot("3-drag"); await touch("touchEnd"); await wait(350);
  must(Math.abs((await S(turned))[r] - t0[r]) === 1, "a slow drag over one tile turns the row by one");
  const t1 = await S(turned); await swipe([1, 1], [2.1, 1], 3, 8); await touch("touchEnd"); await wait(40); await shot("4-flick"); await wait(500);
  must(Math.abs((await S(turned))[r] - t1[r]) === 5, "a flick turns it a side and a step"); console.log("    says:", await S("$('says').textContent"));
  must(sum(await S(cells)) === sum(c0), "no hit was lost"); await shot("5-after");
  const col = await S("line[face][4 + 2][0]"), t2 = await S(turned); await swipe([2, 3], [2, 1.9], 5, 12); await touch("touchEnd"); await wait(500);
  must(Math.abs((await S(turned))[col] - t2[col]) === 5, "up a column too");
  const t3 = await S(turned), a = await at(1, 2); await touch("touchStart", ...a); for (let i = 1; i <= 8; i++) { await touch("touchMove", a[0] + i * 8, a[1]); await wait(16); if (i % 3 === 0) { await wait(70); await touch("touchEnd"); await touch("touchStart", a[0] + i * 8, a[1]); } } await wait(150); const mid = await S("fingers[0]?.mode"); await touch("touchEnd"); await wait(300);
  must(mid === "turn" && (await S(turned)).filter((v, i) => v !== t3[i]).length <= 1, "a finger the phone lifts and puts back is one finger");
  const c1 = await S(cells); await p.touchscreen.tap(...await at(3, 3)); await wait(250); must((await S(cells)) !== c1, "a tap lights a tile"); await p.touchscreen.tap(...await at(3, 3)); await wait(250); must((await S(cells)) === c1, "and another puts it out");
  const h = await at(1.5, 1.5); await touch("touchStart", ...h); await wait(450); await touch("touchMove", h[0] + 90, h[1] - 60); await wait(250); await shot("6-lean"); console.log("    says:", await S("$('says').textContent")); await touch("touchEnd"); await wait(200);
  must(await S("(() => { const k = st[S.LIVES + face * 16 + 10]; return st[S.DIAL + 2 * k] > .7 && st[S.DIAL + 2 * k + 1] > .6; })()"), "press and stay bends the sound");
  must((await S(cells)) === c1, "and lights nothing");
  await shot("15-symbol"); await p.tap("#by-side"); await wait(200); must(await S("st[S.BY_SIDE] === 1 && Array.from({ length: 96 }, (_, i) => st[S.LIVES + i] === i >> 4).every(Boolean)") && (await S(cells)) === c1, "Side: every tile is of its side, and none has moved"); await shot("16-side");
  const t4 = await S(turned); await swipe([1, 1], [2.1, 1], 3, 8); await touch("touchEnd"); await wait(500); must(Math.abs((await S(turned))[r] - t4[r]) === 4, "there a flick is a whole side"); await p.tap("#by-symbol"); await wait(200); must(await S("!st[S.BY_SIDE]"), "and Symbol again");
  for (let i = 0; i < 7; i++) await p.locator("#sounds button").nth(i).tap(); await wait(400); must(await S("face") === 5 && await S("st[S.MUTE]") & 64, "the sounds turn the cube, the kick goes off"); await p.locator("#sounds button").nth(0).tap();
  must(await S("st[S.TURNED]") > 0, "something is turned"); await p.tap("#solve");   // (close before the one, it is done in a 16th)
  const glows = p.waitForFunction("flare.filter((v) => v > .05).length > 60", null, { timeout: 9000 }).then(() => true, () => false);
  await p.waitForFunction("!st[S.DOING] && !st[S.TURNED]", null, { timeout: 9000 }); must(true, "and ends with nothing turned"); must(await glows, "the whole cube flares as it lands"); await shot("7-solved");
  await wrecks({ p, S, wait, shot, at, touch });
  await thumbs(o);
  await paths(o);
  await bends(o);
  await sounds(o);
  await S("call('th_turn', 0, 0)"); await wait(150);                         // (a move: Keep makes room for Drift)
  await rolls({ p, S, wait, shot, touch });
  await p.tap("#drift"); await wait(200); must(await S("st[S.DRIFT]") === 1, "Drift is on"); await p.tap("#drift");
  const k = await S("st[S.KIT]"); for (let i = 0; i < 5; i++) { await p.tap("#next"); await wait(1100); await shot(`9-cube-${i}`); } must(await S("st[S.KIT]") === (k + 5) % 6, "Next, five times"); await wait(1200);
  const was = await S("[st[S.KIT], " + cells + "].join()"); await p.reload(); await p.waitForFunction("st && line.length"); must(await S("[st[S.KIT], " + cells + "].join()") === was, "opened again, it is as it was left");
  const small = await S("[...document.querySelectorAll('button, a')].filter((e) => e.id !== 'start' && e.offsetParent).map((e) => [e.textContent, e.getBoundingClientRect()]).filter(([, r]) => r.width < 44 || r.height < 44).map(([w, r]) => `${w} ${r.width}x${r.height}`)"); must(!small.length, `every button is 44 or more ${small}`);
}
async function sounds({ p, S, wait, shot, at, touch }) {                  // the shelves, and a sound dragged onto another
  const tab = (n) => p.locator('#cubes button').nth(n).tap(), row = (i) => p.locator('#sounds button').nth(i), mid = async (i) => { const q = await row(i).boundingBox(); return [q.x + q.width / 2, q.y + q.height / 2]; };
  const drag = async (a, d, pic) => { await touch("touchStart", ...a); for (let i = 1; i <= 8; i++) { await touch("touchMove", a[0] + (d[0] - a[0]) * i / 8, a[1] + (d[1] - a[1]) * i / 8); await wait(16); } if (pic) await shot(pic); await touch("touchEnd"); await wait(250); };
  const worn = "Array.from(st.slice(S.SOUND, S.SOUND + 7))", c0 = await S(cells), w0 = await S(worn), mute = await S("st[S.MUTE]");
  await S("go(5)"); await tab(2); await wait(400); await packs({ p, S, wait, shot, at, touch, worn, c0, w0, row }); await row(6).tap(); await wait(200); await shot("16-sounds"); must(await S("picking && shelf === 3 && $('path').hidden && !$('shelves').hidden"), "Air tapped below: the shelf its own sound is on");
  await p.locator("#shelves button").nth(3).tap(); await wait(150); await p.touchscreen.tap(...await at(0, 0)); await wait(600); await shot("16-tom");
  must(await S("name(5)") === "Tom" && (await S(worn)).filter((c, i) => c !== w0[i]).length === 1, "a tap makes Air a tom, and nothing else"); must((await row(6).textContent()) === "Tom", "and it says so below");
  const a = await at(3, 1), d = await at(1, 1); await touch("touchStart", ...a); for (let i = 1; i <= 5; i++) { await touch("touchMove", a[0] + (d[0] - a[0]) * i / 5, a[1]); await wait(12); } await touch("touchEnd"); await wait(200); must(await S("shelf") === 3 && await S("name(5)") === "Tom", "a flick is the next shelf, and picks nothing");
  await row(0).tap(); await wait(250); must(await S("place() === KICK && shelf === 0 && !(st[S.MUTE] & 64)"), "the kick has a shelf too"); await p.touchscreen.tap(...await at(0, 0)); await wait(400); await shot("16-kick"); must((await S(worn))[6] !== w0[6], "and can be another");
  const h = await at(1.5, 1.5); await touch("touchStart", ...h); await wait(450); await touch("touchMove", h[0] - 70, h[1] - 50); await wait(250); await shot("16-tune"); must((await S("$('says').textContent")).includes("lower, long"), "press and stay: the kick lower and longer"); await touch("touchEnd"); await wait(250); must(await S("dial(KICK)[0] < .3 && dial(KICK)[1] > .6"), "and it stays so");
  const k = (await S(worn))[6], low = (await S(worn))[0]; await drag(await mid(1), await mid(0), "16-swap"); must((await S(worn))[6] === low && (await S(worn))[0] === k, "Low dragged onto the kick: they swap"); must(await S("st[S.MUTE]") === mute, "and none went off"); await drag(await mid(0), await mid(1)); must((await S(worn))[6] === k, "and back");
  const [x, y] = await mid(0); await drag([x, y], [x, y - 36]); must(await S("st[S.LEVEL + 6]") === 6, "up: louder"); await drag([x, y], [x, y + 36]); must(await S("st[S.LEVEL + 6]") === 0 && await S("st[S.MUTE]") === mute, "down: as it was");
  const now = (await S(worn)).join(); await p.tap("#new"); await wait(250); must((await S(worn)).join() === w0.join(), "New: the cube's own"); await p.tap("#new"); await wait(250); must((await S(worn)).join() === now, "New again: mine");
  const big = await S("[...document.querySelectorAll('button')].filter((e) => e.id !== 'start' && e.offsetParent).map((e) => [e.textContent, e.getBoundingClientRect()]).filter(([, r]) => r.width < 44 || r.height < 44 || r.right > innerWidth || r.left < 0).map(([w]) => w)"); must(!big.length, `every button is big enough, and on the screen ${big}`);
  await p.tap("#next"); await wait(1200); const other = (await S(worn)).join(); await p.tap("#new"); await wait(200); must((await S(worn)).join() === other, "a cube that was not touched has nothing to bring back"); for (let i = 0; i < 5; i++) { await p.tap("#next"); await wait(60); } await wait(1300); must((await S(worn)).join() === now, "another cube and back: mine");
  await tab(0); await wait(300); await shot("16-hits"); must((await S(cells)) === c0 && await S("!picking && !$('path').hidden"), "Hits again: every tile as it was"); await S("call('th_came')"); await wait(200);
}
async function packs({ p, S, wait, shot, at, touch, worn, c0, w0, row }) {  // whole kits, recorded ones too
  const tap = async (x, y) => { await p.touchscreen.tap(...await at(x, y)); await wait(350); }, tab = async (i) => { await p.locator("#shelves button").nth(i).tap(); await wait(200); };
  must(await S("shelf === KITS && $('path').hidden && !$('shelves').hidden"), "Sounds opens on the kits"); await p.waitForFunction("st[S.HAVE] === 15", null, { timeout: 8000 }); must(true, "and every recording comes");
  const step = await S("st[S.STEP]"); await tap(0, 0); await shot("17-808"); must(await S("st[S.WHOLE]") === 0 && (await S(worn)).every((c, i) => c !== w0[i]), "one tap: all seven are the 808's"); await wait(300); must(await S("st[S.STEP]") !== step && (await S(cells)) === c0, "and the pattern plays on, as it was");
  await tap(1, 0); await tap(2, 0); await shot("17-dirt"); await tap(3, 0); await shot("17-hats"); must(await S("st[S.WHOLE]") === 3 && await S("[0,1,2,3,4].every((k) => name(k) === 'Hats')"), "All hats: every mark is a hat");
  await tap(0, 1); must(await S("st[S.WHOLE]") === 4, "and ours"); const pen = await S("st[S.MUTE]"); await row(2).tap(); await wait(200); must(await S("st[S.MUTE]") === pen && await S("shelf !== KITS"), "a place tapped below opens its own shelf, and nothing goes off");
  await tab(5); must(await S("shelf") === 4, "Samples: the 808's"); await shot("17-samples"); await tab(5); must(await S("shelf") === 5, "again: the 909's"); await tap(0, 0); must((await S(worn))[1] === await S("own.th_shelf(80)"), "one of them on its own"); await tab(0); await shot("17-mine"); must(await S("st[S.WHOLE] === -1 && kitAt(15) === own.th_wholes()"), "then the kit is mine, on the last tile");
  const mine = (await S(worn)).join(); await tap(1, 0); await tap(3, 3); must((await S(worn)).join() === mine, "another, and Mine brings it back");
  const a = await at(1, 1), d = await at(3, 1); await touch("touchStart", ...a); for (let i = 1; i <= 5; i++) { await touch("touchMove", a[0] + (d[0] - a[0]) * i / 5, a[1]); await wait(12); } await touch("touchEnd"); await wait(200); must(await S("shelf") === 6, "a flick goes round to the samples"); await shot("17-dirt-hats");
  await S("call('th_came')"); await wait(250); must((await S(worn)).join() === w0.join(), "New: the cube's own"); await p.locator("#says").evaluate((e) => { e.textContent = ""; });
}
async function wrecks({ p, S, wait, shot, at, touch }) {
  const home = await S(cells), mid = async (id) => { const q = await p.locator(id).boundingBox(); return [q.x + q.width / 2, q.y + q.height / 2]; }, w = await mid("#wreck");
  const go = async (...to) => { let from = w; for (const c of to) { for (let i = 1; i <= 6; i++) { await touch("touchMove", from[0] + (c[0] - from[0]) * i / 6, from[1] + (c[1] - from[1]) * i / 6); await wait(14); } from = c; } };
  const into = [await at(2, 3), await at(2, 1), await at(0, 1), await at(1, 2)];
  await touch("touchStart", ...w); await wait(120); await shot("8-held"); await go(...into); await wait(60); must((await S(cells)) !== home && await S("st[S.DOING]") === 3, "Wreck, held and slid up, wrecks it"); must(await S("$('ask').hidden"), "and nothing is asked yet");
  await touch("touchEnd"); await touch("touchStart", ...into[3]); await wait(150); must(await S("!!grip && st[S.DOING] === 3"), "a thumb the phone loses and gives back still has it"); await shot("8-wrecked");
  const ended = await S(cells); await touch("touchEnd"); await wait(3500); must((await S(cells)) === ended && await S("!$('ask').hidden && $('drift').hidden && $('solve').hidden"), "let go: it stays, and Keep and Undo wait"); await shot("8-ask");
  await p.tap("#undo"); await wait(900); must((await S(cells)) === home && await S("$('ask').hidden && !$('drift').hidden"), "Undo: as it was"); await shot("8-home");
  await touch("touchStart", ...w); await go(...into); await wait(60); const m = await S(cells); await touch("touchEnd"); await p.waitForFunction("!$('ask').hidden"); await p.tap("#keep"); await wait(700); must((await S(cells)) === m && m !== home && await S("$('ask').hidden"), "Keep: just as it was when let go"); await p.tap("#solve"); await p.waitForFunction("!st[S.DOING] && !st[S.TURNED]", null, { timeout: 9000 }); must((await S(cells)) === home, "and Solve takes it back");
  await p.tap("#wreck"); await wait(900); await wait(2500); must((await S(cells)) === home && !await S("st[S.DOING]") && await S("$('ask').hidden"), "tapped: nothing moves, and nothing is asked"); await touch("touchStart", ...w); await go(...into); await touch("touchEnd"); await p.waitForFunction("!$('ask').hidden"); await p.tap("#hand"); await wait(150); await shot("8-ask-left"); await p.tap("#hand"); await p.tap("#undo"); await wait(900); must((await S(cells)) === home, "and Undo on the other side");
  const x = async () => (await mid("#next"))[0], r = await x(); await p.tap("#hand"); await wait(150); must((await x()) < r - 150, "the hand button brings Next to the other side"); await shot("8-left"); await p.tap("#hand");
}
async function thumbs({ p, S, wait, shot, at, down, move, up }) {            // both of them
  const mid = async (id) => { const q = await p.locator(id).boundingBox(); return [q.x + q.width / 2, q.y + q.height / 2]; }, tap = async (id, q) => { await down(id, q); await wait(50); await up(id); await wait(160); };
  const slide = async (id, a, b, n, ms) => { for (let i = 1; i <= n; i++) { await move(id, [a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n]); await wait(ms); } }, hit = (c) => S(`st[S.CELL + face * 16 + ${c}]`);
  const home = await S(cells), w = await mid("#wreck"), a = await at(3, 3), b = await at(3, 1);
  await down(1, w); await wait(100); await slide(1, w, a, 8, 14); await slide(1, a, b, 6, 14); const mess = await S(cells), h = await hit(4);
  await tap(2, await at(0, 1)); must((await hit(4)) !== h && await S("st[S.DOING] === 3 && !!grip"), "one thumb wrecks, the other taps a tile"); await shot("17-two");
  await tap(2, await at(0, 1)); must((await S(cells)) === mess, "and taps it out again"); await tap(2, await at(1, 2));
  const r = await S("line[face][3][0]"), t0 = await S(turned), c = await at(0, 3), d = await at(1.2, 3); await down(2, c); await slide(2, c, d, 8, 20); await wait(150); await up(2); await wait(200); must(Math.abs((await S(turned))[r] - t0[r]) === 1 && await S("st[S.DOING]") === 3, "or drags a row");
  const m = await S("st[S.MUTE]"); await tap(2, await mid("#sounds button:first-child")); must((await S("st[S.MUTE]")) !== m, "or puts the kick out"); await tap(2, await mid("#sounds button:first-child"));
  await tap(2, await mid("#next")); must(await S("st[S.DOING] === 3 && st[S.NEXT] < 0"), "a faded button does nothing"); const end = await S(cells); await up(1); await wait(300); must((await S(cells)) === end && await S("!$('ask').hidden"), "let go: all of it stays");
  await p.tap("#undo"); await wait(900); must((await S(cells)) === home, "and one Undo takes all of it back");
  const q = await at(0, 0), z = await at(3, 3), k = await S("st[S.LIVES + face * 16]"), t3 = await hit(15); await down(1, q); await wait(450); await slide(1, q, [q[0] + 60, q[1] + 30], 5, 16); await tap(2, z); must((await hit(15)) !== t3 && await S(`leaner()?.sound === ${k} && st[S.DIAL + 2 * ${k}] > .6`), "one bends a sound, the other taps a tile"); await shot("18-bend-tap");
  await tap(2, z); await up(1); await wait(200); must(!(await S("fingers.length")), "and none is left behind");
  const e = [await at(0, 0), await at(0, 2)], g2 = [await at(1.1, 0), await at(1.1, 2)], r2 = await S("[line[face][0][0], line[face][2][0]]"), t4 = await S(turned); await down(1, e[0]); await down(2, e[1]); for (let i = 1; i <= 8; i++) for (const f of [0, 1]) { await move(f + 1, [e[f][0] + (g2[f][0] - e[f][0]) * i / 8, e[f][1]]); await wait(14); } await wait(150); await shot("19-rows"); await up(1); await up(2); await wait(300);
  const t5 = await S(turned); must(r2.every((x) => Math.abs(t5[x] - t4[x]) === 1), "two rows at once"); must(!(await S("fingers.length")), "and both are let go");
}
async function bends({ p, S, wait, shot, swipe, touch }) {               // the second cube: drawn on, thrown, and the first one left alone
  const drawn = "Array.from(st.slice(S.BEND, S.BEND + 96)).map((v) => Math.round(v * 100)).join()", two = (i) => p.locator("#cubes button").nth(i).tap(), side_ = "Array.from(st.slice(S.BEND + face * 16, S.BEND + face * 16 + 16)).map((v) => Math.round(v * 100))";
  const c0 = await S(cells), t0 = await S(turned); await two(1); await wait(250); must(await S("bending"), "Bends: the second cube is under the thumb"); await shot("30-bends");
  await swipe([0, 1.3], [3, .7], 14, 30, 60); await shot("31-draw"); await touch("touchEnd"); await wait(200); const r = await S(side_);
  must(r[4] < -30 && r[7] > 40 && r[5] <= r[6] && r.every((v, i) => (i >> 2) === 1 || !v), `a stroke along a row draws that row, and no other (${r.slice(4, 8)})`); must((await S(cells)) === c0 && (await S(turned)).join() === t0.join(), "no tile lights or turns");
  await swipe([2, 3], [2, 2.6], 8, 45, 60); await touch("touchEnd"); await wait(150); must((await S(side_))[14] > 60, "one tile, pushed up like a fader");
  const d = await S(drawn), l = "line[face][1][0]", b0 = await S(`st[S.BEND_TURN + ${l}]`); await swipe([1, 1], [2.1, 1], 3, 8); await touch("touchEnd"); await wait(500); must(Math.abs((await S(`st[S.BEND_TURN + ${l}]`)) - b0) === 4 && (await S(drawn)).split(",").sort().join() === d.split(",").sort().join(), "a flick throws the row a side on, with nothing drawn on it"); await shot("32-thrown");
  await swipe([-.6, 1], [.45, 1], 10, 30, 200); await touch("touchEnd"); await wait(300); must(Math.abs((await S(`st[S.BEND_TURN + ${l}]`)) - b0) === 5, "by its edge it goes a tile at a time");
  await swipe([0, 0], [3, 3], 14, 25, 60); await touch("touchEnd"); await wait(150);
  const e = await S(drawn); await p.tap("#new"); await wait(250); must(!(await S(side_)).some(Boolean) && (await S(cells)) === c0, "New there: all as they came, the tiles stay"); await p.tap("#new"); await wait(250); must((await S(drawn)) === e, "New again: as drawn");
  must((await S(cells)) === c0 && (await S(turned)).join() === t0.join(), "through all that the first cube stood still"); await two(0); await wait(250); await shot("33-hits"); must(!await S("bending"), "and Hits is the first one again");
}
async function paths({ p, S, wait, shot, at }) {                              // one playhead on a line
  const pick = (w) => p.locator("#path button", { hasText: w }).tap(), was = await S(cells), head = () => S("st[S.HEAD]");
  await pick("Around"); await wait(700); const a = await head(); await shot("20-around"); await wait(900); must(a >= 0 && a !== await head() && await S("st[S.PATH]") === 1, "Around: one playhead, and it moves");
  await pick("Snake"); await wait(1500); await shot("21-snake"); must(await S("st[S.PATH] === 2 && st[S.HEAD] >= 0"), "Snake too"); must((await S(cells)) === was, "and no tile has changed");
  await p.tap("#new"); await pick("Mine"); await wait(300); must((await S("$('says').textContent")).startsWith("Tap tiles"), "Mine: it says what it waits for"); await wait(3500); await shot("22-mine-empty");
  for (const q of [[0, 0], [1, 1], [3, 1], [2, 2], [2, 3], [0, 3]]) { await p.touchscreen.tap(...await at(...q)); await wait(160); } await wait(1200); await shot("23-mine"); must((await S("Array.from(st.slice(S.ORDER + face * 16, S.ORDER + face * 16 + 16)).join()")) === "1,0,0,0,0,2,0,3,0,0,4,0,6,0,5,0", "tiles tapped are played in that order");
  await p.touchscreen.tap(...await at(3, 1)); await wait(200); must(await S("st[S.ORDER + face * 16 + 7] === 0 && st[S.ORDER + face * 16 + 10] === 3"), "tapped again, it is off the path");
  const order = "Array.from(st.slice(S.ORDER, S.ORDER + 96)).join()", o0 = await S(order), n0 = sum(await S(cells)); must(await S("$('order').classList.contains('on') && !$('ask').hidden"), "Keep and Undo wait"); await p.tap("#keep"); await wait(200); await p.touchscreen.tap(...await at(1, 1)); await wait(200);
  must((await S(order)) === o0 && sum(await S(cells)) < n0, "Keep: now a tap puts a tile out, and it stays in the order"); await p.touchscreen.tap(...await at(0, 2)); await wait(200); must((await S(order)) === o0, "one that is not in it lights, and stays out of it"); await shot("25-kept");
  await p.tap("#order"); await wait(200); must(await S("st[S.ORDERING] === 1 && !$('ask').hidden"), "Order: on, with Keep and Undo"); await p.touchscreen.tap(...await at(3, 3)); await wait(200); must((await S(order)) !== o0, "a tap changes the order"); await shot("26-ordering"); await p.tap("#undo"); await wait(200); must((await S(order)) === o0 && await S("$('ask').hidden"), "Undo: as it was");
  await pick("All"); await p.tap("#new"); await p.tap("#new"); await wait(300); must(await S("st[S.PATH] === 0 && st[S.HEAD] === -1"), "and All again");
}
async function rolls({ p, S, wait, shot, touch }) {                           // the small cube under the thumb, and New
  const c = await S("(() => { const r = cv.getBoundingClientRect(); return [r.left + cubeX, r.top + cubeY, cubeR * 4]; })()"), go = async (dx, dy, steps, ms, rest = 0) => { await touch("touchStart", c[0], c[1]); for (let i = 1; i <= steps; i++) { await touch("touchMove", c[0] + dx * i / steps, c[1] + dy * i / steps); await wait(ms); } if (rest) await wait(rest); };
  await p.locator("#sounds button").nth(1).tap(); await wait(600); const was = await S(cells);
  await go(-120, 0, 12, 20, 150); await shot("13-roll"); await touch("touchEnd"); await wait(500); must(await S("face") === 1, "the small cube rolls under the thumb, and the side to the right comes");
  await go(60, 0, 3, 10); await touch("touchEnd"); await wait(500); must(await S("face") === 0, "flicked, back"); await go(0, 120, 12, 20, 150); await touch("touchEnd"); await wait(500); must(await S("face") === 4, "down: the top"); await go(-110, 0, 12, 20, 150); await touch("touchEnd"); await wait(500); must(await S("face") === 1, "and off the top, sideways");
  await p.locator("#sounds button").nth(1).tap(); await wait(600); const q = await S("(() => { const r = cv.getBoundingClientRect(), t = seen.find(([, c]) => c >> 4 === 1)[0]; return [r.left + (t[0][0] + t[2][0]) / 2, r.top + (t[0][1] + t[2][1]) / 2]; })()"); await p.touchscreen.tap(...q); await wait(500); must(await S("face") === 1, "a tap on a side of it goes there"); must((await S(cells)) === was, "and none of that turned a row");
  await p.tap("#new"); await wait(300); must(!sum(await S(cells)), "New: empty"); await shot("14-new"); await p.tap("#new"); await wait(300); must((await S(cells)) === was, "New again: back");
}
async function short() {                                                    // a phone with the browser's bars in the way
  const { p, S, shot, wait } = await open(390, 640);
  await p.tap("#start"); await p.waitForFunction("playing"); await wait(500); await shot("24-short"); must(await S("$('path').getBoundingClientRect().bottom < cv.getBoundingClientRect().top + by - PEEK"), "a short one: the paths are over the tiles, not on them");
  await p.tap("#path button:nth-child(4)"); await wait(300); must(await S("(() => { const o = $('order').getBoundingClientRect(), on = (i) => { const r = $(i).getBoundingClientRect(); return o.left < r.right && r.left < o.right && o.top < r.bottom && r.top < o.bottom; }; return !on('path') && !on('by') && !on('says'); })()"), "and Order beside them"); await shot("24-short-mine");
}
async function far() {                                                      // Safari zoomed out to 50%: a phone that says it is twice as wide
  const { p, S, wait, shot, swipe, touch } = await open(880, 1660, 1);                     // (at 2 this computer draws it too slowly for a flick)
  await p.tap("#start"); await p.waitForFunction("playing"); await wait(500); must(await S("T > 180 && $('next').getBoundingClientRect().height > 100"), "zoomed out, the tiles and the buttons are as big as ever");
  const r = await S("line[face][1][0]"), t0 = await S(turned); await swipe([1, 1], [2.1, 1], 3, 8); await touch("touchEnd"); await wait(500); must(Math.abs((await S(turned))[r] - t0[r]) === 5, "and a flick is a flick"); await shot("12-far");
}
async function session() {                                                  // shared while it stands still, and played again by tools/session.mjs to the same numbers
  const { p, S, wait, shot, at, swipe, touch } = await open(390, 750), N = (i) => p.locator("#sounds button").nth(i).tap(), texts = () => S("$('session').innerText");
  must(!(await texts()).trim(), "nothing played yet, nothing to share");
  await S("navigator.canShare = () => true, navigator.share = async ({ files }) => { window.shared = [files[0].name, await files[0].text()]; }");
  await p.tap("#start"); await p.waitForFunction("playing"); await wait(500);
  await swipe([1, 1], [2.1, 1], 3, 8); await touch("touchEnd"); await wait(400); await p.tap("#drift"); await swipe([0, 2], [1.2, 2], 3, 8); await touch("touchEnd"); await wait(300);
  const h = await at(1.5, 1.5); await touch("touchStart", ...h); await wait(450); for (let i = 1; i < 9; i++) await touch("touchMove", h[0] + 9 * i, h[1] - 7 * i); await touch("touchEnd");
  await p.tap("#cubes button:nth-child(3)"); await wait(300); await p.touchscreen.tap(...await at(0, 0)); await p.waitForFunction("st[S.HAVE] > 0"); await wait(600); await N(5); await p.tap("#cubes button:nth-child(1)");
  const w = await S("(() => { const r = $('wreck').getBoundingClientRect(); return [r.left + 30, r.top + 20]; })()"); await touch("touchStart", ...w); await wait(200); await touch("touchMove", ...await at(1, 3)); await touch("touchMove", ...await at(2, 1)); await wait(300); await touch("touchEnd");
  await p.tap("#path button:nth-child(3)"); await p.tap("#by-side"); await wait(700);
  await p.tap("#stop"); await wait(500); await shot("25-share"); const had = await S("Array.from(st)"); must(/Share session/.test(await texts()) && !/before/.test(await texts()), "Stop, and there it is to share");
  await p.tap("#share"); await wait(300); const [name, t] = await S("window.shared"), file = `${out}/session.txt`; writeFileSync(file, t); must(!await S("playing"), "sharing does not start it");
  const end = [...t.matchAll(/^(\d+)[:~]|\s(\d+)~/gm)].reduce((a, m) => a + Number(m[1] ?? m[2]), 0), got = JSON.parse(execFileSync("node", ["tools/session.mjs", file, "--site", process.env.SITE ?? "build/pocket/site", "--state", String(end)], { maxBuffer: 1 << 26 }));
  const off_ = had.filter((v, i) => Math.abs(v - got[i]) > 1e-6).length;
  must(/^thumbs-session-.*\.txt$/.test(name) && /build \w+, commit \w+/.test(t) && !off_ && got.length === had.length, `the session, ${t.length} bytes, plays again the same: ${off_} of ${had.length} numbers off`);
  await p.reload(); await p.waitForFunction("st && log"); await wait(300); must(/Share session/.test(await texts()), "opened again: the last one is still there"); await shot("26-before");
  await p.tap("#start"); await p.waitForFunction("playing"); await wait(400); await p.touchscreen.tap(...await at(0, 3)); await wait(300); await p.tap("#stop"); await wait(300); must(/the one before/.test(await texts()), "and beside the new one, the one before"); await shot("27-three");
  for (const [width, height] of [[320, 568], [390, 640], [750, 342], [844, 390]]) { await p.setViewportSize({ width, height }); await wait(300); if (width === 750) await shot("28-wide");
    must(await S("(() => { const r = [...document.querySelectorAll('#session button, #start > *:not(#session)')].filter((e) => e.offsetWidth).map((e) => e.getBoundingClientRect()); return r.length > 4 && r.every((a, i) => a.left >= 0 && a.top >= 0 && a.right <= innerWidth && a.bottom <= innerHeight && r.every((b, j) => j <= i || a.right <= b.left + 1 || b.right <= a.left + 1 || a.bottom <= b.top + 1 || b.bottom <= a.top + 1)); })()"), `${width} x ${height}: each on the screen, none on another`); }
}
async function wide() {
  const { p, S, wait, shot, swipe, touch } = await open(750, 342);
  await p.tap("#start"); await p.waitForFunction("playing"); await wait(500); const r = await S("line[face][2][0]"), t0 = await S(turned);
  await swipe([2, 2], [1, 2], 3, 8); await touch("touchEnd"); await wait(500); must(Math.abs((await S(turned))[r] - t0[r]) === 5, "on its side: a flick"); await shot("10-wide"); await p.locator("#path button", { hasText: "Mine" }).tap(); await wait(200); must(await S("st[S.PATH]") === 3 && await S("$('path').getBoundingClientRect().right < cv.getBoundingClientRect().left + bx - 10"), "the paths are there too, beside the tiles"); await p.locator("#path button", { hasText: "All" }).tap(); await p.tap("#hand"); await wait(250); await shot("11-wide-left");
  must(await S("document.documentElement.scrollHeight <= innerHeight && [...document.querySelectorAll('button, a')].every((e) => { const q = e.getBoundingClientRect(); return q.bottom <= innerHeight + 1 && q.right <= innerWidth + 1; })"), "and everything is on the screen");
}
await upright(); await wide(); await far(); await short(); await session();
console.log(bad.length ? bad : "no errors"); if (bad.length) process.exitCode = 1;
await b.close();
