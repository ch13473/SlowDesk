const plans=[
 {id:'A',title:'苹果树下',name:'麦芽',tag:'暖色果园',scale:1.01,home:[330,186],bend:[270,219],rest:[188,233],bed:[159,281],tea:[91,220],book:[339,244],pond:[410,281],lamp:[318,87],windows:[[407,135,42,39],[331,120,30,15]],palette:['#F7D47D','#AD4B29','#7F922F','#365A43','#63AD99','#693D2B']},
 {id:'B',title:'柠檬温室',name:'铅笔',tag:'微缩庭院',scale:.90,home:[305,185],bend:[275,214],rest:[222,229],bed:[179,263],tea:[151,211],book:[318,254],pond:[410,213],lamp:[287,124],windows:[[358,131,52,25],[261,128,21,37],[337,71,61,25],[254,71,57,32]],palette:['#F9D895','#F28B5A','#C9B449','#375B50','#70B6B5','#355162']},
 {id:'C',title:'松间听雨',name:'砚点',tag:'江南茶舍',scale:.96,home:[332,172],bend:[282,205],rest:[195,226],bed:[167,279],tea:[110,222],book:[279,248],pond:[397,283],lamp:[277,108],windows:[[413,114,48,43],[332,137,51,50]],palette:['#F0D9B9','#BF4627','#889751','#326253','#487C73','#354457']}
];
const shots=[
  [0,2.7,'出门','沿石径走到树下，前后脚错开落地。'],
  [3.6,4.1,'伸懒腰','前爪向前探，背拱起，再抬头回应。'],
  [5.6,6.8,'播种浇水','第一畦落种，水壶倾斜，嫩芽出土。'],
  [7.6,9.55,'番茄成熟','果实转红，收进篮子，地块留空。'],
  [10.6,12.25,'树下茶歇','壶嘴注水，杯口升起两缕茶汽。'],
  [14.6,16.8,'暮色归家','沿小路返身，窗灯由暗转亮。'],
  [17.6,20.6,'雨夜陪读','池塘起涟漪，小猫伏下，书页翻过。'],
  [22,22.55,'让出桌面','模拟全屏避让。短暂停留后恢复白天。']
];
const duration=24, fps=20;
function glow(g,x,y,r,color,alpha){
  if(alpha<.001)return;
  g.save();g.globalAlpha*=alpha;g.globalCompositeOperation='source-atop';
  let a=g.createRadialGradient(x,y,0,x,y,r);
  a.addColorStop(0,color);a.addColorStop(.42,color+'87');a.addColorStop(1,color+'00');
  g.fillStyle=a;g.fillRect(x-r,y-r,r*2,r*2);g.restore();
}
function worldLayer(img,dark){
  const canvas=document.createElement('canvas');canvas.width=960;canvas.height=720;
  const g=canvas.getContext('2d');
  g.imageSmoothingQuality='high';g.scale(2,2);g.drawImage(img,0,0,480,360);
  if(dark){
    const shade=g.createLinearGradient(200,10,300,340);
    shade.addColorStop(0,'#102452bf');shade.addColorStop(1,'#223466ab');
    g.globalCompositeOperation='source-atop';g.fillStyle=shade;g.fillRect(0,0,480,360);
  }
  return canvas;
}
function farm(g,p,t){
  const {path,oval,stroke,grad}=painter(g);
  const [x,y]=p.bed;
  g.save();g.translate(x,y);g.scale(p.scale,p.scale);
  const soil=['#8f502e','#774927','#8d5738'][plans.indexOf(p)],edge='#603b28';
  const sprout=ramp(6.86,7.9,t),ripe=ramp(8.1,9.2,t),pick=ramp(9.66,10.4,t);
  for(let j=0;j<3;j++){
    g.save();g.translate((j-1)*44,(j-1)*5);
    path('M-23 6L-11 -10 26 -6 17 13 -22 10Z','#57301d45');
    path('M-23 5L-11 -13 25 -9 16 10 -23 7Z','#a96436',edge,1.4);
    path('M-23 3L-12 -14 25 -10 16 7Z','#edb574',edge,1.2);
    path('M-18 1L-11 -11 21 -8 14 4Z',soil);
    for(let col=0;col<3;col++){
      const a=-11+col*10;
      stroke('M'+a+' 0l5 -8','#54311d',2.5);stroke('M'+(a+2)+' 0l4 -6','#c18651',1);
    }
    if(!j&&t>=5.62&&t<7.4){
      const v=ramp(5.62,6.1,t);
      oval(0,-3,5,2,'#42200b5c');oval(0,-3-36*(1-v),3,2.2,'#ffe1a1',edge,.9);
    }
    for(let k=0;k<3;k++){
      const u=(k-1)*11+1,v=k===1?-7:-1;
      const h=j===0?sprout*(1-pick):j===1?.63:.92;
      if(h<.02)continue;
      g.save();g.translate(u,v);g.scale(h,h);g.rotate(.07*S(t*3.2+j+k));
      stroke('M0 0Q-2 -10 1 -16','#42522c',2);
      for(let s of [-1,1]){
        g.save();g.scale(s,1);
        path('M0 -9 Q-1 -18 -9 -18 Q-8 -9 0 -9',grad(0,-11,-7,-17,'#397338','#b2d050'),'#385732',1);
        stroke('M0 -9L-5 -15','#d1e476',.7);g.restore()
      }
      if(!j&&ripe>0){
        oval(0,-8,ripe*6.8,ripe*6.4,grad(-4,-12,4,-5,'#ff9d50','#e64827','#b8301f'),'#882f1a',.9);
        oval(-2.2,-10,1.6,1.4,'#ffeab4');
        path('M-5 -13L-2 -15 0 -18 1 -15 6 -14 0 -12Z','#466222')
      }
      if(j===2){path('M-5 -8 Q-1 -13 5 -8 L0 2Z','#ec8d31','#a95023',1);stroke('M-3 -7l3 1','#ffe194',1)}
      g.restore()
    }
    g.restore()
  }
  if(t>6&&t<7.56){
    const a=span(6,6.28,7.22,7.56,t);
    g.save();g.globalAlpha*=a;g.translate(-21,-46-6*(1-a));g.rotate(-.4*a);
    stroke('M7 -4C26 -11 19 12 9 6','#285a54',4);
    path('M-12 6L-26 -6 -24 -9 -8 -2Z','#569589','#2f5951',1.4);
    path('M-10 -8L11 -8 13 10 Q2 14 -11 10Z',grad(-10,1,11,0,'#38685f','#91bfa4','#33756a'),'#2c554f',1.6);
    oval(0,-8,10.6,3.2,'#214b4e','#b1d3be',1.4);g.restore();
    for(let k=0;k<5;k++){
      const f=(t*2.8+k*.2)%1;oval(-47+S(k)*3,-42+f*30,1.5,2.7,'#90d7dc','#43788a',.7)
    }
  }
  const bx=81,by=5;
  oval(bx,by+6,19,4,'#4c281a40');
  stroke('M67 -3Q81 -31 95 -3',edge,3);
  if(pick){
    for(let k=0;k<3;k++){
      let f=clamp(pick*1.36-k*.18);
      oval(-44+125*f+(k-1)*8,-15+9*f-41*S(Math.PI*f),5.6,5.4,'#eb4926','#913c1f',1);
      oval(-46+125*f+(k-1)*8,-17+9*f-41*S(Math.PI*f),1.5,1.2,'#ffce88')
    }
  }
  path('M64 -4L98 -4 94 6Q81 10 68 6Z','#cb8641',edge,1.4);
  stroke('M65 -3Q83 0 97 -3 M69 3Q80 6 94 3','#ffd58a',1.7);
  for(let n=0;n<4;n++)stroke('M'+(71+n*6)+' -1l1 7','#965124',1);
  g.restore()
}
function teaSet(g,p,t){
  const {path,oval,stroke,grad}=painter(g);
  const [x,y]=p.tea;g.save();g.translate(x,y);g.scale(p.scale,p.scale);
  const ink='#5e3922',cer=p.id==='C'?'#ac4e32':p.id==='B'?'#2a4c62':p.palette[3];
  oval(0,2,36,6,'#35180649');
  for(let u of [-19,18]){
    stroke('M'+u+' -21l'+(u/4)+' 23',ink,5);stroke('M'+u+' -21l'+(u/4)+' 21','#c98142',2.3)
  }
  oval(0,-19,35,11,'#985532',ink,1.6);
  oval(0,-23,35,10,grad(0,-30,0,-14,'#f6d794','#df934a'),ink,1.6);
  oval(-4,-24,14,4,'#fff2c9','#bb743a',.9);
  stroke('M4 -33C17 -37 13 -24 4 -27',ink,4);stroke('M4 -33C17 -37 13 -24 4 -27','#ffefce',2.4);
  path('M-15 -36Q-14 -15 5 -27L7 -36Z','#ffefcb',ink,1.4);
  oval(-4,-36,10.8,3.8,'#fff8dc',ink,1.3);
  oval(-4,-35,8.8,2.5,t>11.6?'#a66325':'#e8c890');
  stroke('M-13 -32q9 3 18 0',cer,1.6);
  const pour=span(10.65,11.32,12.62,13.28,t);
  if(pour>0){
    g.save();g.globalAlpha*=pour;
    if(pour>.7){
      stroke('M0 -56Q-5 -55 -4 -35','#ad6d2a',2.8);
      stroke('M0 -56Q-6 -54 -4 -37','#ffdaa2',1.1);
    }
    g.translate(23,-58+12*(1-pour));g.rotate(-.52*pour);
    stroke('M10 -9C30 -12 25 14 11 5',cer,4);
    path('M-10 4Q-19 1 -21 -10L-17 -12Q-15 -6 -9 -6Z',cer,ink,1.3);
    oval(0,0,15,12,grad(-9,-10,9,8,'#a5c6a9',cer,'#253c39'),ink,1.1);
    oval(0,-10,10,3,cer,ink,1.4);oval(0,-14,2.6,2.6,'#efbb64',ink,1);
    stroke('M-8 -3q7 4 14 -1','#f6d89a',1.2);g.restore()
  }
  if(t>11.5)for(let n=0;n<3;n++){
    const a=(t*.46+n/3)%1;
    g.save();g.globalAlpha*=ramp(11.5,12,t)*S(Math.PI*a)*.85;
    g.translate(-5+S(t*2+n*2)*4,-37-a*30);
    stroke('M0 0C9 -6 -8 -9 1 -17','#fffae6',2.3);g.restore()
  }
  g.restore()
}
function library(g,p,t,night){
  const {path,oval,stroke,grad}=painter(g);
  const [x,y]=p.book;
  g.save();g.translate(x,y);g.scale(p.scale,p.scale);
  glow(g,0,-12,52,'#ffae39',night*.46);
  oval(2,3,32,5,'#452a1f55');
  stroke('M-18 -1L-16 -18M18 -1L16 -18','#69371f',4);
  path('M-29 -12L-24 -23H24L29 -12V-8H-29Z','#b47641','#663a23',1.5);
  path('M-26 -12L-20 -32L0 -28L20 -32L26 -12L0 -8Z',p.palette[3],'#512e1f',1.8);
  for(let s of [-1,1]){
    g.save();g.scale(s,1);
    path('M0 -11L0 -28Q6 -34 19 -33L23 -14Q9 -16 0 -11Z',grad(0,-21,20,-31,'#d49b57','#fff0bb','#fffbd5'),'#975e30',1);
    for(let k=0;k<4;k++)stroke('M4 '+(-26+3*k)+'q6 -3 12 -2','#a7784b',.86);
    g.restore()
  }
  stroke('M9 -32l2 11','#b94728',2.4);
  const f=ramp(18.6,19.87,t);
  if(f>0&&f<1){
    g.save();g.scale(C(Math.PI*f),1);g.translate(0,-7*S(Math.PI*f));
    path('M0 -28L21 -35L24 -14L0 -10Z','#fff1c7','#b08a55',1);g.restore()
  }
  g.restore()
}

