const fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url'),assert=require('node:assert/strict');
const {chromium}=require('playwright');
process.chdir(path.resolve(__dirname,'..'));
const out='out/v08/',target='dist/SlowDesk-1.0.0-rc2.html';
function file(p){
 const type={'.mp4':'video/mp4','.png':'image/png','.wav':'audio/wav'}[path.extname(p)];
 return 'data:'+type+';base64,'+fs.readFileSync(p).toString('base64');
}
const data={};
for(const name of ['lamb','dog','malt','rabbit','water'])for(const ext of ['.mp4','.png'])data[name+ext]=file(out+name+ext);
for(const name of ['rain','forest','coffee','sea','crisp','biscuit','leaf','carrot','pond','bubble'])data[name+'.wav']=file(out+name+'.wav');
const text=fs.readFileSync('tools/review08.html','utf8').replace('@SHEET@',file(out+'poses.png')).replace('@FILES@',JSON.stringify(data));
fs.writeFileSync(target,text);
(async()=>{
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--mute-audio']});
 try{
  const p=await browser.newPage({offline:true,viewport:{width:1280,height:900}});
  let errors=[];p.on('pageerror',e=>errors.push(e.message));
  await p.goto(pathToFileURL(path.resolve(target)).href);
  await p.waitForFunction(()=>document.querySelector('video').readyState>=2);
  await p.screenshot({path:out+'review.png'});
  for(const [selector,tag,n] of [['modes','video',5],['sounds','audio',10]]){
   for(let i=0;i<n;i++){
    await p.locator('#'+selector+' button').nth(i).click();
    await p.waitForFunction(tag=>{const el=document.querySelector(tag);return el.currentTime>.11&&el.duration>1&&!el.paused},tag);
    const seconds=await p.locator(tag).evaluate(el=>{el.pause();return el.duration});
    if(tag==='audio')assert(Math.abs(seconds-(i<4?24:4.2))<.03);
    console.log('PASS',selector,i,seconds);
   }
  }
  await p.setViewportSize({width:375,height:820});
  await p.locator('#modes button').first().click();
  await p.waitForFunction(()=>document.querySelector('video').currentTime>.1);
  await p.evaluate(()=>{window.scrollTo(0,0);document.querySelector('video').pause()});
  assert(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
  await p.screenshot({path:out+'narrow.png'});
  assert.deepEqual(errors,[]);
  console.log('PASS offline playback, 1280 and 375 px');
 } finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
