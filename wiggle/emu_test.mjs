// SPDX-License-Identifier: MPL-2.0
import { startEmu, check, done } from '../fm1-base/tests/emu_harness.mjs';
const emu = await startEmu('build/emu');
function frame() { return emu.take('frame').at(-1); }
function tap(bit) {
  emu.send({type:'buttons', mask:1 << bit});
  emu.run(90);
  emu.send({type:'buttons', mask:0});
  emu.run(100);
}
const peak = emu.run(1500);
check(peak > 0.01 && peak < 1, `audio peak ${peak}`);
check(frame().keys !== 0, 'crate lights');
tap(6);
const lanes = (1<<1)|(1<<3)|(1<<5)|(1<<8);
check(frame().keys === lanes, 'pet: all four parts lit');
emu.send({type:'keys',mask:8});
emu.run(100);
check(frame().keys === (lanes & ~8), 'bass goes dark on press');
emu.send({type:'keys',mask:0}); emu.run(100);
check(frame().keys === (lanes & ~8), 'bass stays dark after release');
emu.send({type:'keys',mask:8}); emu.run(90);
emu.send({type:'keys',mask:0}); emu.run(90);
emu.send({type:'keys', mask:1});
emu.run(120);
check(frame().keys === (lanes|1), 'poke');
emu.send({type:'keys', mask:0});
tap(6);
check((frame().keys & ~lanes).toString(2).split('1').length === 5, 'four matching swat keys');
tap(10);
check(emu.run(200) === 0, 'pause silences audio');
tap(10);
check(emu.run(800) > 0.01, 'resume');
done();
