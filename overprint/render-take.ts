#!/usr/bin/env bun
// Render a saved performance with the same engine and terminal pixel renderer.
import { mkdirSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { Overprint } from "./engine";
import { render } from "./draw";
import { png, rasterCells } from "./vendor/saver/render";
const [file, out = "overprint/artifacts/frames", secondsArg, fpsArg] =
  process.argv.slice(2);
if (!file)
  throw new Error(
    "bun overprint/render-take.ts PERFORMANCE.json OUTPUT_DIR [SECONDS] [FPS]",
  );
const take = await Bun.file(file).json(),
  e = new Overprint();
e.replay(take, take.initial.time);
e.load(take.initial);
const seconds = Math.min(
    (take.end - take.initial.time) / 1000,
    Number(secondsArg ?? 60),
  ),
  fps = Number(fpsArg ?? 12);
if (
  !Number.isFinite(seconds) ||
  seconds <= 0 ||
  seconds > 3600 ||
  !Number.isFinite(fps) ||
  fps < 1 ||
  fps > 60
)
  throw new Error("Use 1..3600 seconds and 1..60 fps");
mkdirSync(out, { recursive: true });
let index = 0;
for (let f = 0; f < seconds * fps; f++) {
  const t = take.initial.time + (f * 1000) / fps;
  while (index < take.actions.length && take.actions[index].at <= t) {
    const a = take.actions[index++];
    e.advanceTo(a.at);
    e.dispatch(a.action);
  }
  e.advanceTo(t);
  writeFileSync(
    join(out, `frame-${String(f).padStart(6, "0")}.png`),
    png(
      rasterCells(render(e.state.scene, 128, 48), 128, 0, 0, 128, 48, 8, 16, 1),
    ),
  );
}
console.log(`${Math.ceil(seconds * fps)} frames in ${out}`);
