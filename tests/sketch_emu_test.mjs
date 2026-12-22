// SPDX-License-Identifier: MPL-2.0
// Any sketch's browser emulator (make sketch-web S=NAME) under node, through fm1-base's own worklet: it boots, draws,
// sounds by itself without clipping, and K1 turned reaches the screen.   node tests/sketch_emu_test.mjs build/sketch/NAME/build/emu
import { startEmu, check, done } from "../fm1-base/tests/emu_harness.mjs";

const emu = await startEmu(process.argv[2]);
check(emu.take("ready").length === 1, "the worklet says ready after the load");
emu.run(700);
const frames = emu.take("frame");
const fb = frames.filter((f) => f.fb).pop();
check(frames.length >= 15, `frames reach the page (${frames.length} in 0.7 s)`);
check(!!fb && fb.fb.some((v) => v !== 0), "the screen is drawn after boot");
const peak = emu.run(3000);
check(peak > 0.01, `it sounds without a touch (peak ${peak.toFixed(3)} in 3 s)`);
check(peak < 1.0, "nothing clips");
emu.take("frame");
emu.run(500);
const before = emu.take("frame").filter((f) => f.fb).pop();
// K1's row: its label and its bar, y 48..76 (sketches/common/sk_app.c draw_knobs); the step row moves on its own.
// Turned down, then up: one of the two moves it, whatever its default
const row = (f) => f.fb.slice(48 * 240, 76 * 240);
const moved = (a, b) => !!a && !!b && row(b).some((v, i) => v !== row(a)[i]);
emu.send({ type: "enc", role: 3, n: -7 });   // K1 (plat.h EN_K1)
emu.run(300);
const down = emu.take("frame").filter((f) => f.fb).pop();
emu.send({ type: "enc", role: 3, n: 20 });
emu.run(300);
const up = emu.take("frame").filter((f) => f.fb).pop();
check(moved(before, down) || moved(down, up), "K1 turned: its row on the screen changes");
done();
