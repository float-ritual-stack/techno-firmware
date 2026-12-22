#!/usr/bin/env bun
// Reproducible, editable studies of the pixel surface; no external artwork.
import { Overprint } from "./engine";
import { raster, render } from "./draw";
import { png, rasterCells } from "./vendor/saver/render";
import { mkdirSync } from "node:fs";
import type { Instrument } from "./model";
const out = "overprint/artifacts/ink";
mkdirSync(out, { recursive: true });
const studies: [
  string,
  Instrument,
  number,
  Record<string, number>,
  number[]?,
][] = [
  [
    "STITCH / COLOURED CLOTH",
    "hitomezashi",
    9,
    { fold: 0.13, cloth: 0.6, spacing: 0.28, mirror: 0.55 },
  ],
  [
    "CANOPY / TWO IMPACTS",
    "canopy",
    5,
    {
      fold: 0.45,
      rotation: 0.06,
      width: 0.48,
      second: 0.85,
      curve: 0.4,
      frequency: 0.28,
    },
  ],
  [
    "LOOM / CUT RIBBONS",
    "loom",
    8,
    { fold: 0.22, rotation: 0.08, weft: 0.45, window: 0.28, hole: 0.24 },
  ],
  [
    "PHRASE / YOUR LINE",
    "hitomezashi",
    10,
    { fold: 0.45, rotation: 0.08, hatch: 0.7, echoes: 0.42 },
    [0, 2, 7, 11, 14, 12, 8, 0],
  ],
  [
    "OVERPRINT / THIRD INK",
    "canopy",
    6,
    { fold: 0.55, width: 0.45, second: 0.85, curve: 0.8, frequency: 0.18 },
  ],
  [
    "GHOST / AFTERIMAGE",
    "canopy",
    11,
    { fold: 0.2, curve: 0.5, width: 0.38, frequency: 0.25 },
  ],
];
const cards: string[] = [];
const timings: object[] = [];
for (const [
  i,
  [name, instrument, palette, knobs, phrase],
] of studies.entries()) {
  const e = new Overprint(4242);
  e.dispatch({ type: "param", key: "drift", value: 0 });
  e.dispatch({ type: "auto", value: false });
  e.dispatch({ type: "mix", value: 0 });
  e.dispatch({ type: "instrument", name: instrument });
  e.dispatch({ type: "palette", value: palette });
  for (const [key, value] of Object.entries({ ink: 0.86, ...knobs }))
    e.dispatch({ type: "param", key, value });
  if (phrase) {
    for (const point of phrase) e.dispatch({ type: "point", point });
    e.dispatch({ type: "phrase-mode", value: "only" });
  }
  if (i === 4) {
    e.dispatch({ type: "instrument", name: "loom", deck: 1 });
    e.dispatch({ type: "palette", value: 5, deck: 1 });
    for (const [key, value] of Object.entries({
      ink: 0.8,
      fold: 0.52,
      rotation: 0.125,
      hole: 0.28,
    }))
      e.dispatch({ type: "param", key, value, deck: 1 });
    e.dispatch({ type: "mix", value: 0.5 });
  }
  if (i === 5) {
    e.dispatch({ type: "gesture", name: "ghost" });
    e.dispatch({ type: "instrument", name: "loom" });
    e.dispatch({ type: "param", key: "ink", value: 0.5 });
    e.dispatch({ type: "palette", value: 7 });
  }
  e.dispatch({ type: "gesture", name: "hold" });
  e.dispatch({ type: "gesture", name: "keep" });
  await Bun.write(
    `${out}/study-${i}.json`,
    JSON.stringify(e.snapshot(), null, 2),
  );
  const ms: number[] = [];
  for (let k = 0; k < 8; k++) {
    const start = performance.now();
    const pixels = raster(e.state.scene, 240, 240, "mix", true);
    ms.push(performance.now() - start);
    if (k === 7)
      await Bun.write(
        `${out}/study-${i}.png`,
        png({ width: 240, height: 240, data: new Uint8Array(pixels.buffer) }),
      );
  }
  timings.push({
    name,
    medianMs: ms.slice(2).sort((a, b) => a - b)[3],
    maxMs: Math.max(...ms.slice(2)),
  });
  await Bun.write(
    `${out}/type-${i}.png`,
    png(rasterCells(render(e.state.scene, 60, 30), 60, 0, 0, 60, 30, 8, 16, 1)),
  );
  cards.push(
    `<figure><div class="pair"><div><img src="type-${i}.png"><small>TYPE</small></div><div><img src="study-${i}.png"><small>INK · 240 × 240 · RGB565</small></div></div><figcaption>${name}</figcaption></figure>`,
  );
}
await Bun.write(`${out}/render-times.json`, JSON.stringify(timings, null, 2));
await Bun.write(
  `${out}/contact.html`,
  `<!doctype html><meta charset="utf-8"><title>OVERPRINT 03 / WET INK</title><style>
*{box-sizing:border-box}body{margin:0;padding:32px;background:#0c0d11;color:#deded8;font:12px monospace}h1{font:800 28px system-ui;letter-spacing:1px;margin:0 0 8px}header{margin-bottom:28px}header p{color:#999}main{display:grid;grid-template-columns:repeat(2,1fr);gap:24px}figure{margin:0}.pair{display:grid;grid-template-columns:1fr 1fr;gap:12px}img{width:100%;display:block;image-rendering:pixelated}small{display:block;color:#93999e;font-size:9px;margin:8px 0}figcaption{border-top:1px solid #34363b;padding-top:10px;font-size:10px;color:#75e8d2}
</style><header><h1>OVERPRINT 03 / WET INK</h1><p>SAME COMPOSITION, TWO SURFACES. COLOUR IN THE MATERIAL.</p></header><main>${cards.join("")}</main>`,
);
console.log(`Six editable studies and a comparison sheet in ${out}`);
