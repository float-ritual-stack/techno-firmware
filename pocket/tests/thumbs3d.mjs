// SPDX-License-Identifier: MPL-2.0
// THUMBS 3D played with real fingers (touch events), one and two at a time, and pictures of it.   node pocket/tests/thumbs3d.mjs PAGE_URL [OUTDIR]
import { createRequire } from "node:module";
import { execFileSync } from "node:child_process";
import { writeFileSync } from "node:fs";
const { chromium } = createRequire(import.meta.url)("playwright");
const [url, out = "/tmp"] = process.argv.slice(2), bad = [];
const b = await chromium.launch({ args: ["--autoplay-policy=no-user-gesture-required", "--use-gl=angle", "--use-angle=swiftshader", "--enable-unsafe-swiftshader"] });
const must = (ok, what) => { console.log(ok ? "ok  " : "FAIL", what); if (!ok) process.exitCode = 1; };
const sum = (a) => a.reduce((x, y) => x + y, 0), same = (a, c) => a.join() === c.join();

async function open(width, height, scale = 1, sharp = .12) {
  const c = await b.newContext({ viewport: { width, height }, deviceScaleFactor: scale, hasTouch: true, isMobile: true }), p = await c.newPage(), cdp = await c.newCDPSession(p), on = new Map();
  p.on("pageerror", (e) => bad.push(e.message)); p.on("console", (m) => m.type() === "error" && bad.push(m.text()));
  await p.goto(url); await p.evaluate(async () => { const id = new URL(document.querySelector("script[src]").src).search; window.T = await import(`./state.js${id}`); });
  await p.waitForFunction("T.it.st && T.line.length"); await p.evaluate((s) => { T.it.sharp = s; T.it.cube.size(); }, sharp); await p.waitForTimeout(400);
  const S = (f) => p.evaluate(f), wait = (ms) => p.waitForTimeout(ms), many = (type, ids = [...on.keys()]) => cdp.send("Input.dispatchTouchEvent", { type, touchPoints: ids.map((id) => ({ id, x: on.get(id)[0], y: on.get(id)[1] })) });
  const o = {
    p, S, wait, shot: async (n) => { await p.evaluate(() => { T.it.sharp = 1; T.it.cube.size(); }); await wait(350); await p.screenshot({ path: `${out}/3d-${n}.png` }); await p.evaluate((s) => { T.it.sharp = s; T.it.cube.size(); }, sharp); await wait(60); },   // (this computer draws without a graphics chip: sharp only for a picture)
    get: (at, n = 1) => S(`Array.from(T.it.st.slice(T.S.${at}, T.S.${at} + ${n}))`), one: async (at) => (await o.get(at))[0],
    at: (col, row, f = "T.it.face") => S(`(() => { const r = T.$("c").getBoundingClientRect(), q = T.it.cube.shown(T.it.cube.point(${f}, ${col} + .5, ${row} + .5)); return [r.left + q.x, r.top + q.y]; })()`),
    mid: async (id) => { const q = await p.locator(id).boundingBox(); return [q.x + q.width / 2, q.y + q.height / 2]; },
    down: (id, q) => { on.set(id, q); return many("touchStart"); }, move: (id, q) => { on.set(id, q); return many("touchMove"); }, up: async (id) => { await many("touchEnd", [id]); on.delete(id); },
    slide: async (id, a, d, n, ms) => { for (let i = 1; i <= n; i++) { await o.move(id, [a[0] + (d[0] - a[0]) * i / n, a[1] + (d[1] - a[1]) * i / n]); await wait(ms); } },
    tap: async (id, q) => { await o.down(id, q); await wait(50); await o.up(id); await wait(220); },
    drag: async (a, d) => { await o.down(1, a); await o.slide(1, a, d, 10, 25); await wait(200); await o.up(1); await wait(350); },
    flick: async (a, d) => {                                                // (it isn't drawn meanwhile, or this computer is too slow for a flick)
      await o.dark(true); await o.down(1, a); await o.slide(1, a, d, 3, 8); await o.up(1); await o.dark(false); await wait(450);
    },
    dark: async (on) => { await S(on ? "(() => { const c = T.it.cube; window.F = c.frame; c.frame = () => {}; })()" : "T.it.cube.frame = F; 0"); await wait(60); },
    start: async () => { await p.tap("#start"); await p.waitForFunction("T.it.playing"); await wait(900); },
  };
  return o;
}
const ringOf = (o, l, f = "T.it.face") => o.S(`T.line[${f}][${l}][0]`), moved = (a, c) => c.map((v, i) => v - a[i]);

