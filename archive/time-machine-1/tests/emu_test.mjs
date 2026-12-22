// SPDX-License-Identifier: MPL-2.0
// TIME MACHINE's browser emulator (make web) under node, through fm1-base's own worklet: it boots, draws, and plays
// by itself, and a knob reaches the app.   node tests/emu_test.mjs build/emu
import { startEmu, check, done } from "../fm1-base/tests/emu_harness.mjs";

const emu = await startEmu(process.argv[2] || "build/emu");
check(emu.take("ready").length === 1, "the worklet says ready after the load");
emu.run(700);
const frames = emu.take("frame");
const fb = frames.filter((f) => f.fb).pop();
check(frames.length >= 15, `about 30 frames a second reach the page (${frames.length} in 0.7 s)`);
check(!!fb && fb.fb.some((v) => v !== 0), "the screen is drawn after boot");
// PLAY (button 10) blinks on every kick: dark through the four-bar intro, then it blinks
emu.take("frame");
const pad = emu.run(4000);
check(pad > 0.01, `the pad and sub sound without a touch (peak ${pad.toFixed(3)})`);
check(!emu.take("frame").some((f) => f.buttons & 1 << 10), "no kick in the intro");
emu.run(4500);
emu.take("frame");
const kick = emu.run(2000);
check(emu.take("frame").some((f) => f.buttons & 1 << 10), `the kick comes in after the intro (peak ${kick.toFixed(3)})`);
check(kick < 1.0, "nothing clips");
// a knob: K1 (role 3, plat.h EN_K1) turned changes DEPTH, so SAVE (button 7) lights; before, it is dark
emu.take("frame");
emu.run(300);
check(!emu.take("frame").some((f) => f.buttons & 1 << 7), "SAVE is dark while nothing was changed");
emu.send({ type: "enc", role: 3, n: 5 });
emu.run(300);
check(emu.take("frame").some((f) => f.buttons & 1 << 7), "K1 turned: the setting changed and SAVE lights");
done();
