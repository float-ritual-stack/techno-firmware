// SPDX-License-Identifier: MPL-2.0
// PRISM's real browser boundary: touch hits the drawn cube; the new controls reach the audio owner;
// Wreck has an explicit, lasting decision; saves and kits survive the alternate layout.
import {createRequire} from 'node:module';
import {mkdirSync} from 'node:fs';
import assert from 'node:assert/strict';
const {chromium}=createRequire(import.meta.url)('playwright');
const url=process.argv[2]??'http://127.0.0.1:8766/thumbs-prism/',out=process.argv[3]??'/tmp/prism-check';mkdirSync(out,{recursive:true});
const browser=await chromium.launch({args:['--autoplay-policy=no-user-gesture-required','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
const errors=[];
async function open(width,height){
 const context=await browser.newContext({viewport:{width,height},hasTouch:true,isMobile:width<950}),p=await context.newPage();
 p.on('pageerror',e=>errors.push(e.message));p.on('console',m=>{if(m.type()==='error')errors.push(m.text());});
 await p.goto(url);await p.evaluate(async()=>{window.T=await import(`./state.js${new URL(document.querySelector('script[src]').src).search}`);});
 await p.waitForFunction(()=>window.T.it.st);await p.evaluate(()=>{T.it.sharp=.12;T.it.cube.size();});
 await p.tap('#start');await p.waitForFunction(()=>T.it.playing);await p.waitForTimeout(500);
 return p;
}
const get=(p,key,n=1)=>p.evaluate(([key,n])=>Array.from(T.it.st.slice(T.S[key],T.S[key]+n)),[key,n]);
const shot=async(p,name)=>{await p.evaluate(()=>{T.it.sharp=1;T.it.cube.size()});await p.waitForTimeout(200);await p.screenshot({path:`${out}/${name}.png`});await p.evaluate(()=>{T.it.sharp=.12;T.it.cube.size()});};
const at=(p,col,row)=>p.evaluate(([x,y])=>{const r=T.$('c').getBoundingClientRect(),q=T.it.cube.shown(T.it.cube.point(T.it.face,x+.5,y+.5));return [r.left+q.x,r.top+q.y];},[col,row]);
const delay=ms=>new Promise(r=>setTimeout(r,ms));
async function fingers(p){
 const cdp=await p.context().newCDPSession(p),points=new Map();
 const send=type=>cdp.send('Input.dispatchTouchEvent',{type,touchPoints:[...points].map(([id,[x,y]])=>({id,x,y}))});
 return {down:async(id,q)=>{points.set(id,q);await send('touchStart')},move:async(id,q)=>{points.set(id,q);await send('touchMove')},up:async(id)=>{const [x,y]=points.get(id);await cdp.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[{id,x,y}]});points.delete(id)},slide:async(id,a,b)=>{for(let k=1;k<=10;k++){points.set(id,[a[0]+(b[0]-a[0])*k/10,a[1]+(b[1]-a[1])*k/10]);await send('touchMove');await delay(22);}}};
}
try{
 if(process.env.LAYOUT_ONLY!=='1'){
 const p=await open(390,750),f=await fingers(p),wait=ms=>p.waitForTimeout(ms);
 const start=await get(p,'CELL',96),tap=await at(p,3,3);await f.down(1,tap);await wait(60);await f.up(1);await wait(250);
 assert.notDeepEqual(await get(p,'CELL',96),start,'a tap must hit the visible tile');await f.down(1,tap);await wait(60);await f.up(1);await wait(250);assert.deepEqual(await get(p,'CELL',96),start);
 const turns=await get(p,'TURN',12),a=await at(p,1,1),b=await at(p,2.2,1);await f.down(1,a);await f.slide(1,a,b);await wait(180);await f.up(1);await wait(300);
 assert.equal((await get(p,'TURN',12)).reduce((n,x,i)=>n+Math.abs(x-turns[i]),0),1,'a slow drag shifts exactly one row once');
 assert.equal((await get(p,'CELL',96)).reduce((a,b)=>a+b),start.reduce((a,b)=>a+b),'a turn conserves hits');
 await p.tap('#routes');await p.locator('#ways button').nth(6).tap();await p.locator('#sides button').nth(1).tap();await p.locator('#when button').nth(1).tap();await wait(200);
 assert.deepEqual(await get(p,'WAY'),[6]);assert.deepEqual(await get(p,'SIDES'),[1]);assert.deepEqual(await get(p,'WHEN'),[1]);assert.deepEqual(await get(p,'WHO'),[1]);
 await p.tap('#close-settings');await p.tap('#trace');await shot(p,'phone');assert(await p.locator('#route-drawing polyline').getAttribute('points'));
 await p.tap('#drift'); // the timing choice enabled it; pause evolution for exact Undo.

 const before=await get(p,'CELL',96),rect=await p.locator('#wreck').boundingBox(),w=[rect.x+rect.width/2,rect.y+rect.height/2],enter=await at(p,2,3),up=await at(p,2,1),left=await at(p,0,1);
 await f.down(1,w);await f.slide(1,w,enter);await f.slide(1,enter,up);await f.slide(1,up,left);
 const second=await at(p,3,3);await f.down(2,second);await wait(60);await f.up(2);await wait(180);await f.up(1);await wait(400);
 assert.notDeepEqual(await get(p,'CELL',96),before,'two-thumb wreck changes the phrase');await p.waitForFunction(()=>!T.$('ask').hidden, null, {timeout:3000});await wait(1600);assert(await p.locator('#ask').isVisible(),'Keep must not time out');
 await p.tap('#undo');await wait(900);assert.deepEqual(await get(p,'CELL',96),before,'Undo includes the other thumb');
 await p.locator('#cubes button').nth(1).tap();const ba=await at(p,0,1.3),bb=await at(p,3,.7);await f.down(1,ba);await f.slide(1,ba,bb);await wait(180);await f.up(1);await wait(300);assert((await get(p,'BEND',96)).some(x=>Math.abs(x)>.2),'drawing bends reaches the engine');
 await shot(p,'bends');await p.locator('#cubes button').nth(2).tap();await p.waitForFunction(()=>T.it.st[T.S.HAVE]===15,null,{timeout:15000});
 const rhythm=await get(p,'CELL',96),bend=await get(p,'BEND',96),tempo=await get(p,'BPM');await p.locator('#leaves button').nth(0).tap();await wait(300);assert.deepEqual(await get(p,'WHOLE'),[0]);assert.deepEqual(await get(p,'CELL',96),rhythm);assert.deepEqual(await get(p,'BEND',96),bend);assert.deepEqual(await get(p,'BPM'),tempo);await shot(p,'kits');
 await p.locator('#cubes button').nth(0).tap();await p.tap('#stop');await wait(300);await p.reload();await p.evaluate(async()=>{window.T=await import(`./state.js${new URL(document.querySelector('script[src]').src).search}`)});await p.waitForFunction(()=>T.it.st);assert.deepEqual(await get(p,'CELL',96),rhythm);assert.deepEqual(await get(p,'WAY'),[6]);
 console.log('PASS touch: tap, row drag, route, pairs, drift timing, two thumbs, Wreck/Undo, bends, kit preservation, reload');await p.context().close();
 }
 for(const [w,h] of [[320,568],[390,750],[844,390],[1280,650],[1440,940]]){
  const q=await open(w,h);const bad=await q.evaluate(()=>[...document.querySelectorAll('button')].filter(e=>e.offsetParent&&e.id!=='start').filter(e=>{const r=e.getBoundingClientRect();return r.width<35||r.height<43||r.left<-.5||r.right>innerWidth+.5||r.bottom>innerHeight+.5}).map(e=>[e.id,e.textContent,e.getBoundingClientRect().toJSON()]));
  assert.deepEqual(bad,[],`reachable buttons at ${w}x${h}`);
  const tile=await q.evaluate(()=>T.it.cube.axes(T.it.face,2,2).map(p=>Math.hypot(p.x,p.y)));console.log(`layout ${w}x${h}: tile ${tile.map(Math.round).join('×')} px`);assert(Math.min(...tile)>=35,'tiles remain touchable');
  await shot(q,`layout-${w}`);await q.tap('#routes');await shot(q,`routes-${w}`);await q.context().close();
 }
 assert.deepEqual(errors,[],'no browser, shader or worklet errors');console.log('PASS layouts and runtime');
}catch(e){for(const c of browser.contexts())for(const p of c.pages()){console.log(await p.evaluate(()=>({doing:T.it.st[T.S.DOING],spare:T.it.st[T.S.SPARE],playing:T.it.playing,says:T.$('says').textContent})));await p.screenshot({path:`${out}/failure.png`});}throw e;}finally{await browser.close()}