const visibility=t=>1-span(21.9,22.28,22.97,23.48,t);
function render(g,i,t,raw=false){
  const opacity=visibility(t);
  // Reset the story to morning only while the garden is fully hidden.
  if(t>=22.65)t-=duration;
  const p=plans[i],{oval,path,stroke}=painter(g);
  const dusk=span(14,16.4,17,18.35,t),night=ramp(16.25,18.5,t);
  const rain=span(17.2,18.9,21.5,22.2,t);
  g.clearRect(0,0,480,360);g.save();
  g.translate(8,6);g.scale(464/480,464/480);g.imageSmoothingQuality='high';
  g.drawImage(p.day,0,0,480,360);
  if(night){
    g.save();g.globalAlpha=night;g.globalCompositeOperation='source-atop';g.drawImage(p.night,0,0,480,360);g.restore()
  }
  if(dusk>0){
    g.save();g.globalCompositeOperation='source-atop';g.globalAlpha=dusk;
    const light=g.createLinearGradient(70,20,350,300);
    light.addColorStop(0,'#feb65852');light.addColorStop(.6,'#e9764a57');light.addColorStop(1,'#7d436c91');
    g.fillStyle=light;g.fillRect(0,0,480,360);g.restore()
  }
  let lights=ramp(15.65,16.86,t);
  if(lights){
    for(let [x,y,w,h] of p.windows){
      glow(g,x,y,w*1.18,'#ff9934',lights*.38);
      g.save();g.globalCompositeOperation='screen';g.globalAlpha=lights*.35;
      const a=g.createRadialGradient(x,y,0,x,y,w*.6);
      a.addColorStop(0,'#ffcd69');a.addColorStop(1,'#ff822400');
      g.fillStyle=a;g.fillRect(x-w/2,y-h/2,w,h);g.restore()
    }
    panes(g,i,lights);
    glow(g,...p.lamp,i===2?31:19,'#ff9d42',lights*(.8+.05*S(t*3)));
    glow(g,...p.lamp,10,'#ffd484',lights);
    oval(...p.lamp,i===2?5.8:3,i===2?8.7:4,'rgba(255,241,164,'+lights*.96+')');
  }
  const [u,v]=p.pond;
  for(let k=0;k<4;k++){
    const xx=u+(k-1.5)*11, yy=v+(k%3-1)*5;
    if(rain){
      const f=(t*1.17+.354*k)%1;
      g.save();g.globalAlpha=rain*(1-f);
      oval(xx,yy,f*13,f*4,null,'#cbf4ec',1);g.restore()
    }else{
      const w=3+2.8*S(t*2+k);
      stroke('M'+(xx-w)+' '+yy+'q'+w+' 1 '+(2*w)+' 0','#fff9bfad',1.26)
    }
  }
  teaSet(g,p,t);
  const out=ramp(.24,3.65,t),back=ramp(14.88,18.85,t),walk=span(.2,.72,3.1,3.74,t)+span(14.78,15.4,18.28,18.93,t);
  const f=out-.88*back,at=k=>p.home[k]*(1-f)**2+2*p.bend[k]*f*(1-f)+p.rest[k]*f*f;
  const cx=at(0),cy=at(1)+8*S(f*Math.PI);
  const dist=Math.hypot(p.home[0]-p.rest[0],p.home[1]-p.rest[1]);
  const nap=ramp(19.05,20.12,t);
  const happy=span(4.4,4.65,5.1,5.45,t);
  const body={walk,phase:dist*(out+back*.88)/32,nap,happy,stretch:span(3.5,3.96,4.18,4.66,t),
    look:.8*S(t*.9),flip:t>14.95&&t<18.85,blink:span(.01,.085,.15,.28,(t+.2)%4.1)};
  cat(g,i,t,cx,cy,p.scale*(.84+.16*f),body);
  if(happy){
    g.save();g.translate(cx+12,cy-69-(t-4.4)*15);g.scale(happy,happy);
    path('M0 6C-16 -6 -4 -11 0 -5C4 -11 16 -6 0 6Z','#dd5938','#fff0bc',1.5);g.restore()
  }
  farm(g,p,t);library(g,p,t,night);
  if(night){
    g.save();g.globalCompositeOperation='source-atop';
    g.fillStyle='rgba(22,36,84,'+(night*.18)+')';g.fillRect(0,0,480,360);g.restore();
    glow(g,cx,cy-28,48,'#ffbd65',night*.14)
  }
  if(!rain){
    g.save();g.globalAlpha=1-night;
    const bx=136+36*S(t*.89),by=143+18*C(t*.71)+3*S(t*4.2);
    for(let k of [-1,1])oval(bx+k*3,by,2+1.7*C(t*13),4.4,'#ffefbc','#b4672d',.85,k*.63);
    stroke('M'+bx+' '+(by-2)+'l1 6','#734520',1.3);g.restore()
  }
  if(rain>0){
    g.save();g.globalCompositeOperation='source-atop';g.globalAlpha=rain;
    for(let j=0;j<61;j++){
      const v=(t*(.89+(j%5)*.065)+j*j*.21723+j*.139)%1;
      let x=71+(j*79)%376-24*v,y=113+183*v;
      if(y<(x>209?198:170)||x<60||x>435)continue;
      stroke('M'+x+' '+y+'l-2 8','#c8ecff91',1.2)
    }
    g.restore()
  }
  if(lights){
    for(let n=0;n<9;n++){
      const x=79+n*38+6*S(n+t*1.3),y=208+60*S(n*2.94)+8*C(n+t*1.4),k=lights*(.55+.41*C(2*n+t*2));
      glow(g,x,y,6,'#ffe28c',k);oval(x,y,.95,.95,'rgba(255,248,159,'+k+')')
    }
  }
  g.restore();
  if(!raw&&opacity<1){
    g.save();g.globalCompositeOperation='destination-in';g.fillStyle='rgba(0,0,0,'+opacity+')';g.fillRect(0,0,480,360);g.restore()
  }
}
async function prepare(images){
  await Promise.all(images.map(async(src,i)=>{
    let img=new Image();img.src=src;await img.decode();
    plans[i].day=worldLayer(img,false);plans[i].night=worldLayer(img,true);
  }))
}

