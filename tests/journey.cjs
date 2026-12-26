const {chromium}=require('playwright-core'),{pathToFileURL}=require('url');
const path=require('path');
const exe=process.env.CHROME;
(async()=>{
const browser=await chromium.launch({executablePath:exe,headless:true,args:['--enable-unsafe-swiftshader','--use-angle=swiftshader','--autoplay-policy=no-user-gesture-required']});
const p=await browser.newPage({viewport:{width:1024,height:576}});
try{
p.on('console',m=>{if(m.type()==='error'||m.text().includes('WARNING')||m.text().includes('AUDIO:'))console.log(m.text().slice(0,210))});
p.on('pageerror',m=>console.log('error',m.message.slice(0,300)));
await p.goto(pathToFileURL(__dirname+'/../build/check.html').href);
const wait=ms=>p.waitForTimeout(ms);
const state=()=>p.evaluate(()=>Module.state);
const snap=async n=>{await wait(100);console.log(n,JSON.stringify(await state()));await p.screenshot({path:__dirname+'/../build/'+n+'.png'})};
const key=async k=>{await p.keyboard.press(k,{delay:65});await wait(90)};
const click=async(x,y)=>{await p.mouse.click(x*2,y*2,{delay:64});await wait(92)};
const is=async (m,timeout=16500)=>p.waitForFunction(m=>Module.state&&Module.state[0]==m,m,{timeout});
const story=async()=>{await is(3);await wait(120);for(let i=0;i<5&&(await state())[0]==3;i++)await key('Enter')};
const go=async()=>{await is(2);await key('g');await wait(120)};
const stage=async s=>p.waitForFunction(s=>Module.state?.[1]===s,s,{timeout:18000});
const fight=async n=>{
 await is(4);await wait(350); await snap('fight'+n);
 for(let i=0;i<70;i++){
   const st=await state();
   if(st[0]!=4)break;
   let [phase,t,charge]=await p.evaluate(()=>Module.combat);
   if(phase===0){await click(charge===3?350:60,231)}
   else if(phase===2||phase===5){
     await p.waitForFunction(()=>Module.combat[1]>=.71||![2,5].includes(Module.combat[0]),null,{timeout:3000});
     
     await key('z')
   }else await wait(200)
 }
 await is(3,3500);await snap('victory'+n);await story()
};
await is(0);await key('Enter');await story();await wait(2200);await snap('orchard');
await go();await story();await go();await story();await is(5);await snap('channel');
for(let xy of [[256,88],[308,88],[204,140],[256,192]])await click(...xy);
await story();await go();await story();await fight(0);
await go();await stage(4);await wait(600);await snap('bazaar');
await go();await story();
await p.reload();await is(0);await snap('continue');await key('Enter');await is(2);await stage(5);
await go();await story();await fight(1);
await go();await story();await is(5);await wait(450);await snap('lanterns');
for(let seq of [[1,3,2],[1,3,2,3]]){
 await p.waitForFunction(()=>Module.puzzle===0,null,{timeout:12000});
 for(let m of seq)await click(48+104*m,138)
}
await story();await go();await stage(8);await wait(500);await snap('pass');
await go();await story();await fight(2);await go();await story();await fight(3);
await go();await story();await is(9);await wait(800);await snap('end');
if((await state())[1]!==10)throw Error('Saved completion before the ending');
await key('Enter');await is(2);await snap('postgame');
if((await state())[1]!==11)throw Error('Missing post-story save');
console.log('PLAYTHROUGH PASS');
} catch(e){await p.screenshot({path:__dirname+'/../build/fail.png'});console.log(await p.evaluate(()=>[Module.state,Module.combat,Module.puzzle]));throw e}finally{await browser.close()}
})().catch(e=>{console.error(e);process.exit(1)})
