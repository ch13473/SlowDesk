// Shared fixed-size layers for both renderers, evaluated once at export.
function landmarks(tracks){
  const add=(name,w,h,count,draw,y=h/2)=>tracks.push({name,w,h,count,x:w/2,y,draw});
  add('Rotor',116,116,48,(g,i)=>{
    const {path,oval,grad,stroke}=painter(g);
    g.scale(.9,1);g.rotate(i*tau/192);
    for(let d=0;d<4;d++){
      path('M-2 -12L-8 -52L8 -52L4 -12Z',grad(-8,0,8,0,'#e4a259','#fff4c5','#ffdd88'),'#854022',1.25);
      for(let y=18;y<51;y+=7)stroke('M-'+(y*.14)+' -'+y+'h'+y*.28,'#b36c37',.86);
      stroke('M0 -54V0','#844121',3.2);stroke('M-1 -53V0','#da8f44',1.1);
      g.rotate(tau/4);
    }
    oval(0,0,7,7,grad(-4,-5,4,6,'#fff2aa','#d4832e','#7b3d21'),'#753719',1);
    oval(0,0,2,2,'#693518');
  });
  add('WinterGuest',52,62,3,(g,k)=>{
    const {path,oval,stroke,grad}=painter(g);
    const ice=grad(-11,0,12,5,'#fffef0','#e9f8ff','#adc4eb');
    oval(0,26,19,3,'#75599a44');
    oval(0,13,15,13,ice,'#7385a6',1);
    if(!k)return;
    stroke('M-12 11L-21 1M-17 5L-22 6M12 10L22 -1M19 3L18 -3','#784039',1.84);
    oval(0,-6,11.6,11.2,ice,'#7385a6',1);
    for(let d of [-1,1])oval(d*4,-7,1.52,1.71,'#493236');
    for(let y of [12,18])oval(0,y,1.53,1.53,'#513435');
    path('M0 -5L-8 -3L0 -2Z','#ef7322','#a75023',.63);
    if(k<2)return;
    path('M-11 -14Q-5 -31 9 -20L14 -17L10 -12Z','#da4632','#9d291d',1);
    oval(13,-18,3.6,3.6,'#fff8d9');
    stroke('M-11 -14Q-1 -11 10 -14','#ffb64a',3.7);
    stroke('M-10 3Q0 6 10 3L15 15','#bf3521',5);stroke('M-9 2Q0 5 10 2','#ff8939',1.45);
  });
  add('Hedge',52,40,12,(g,i)=>{
    const {oval,path,grad,stroke}=painter(g);
    g.translate(0,5);g.rotate(-.19*i/11);
    let shape='M-16 7';
    for(let j=0;j<=24;j++){
      let a=Math.PI*j/24,r=j%2?14:18;
      shape+='L'+(3-r*C(a))+' '+(4-r*S(a));
    }
    path(shape+'Z',grad(-11,-14,6,10,'#d97e32','#904b2d','#59301e'),'#633327',1);
    for(let j=-2;j<=2;j++)stroke('M'+(4+5*j)+' -4l2 -4','#f8b661',1.26);
    for(let x of [-10,10])oval(x,8,4,2.8,'#6f3b22');
    path('M-20 2Q-15 -9 -7 -4Q2 6 15 5Q-4 15 -20 2', '#ffe6ae','#863e1f',.9);
    oval(-12,0,1.9,2,'#382532');oval(-12.55,-.6,.7,.7,'white');oval(-20,2,2.5,2,'#452a28');
    oval(-8,3,2.2,1.2,'#ff9c70');
    oval(-6,-5,3,3,'#efa876','#87421e',1);
  });
  add('Sakura',20,20,1,g=>{
    const {oval}=painter(g);
    for(let j=0;j<5;j++){g.rotate(tau/5);oval(0,-4,3.53,4.65,'#ffd1d9','#c55565',.78);}
    oval(0,0,2.5,2.5,'#ffc432','#da712f',.7);
  });
  add('GlowBug',30,30,1,g=>{
    let l=g.createRadialGradient(0,0,0,0,0,14);
    l.addColorStop(0,'#ffffba');l.addColorStop(.29,'#faff5694');l.addColorStop(1,'#fff23900');
    const {oval}=painter(g);oval(0,0,14,14,l);oval(0,0,2.88,2.88,'#ffffcc','#b4830e',.88);
  });
  for(const [idx,name] of ['DogCurious','LambCurious','RabbitCurious'].entries()){
    add(name,120,96,30,(g,j)=>{
      const u=j/29;
      paintFriend(g,idx+1,{t:tau*u,notice:span(.03,.21,.45,.71,u),look:-.93*span(0,.15,.45,.78,u),
        ear:span(0,.12,.22,.54,u),earFar:span(.13,.31,.41,.62,u),
        blink:span(.43,.49,.51,.57,u),happy:span(.64,.77,.86,1,u)});
    },84);
  }
}
