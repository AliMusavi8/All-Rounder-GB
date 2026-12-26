// Play all 19 landmark activities through the same inputs used by the shipping game.
const {chromium}=require('playwright-core');
const {pathToFileURL}=require('node:url');
const assert=require('node:assert/strict');
const path=require('node:path');
const root=path.join(__dirname,'..');
(async()=>{
 const b=await chromium.launch({executablePath:process.env.CHROME,headless:true,args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']});
 const p=await b.newPage({viewport:{width:1024,height:576},hasTouch:true});
 const wait=ms=>p.waitForTimeout(ms);
 const status=()=>p.evaluate(()=>[Module.state, Module.tour, Module.sports, Module.combat, Module.outdoors]);
 const game=async n=>p.waitForFunction(n=>Module.state?.[0]===n,n,{timeout:9000});
 const tour=async (n,ms=6500)=>p.waitForFunction(n=>Module.state?.[0]===10 && Module.tour?.[0]===n,n,{timeout:ms});
 const snap=async n=>{await wait(95);await p.screenshot({path:path.join(root,'build',n+'.png')})};
 const key=async(k='Enter',ms=105)=>{await p.keyboard.press(k);await wait(ms)};
 const tap=async(x,y,ms=108)=>{await p.touchscreen.tap(x*2,y*2);await wait(ms)};
 let errors=[];
 p.on('pageerror',e=>errors.push(e.message));
 p.on('console',m=>{if(m.type()==='error'||m.text().includes('WARNING:'))errors.push(m.text())});
 async function solveSport(k){
   for(let z=0;z<240;z++){
     const [,t,s]=await status();
     if(t[0]!==3)return;
     const [kind,score,target,pos,balance,aim,flight]=s;
     assert.equal(kind,k);
     if(k===0||k===3){
       if(Math.abs(target-pos)>6)await tap(k===0?250:target,k===0?target:204,110);
       else await wait(110);
     }else if(k===1&&Math.abs(balance)<.35)await key('z',420);
     else if(k===2&&flight===0&&Math.abs(aim-target)<24)await tap(224,168,590);
     else await wait(35);
   }
   throw Error('sport ran long');
 }
 async function workshop(k){
    if(k===1) await wait(3650);
    const choices=[[0,1,1,2,3,3,3],[0,2,1,1,0],[1,3,0],[0,1,0,1,0],[0,5,1,7,2,4,3,6]][k];
    const cols=[4,3,4,2,4][k];
    for(const i of choices)await tap(64+(i%cols+.5)*384/cols,k===4?127+64*Math.floor(i/4):184,135);
 }
 async function postcard(k){
    const tiles=[[2,0,3,1],[3,2,0,1],[3,5,4,2,0,1]][k];
    const cols=[4,1,3][k];
    const touch=i=>tap(64+(i%cols+.5)*384/cols,44+(Math.floor(i/cols)+.5)*200/(tiles.length/cols),128);
    for(let i=0;i<tiles.length;i++){
       const j=tiles.indexOf(i);if(i===j)continue;
       await touch(i);await touch(j);
       [tiles[j],tiles[i]]=[tiles[i],tiles[j]];
    }
 }
 async function photos(){
    for(let j=0;j<12;j++){
       const [,t,,,o]=await status();
       if(t[0]!==3||o[2]===3)return;
       if(o[5]>0){await wait(180);continue}
       await tap(o[3],o[4],395);
    }
 }
 async function spar(){
   for(let i=0;i<210;i++){
    const [,t,,combat]=await status();
    if(t[0]!==3)return;
    let [phase,elapsed,charge]=combat;
    if(phase===0){await tap(charge===3?350:60,231)}
    else if(phase===2||phase===5){
      if(elapsed>.71)await key('z',500);
      else await wait(40);
    }else await wait(140);
   }
   throw Error('spar ran long');
 }
 try{
   await p.goto(pathToFileURL(path.join(root,'build/check.html')).href);
   await game(0);await key();await game(3);await wait(130);await key();await key();await game(2);
   await tap(46,211);await game(6);await tap(411,118);await tour(0);
   await snap('atlas');
   await key('ArrowRight');await snap('locked');await key();assert.equal((await status())[1][0],0);
   await tap(465,18);await game(6);await key('Escape');await game(2);
   await tap(45,267);await tour(0);
   for(let i=0;i<19;i++){
      await tour(0);
      let [g,t]=await status();
      assert.equal(t[1],i);assert.equal(t[6],1);
      console.log('Stop',i+1,'activity',t[7],t[8],'HP',g[16]);
      if([3,9,18].includes(i))await snap('route'+i);
      if(i%2)await tap(420,225);else await key();
      await tour(1);await snap('village'+i);
      if(i%2)await tap(357,223);else await key('g');
      await tour(2);await snap('brief'+i);
      if(i%2)await tap(191,259);else await key();
      await tour(3);await snap('activity'+i);
      await [solveSport,workshop,photos,postcard,spar][t[7]](t[8]);
      await tour(4);await wait(240);await snap('stamp'+i);
      [g,t]=await status();
      assert.equal(g[14],(1<<(i+1))-1);assert.equal(g[8],4+i);
      assert.equal(g[16],28+2*[2,9,12,18].filter(x=>i>=x).length);
      await key();
      if(i===3){
         await p.reload();await game(0);await key();await game(2);
         assert.equal((await status())[0][14],15);
         await key('b');await tour(0);
      }
   }
   await tour(6);await snap('festival');await key();await tour(0);await snap('all-stamps');
   await key('Escape');await game(2);await p.reload();await game(0);await key();await game(2);
   const [final]=await status();
   assert.equal(final[14],524287);assert.equal(final[16],36);assert.equal(final[7],36);
   assert.deepEqual(errors,[]);
   console.log('All 19 activities, festival and save reload passed');
 }catch(e){await snap('tour-failure');console.log(await status(),errors);throw e}finally{await b.close()}
})().catch(e=>{console.error(e);process.exit(1)});
