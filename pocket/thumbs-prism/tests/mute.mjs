// SPDX-License-Identifier: MPL-2.0
// Public audio boundary: a held edit must not defeat an explicit mute, and the edit remains after release.
// This intentionally fails for THUMBS 3D's audition-on-bend policy; PRISM chooses strict ownership.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const file=process.argv[2]??'build/pocket/site/thumbs-prism/thumbs.wasm';
const ex=new WebAssembly.Instance(new WebAssembly.Module(readFileSync(file)),{}).exports;
ex.th_boot();
const state=()=>new Float32Array(ex.memory.buffer,ex.th_state(),ex.th_state_n()).slice();
const run=seconds=>{let peak=0;for(let i=0;i<Math.ceil(seconds*44100/128);i++){ex.th_run();for(const at of [ex.th_l(),ex.th_r()])for(const x of new Float32Array(ex.memory.buffer,at,128)){assert(Number.isFinite(x));peak=Math.max(peak,Math.abs(x));}}return peak;};
for(let f=0;f<7;f++)ex.th_mute(f,1);
run(15);
for(let f=0;f<7;f++){
 ex.th_lean(f,.9,.8);
 assert.equal(state()[3],127,`held bend must not clear mute ${f}`);
 const peak=run(1.5);assert(peak<1e-5,`muted voice ${f} made a new sound: ${peak}`);
 ex.th_lift(f);
 const offset=f===6?475:40+2*f;
 assert(Math.abs(state()[offset]-.9)<1e-5,`edit ${f} must remain after lift`);
}
ex.th_mute(6,0);assert(run(2)>.01,'the independent kick remains available');
console.log('PASS: all seven held edits respect mute, persist after release, and kick remains audible');
// A face's visual trace must agree with the audio's continuous snake, including reversed faces.
ex.th_boot();ex.th_sides(2);ex.th_way(4);
for(let c=0;c<96;c++)if(!state()[52+c])ex.th_tap(c);
const actual=Array.from({length:6},()=>[]);let last=-1,collect=false,steps=0;
for(let block=0;block<30000&&steps<96;block++){
 ex.th_run();const s=state();if(s[248]===last)continue;last=s[248];
 const cell=s[493];if(cell===0)collect=true;if(!collect)continue;
 actual[cell>>4].push(cell&15);steps++;
}
assert.equal(steps,96);
for(let f=0;f<6;f++)assert.deepEqual(actual[f],Array.from({length:16},(_,i)=>ex.th_route_cell(4,2,f,i)),`trace matches heard Snake on face ${f+1}`);
console.log('PASS: projected trace agrees with the audio route across all six snake orientations');
