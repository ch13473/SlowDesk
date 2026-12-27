// All resident sprites reuse the original 480 x 360 camera. Each new animal shares the
// same animation controller, with poses evaluated through an independent 3D model.
async function seasons(tracks,urls){
  const base=tracks.filter(t=>t.pose);
  if(base.length!==9||base.reduce((n,t)=>n+t.count,0)!==244)throw Error('unknown pose layout');
  for(const [idx,key] of ['Dog','Lamb','Rabbit'].entries()){
    for(const clip of base){
      tracks.push({...clip,name:key+clip.name,draw:(g,k)=>renderFriend(g,idx+1,clip.pose(k/clip.count,k/(clip.count-1)))});
    }
  }
  function add(name,w,h,draw,count=1){
    tracks.push({name,w,h,draw,count,x:w/2,y:h/2});
  }
  for(const [key,url] of Object.entries(urls)){
    const img=new Image();img.src=url;await img.decode();
    add(key,480,360,g=>g.drawImage(img,-232,-174,464,348))
  }
  add('Toy',36,38,(g,i)=>{
    const {oval,stroke,path,grad}=painter(g);
    if(i<2){
      oval(0,0,10,10,grad(-6,-10,5,9,i?'#96fff1':'#ffbeaf',i?'#318ea2':'#e05854',i?'#164262':'#a33051'),'#643326',1);
      if(!i)stroke('M-7 -6Q6 -2 7 5 M-9 -2Q4 1 5 8 M-2 9Q1 0 6 -6 M-7 5Q-5 -4 1 -9','#ffb184',1.5);
      else stroke('M-9 0Q1 -5 7 6M-4 9Q-8 -2 1 -9','#fffbd4',2.1);
      oval(-4,-5,2,1.3,'#fffbd4');
    }else if(i===2){
      stroke('M0 -14V13','#6a5238',1.6);oval(0,11,2.4,2.4,'#df6553');
      path('M-9 4Q-5 0 -6 -6Q0 -17 6 -6Q5 0 9 4Q0 8 -9 4',grad(-8,-7,8,2,'#ffd072','#fff9cc','#e88636'),'#835121',1.3);
      stroke('M-6 2H6','#ac5328',1.3);path('M0 -11Q3 -18 11 -15Q7 -9 0 -11','#6eaa57')
    }else{
      for(let j=0;j<6;j++){g.rotate(Math.PI/3);oval(0,-6,4.3,6.4,'#fff0ea','#b87352',.75)}
      oval(0,0,4.8,4.8,'#ffbc42','#b96637',1);
    }
  },4);
  add('Treat',32,30,(g,i)=>{
    const {oval,stroke,path,grad}=painter(g);
    if(!i){
      path('M-5 -1L-12 -7V6L-6 2Q6 10 12 0Q5 -10 -5 -1','#83c3ba','#475955',1.3);
      oval(7,-1,1.3,1.3,'#43322a');stroke('M-1 -3L1 4','#e5fdf5',1.2)
    }else if(i===1){
      path('M-6 -3C-13 -12 -17 -1 -11 0C-17 6 -7 10 -6 3H6C10 11 17 3 11 0C17 -5 9 -10 6 -3Z','#ffcc76','#8c4d2e',1.4);
      for(let x=-4;x<5;x+=4)oval(x,0,1,1,'#b67634');
    }else if(i===2){
      stroke('M-9 10Q1 -1 0 -9 M-4 4L8 -4','#46724b',2);
      for(let j=0;j<3;j++){g.rotate(2*Math.PI/3);oval(0,-6,5,6,'#85b85c','#326340',1);stroke('M0 -8V-3','#f0f391',1)}
    }else{
      path('M-10 9Q-5 -6 1 -7Q9 -8 7 0Q5 6 -10 9',grad(-6,0,5,5,'#ffc764','#f97720'),'#ae5323',1);
      stroke('M-4 1l3 3 M0 -3l2 2','#ffe0a1',1.4);stroke('M4 -5l2 -6M5 -4l7 -3','#448347',3)
    }
  },4);
  add('FloatBubble',24,24,g=>{
    const {oval,stroke,grad}=painter(g);
    oval(0,0,9,9,grad(-6,-8,5,7,'#fffcd5a1','#bde9ff23','#ffa6e874'),'#b0f6fc',1.15);
    stroke('M-6 -3Q-5 -6 -1 -7 M4 6l1 -1','#fffcf4',1.9)
  });
  add('Raft',30,22,g=>{
    const {oval,path,stroke}=painter(g);
    oval(0,6,14,2.5,'#2a59678c');
    path('M-13 -2L-6 6H7L13 -2 1 0Z','#ffdb8e','#794126',1);
    path('M-7 1L0 -9 7 1Z','#fffbee','#854828',1);
    stroke('M0 -7L1 1','#cc4636',1.6)
  });
  add('Pillow',86,32,g=>{
    const {oval,stroke,grad}=painter(g);
    oval(0,4,40,11,'#5e32144b');
    oval(0,2,37,11,'#984529','#6b3528',1.4);
    oval(0,0,37,10,grad(-32,2,24,4,'#ffd090','#f69673','#e7795a'),'#9f472b',1.2);
    for(let k=-3;k<4;k++)stroke('M'+(9*k-1)+' '+(9-k*k*.42)+'l3 0','#fff4d1',1.3)
  });
  add('Flurry',16,16,(g,i)=>{
    const {oval,path,stroke}=painter(g);
    if(i===0){
      oval(0,0,2.1,2.1,'#fffef1','#c3ddfb',.4);oval(0,0,4,4,'#ffffff44');
    }else if(i===1)path('M-6 3Q-3 -6 5 -4Q8 4 -6 3','#ffbace','#e87a98',.7);
    else if(i===2)path('M0 -7L2 -3L6 -4L4 0L6 3L1 3L0 7L-1 4L-6 1L-4 -1L-5 -4L-2 -3Z','#ec6b28','#bd421a',.7);
    else {oval(0,0,2,5,'#f2e4a7','#957946',.7,.81);stroke('M1 -1L-4 4','#976a33',.7)}
  },4);
  // Cat-only tracks follow the complete shared pose bank, preserving all offsets.
  for(const [name,count,pose] of [
    ['Wash',48,u=>({
      t:tau*u,groom:span(0,.21,.79,1,u),wipe:span(.24,.37,.42,.54,u)+span(.55,.68,.72,.83,u)*span(0,.21,.79,1,u),
      look:-.5*S(Math.PI*u),ear:span(.32,.4,.45,.52,u),earFar:.63*span(.63,.68,.72,.82,u),
      blink:span(.18,.27,.44,.55,u)+span(.55,.62,.76,.89,u)
    })],
    ['Study',56,u=>({
      t:tau*u,study:span(0,.17,.78,1,u),look:-.66*S(Math.PI*u),
      scan:-span(.11,.18,.24,.45,u)+span(.27,.43,.48,.53,u)-span(.49,.54,.6,.75,u)+span(.62,.73,.78,.87,u),
      blink:span(.46,.49,.5,.53,u),earFar:span(.68,.75,.79,.9,u)
    })],
    ['Watch',13,u=>({look:(u-.5)*1.96,scan:(u-.5)*1.8,ear:Math.max(0,1-2*u)*.39,earFar:Math.max(0,2*u-1)*.44})]
  ])tracks.push({name,w:120,h:96,count,x:60,y:84,draw:(g,i)=>malt(g,pose(i/(count-1)))});
  // 9 samples of load transfer, followed by 15 samples of lateral swing.
  for(let kind=0;kind<4;++kind)tracks.push({
    name:['Carry','DogCarry','LambCarry','RabbitCarry'][kind],w:120,h:96,count:24,x:60,y:84,
    draw(g,k){
      const carry=smooth(Math.min(k/8,1)),sway=k<9?0:(k-16)/7;
      const pose={carry,sway,look:-sway*.76,ear:.58*sway,earFar:-.38*sway,
        blink:k<9?.7*span(0,.26,.41,.84,k/8):0};
      if(kind)renderFriend(g,kind,pose);else malt(g,pose);
    }
  });
  tracks.push({name:'Cover',w:72,h:58,count:19,x:36,y:48,draw(g,k){
    const f=k/18;
    if(k===18){library(g,{...plans[0],book:[0,0],scale:1},18.6,0);return;}
    const {path,oval,stroke,grad}=painter(g);
    oval(2,3,32,5,'#452a1f55');
    stroke('M-18 -1L-16 -18M18 -1L16 -18','#69371f',4);
    path('M-29 -12L-24 -23H24L29 -12V-8H-29Z','#b47641','#663a23',1.5);
    g.save();g.translate(-11*(1-f),0);
    function half(side){
      g.save();g.scale(side,1);
      path('M0 -9L0 -29L20 -33L26 -12Z',plans[0].palette[3],'#512e1f',1.7);
      path('M0 -11L0 -28Q6 -34 19 -33L23 -14Q9 -16 0 -11Z',grad(0,-21,20,-31,'#d49b57','#fff0bb','#fffbd5'),'#975e30',1);
      for(let j=0;j<4;++j)stroke('M4 '+(-26+3*j)+'q6 -3 12 -2','#a7784b',.86);
      g.restore();
    }
    half(1);stroke('M9 -32l2 11','#b94728',2.4);
    const theta=Math.PI*smooth(f),r=C(theta);
    g.transform(r,-.42*S(theta),0,1,0,0);
    half(1);
    if(r>=0){
      path('M0 -9V-30L20 -34L25 -13Z','#467867','#493921',1.4);
      path('M4 -13V-28L18 -31L22 -16Z','#548674','#f2d986',.82);
      stroke('M10 -17L15 -27M12 -21l-3 -3M13 -23l4 -1','#f9d981',1.55);
    }
    g.restore();
  }});

  // Anticipation, three uneven bites, a swallow and a return to neutral.
  for(let kind=0;kind<4;kind++)tracks.push({
    name:['Nibble','DogNibble','LambNibble','RabbitNibble'][kind],w:120,h:96,count:37,x:60,y:84,
    draw(g,k){
      const u=k/36, lean=span(0,.18,.49,.73,u);
      const jaw=span(.12,.18,.20,.26,u)+span(.28,.33,.35,.43,u)+span(.46,.53,.54,.61,u);
      const taste=span(.57,.69,.76,.99,u);
      const pose={t:tau*u,sniff:lean*[1,.86,1.12,.92][kind],chew:jaw,look:-.52*lean,
        blink:(kind===3?.43:.65)*jaw+.82*taste,
        happy:.56*taste,ear:(kind===3?1.6:1)*span(.04,.12,.18,.31,u)-.5*span(.44,.56,.66,.8,u),
        earFar:.77*span(.29,.36,.43,.57,u),wave:kind===1?.38*span(0,.14,.19,.37,u):0};
      if(kind)renderFriend(g,kind,pose);else malt(g,pose);
    }
  });
  for(let kind=1;kind<4;kind++)tracks.push({
    name:['','DogWatch','LambWatch','RabbitWatch'][kind],w:120,h:96,count:13,x:60,y:84,
    draw(g,k){let look=k/6-1;renderFriend(g,kind,{look,ear:look*.79,t:look*.52})}
  });
  const snack=tracks.find(c=>c.name==='Treat');
  add('Portion',32,30,(g,k)=>{
    const f=[1,.73,.46][Math.floor(k/4)];
    g.save();g.scale(f,f);snack.draw(g,k%4);g.restore();
  },12);
}
