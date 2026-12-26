// Exercise held movement, pointer routing and occlusion at foot level on both sides of a post.
const {chromium}=require('playwright-core');
const {pathToFileURL}=require('node:url');
const path=require('node:path');
const assert=require('node:assert/strict');
(async()=>{
 const b=await chromium.launch({executablePath:process.env.CHROME,headless:true,args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']});
 const p=await b.newPage({viewport:{width:1024,height:576},hasTouch:true});
 const game=pathToFileURL(path.join(__dirname,'../build/check.html')).href;
 const wait=ms=>p.waitForTimeout(ms);
 const key=async k=>{await p.keyboard.press(k);await wait(120)};
 const tap=async(x,y)=>{await p.touchscreen.tap(x*2,y*2);await wait(130)};
 const state=()=>p.evaluate(()=>Module.state);
 const snap=async name=>p.screenshot({path:path.join(__dirname,'../build',name+'.png')});
 const screen=n=>p.waitForFunction(n=>Module.state?.[0]===n,n,{timeout:6000});
 const place=async (a,x,y)=>{
    await p.evaluate(save=>localStorage.setItem('gb.apricot.v2',save),'2 '+a+' 11 0 0 0 0 48 7 '+x+' '+y);
    await p.reload();await screen(0);await key('Enter');await screen(2);await wait(340);
    let s=await state();assert.equal(s[3],x);assert.equal(s[4],y);
 };
 const walk=async(toX,dir)=>{
    await p.keyboard.down(dir);
    try{await p.waitForFunction(([x,dir])=>dir==='ArrowRight'? Module.state[3]>=x : Module.state[3]<=x,[toX,dir],{timeout:3000})}
    finally{await p.keyboard.up(dir)}
 };
 try{
   await p.goto(game);await screen(0);
   await place(1,320,325);
   let start=Date.now();
   await walk(410,'ArrowRight');
   let normal=Date.now()-start;
   assert.equal((await state())[4],325);
   await p.keyboard.down('Shift');
   start=Date.now();
   await walk(320,'ArrowLeft');
   let fast=Date.now()-start;
   assert((await state())[15]);
   assert.equal((await state())[4],325);
   await p.keyboard.up('Shift');
   assert(fast<normal*.86,'Sprint timings '+[fast,normal]);
   console.log('Bridge crossing both directions in ms',normal,fast);
   await place(1,386,325);await snap('pier');
   await tap(464,266);assert.equal((await state())[15],1);
   let s=await state();
   await tap(543-s[11],259-s[12]);
   await p.waitForFunction(()=>Module.state[3]>=540,null,{timeout:3500});
   await snap('bridge');
   await tap(464,266);assert.equal((await state())[15],0);
   await place(0,310,286);await walk(363,'ArrowRight');assert.equal((await state())[4],286);
   await place(0,335,286);await snap('tree');
   await p.keyboard.down('ArrowDown');await wait(490);await p.keyboard.up('ArrowDown');
   assert((await state())[4]<302,'Trunk base was permeable');
   await place(0,335,349);await snap('tree-front');
   await place(2,300,150);await snap('pine');
   console.log('Pointer sprint, trunk base and behind-tree passage passed');
 }catch(e){console.error(await state());await snap('movement-failure');throw e}
 finally{await b.close()}
})().catch(e=>{console.error(e);process.exit(1)});
