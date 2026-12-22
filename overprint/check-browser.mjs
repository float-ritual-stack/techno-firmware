// Real browser boundary: keyboard, sliders, recordings, exact recall, downloads and resizing.
import { chromium } from "playwright-core";
import { mkdir, readFile, writeFile } from "node:fs/promises";
import assert from "node:assert/strict";
const url = process.env.OVERPRINT_URL ?? "http://127.0.0.1:8810";
await mkdir("overprint/artifacts", { recursive: true });
const initial = JSON.parse(
  await readFile("overprint/fixtures/browser-initial.json", "utf8"),
);
await fetch(url + "/composition", {
  method: "POST",
  headers: { "Content-Type": "application/json" },
  body: JSON.stringify(initial),
});
const b = await chromium.launch({
  executablePath: process.env.CHROMIUM_PATH || chromium.executablePath(),
  headless: true,
  args: ["--no-sandbox"],
});
const page = await b.newPage({
  viewport: { width: 1440, height: 1000 },
  acceptDownloads: true,
});
const errors = [];
page.on("pageerror", (e) => errors.push(e.message));
const state = () => page.evaluate(() => window.overprint.snapshot());
const action = async (a) => {
  await page.evaluate((a) => window.overprint.action(a), a);
  await page.waitForTimeout(80);
};
const image = () => page.locator("#art").evaluate((c) => c.toDataURL());
const waitImage = (before, equal = false) =>
  page.waitForFunction(
    ({ before, equal }) =>
      (document.getElementById("art").toDataURL() === before) === equal,
    { before, equal },
    { timeout: 5000 },
  );
