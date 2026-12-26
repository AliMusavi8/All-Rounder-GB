// Check every guide from a legacy save, locked gates, and trading inputs on the same frame.
const {chromium}=require('playwright-core');
const {pathToFileURL}=require('node:url');
const path=require('node:path');
const assert=require('node:assert/strict');
(async()=>{
 const b=await chromium.launch({executablePath:process.env.CHROME,headless:true,args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']});
 const p=await b.newPage({viewport:{width:1024,height:576}});
 const wait=ms=>p.waitForTimeout(ms);
 const key=async k=>{await p.keyboard.press(k);await wait(135)};
 const tap=async(x,y)=>{await p.mouse.click(2*x,2*y);await wait(165)};
 const load=async(a,x,y,stage=11,stamps='')=>{
    await p.evaluate(v=>localStorage.setItem('gb.apricot.v2',v),
      '2 '+a+' '+stage+' 0 0 0 0 '+(stage===11?48:28)+' 3 '+x+' '+y+stamps);
    await p.reload();await screen(0);await key('Enter');await screen(2);await wait(270);
 };
 const screen=n=>p.waitForFunction(n=>Module.state?.[0]===n,n,{timeout:6500});
 const tour=n=>p.waitForFunction(n=>Module.state?.[0]===10&&Module.tour?.[0]===n,n,{timeout:6500});
 const state=()=>p.evaluate(()=>[Module.state,Module.tour]);
 const shot=n=>p.screenshot({path:path.join(__dirname,'../build/'+n+'.png')});
 try{
   await p.goto(pathToFileURL(path.join(__dirname,'../build/check.html')).href);await screen(0);
   await load(0,202,238,0);
   await key('Escape');await screen(6);
   await tap(27+832*288/896,60+65*162/504);
   assert.equal((await state())[0][0],6);
   await shot('locked-road');
   await key('Escape');await key('b');await tour(0);
   await key('ArrowRight');await key('Enter');assert.equal((await state())[1][0],0);
   await key('ArrowDown');assert.equal((await state())[1][1],3);
   await key('Enter');await tour(1);
   await p.keyboard.down('ArrowRight');
   await p.waitForFunction(()=>Module.tour[3]>=322,null,{timeout:5000});
   await key('z');await p.keyboard.up('ArrowRight');await tour(2);
   await key('Escape');await tour(1);await key('Escape');await tour(0);
   console.log('Locked road, route navigation and interaction while walking passed');
   for(const [a,x,y,route] of [[0,224,313,0],[0,580,245,3],[1,238,310,13],[2,246,392,10]]){
     await load(a,x,y);await key('z');await screen(3);await shot('guide-'+route);await key('z');await tour(0);
     assert.equal((await state())[1][1],route);
     await key('Escape');await screen(2);
   }
   await load(0,224,313,11,' 1');await key('z');await screen(3);await key('z');await tour(0);
   assert.equal((await state())[1][1],1);
   await key('ArrowLeft');await key('Enter');await tour(1);
   await key('c');await tour(4);await wait(250);await key('Enter');await tour(0);
   assert.equal((await state())[0][8],3);
   console.log('All four field guides, first unfinished stop and re-reading notes passed');
   await load(0,202,238,11,' 255');
   await key('b');await tour(0);await key('Enter');await tour(1);await key('Enter');await tour(2);
   await key('Enter');await tour(3);
   await p.waitForFunction(()=>Module.combat?.[0]===0);
   await key('Escape');await key('Enter');await tour(1);
   const [g]=await state();assert.equal(g[14],255);assert.equal(g[7],48);assert.equal(g[8],3);
   console.log('Leaving a landmark fight keeps supplies and awards no stamp');
 }catch(e){console.error(await state());await shot('guides-failure');throw e}
 finally{await b.close()}
})().catch(e=>{console.error(e);process.exit(1)});
