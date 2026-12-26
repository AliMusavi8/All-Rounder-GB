const {chromium}=require('playwright-core'),{pathToFileURL}=require('url'),assert=require('node:assert/strict');
(async()=>{
const b=await chromium.launch({executablePath:process.env.CHROME,args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']});
try{
 const page=await b.newPage({viewport:{width:1024,height:576}});
 await page.goto(pathToFileURL(__dirname+'/../All-Rounder GB.html').href);
 const ready=async()=>{await page.waitForSelector('body.ready');await page.waitForTimeout(280)};
 const key=async k=>{await page.keyboard.press(k);await page.waitForTimeout(180)};
 const save=()=>page.evaluate(()=>localStorage.getItem('gb.apricot.v2'));
 await ready();
 await page.evaluate(()=>localStorage.setItem('gb.apricot.v2','2 0 99 -700 1 2'));
 await page.reload();await ready();
 await key('Enter');assert.match(await save(),/^2 0 0 /);
 // A stamp from an inaccessible branch is invalid and must never unlock the route.
 await page.evaluate(()=>localStorage.setItem('gb.apricot.v2','2 0 0 0 0 0 0 28 3 202 238 2'));
 await page.reload();await ready();await key('Enter');assert.match(await save(),/^2 0 0 .* 0$/);
 await page.evaluate(()=>localStorage.setItem('gb.apricot.v2','2 1 5 1 1 0 0 33 4 284 354'));
 await page.reload();await ready();await key('Enter');
 assert.equal(await save(),'2 1 5 1 1 0 0 33 4 284 354 0');
 console.log('Old river bazaar save and inaccessible stamp rejection passed');
 await page.reload();await ready();const initial=await save();
 await key('ArrowDown');await key('Enter');await key('Escape');
 assert.equal(await save(),initial);console.log('Corrupt save recovery and replacement cancellation passed');
 await key('ArrowDown');await key('Enter');await key('ArrowRight');await key('Enter');
 assert.match(await save(),/^2 0 0 /);console.log('Confirmed reset passed');
}finally{await b.close()}
})().catch(e=>{console.error(e);process.exit(1)});
