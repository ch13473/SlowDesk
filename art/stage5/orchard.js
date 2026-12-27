// Asset drawings in design units. Exported at twice desktop resolution.
// A track can only change the contents of its slot, never the texture size.
async function paintOrchard(url){
  const bg=new Image();bg.src=url;await bg.decode();
  const tracks=[];
  function add(name,w,h,draw,count=1,x=w/2,y=h/2){
    tracks.push({name,w,h,draw,count,x,y})
  }
  add('Orchard',480,360,g=>g.drawImage(bg,-232,-174,464,348));
  function sequence(name,n,pose){
    add(name,120,96,(g,k)=>malt(g,pose(k/n,k/(n-1))),n,60,84);
    tracks[tracks.length-1].pose=pose;
  }
  sequence('Rest',56,f=>({t:tau*f,look:.6*S(f*tau),scan:span(.12,.16,.25,.39,f)-span(.64,.69,.81,.9,f),
    ear:span(.32,.35,.37,.43,f),earFar:span(.78,.825,.844,.94,f),
    blink:span(.62,.646,.663,.69,f)+.44*span(.7,.72,.73,.75,f)}));
  sequence('Stride',24,f=>({t:tau*f,phase:f,walk:1,look:-.58,ear:.16*S(tau*f)}));
  sequence('Turn',10,(f,u)=>({t:0,turn:smooth(u),look:.71*S(u*Math.PI),blink:smooth(u)*.82}));
  sequence('Stand',10,(f,u)=>({t:0,phase:0,walk:smooth(u),look:-.58*smooth(u)}));
  sequence('Stretch',36,(f,u)=>({t:tau*u,stretch:span(0,.36,.59,1,u),ear:span(.71,.78,.81,.93,u),blink:span(.16,.3,.64,.87,u)}));
  sequence('Nuzzle',24,(f,u)=>({t:tau*u,happy:span(0,.18,.61,1,u),look:-.5*S(tau*u),ear:span(0,.11,.22,.42,u)}));
  sequence('Settle',16,(f,u)=>({t:tau*u,nap:smooth(u),blink:span(0,.46,.83,1,u)}));
  sequence('Sleep',32,f=>({t:tau*f,nap:1,ear:.48*span(.7,.76,.79,.88,f),earFar:.39*span(.46,.49,.52,.57,f)}));
  sequence('Greet',36,(f,u)=>({
    t:tau*u,wave:span(.05,.31,.67,.98,u)*(.91-.09*C(tau*3*u)),
    look:.74*S(Math.PI*u),ear:span(.04,.15,.23,.4,u)-.34*span(.55,.67,.72,.9,u),
    blink:span(.36,.42,.47,.55,u)
  }));
  const p={...plans[0],book:[0,0],tea:[0,0],scale:1};
  add('Desk',72,58,(g,k)=>library(g,p,18.6+1.27*k/16,0),17,36,48);
  add('China',100,96,(g,k)=>{
    teaSet(g,p,k<2?0:10.65+2.63*(k-2)/27);
    if(k===1){
      const {oval,stroke}=painter(g);
      oval(-4,-35,8.3,2.3,'#623220');stroke('M-9 -36q10 3 9 0q-2 -1-5 0','#f5d2a1',1);
    }
  },30,44,84);
  add('Handle',48,42,g=>{
    const {oval,path,stroke,grad}=painter(g);
    stroke('M7 -4C26 -11 19 12 9 6','#285a54',4);
    path('M-12 6L-26 -6 -24 -9 -8 -2Z','#569589','#2f5951',1.4);
    path('M-10 -8L11 -8 13 10 Q2 14 -11 10Z',grad(-10,1,11,0,'#38685f','#91bfa4','#33756a'),'#2c554f',1.6);
    oval(0,-8,10.6,3.2,'#214b4e','#b1d3be',1.4);
    stroke('M-5 4Q-7 -3 1 1Q8 -5 6 2Q2 7-5 4','#ffe6a8',1.1)
  },1,27,20);
  add('BedArt',52,48,(g,k)=>{
    const {oval,path,stroke,grad}=painter(g),edge='#603b28';
    path('M-23 6L-11 -10 26 -6 17 13 -22 10Z','#57301d57');
    path('M-23 5L-11 -13 25 -9 16 10 -23 7Z','#a96436',edge,1.4);
    path('M-23 3L-12 -14 25 -10 16 7Z',grad(0,-16,0,5,'#ffe1a0','#d78b4b'),edge,1.2);
    path('M-18 1L-11 -11 21 -8 14 4Z',k>1?'#623421':'#915130');
    for(let n=-1;n<=1;n++){
      const a=n*11;
      stroke('M'+a+' 0l5 -8','#54311d',2.2);stroke('M'+(a+2)+' 0l4 -6','#c18651',1);
      if(k===1)oval(a+1,-4,2.2,1.45,'#ffdc85','#562c1e',.8);
      if(k<2)continue;
      g.save();g.translate(a,n?-2:-7);g.rotate(n*.1);
      const s=[0,0,.44,.7,.94,1,1,1][k];g.scale(s,s);
      stroke('M0 0Q-2 -10 1 -16','#42522c',2);
      for(let sign of [-1,1]){
        g.save();g.scale(sign,1);
        path('M0 -9 Q-1 -18 -9 -18 Q-8 -9 0 -9',grad(0,-11,-7,-17,'#397338','#c5df56'),'#385732',1.1);
        stroke('M0 -9L-5 -15','#d1e476',.7);g.restore()
      }
      if(k===4)oval(1,-9,3,3,'#e7db68','#837833',1);
      if(k>4)fruit(g,k===6,k===7);
      g.restore()
    }
    if(k===1){
      path('M0 -31Q-14 -13 0 -13Q14 -13 0 -31','#5fcbee','#1f505d',1.4);
      stroke('M-3 -21l1 -2','#ffffff',1.9)
    }
  },8,26,34);
  function fruit(g,carrot,berry=false){
    const {path,oval,grad,stroke}=painter(g);
    if(berry){
      path('M0 0 C-4 -3 -10 -10 -5 -13 Q0 -16 5 -13 C10 -10 4 -3 0 0',grad(-4,-12,4,-3,'#ffaf9b','#ef3c62','#ad1b46'),'#831838',.9);
      path('M-6 -14L-2 -15 0 -18 2 -15 6 -14 2 -12 0 -10 -2 -13Z','#629632','#375628',.7);
      for(let i=-1;i<=1;i++)for(let j=0;j<2;j++)oval(i*(3-j),-10+j*4,.56,.9,'#ffe7a2');
    }else if(carrot){
      path('M-6 -10 Q-1 -16 6 -10 Q4 -2 0 3 Q-4 -1 -6 -10',grad(-6,0,6,0,'#ffcf45','#ff9137','#cc5220'),'#963814',1);
      stroke('M-4 -9l4 1 M-2 -4l2 .5','#ffe194',1);
    }else{
      oval(0,-8,6.8,6.4,grad(-4,-12,4,-5,'#ff9d50','#e64827','#b8301f'),'#882f1a',.9);
      oval(-2.2,-10,1.6,1.4,'#ffeab4');
      path('M-5 -13L-2 -15 0 -18 1 -15 6 -14 0 -12Z','#466222')
    }
  }
  for(const carrot of [false,true])add(carrot?'Root':'Red',18,24,g=>fruit(g,carrot),1,9,19);
  add('BerryArt',18,24,g=>fruit(g,false,true),1,9,19);
  add('Basket',44,40,(g,k)=>{
    const {oval,path,stroke,grad}=painter(g);
    oval(0,10,20,4,'#4c281a60');
    stroke('M-15 -1Q0 -31 15 -1','#65351c',3);
    if(k){
      for(let j=-1;j<=1;j++){
        g.save();g.translate(j*8,j?2:-1);g.rotate(j*.46);fruit(g,(k&3)===2||((k&3)===3&&j===1),k>=4&&(!((k&3))||!j));g.restore()
      }
    }
    path('M-17 -4L17 -4 13 6Q0 10 -13 6Z',grad(-16,0,15,0,'#ad632e','#f3b766','#ad672a'),'#64301c',1.5);
    stroke('M-16 -3Q2 0 16 -3 M-12 3Q-1 6 13 3','#ffdd91',1.7);
    for(let n=-2;n<=2;n++)stroke('M'+(n*5)+' -1l1 7','#965124',1)
  },8);
  add('Warmth',132,132,g=>{
    const a=g.createRadialGradient(0,0,1,0,0,65);
    a.addColorStop(0,'#ffcb68d4');a.addColorStop(.25,'#ffba4581');a.addColorStop(.6,'#ff982037');a.addColorStop(1,'#ffad2c00');
    g.fillStyle=a;g.fillRect(-66,-66,132,132)
  });
  add('Lamp',148,84,g=>{
    g.translate(-301,-75);panes(g,0,1);
    const {oval,path,stroke,grad}=painter(g);
    stroke('M317 90v9','#663315',1.5);
    oval(317,105,6.6,8,grad(311,105,323,105,'#de5a24','#ffe884','#de6225'),'#ab481d',1);
    stroke('M314 97h6 M314 113h6 M317 114v4','#713b24',1.6)
  },1,0,0);
  add('Firefly',24,24,g=>{
    const a=g.createRadialGradient(0,0,1,0,0,12);
    a.addColorStop(0,'#fffac6');a.addColorStop(.19,'#ffdb6792');a.addColorStop(1,'#ffd76700');
    g.fillStyle=a;g.fillRect(-12,-12,24,24)
  });
  add('Rings',32,14,(g,k)=>{
    const {oval}=painter(g);oval(0,0,3+k*1.6,1+k*.51,null,'#d4faff',1)
  },8);
  add('Sun',40,40,(g,k)=>{
    const {oval,path,stroke,grad}=painter(g);
    if(k===2){
      path('M5 -15C-8 -6 -1 10 14 5A15 15 0 1 1 5 -15','#ffe6a1','#9f5a31',1);
      path('M9 -11L10 -7 14 -6 10 -5 9 -1 8 -5 4 -6 8 -7Z','#fffbd4')
    }else{
      for(let n=0;n<10;n++){g.rotate(tau/10);stroke('M0 -14v-3','#c17b2e',2.7);stroke('M0 -14v-3','#ffe38d',1.7)}
      oval(0,0,10,10,grad(-4,-8,5,9,'#fffbc8',k?'#ff864c':'#ffbd42'),'#b86631',1.1)
    }
  },3);
  add('Stroke',8,14,g=>painter(g).stroke('M2 -6L-2 6','#d0edff',1.15));
  add('Bead',6,8,g=>painter(g).oval(0,0,1.7,2.8,'#90d7dc','#43788a',.65));
  add('Seed',8,8,g=>painter(g).oval(0,0,3,2,'#ffe699','#6a331d',1));
  return tracks;
}
