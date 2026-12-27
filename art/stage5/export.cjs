// Build-time only. No JS runtime required by SlowDesk.
const fs=require('node:fs'),path=require('node:path'),{chromium}=require('playwright');
const {execFileSync}=require('node:child_process');
process.chdir(path.resolve(__dirname,'../..'));
const dir='out/rc4/';fs.mkdirSync(dir,{recursive:true});
(async()=>{
 const browser=await chromium.launch({channel:'chrome',headless:true});
 try{
  const page=await browser.newPage({offline:true});
  for(const k of ['stage4/rig','stage4/garden','stage5/bough','stage5/malt','stage5/orchard','seasons/painted','seasons/landmarks','seasons/seasons'])await page.addScriptTag({path:'art/'+k+'.js'});
  const png=p=>'data:image/png;base64,'+fs.readFileSync(p).toString('base64');
  const urls=Object.fromEntries(['Meadow','Forest','Snow','Spring','Autumn'].map(id=>[id,png('art/seasons/rc4/'+id.toLowerCase()+'.png')]));
  const list=await page.evaluate(async ([url,urls])=>{
    window.list=await paintOrchard(url);
    await seasons(window.list,urls,paintFriend);
    orchardExtras(window.list);
    landmarks(window.list);
    return list.map(({name,w,h,count,x,y})=>({name,w,h,count,x,y}))
  },[png('art/stage5/sunlit.png'),urls]);
  const file=fs.openSync(dir+'asset.raw','w');
  for(const [i,r] of list.entries()){
    if(r.count>8)console.log(r.name,r.count);
    const encoded=await page.evaluate(i=>{
      const {name,w,h,x,y,draw,count}=list[i],items=[];
      const canvas=document.createElement('canvas');canvas.width=w*2;canvas.height=h*2;
      const g=canvas.getContext('2d',{willReadFrequently:true});g.imageSmoothingQuality='high';
      for(let j=0;j<count;j++){
        g.clearRect(0,0,w*2,h*2);g.save();g.scale(2,2);g.translate(x,y);draw(g,j);g.restore();
        const b=g.getImageData(0,0,w*2,h*2).data;
        let ink=0;
        for(let a=0;a<b.length;a+=4){
          const alpha=b[a+3]/255,r=b[a];ink+=alpha;
          b[a]=b[a+2]*alpha;b[a+1]*=alpha;b[a+2]=r*alpha;
          if(w===120&&h===96&&alpha>.1){
            const n=a/4;
            if(n<2*w||n>=4*w*h-2*w||n%(2*w)===0||n%(2*w)===2*w-1)throw Error(name+' clipped '+j)
          }
        }
        if(ink<1)throw Error(name+' empty '+j);
        let s='';for(let k=0;k<b.length;k+=16384)s+=String.fromCharCode(...b.subarray(k,k+16384));
        items.push(btoa(s))
      }return items
    },i);
    for(const frame of encoded)fs.writeSync(file,Buffer.from(frame,'base64'))
  }
  fs.closeSync(file);fs.writeFileSync(dir+'asset.json',JSON.stringify(list));
  execFileSync('python',['art/stage5/pack.py'],{windowsHide:true,stdio:'inherit'});
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