async function rows(o) {                                                    // one finger on the cube
  const { S, at, get, one, shot, wait } = o, c0 = await get("CELL", 96), r = await ringOf(o, 1), t0 = await get("TURN", 12);
  await o.drag(await at(1, 1), await at(2.25, 1)); const d = moved(t0, await get("TURN", 12)); must(Math.abs(d[r]) === 1 && sum(d.map(Math.abs)) === 1, "a slow drag over one tile turns that row by one, and no other");
  const t1 = await get("TURN", 12); await o.flick(await at(1, 1), await at(2.2, 1)); must(Math.abs(moved(t1, await get("TURN", 12))[r]) === 5, "a flick turns it a side and a step"); await shot("2-flicked");
  const col = await ringOf(o, 6), t2 = await get("TURN", 12); await o.flick(await at(2, 3), await at(2, 1.8)); must(Math.abs(moved(t2, await get("TURN", 12))[col]) === 5, "up a column too");
  must(sum(await get("CELL", 96)) === sum(c0), "no hit was lost");
  const c1 = await get("CELL", 96); await o.tap(1, await at(3, 3)); must(!same(await get("CELL", 96), c1), "a tap lights a tile, or puts it out"); await o.tap(1, await at(3, 3)); must(same(await get("CELL", 96), c1), "and again: as it was");
  const h = await at(1, 2); await o.down(1, h); await wait(450); await o.move(1, [h[0] + 80, h[1] - 50]); await wait(300); await shot("3-lean"); console.log("    says:", await S("T.$('says').textContent")); await o.up(1); await wait(300);
  const k = await S("T.livesAt(T.it.face * 16 + 9)"), dial = await get("DIAL", 12); must(dial[2 * k] > .7 && dial[2 * k + 1] > .6 && same(await get("CELL", 96), c1), "press and stay bends the sound, and lights nothing"); must(await one("DOING") === 0, "nothing else goes on");
}
async function side(o) {                                                    // the sides beside it, and rolling it
  const { S, at, get, shot, wait } = o, face = await S("T.it.face"), all = await S("T.it.cube.sides().map((q) => q.f)"), far = all.find((f) => f !== face); must(all.length === 3, `three sides in view (${all.map((f) => f + 1)})`);
  const t0 = await get("TURN", 12), two = await Promise.all([at(0, 1, far), at(3, 1, far)]), long = await S(`T.line[${far}].map((l) => l[0])`); await o.drag(two[0], two[1]); const d = moved(t0, await get("TURN", 12)); must(d.some(Boolean) && d.every((v, i) => !v || long.includes(i)), "a side that is seen at an angle turns under a finger too");
  const c0 = await get("CELL", 96); await o.tap(1, await at(1, 1, far)); await wait(700); must(await S("T.it.face") === far && same(await get("CELL", 96), c0), "a tap on it brings it to the front, and lights nothing"); await shot("4-side");
  const r = await S("(() => { const r = T.$('c').getBoundingClientRect(); return [r.left, r.top, r.width, r.height]; })()"), edge = [r[0] + 12, r[1] + r[3] - 12], t1 = await get("TURN", 12);
  await o.down(1, edge); await o.slide(1, edge, [edge[0] + 220, edge[1]], 12, 20); await wait(120); await shot("5-rolling"); await o.up(1); await wait(800); must(await S("T.it.face") !== far && same(await get("TURN", 12), t1), "beside the cube a drag rolls it, and turns no row");
  for (const f of [1, 2, 3, 4, 5, 0]) { await o.p.locator("#sounds button").nth(f + 1).tap(); await wait(700); const ok = await S(`T.it.face === ${f} && T.it.cube.pick(...(() => { const q = T.it.cube.shown(T.it.cube.point(${f}, .5, .5)); return [q.x, q.y]; })()).cell === ${f * 16}`); if (!ok) must(false, `side ${f + 1} comes to the front, its first tile where it is drawn`); } must(!(await o.one("MUTE")), "each of the six comes when its sound is tapped, and none goes off");
}
async function two(o) {                                                     // both thumbs
  const { S, at, get, one, shot, wait, slide, down, up } = o, a = [await at(0, 0), await at(0, 2)], d = [await at(1.2, 0), await at(1.2, 2)], r = [await ringOf(o, 0), await ringOf(o, 2)], t0 = await get("TURN", 12);
  await o.dark(true); await down(1, a[0]); await down(2, a[1]); for (let i = 1; i <= 8; i++) { for (const f of [0, 1]) await o.move(f + 1, [a[f][0] + (d[f][0] - a[f][0]) * i / 8, a[f][1] + (d[f][1] - a[f][1]) * i / 8]); await wait(20); } await o.dark(false); await wait(150); await shot("6-two"); await up(1); await up(2); await wait(300);
  const q = moved(t0, await get("TURN", 12)); must(r.every((x) => Math.abs(q[x]) === 1) && sum(q.map(Math.abs)) === 2, "two rows at once, one for each thumb");
  const home = await get("CELL", 96), w = await o.mid("#wreck"), into = [await at(2, 3), await at(2, 1), await at(0, 1), await at(1, 2)];
  await down(1, w); await wait(120); let from = w; for (const c of into) { await slide(1, from, c, 6, 14); from = c; } await wait(80); must(!same(await get("CELL", 96), home) && await one("DOING") === 3, "Wreck, held and slid up, wrecks it"); await shot("7-wreck");
  const mess = await get("CELL", 96), z = await at(3, 3); await o.tap(2, z); must(!same(await get("CELL", 96), mess) && await one("DOING") === 3, "the other thumb taps a tile meanwhile"); const end = await get("CELL", 96);
  await up(1); await wait(700); must(same(await get("CELL", 96), end) && await S("!T.$('ask').hidden"), "let go: it stays, and Keep and Undo wait"); await shot("8-ask"); await o.p.tap("#undo"); await wait(900); must(same(await get("CELL", 96), home) && await S("T.$('ask').hidden"), "Undo: as it was");
}
async function plans(o) {                                                   // how it is read, and how it drifts
  const { p, get, one, shot, wait, at } = o, nth = (id, i) => p.locator(`#${id} button`).nth(i).tap(), c0 = await get("CELL", 96), still = await get("TURN", 12); must(await one("WHO") === 1 && await one("WHEN") === 0, "Drift begins with one row after the other, by the bar");
  for (let i = 1; i < 8; i++) { await nth("ways", i); await wait(150); if (await one("WAY") !== i) must(false, `way ${i}`); } await nth("sides", 1); await wait(900); await shot("9-pairs"); must(await one("WAY") === 7 && await one("SIDES") === 1, "eight ways across a side, and the sides in pairs");
  const sides = new Set(); for (let i = 0; i < 30; i++) { sides.add((await get("HEADS", 6)).map((c) => c >= 0 ? c >> 4 : "").join("")); await wait(130); } must([...sides].every((s) => ["01", "23", "45", ""].includes(s)) && sides.size > 1, `1 and 2 together, then the next two (${[...sides].join(" ")})`);
  must(same(await get("CELL", 96), c0) && same(await get("TURN", 12), still), "and through all of that no row has moved"); await nth("ways", 0); await nth("sides", 0);
  await p.tap("#drift"); await wait(300); await shot("10-drift"); await nth("when", 1); await o.flick(await at(0, 0), await at(1.2, 0)); await o.flick(await at(0, 2), await at(1.2, 2)); const t = []; for (let i = 0; i < 40; i++) { t.push(await get("TURN", 12)); await wait(60); }
  const went = t.slice(1).map((q, i) => moved(t[i], q).flatMap((v, k) => (v ? [k] : []))).filter((q) => q.length); must(went.length > 2 && went.every((q) => q.length === 1) && went.every((q, i) => !i || q[0] !== went[i - 1][0]), `Drift, in turn, by the beat: one row, then the other (${went.join(" ")})`);
  await p.tap("#drift"); await wait(300); const u = await get("TURN", 12); await wait(1200); must(same(await get("TURN", 12), u), "off: it holds still");
}
async function trails(o) {                                                  // what a hit and a turned row leave on the picture
  const { p, S, at, shot, wait } = o, nth = (id, i) => p.locator(`#${id} button`).nth(i).tap(); await nth("ways", 0);
  const seen = []; for (let i = 0; i < 25; i++) { seen.push(await S("Array.from(T.it.trail).flatMap((v, c) => v > .3 ? [[T.it.st[T.S.CELL + c], T.line[c >> 4].findIndex((l) => l[0] === T.it.tail[c] >> 1) < 4]] : [])")); await wait(60); }
  must(seen.flat().length > 5 && seen.flat().every(([lit, across]) => lit && across), `a hit leaves a trail, along the way it was read (${seen.flat().length} seen)`); await S("T.it.spun.fill(0)");
  const r = await ringOf(o, 2), a = await at(1, 2), d = await at(2.25, 2); await o.down(1, a); await o.slide(1, a, d, 10, 25); const lit = await S("Array.from(T.it.spun)"), way = await S(`T.it.went[${r}] * T.line[T.it.face][2][2]`); await o.up(1); must(lit[r] > 0 && lit.every((v, i) => !v || i === r) && way === 1, "a row that turned is lit, it alone, and the way it went"); await wait(900); must(!(await S("Math.max(...T.it.spun)")), "and then no more"); await shot("17-after");
}
/* the screensaver: it turns by itself, and is played on all the same */
const saving = ({ S }) => ({ gone: () => S("['ways', 'sounds', 'acts', 'says'].every((id) => !T.$(id).offsetParent)"), shows: () => S("getComputedStyle(T.$('saver')).pointerEvents !== 'none'"), stands: () => S("T.it.cube.shown([2, 2, 2])") });
async function saver(o) {
  const { p, S, get, shot, wait } = o, { gone, shows, stands } = saving(o), c0 = await get("CELL", 96), t0 = await get("TURN", 12);
  await p.tap("#saver"); await wait(1500); const box = await S("[T.$('c').clientWidth - innerWidth, T.$('c').clientHeight - innerHeight]"); must(await gone() && !box[0] && !box[1] && await shows(), "the screensaver: the cube has the whole screen, and the way out shows at first"); const a = await stands(); await wait(2500); const d = await stands(); must(Math.hypot(a.x - d.x, a.y - d.y) > 8 && same(await get("CELL", 96), c0) && same(await get("TURN", 12), t0), "it turns, and no row of it does"); await shot("18-saver"); await wait(1200); must(!(await shows()), "the way out is gone again");
  await paced(o); await poked(o); await leaves(o);
}
async function paced(o) {                                                   // pictures a second, and how many there could have been (nothing is really drawn: this computer is too slow for it)
  const { S, wait, at } = o, rate = () => S("new Promise((done) => { const c = T.it.cube, f = c.frame; let n = 0, ticks = 0, from = 0; c.frame = () => { n++; }; const tick = (t) => { from ||= t; ticks++; if (t - from < 1000) return requestAnimationFrame(tick); c.frame = f; done([n, ticks]); }; requestAnimationFrame(tick); })");
  const rest = await rate(); await o.down(1, await at(1.5, 1.5, "T.it.cube.facing()")); const held = await rate(); await o.up(1); await wait(500);
  must(rest[0] >= 20 && rest[0] <= 34 && held[0] >= held[1] - 3 && held[0] > rest[0] * 1.4, `left alone it is drawn at half speed, under a finger at full (${rest[0]} of ${rest[1]}, ${held[0]} of ${held[1]})`);
}
async function poked(o) {
  const { S, get, wait, at } = o, { stands } = saving(o);
  const all = () => S("[0, 1, 2, 3, 4, 5].flatMap((f) => { const c = T.it.cube.shown(T.it.cube.point(f, 2.5, 1.5)), s = T.it.cube.pick(c.x, c.y); return s && s.face === f && s.cell === f * 16 + 6 && c.x > 5 && c.x < innerWidth - 5 ? [{ f, x: c.x, y: c.y }] : []; })"), n = (await all()).length; let lit = 0, tried = 0;
  for (let i = 0; i < n; i++) { const was = await get("CELL", 96), q = (await all())[i]; if (!q) continue; await o.tap(1, [q.x, q.y]); const now = await get("CELL", 96); tried++; if (now.filter((v, c) => v !== was[c]).length === 1 && !!now[q.f * 16 + 6] !== !!was[q.f * 16 + 6]) lit++; } must(tried > 1 && lit === tried, `what is hit is hit, on any side (${lit} of ${tried})`);
  const f = (await all())[0].f, t1 = await get("TURN", 12), long = await S(`T.line[${f}].map((l) => l[0])`), h = (await all())[0]; await o.down(1, [h.x, h.y]); await wait(150); const to = await at(3.9, 1.5 - .5, f); await o.slide(1, [h.x, h.y], to, 10, 25); await wait(150); const s0 = await stands(); await wait(400); const s1 = await stands(); await o.up(1); await wait(300); const went = moved(t1, await get("TURN", 12)); must(went.some(Boolean) && went.every((v, i) => !v || long.includes(i)) && Math.hypot(s0.x - s1.x, s0.y - s1.y) < 3, "a row turns under a finger, and the cube waits for it");
}
async function leaves(o) {
  const { p, S, get, wait, shot } = o, { gone, shows, stands } = saving(o);
  const e = [30, 60], b0 = await stands(), t2 = await get("TURN", 12); await o.down(1, e); await o.slide(1, e, [e[0] + 200, e[1]], 10, 15); await o.up(1); await wait(300); const b1 = await stands(); must(Math.hypot(b0.x - b1.x, b0.y - b1.y) > 20 && same(await get("TURN", 12), t2) && !(await shows()), "a push beside the cube turns it that way");
  await o.tap(1, e); must(await shows() && await gone(), "a tap beside it shows the way out, and doesn't take it"); await wait(600); const end = await get("CELL", 96); await p.tap("#saver"); await wait(1600); must(!(await gone()) && await S("T.it.cube.pick(...(() => { const q = T.it.cube.shown(T.it.cube.point(T.it.face, .5, .5)); return [q.x, q.y]; })()).cell === T.it.face * 16") && same(await get("CELL", 96), end), "out again: a side faces the hand, and all is as it was left"); await shot("19-back");
}
async function bends(o) {
  const { p, S, get, shot, wait, at } = o, c0 = await get("CELL", 96), half = () => S("Array.from(T.it.st.slice(T.S.BEND + T.it.face * 16, T.S.BEND + T.it.face * 16 + 16))"); await p.locator("#cubes button").nth(1).tap(); await wait(300);
  const a = await at(0, 1.3), d = await at(3, .7); await o.down(1, a); await o.slide(1, a, d, 14, 30); await wait(100); await shot("11-bends"); await o.up(1); await wait(300); const v = await half(); must(v[4] < -.3 && v[7] > .4 && v.every((x, i) => (i >> 2) === 1 || !x), `Bends: a stroke along a row draws that row (${v.slice(4, 8).map((x) => x.toFixed(1))})`);
  const b0 = await get("BEND_TURN", 12), t0 = await get("TURN", 12); await o.flick(await at(1, 1), await at(2.2, 1)); must(Math.abs(moved(b0, await get("BEND_TURN", 12))[await ringOf(o, 1)]) === 4 && same(await get("TURN", 12), t0) && same(await get("CELL", 96), c0), "flicked, the bends go round and the hits stay");
  await p.locator("#cubes button").nth(0).tap(); await wait(200);
}
async function kits(o) {
  const { p, S, get, one, shot, wait } = o, c0 = await get("CELL", 96), w0 = await get("SOUND", 7); await p.locator("#cubes button").nth(2).tap(); await p.waitForFunction("T.it.st[T.S.HAVE] === 15", null, { timeout: 9000 }); await wait(200); await shot("12-kits");
  await p.locator("#leaves button").nth(0).tap(); await wait(400); must(await one("WHOLE") === 0 && (await get("SOUND", 7)).every((c, i) => c !== w0[i]), "Sounds: one tap, and all seven are the 808's");
  await p.locator("#sounds button").nth(6).tap(); await wait(300); await p.locator("#shelves button").nth(3).tap(); await p.locator("#leaves button").nth(0).tap(); await wait(400); await shot("13-shelf"); must(await S("T.name(5)") === "Tom", "a place tapped below opens its shelf, and Air becomes a tom");
  await p.tap("#new"); await wait(300); must(same(await get("SOUND", 7), w0) && same(await get("CELL", 96), c0), "New there: the cube's own sounds, and every tile where it was"); await p.locator("#cubes button").nth(0).tap();
}
async function fits(o, name) {                                              // nothing too small for a thumb, nothing off the screen, the whole cube in its place
  const small = await o.S("[...document.querySelectorAll('button, a')].filter((e) => e.offsetParent && e.id !== 'start').map((e) => [e.textContent || e.ariaLabel, e.getBoundingClientRect()]).filter(([, r]) => r.width < 36 || r.height < 43.9 || r.right > innerWidth + .5 || r.left < 0 || r.bottom > innerHeight + .5).map(([w, r]) => `${w} ${r.width.toFixed()}x${r.height.toFixed()}`)");
  const t = await o.S("(() => { const a = T.it.cube.axes(T.it.face, 2, 2).map((q) => Math.hypot(q.x, q.y)), c = T.$('c').getBoundingClientRect(); return [...a.map(Math.round), c.width, c.height]; })()"); must(!small.length && Math.min(t[0], t[1]) >= 40, `${name}: every button is big enough, and a tile ${t[0]} by ${t[1]} ${small}`);
}
async function session() {                                                  // shared, and played again by tools/session.mjs to the same numbers
  const o = await open(390, 750), { p, S, wait, at } = o; await S("navigator.canShare = () => true, navigator.share = async ({ files }) => { window.shared = [files[0].name, await files[0].text()]; }"); await o.start();
  await o.flick(await at(1, 1), await at(2.2, 1)); await p.tap("#drift"); await p.locator("#ways button").nth(6).tap(); await p.locator("#sides button").nth(1).tap(); await p.locator("#when button").nth(0).tap(); await wait(1500); await p.tap("#stop"); await wait(500);
  const had = await S("Array.from(T.it.st)"); await p.tap("#share"); await wait(300); const [name, t] = await S("window.shared"), file = `${out}/session-3d.txt`; writeFileSync(file, t);
  const end = [...t.matchAll(/^(\d+)[:~]|\s(\d+)~/gm)].reduce((a, m) => a + Number(m[1] ?? m[2]), 0), run = (...a) => execFileSync("node", ["tools/session.mjs", file, "--site", process.env.SITE ?? "build/pocket/site", ...a], { encoding: "utf8", maxBuffer: 1 << 26 }), got = JSON.parse(run("--state", String(end))), off = had.filter((v, i) => Math.abs(v - got[i]) > 1e-6).length;
  must(!off && got.length === had.length, `${name}: plays again the same, ${off} of ${had.length} numbers off`); console.log(run().split("\n").slice(0, 20).map((l) => `    ${l}`).join("\n")); await o.shot("14-stopped");
  await p.reload(); await p.waitForTimeout(1500); await S("import(`./state.js${new URL(document.querySelector('script[src]').src).search}`).then((m) => { window.T = m; })"); must(same((await o.get("CELL", 96)), had.slice(52, 148)) && await o.one("WAY") === 6, "opened again, it is as it was left"); await p.context().close();
}
const o = await open(390, 750, 2, .06); await o.start(); await o.shot("1-playing"); await fits(o, "390 by 750");
for (const part of [rows, side, two, plans, trails, saver, bends, kits]) await part(o);
for (let i = 0; i < 2; i++) { await o.p.tap("#next"); await o.wait(2300); await o.shot(`15-cube-${i}`); } await o.p.context().close();
await session();
for (const [w, h] of [[320, 568], [375, 620], [844, 390], [667, 375], [1280, 800]]) { const q = await open(w, h); await q.start(); await q.shot(`16-${w}`); await fits(q, `${w} by ${h}`); await q.p.context().close(); }
must(!bad.length, `no errors ${bad.slice(0, 3)}`); await b.close();
