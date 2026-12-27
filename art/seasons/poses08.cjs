const {chromium}=require('playwright'),fs=require('node:fs');
(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true});
 try{
  const p=await b.newPage({offline:true});
  for(const f of ['stage4/rig','stage4/garden','stage5/malt','stage5/orchard','seasons/friends','seasons/seasons'])await p.addScriptTag({path:'art/'+f+'.js'});
  const sheet=await p.evaluate(async url=>{
   const list=await paintOrchard(url);await seasons(list,{});
   const make=(w,h)=>{let c=document.createElement('canvas');c.width=w;c.height=h;return c};
   let out=make(660,490),g=out.getContext('2d');g.fillStyle='#ecede0';g.fillRect(0,0,660,490);
   list.slice(-8,-1).filter((_,i)=>i<4||i===6).forEach((track,j)=>{
    (j===4?[0,3,6,9,12]:[0,6,11,16,26]).forEach((k,i)=>{
     let tmp=make(240,192),c=tmp.getContext('2d');c.scale(2,2);c.translate(60,84);
     track.draw(c,k);g.drawImage(tmp,5+130*i,96*j,120,96)
        if(j!==4&&i>0&&i<4){
          g.save();g.translate(5+130*i+60-(j?16:12),96*j+84-(j?21:26));
          list.at(-1).draw(g,j+(i-1)*4);g.restore()
        }
    })
   });
   return out.toDataURL()
  },'data:image/png;base64,'+fs.readFileSync('art/stage4/paintings/A.png').toString('base64'));
  fs.writeFileSync('out/v08/poses.png',Buffer.from(sheet.split(',')[1],'base64'));
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
