// SPDX-License-Identifier: MPL-2.0
// The six pictures, as they were and in VECTOR, stay plain to see while their sound is heard, however quiet, thin or broken up its dials make them, and stand well clear of one that is off.
//   node pocket/tests/visible.mjs [folder of figures.js and look.js] [shot.png]      (a few seconds; needs no build)
import { createRequire } from "node:module";
import { execSync } from "node:child_process";
import { readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
const require = createRequire(import.meta.url);
let pw;
try { pw = require("playwright"); } catch { pw = require(execSync("npm root -g").toString().trim() + "/playwright"); }
const from = process.argv[2] || join(dirname(fileURLToPath(import.meta.url)), "../tenement"), png = process.argv[3];
let bad = 0;
const check = (ok, t) => { console.log(`${ok ? "ok    " : "FAILED"} ${t}`); bad += !ok; };
const browser = await pw.chromium.launch(), page = await (await browser.newContext({ viewport: { width: 1180, height: 1180 }, deviceScaleFactor: 2 })).newPage();
await page.route("http://pictures/**", (r) => { const f = new URL(r.request().url()).pathname.slice(1); return f ? r.fulfill({ contentType: "text/javascript", body: readFileSync(join(from, f)) }) : r.fulfill({ contentType: "text/html", body: "<body style='margin:0;background:#08070c'><canvas id=c width=2360 height=2360 style='width:1180px'></canvas>" }); });
await page.goto("http://pictures/");
const look = (vector) => page.evaluate(async (vector) => {
  const { figure } = await import("/figures.js"), { Look } = await import("/look.js"), ART = vector ? (await import("/vector.js")).ART : undefined, g = document.getElementById("c").getContext("2d", { willReadFrequently: true });
  const cases = { plain: {}, quiet: { level: .15 }, thin: { push: 0, level: .35 }, broken: { depth: 1, level: .35 }, "all three": { push: 0, depth: 1, level: .15 } }, all = [], S = 196, now = 5e4;
  // how bright its lines are (the brightest fiftieth of its room, above the ground), and how much of it there is (the mean). A dial may make a picture small or sparse; its lines stay bright
  const ink = (x, y) => { const d = g.getImageData(2 * x, 2 * y, 2 * S, 2 * S).data; const p = []; for (let k = 0; k < d.length; k += 4) p.push(Math.max(0, (.2126 * d[k] + .7152 * d[k + 1] + .0722 * d[k + 2]) * d[k + 3] / 255 - 8)); p.sort((a, b) => b - a); const mean = (l) => l.reduce((s, v) => s + v, 0) / l.length; return [mean(p.slice(0, p.length / 50)), mean(p)]; };
  g.setTransform(2, 0, 0, 2, 0, 0);
  const one = (l, to, light, x, y) => { const look = new Look(); look.ease({ tone: .5, push: .5, long: .5, level: .7, ...to }, now); g.fillStyle = "#08070c"; g.fillRect(x, y, S, S); figure(g, l, { v: [.5, to.push ?? .5, .5, .4, .5, .4, .5, .4], lit: 0, now, n: 3, since: 5000, rx: S * .43, ry: S * .43, big: true, u: to.u ?? 1, look }, x + S / 2, y + S / 2, [70, 150, 100], light, ART); return ink(x, y); };
  for (let l = 0; l < 6; l++) {
    const q = { off: one(l, {}, .25, l * S, 5 * S) };
    Object.entries(cases).forEach(([n, to], k) => { const r = (to.depth ? [0, 1, 2, 3, 4, 5, 6] : [0]).map((shape) => one(l, { ...to, shape }, .85, l * S, k * S)); q[n] = [0, 1].map((i) => Math.min(...r.map((v) => v[i]))); });
    // its thickest line, on a phone and on a page twice that big: a big page must not make the pictures chunky
    const own = g.stroke; q.wide = [1, 2].map((u) => { let most = 0; g.stroke = function (...a) { if (!g.getLineDash().length) most = Math.max(most, g.lineWidth); return own.apply(g, a); }; one(l, { u }, .85, l * S, 5 * S); g.stroke = own; return most; });
    one(l, {}, .25, l * S, 5 * S);
    all.push(q);
  }
  return all;
}, vector);
const sets = {};
for (const [name, vector] of [["as they were", false], ["VECTOR", true]]) { sets[name] = await look(vector); if (png) await page.screenshot({ path: vector ? png.replace(/(\.\w+)?$/, "-vector$1") : png }); }
await browser.close();
for (const [set, seen] of Object.entries(sets)) ["Kick", "Low", "Dust", "Voice", "Metal", "Air"].forEach((sound, l) => {
  const name = `${sound} ${set}`;
  const { off, plain, wide, ...rest } = seen[l];
  check(Object.values(rest).every(([line, all]) => line > .55 * plain[0] && line > 1.6 * off[0] && all > .25 * plain[1]), `${name}, how bright its lines are (and how much of it there is): ${Object.entries({ off, plain, ...rest }).map(([n, v]) => `${n} ${v.map((x) => x.toFixed(x < 20 ? 1 : 0)).join(" (")})`).join(", ")}`);
  check(wide[1] <= wide[0] + .01, `${name}, its lines are as thin on a big page: ${wide.map((x) => x.toFixed(2)).join(", ")}`);
});
process.exit(bad ? 1 : 0);
