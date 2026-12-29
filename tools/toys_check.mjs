// SPDX-License-Identifier: MPL-2.0
// All the toys: load every link in toys/toys.json in a real browser, and take the pictures.
//   node tools/toys_check.mjs site/toys https://bbs.floatbbs.net/tm/toys/ [id ...]
// Writes checks.json and shots/ID.jpg beside the page; run tools/toys.py after it. With ids, only those.
// Needs playwright (PLAYWRIGHT=path/to/node_modules/playwright if it is not found from here).
import { createRequire } from "node:module";
import fs from "node:fs";
import path from "node:path";

const [out, base, ...only] = process.argv.slice(2);
const here = path.dirname(path.dirname(new URL(import.meta.url).pathname));
const { chromium } = createRequire(import.meta.url)(process.env.PLAYWRIGHT || "playwright");
const data = JSON.parse(fs.readFileSync(`${here}/toys/toys.json`));
const file = `${out}/checks.json`;
const checks = fs.existsSync(file) ? JSON.parse(fs.readFileSync(file)) : { links: {} };
fs.mkdirSync(`${out}/shots`, { recursive: true });

const jobs = [];
for (const s of data.sections) {
  if (s.id === "missing" || s.private) continue; // private ones answer only to their owner's sign-in
  for (const t of s.things) {
    jobs.push({ id: t.id, key: t.url, shot: true, wait: t.wait });
    for (const [, u] of t.links || []) jobs.push({ id: t.id, key: u });
  }
}
const list = await (await fetch(new URL("../sketch/", base))).text();
for (const m of new Set([...list.matchAll(/<a class=big href='([\w-]+)\/'/g)].map((m) => m[1])))
  jobs.push({ id: `sketch-${m}`, key: `../sketch/${m}/`, shot: true });

const browser = await chromium.launch({
  executablePath: process.env.CHROME || undefined,
  args: ["--use-gl=swiftshader", "--enable-unsafe-swiftshader", "--autoplay-policy=no-user-gesture-required"],
});
const START = /^\W*(play|start|enter|begin|dial|tap|click|initiate|run|switch on|engage|press)/i;

async function one(j) {
  const ctx = await browser.newContext({ viewport: { width: 960, height: 600 }, ignoreHTTPSErrors: false });
  const page = await ctx.newPage();
  const r = { ok: false };
  try {
    const res = await page.goto(new URL(j.key, base).href, { waitUntil: "domcontentloaded", timeout: 40000 });
    r.status = res.status();
    await page.waitForTimeout(5000);
    r.title = await page.title();
    r.text = (await page.evaluate(() => document.body.innerText)).replace(/\s+/g, " ").slice(0, 160);
    r.ok = r.status < 400;
    // claude.ai may stop a robot at the door: that says nothing about the page, so keep it listed and take no picture
    if (/just a moment|verify you are human|security verification/i.test(r.title + r.text)) Object.assign(r, { ok: true, unseen: true });
    if (j.shot && r.ok && !r.unseen) {
      // An emulator page also has the machine's own PLAY button, which does nothing until it is switched on.
      const on = page.getByRole("button", { name: /^\W*switch on/i }).first();
      const b = (await on.isVisible().catch(() => false)) ? on : page.getByRole("button", { name: START }).first();
      if (await b.isVisible().catch(() => false)) await b.click({ timeout: 2000 }).catch(() => {});
      else await page.mouse.click(480, 300);
      await page.waitForTimeout(j.wait ?? 5000);
      // of an emulator only the machine's own screen, with a little of the panel beside it: the whole page is too small to read
      const lcd = page.locator("canvas#screen[width]");
      let clip;
      if (j.id.startsWith("sketch-") && (await lcd.count()) === 1) {
        await lcd.evaluate((c) => c.scrollIntoView({ block: "center" }));
        const r = await lcd.boundingBox(), w = Math.min(960, r.width * 1.6);
        clip = { x: Math.max(0, Math.min(960 - w, r.x + r.width / 2 - w / 2)), y: r.y, width: w, height: r.height };
      }
      await page.screenshot({ path: `${out}/shots/${j.id}.jpg`, type: "jpeg", quality: 72, timeout: 20000, clip })
        .catch((e) => { r.shot = String(e).slice(0, 120); });
    }
  } catch (e) {
    r.error = String(e).slice(0, 200);
  }
  await ctx.close();
  checks.links[j.key] = r;
  console.log(r.unseen ? "DOOR" : r.ok ? "ok  " : "FAIL", r.status ?? "-", j.id, j.key, "|", r.title ?? "", "|", r.text ?? r.error ?? "");
}

const todo = jobs.filter((j) => !only.length || only.includes(j.id));
await Promise.all([0, 1, 2].map(async () => { while (todo.length) await one(todo.shift()); }));
await browser.close();
checks.at = new Date().toLocaleDateString("en-CA", { timeZone: "America/Toronto" });
fs.writeFileSync(file, JSON.stringify(checks, null, 1));
