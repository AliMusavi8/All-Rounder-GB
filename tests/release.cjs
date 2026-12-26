// Exercise the shipped builds in Chromium. No web server or network access needed.
const {chromium}=require('playwright-core');
const {pathToFileURL}=require('node:url');
const path=require('node:path');
const assert=require('node:assert/strict');
const root=path.join(__dirname,'..');
const game=pathToFileURL(path.join(root,'All-Rounder GB.html')).href;
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROME,headless:true,args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']});
 try{
  for (const portable of [true,false]){
   const page=await browser.newPage({viewport:portable?{width:1024,height:576}:{width:844,height:390},hasTouch:!portable,isMobile:!portable});
   let errors=[],messages=[];
   page.on('pageerror',e=>errors.push(String(e)));
   page.on('console',m=>{messages.push(m.text());if(m.type()==='error')errors.push(m.text())});
   await page.route('**/*', r=>{
    let url=new URL(r.request().url());
    if(url.protocol==='file:')return r.continue();
    if(url.hostname!=='gbgame.test'||!/^\/index\.(js|html|wasm)$/.test(url.pathname))return r.abort();
    return r.fulfill({path:path.join(root,'dist',url.pathname.slice(1)),contentType:({'/index.html':'text/html','/index.js':'application/javascript','/index.wasm':'application/wasm'})[url.pathname]});
   });
   await page.goto(portable?game:'https://gbgame.test/index.html');
   await page.waitForSelector('body.ready',{timeout:12000});
   assert.equal(await page.title(),"All-Rounder GB");
   const assertWebGL=()=>page.evaluate(()=>!!document.querySelector('canvas').getContext('webgl2'));
   assert(await assertWebGL());
   await page.waitForTimeout(440);
   const box=await page.locator('canvas').boundingBox();
   async function tap(x,y){
    const px=box.x+box.width*x/512,py=box.y+box.height*y/288;
    if(portable)await page.mouse.click(px,py);
    else await page.touchscreen.tap(px,py);
    await page.waitForTimeout(270);
   }
   const save=()=>page.evaluate(()=>localStorage.getItem('gb.apricot.v2'));
   assert.equal(await save(),null);
   if(portable){
    // A press and release in the same frame must still start a journey.
    await page.keyboard.press("Enter");
    await page.waitForFunction(()=>window.miniaudio?.devices.some(d=>d?.webaudio?.state==="running"),null,{timeout:4000});
    await page.waitForTimeout(240);
   }else{
    await tap(486,17);
    assert.equal(await page.evaluate(()=>localStorage.getItem('gb.apricot.muted')),'1');
    await tap(486,17);
    await tap(256,192);
   }
   assert.match(await save(),/^2 0 0 /);
   await tap(240,210);await tap(240,210);
   await tap(256,107);
   await page.waitForFunction(()=>localStorage.getItem('gb.apricot.v2').startsWith('2 0 1 '),null,{timeout:5000});
   await page.reload();await page.waitForSelector('body.ready');await page.waitForTimeout(240);
   await tap(252,165);
   await page.waitForTimeout(400);
   assert.match(await save(),/^2 0 1 /);
   // Follow a regional label, meet the cook and finish the recipe on real builds.
   await tap(464,266);
   await tap(45,267);
   await page.screenshot({path:path.join(root,'build',portable?'offline-map.png':'touch-map.png')});
   await tap(265,126); // Skardu / Ghanche
   await tap(418,227);
   await tap(355,225);
   await page.waitForTimeout(1550);
   await tap(178,257);
   for(const x of [208,400,112])await tap(x,186);
   await page.waitForFunction(()=>localStorage.getItem('gb.apricot.v2').endsWith(' 8192'),null,{timeout:5000});
   await page.waitForTimeout(350);
   await page.screenshot({path:path.join(root,'build',portable?'offline-stamp.png':'touch-stamp.png')});
   assert.equal(await page.evaluate(()=>typeof Module.state),'undefined');
   assert.equal(await page.evaluate(()=>typeof Module.tour),'undefined');
   assert(messages.some(x=>x.includes('Device initialized successfully')));
   assert.deepEqual(errors,[]);
   console.log(portable?'Offline file + mouse passed':'Hosted WebAssembly + mobile touch passed');
   await page.close();
  }
 } finally{await browser.close()}
})().catch(e=>{console.error(e);process.exit(1)});
