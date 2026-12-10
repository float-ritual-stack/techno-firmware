// SPDX-License-Identifier: MPL-2.0
// TIME MACHINE's browser emulator (make web) under node, through fm1-base's own worklet: it boots, draws, and plays
// by itself.   node tests/emu_test.mjs build/emu
import { startEmu, check, done } from "../fm1-base/tests/emu_harness.mjs";

const emu = await startEmu(process.argv[2] || "build/emu");
check(emu.take("ready").length === 1, "the worklet says ready after the load");
emu.run(700);
const frames = emu.take("frame");
const fb = frames.filter((f) => f.fb).pop();
check(frames.length >= 15, `about 30 frames a second reach the page (${frames.length} in 0.7 s)`);
check(!!fb && fb.fb.some((v) => v !== 0), "the screen is drawn after boot");
const pad = emu.run(4000);
check(pad > 0.01, `the pad and sub sound without a touch (peak ${pad.toFixed(3)})`);
emu.run(5000);                          // past the four-bar intro: the kick is in
const kick = emu.run(2000);
check(kick > pad * 1.3, `the kick comes in after the intro (peak ${kick.toFixed(3)})`);
check(kick < 1.0, "nothing clips");
done();
