// SPDX-License-Identifier: MPL-2.0
// The actual wasm + pinned AudioWorklet own input transport and resampling.
import {startEmu,check,done} from '../fm1-base/tests/emu_harness.mjs';
const sampleRate=Number(process.argv[2]||44100);
const emu=await startEmu('build/emu',{sampleRate});
const button=bit=>{emu.send({type:'buttons',mask:1<<bit});emu.run(85);emu.send({type:'buttons',mask:0});emu.run(85);};
check(emu.run(100)===0,'boot waits for PLAY');
button(10);
let peak=emu.run(2100);
check(peak>.1&&peak<.85,`PLAY reaches the audio output at ${sampleRate} Hz (peak ${peak.toFixed(5)})`);
emu.send({type:'enc',role:0,n:2});emu.run(100);button(2); // select/solo wood
emu.run(1000);
check(emu.run(100)<.00001,'wood solo reaches silence before a gesture');
emu.send({type:'keys',mask:1});
check(emu.run(35)>.015,'physical key reaches a dry audible tap within 35 ms');
emu.send({type:'keys',mask:0});emu.run(80);
emu.send({type:'master',value:0});emu.run(200);
check(emu.run(100)===0,'platform master silences the output');
emu.send({type:'master',value:4096});button(10);emu.run(150);
check(emu.run(100)===0,'PLAY pause silences the worklet');
done();
