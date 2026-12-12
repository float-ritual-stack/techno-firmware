import { startEmu, check, done } from '../fm1-base/tests/emu_harness.mjs';
const emu = await startEmu('build/emu');
const peak = emu.run(1700);
check(peak>0.02 && peak<1, `starts by itself, peak ${peak}`);
const frame=()=>emu.take('frame').at(-1);
check(frame().keys===298,'four lit stems');
emu.send({type:'keys',mask:298}); emu.run(130);
emu.send({type:'keys',mask:0}); emu.run(1100);
check(frame().keys===0 && emu.run(150)<0.001,'four soft mutes');
emu.send({type:'keys',mask:256}); emu.run(100);
emu.send({type:'keys',mask:1});
check(emu.run(230)>0.01,'manual cut');
emu.send({type:'keys',mask:0});
emu.send({type:'buttons',mask:1<<10}); emu.run(150);
check(emu.run(100)===0,'pause');
emu.send({type:'buttons',mask:0}); emu.run(100);
function button(bit) {
  emu.send({type:'buttons',mask:1<<bit}); emu.run(100);
  emu.send({type:'buttons',mask:0}); emu.run(110);
}
button(10); button(6); button(6);
emu.run(1000);
check((frame().keys & 1)!==0, 'crank root lit');
emu.send({type:'keys',mask:1<<24});
const spin=emu.run(1300);
check(spin>0.02 && spin<1 && (frame().buttons & (1<<8)), 'crank spin sounding');
emu.send({type:'keys',mask:1<<26}); emu.run(1300);
emu.send({type:'keys',mask:0}); emu.run(150);
check((frame().buttons & (1<<7))!==0,'crank anchor retained');
button(6);
const room=emu.run(1200);
check(room>0.02 && room<1 && (frame().buttons & (1<<5)), 'Same Room active');
function key(n) {
  emu.send({type:'keys',mask:1<<n}); emu.run(100);
  emu.send({type:'keys',mask:0}); emu.run(200);
}
key(6); key(16); key(15);
const marks=(1<<6)|(1<<16);
const rain=frame(); // take() drains every queued frame
check((rain.keys & marks)===marks && (rain.keys & (1<<15)), 'two marks survive Rain');
check(!(rain.buttons & (1<<8)), 'choosing a score takes the wheel');
button(8);
check((frame().buttons & (1<<8))!==0,'automatic journey resumed');
button(10); emu.run(150);
check(emu.run(100)===0,'Same Room stops');
done();
