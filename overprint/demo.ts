#!/usr/bin/env bun
// A performance, expressed entirely through the public action model.
import { Overprint } from "./engine";
import type { Action } from "./model";
import { render } from "./draw";
import { rasterCells, png } from "./vendor/saver/render";
import { mkdirSync, writeFileSync } from "node:fs";
import { join } from "node:path";
const out = process.argv[2] ?? "overprint/artifacts/demo";
mkdirSync(out, { recursive: true });
const e = new Overprint(4242),
  events: { at: number; action: Action }[] = [];
const at = (seconds: number, action: Action) =>
  events.push({ at: seconds * 1000, action });
at(0, { type: "mix", value: 0 });
at(0, { type: "param", key: "drift", value: 0 });
at(0, { type: "phrase-mode", value: "only" });
at(0, { type: "param", key: "echoes", value: 0 });
at(0, { type: "palette", value: 0 });
[0, 1, 5, 6, 10, 9, 13].forEach((point, i) =>
  at(0.5 + i * 0.48, { type: "point", point }),
);
at(4, { type: "gesture", name: "keep" });
for (let i = 0; i < 30; i++)
  at(5 + i * 0.1, { type: "param", key: "fold", value: (i / 29) * 0.38 });
at(9, { type: "phrase-mode", value: "mask" });
at(9, { type: "param", key: "ink", value: 0.75 });
at(10, { type: "mix", value: 0.47 });
at(10, { type: "mode", value: "difference" });
at(12, { type: "record", key: "slip" });
for (let i = 0; i <= 70; i++) {
  const t = i / 10,
    value =
      t < 2
        ? 0.18 + t * 0.18
        : t < 3.5
          ? 0.54
          : t < 6
            ? 0.54 - (t - 3.5) * 0.11
            : 0.265 + (t - 6) * 0.2;
  at(12 + t, { type: "param", key: "slip", value });
}
at(19, { type: "record", key: "slip" });
at(19, { type: "record", key: "fold" });
for (let i = 0; i <= 110; i++)
  at(19 + i / 10, {
    type: "param",
    key: "fold",
    value: 0.3 + Math.sin((i / 110) * Math.PI * 2) * 0.12,
  });
at(30, { type: "record", key: "fold" });
at(31, { type: "loop", key: "fold", speed: -0.8 });
at(32, { type: "gesture", name: "echo" });
at(32, { type: "gesture", name: "ghost" });
at(33, { type: "param", key: "drift", value: 0.8 });
at(33, { type: "gesture", name: "release" });
at(36, { type: "instrument", name: "loom", deck: 1 });
at(36, { type: "param", key: "drift", value: 0.7, deck: 1 });
at(38, { type: "mode", value: "weave" });
at(39, { type: "mix", value: 0.6 });
at(48, { type: "gesture", name: "again" });
at(53, { type: "gesture", name: "strip" });
at(53, { type: "param", key: "ink", value: 0.2 });
at(53, { type: "erase", all: true });
at(53, { type: "point", point: 5 });
at(53.3, { type: "point", point: 10 });
at(53.6, { type: "point", point: 9 });
const labels = [
  { at: 4, label: "01 / FOUR SECONDS OF YOUR HAND" },
  { at: 8, label: "02 / THE FIRST FOLD" },
  { at: 11, label: "03 / TWO DRAWINGS DISAGREE" },
  { at: 24, label: "04 / SEVEN AGAINST ELEVEN" },
  { at: 37, label: "05 / GHOSTS IN THE LOOM" },
  { at: 45, label: "06 / LETTING IT WANDER" },
  { at: 50, label: "07 / EXACTLY THAT ONE AGAIN" },
  { at: 56, label: "08 / ALMOST NOTHING" },
];
let index = 0;
for (let frame = 0; frame < 60 * 12; frame++) {
  const time = (frame / 12) * 1000;
  while (index < events.length && events[index].at <= time) {
    e.advanceTo(events[index].at);
    e.dispatch(events[index].action);
    index++;
  }
  e.advanceTo(time);
  const cells = render(e.state.scene, 128, 48);
  writeFileSync(
    join(out, `frame-${String(frame).padStart(4, "0")}.png`),
    png(rasterCells(cells, 128, 0, 0, 128, 48, 8, 16, 1)),
  );
  if (frame % 12 === 0 && labels.some((x) => x.at === frame / 12))
    writeFileSync(
      join(out, `moment-${frame / 12}.json`),
      JSON.stringify(e.snapshot(), null, 2),
    );
}
writeFileSync(join(out, "performance.json"), JSON.stringify(e.take(), null, 2));
const cards = labels
  .map(
    (x) =>
      `<figure><img src="frame-${String(x.at * 12).padStart(4, "0")}.png"><figcaption>${x.label}</figcaption></figure>`,
  )
  .join("");
writeFileSync(
  join(out, "contact.html"),
  `<meta charset="utf-8"><style>body{margin:0;padding:30px;background:#0c0d11;color:#d4cbb8;font:12px monospace}h1{font:32px sans-serif;letter-spacing:3px}main{display:grid;grid-template-columns:repeat(4,1fr);gap:20px}figure{margin:0}img{width:100%;display:block}figcaption{border-top:1px solid #444;padding-top:10px;font-size:10px}</style><h1>OVERPRINT / ONE MINUTE</h1><p>ONE PHRASE · TWO DRAWINGS · SEVEN SECONDS AGAINST ELEVEN</p><main>${cards}</main>`,
);
console.log(
  `Rendered ${60 * 12} frames and reproducible performance to ${out}`,
);