function panes(g,i,a){
  const {path,stroke,grad}=painter(g);
  g.save();g.globalAlpha=a*.81;
  function windowPane(x,y,w,h,n,m,angle,shape=''){
    g.save();g.translate(x,y);g.transform(1,angle,0,1,0,0);
    let mask=new Path2D(shape||('M0 0h'+w+'v'+h+'h-'+w+'Z'));g.clip(mask);
    g.fillStyle=grad(0,0,0,h,'#ff9b39','#ffe08a','#ffc354');g.fillRect(0,0,w,h);
    for(let k=1;k<n;k++)stroke('M'+w*k/n+' 0v'+h,'#774020',i===2?1.2:1.8);
    for(let k=1;k<m;k++)stroke('M0 '+h*k/m+'h'+w,'#754224',i===2?1:1.6);
    g.restore()
  }
  if(i===0){
    windowPane(386,115,41,32,2,2,0,'M0 6Q18 -5 41 4V32H0Z');
    windowPane(318,112,29,17,2,1,0,'M0 17C1 -3 27 -4 29 17Z');
    stroke('M319 118l12 10 11-11','#85502e',1.6)
  }else if(i===1){
    windowPane(251,104,20,43,2,3,.25);
    windowPane(334,121,50,18,4,2,-.08);
    windowPane(299,108,18,30,2,2,-.05,'M0 9Q7 -5 18 2L18 30H0Z');
    windowPane(223,48,53,28,5,2,.11);
    windowPane(287,37,95,49,8,2,-.08,'M1 49L54 2L95 49Z');
  }else{
    windowPane(389,93,48,41,6,4,-.02);
    windowPane(348,104,15,38,2,3,0,'M0 0Q27 19 12 38H0Z');
    glow(g,321,131,32,'#ffc36b',.45)
  }
  g.restore()
}