const slider = async (key, value) => {
  await page.locator("#param-" + key).evaluate((el, v) => {
    el.value = String(v);
    el.dispatchEvent(new Event("input", { bubbles: true }));
  }, value);
  await page.waitForTimeout(80);
};
try {
  await page.goto(url);
  await page.waitForFunction(() => window.overprint?.snapshot()?.scene);
  await action({ type: "auto", value: false });
  await action({ type: "mix", value: 0 });
  await page.waitForFunction(() =>
    document.getElementById("dimensions").textContent.includes("INK"),
  );
  const inside = page.locator("summary").filter({ hasText: "INSIDE THE RULE" });
  await inside.click();
  const beforeStitch = await image();
  await page.locator("#flipY").click();
  await waitImage(beforeStitch);
  await page.locator("#flipY").click();
  await action({ type: "deck", deck: 1 });
  assert.equal(await page.locator("#bitControls").isVisible(), false);
  await action({ type: "deck", deck: 0 });
  await inside.click();
  await page.keyboard.type("12wedsx");
  await page.waitForTimeout(150);
  assert.deepEqual(
    (await state()).scene.decks[0].phrase,
    [0, 1, 5, 6, 10, 9, 13],
  );
  const originalColour = await image();
  await page.locator("#palette").selectOption("9");
  await waitImage(originalColour);
  const beforePicker = await image();
  await page.locator("#ink0").evaluate((el) => {
    el.value = "#ff4900";
    el.dispatchEvent(new Event("input", { bubbles: true }));
  });
  await waitImage(beforePicker);
  assert.equal((await state()).scene.decks[0].inks[0], "#ff4900");
  const beforeHue = await image();
  await page.keyboard.press("F5");
  await page.keyboard.press("ArrowRight");
  await waitImage(beforeHue);
  assert.equal(await page.locator("#loopParam").inputValue(), "hue");
  const beforePhrase = await image();
  await page.locator("#phraseMode").selectOption("only");
  await waitImage(beforePhrase);
  await page.locator("[data-gesture=keep]").click();
  await page.waitForTimeout(100);
  const kept = await image();
  await slider("fold", 0.7);
  await waitImage(kept);
  await page.locator("[data-gesture=again]").click();
  await waitImage(kept, true);
  await page.waitForTimeout(400);
  assert.equal(await image(), kept);
  await page.locator("[data-gesture=hold]").click();
  await page.keyboard.press("F3");
  await page.locator("#record").click();
  for (const v of [0.25, 0.5, 0.5, 0.8, 0.2]) {
    await slider("slip", v);
    await page.waitForTimeout(200);
  }
  await page.locator("#record").click();
  await page.waitForTimeout(100);
  const loop = (await state()).scene.decks[0].loops.slip;
  assert.ok(loop.duration > 1 && loop.points.length >= 6);
  await page.locator("#reverse").click();
  await page.waitForTimeout(100);
  assert.equal((await state()).scene.decks[0].loops.slip.speed, -1);
  await page.locator("[data-gesture=hold]").click();
  await page.waitForTimeout(100);
  const before = (await state()).scene;
  const inkPrint = await image();
  await page.locator("[data-display=type]").click();
  await page.waitForFunction(() =>
    document.getElementById("dimensions").textContent.includes("TYPE"),
  );
  assert.notEqual(await image(), inkPrint);
  await page.locator("[data-display=fm1]").click();
  await page.waitForFunction(() =>
    document.getElementById("dimensions").textContent.includes("RGB565"),
  );
  assert.deepEqual(
    (await state()).scene,
    before,
    "changing surface must not change the composition",
  );
  await page.setViewportSize({ width: 390, height: 844 });
  await page.waitForTimeout(100);
  assert.deepEqual((await state()).scene, before);
  assert.equal(
    await page.evaluate(
      () => document.documentElement.scrollWidth > innerWidth,
    ),
    false,
  );
  await page.screenshot({
    path: "overprint/artifacts/mobile.png",
    fullPage: true,
  });
  await page.setViewportSize({ width: 1440, height: 1000 });
  await page.screenshot({ path: "overprint/artifacts/browser.png" });
  for (const [id, name] of [
    ["print", "browser-print.png"],
    ["save", "browser-composition.json"],
    ["take", "browser-performance.json"],
  ]) {
    const promise = page.waitForEvent("download");
    await page.locator("#" + id).click();
    const download = await promise;
    await download.saveAs("overprint/artifacts/" + name);
  }
  assert.equal(
    JSON.parse(
      await readFile("overprint/artifacts/browser-composition.json", "utf8"),
    ).schema,
    "overprint/1",
  );
  assert.equal(
    JSON.parse(
      await readFile("overprint/artifacts/browser-performance.json", "utf8"),
    ).schema,
    "overprint-take/1",
  );
  const printed = await readFile("overprint/artifacts/browser-print.png");
  assert.equal(printed.readUInt32BE(16), 240, "FM-1 export width");
  assert.equal(printed.readUInt32BE(20), 240, "FM-1 export height");
  const nativeColours = await page.evaluate(async (base64) => {
    const img = new Image();
    img.src = "data:image/png;base64," + base64;
    await img.decode();
    const c = document.createElement("canvas");
    c.width = c.height = 240;
    const ctx = c.getContext("2d");
    ctx.drawImage(img, 0, 0);
    const rgba = ctx.getImageData(0, 0, 240, 240).data;
    return [0, 1, 2].map((k) => [
      ...new Set(Array.from(rgba).filter((_, i) => i % 4 === k)),
    ]);
  }, printed.toString("base64"));
  for (let k = 0; k < 3; k++) {
    const levels = k === 1 ? 63 : 31;
    const allowed = new Set(
      Array.from({ length: levels + 1 }, (_, i) =>
        Math.round((i / levels) * 255),
      ),
    );
    assert.ok(
      nativeColours[k].every((v) => allowed.has(v)),
      "print uses the RGB565 channel levels",
    );
  }
  const output = await b.newPage();
  await output.goto(url + "/?view=b");
  await output.waitForFunction(() => window.overprint?.snapshot()?.scene);
  assert.equal(await output.locator("body").getAttribute("class"), "clean");
  assert.equal(
    (await output.evaluate(() => window.overprint.snapshot())).seed,
    (await state()).seed,
  );
  await output.close();
  assert.deepEqual(errors, []);
  const result = {
    keyboardPhrase: "pass",
    visibleStitchAndContext: "pass",
    colourPalettePickerAndKeyboard: "pass",
    holdRecallPixels: "identical",
    gestureDuration: loop.duration,
    gestureSamples: loop.points.length,
    reverse: "pass",
    resize: "state preserved",
    mobileOverflow: false,
    downloads: "PNG, composition JSON, performance JSON",
    secondScreen: "same session",
    surfaces: "INK / TYPE / FM-1 preserve state",
    fm1Print: "240 × 240, verified RGB565 channel levels",
    pageErrors: errors,
  };
  await writeFile(
    "overprint/artifacts/browser-check.json",
    JSON.stringify(result, null, 2),
  );
  console.log(JSON.stringify(result, null, 2));
} finally {
  await b.close();
}
