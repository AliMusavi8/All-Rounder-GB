const {chromium}=require('playwright-core'),{pathToFileURL}=require('url'),assert=require('assert');
const exe=process.env.CHROME;
(async()=>{
 const browser=await chromium.launch({executablePath:exe,headless:true,args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']});
 const p=await browser.newPage({viewport:{width:1152,height:720}});
 const state=()=>p.evaluate(()=>Module.state);
 const wait=ms=>p.waitForTimeout(ms);
 const key=async k=>{await p.keyboard.press(k,{delay:50});await wait(140)};
 const is=async m=>p.waitForFunction(m=>Module.state?.[0]===m,m,{timeout:15000});
 const tap=async(x,y)=>{await p.mouse.click(x*2.25,36+y*2.25);await wait(180)};
 const point=async(x,y)=>{await is(2);await key("Escape");await is(6);await tap(27+x*288/896,60+y*162/504)};
 const story=async()=>{await is(3);await wait(110);for(let i=0;i<4&&(await state())[0]==3;i++)await key('Enter')};
 const area=async a=>p.waitForFunction(a=>Module.state[2]===a,a,{timeout:17000});
 try{
 p.on('pageerror',console.error);
 await p.goto(pathToFileURL(__dirname+'/../build/check.html').href);
 await is(0);
 // Valid post-story save with all optional content still available.
 await p.evaluate(()=>localStorage.setItem("gb.apricot.v2","2 0 11 0 0 0 0 48 7 202 238"));
 await p.reload();await is(0);await key('Enter');await is(2);
 await point(797,198);await story();assert.equal((await state())[9],1);
 await point(832,65);await area(1);console.log('orchard patch pass');
 await point(845,268);await story();assert.equal((await state())[9],3);
 await point(810,52);await area(2);console.log('river patch pass');
 await point(504,133);await story();assert.equal((await state())[9],7);
 await point(53,469);await area(1);console.log('pass patch pass');
 await point(173,280);await story();const s=await state();assert.equal(s[10],1);assert.equal(s[7],54);
 await p.reload();await is(0);await key('Enter');await is(2);assert.equal((await state())[10],1);assert.equal((await state())[7],54);console.log('SASH PERSISTED');
 await point(815,151);await story();await is(4);await key('Escape');await key('Enter');await is(2);assert.equal((await state())[7],54);console.log('side battle flee passed');
 }catch(e){console.log('ERROR',await state(),e);await p.screenshot({path:__dirname+'/../build/sidefail.png'});process.exitCode=1}finally{await browser.close()}
})();
