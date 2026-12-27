/* SlowDesk • procedural character poses. Coordinates grow downwards from the planted paws. */
const tau=Math.PI*2,S=Math.sin,C=Math.cos;
const clamp=x=>Math.min(1,Math.max(0,x)),smooth=x=>(x=clamp(x),x*x*(3-2*x));
const ramp=(a,b,t)=>smooth((t-a)/(b-a)),span=(a,b,c,d,t)=>ramp(a,b,t)-ramp(c,d,t);
function painter(g){
  g.lineJoin=g.lineCap='round';
  function ink(p,col,line,w=1){
    if(col){g.fillStyle=col;g.fill(p)}
    if(line){g.strokeStyle=line;g.lineWidth=w;g.stroke(p)}
  }
  function path(d,...args){ink(new Path2D(d),...args)}
  function oval(x,y,rx,ry,col,line,w,angle=0){
    const p=new Path2D();p.ellipse(x,y,rx,ry,angle,0,tau);ink(p,col,line,w)
  }
  function stroke(d,c,w){path(d,null,c,w)}
  function grad(x,y,X,Y,...arr){
    const gr=g.createLinearGradient(x,y,X,Y);arr.forEach((c,i)=>gr.addColorStop(i/(arr.length-1),c));return gr;
  }
  return {path,oval,stroke,grad}
}
const coats=[
  {ink:'#683a24',fur:'#e8963b',light:'#ffc96d',deep:'#bf5925',shade:'#c7672b',milk:'#fff1ca',collar:'#40765a',iris:'#52633c'},
  {ink:'#213337',fur:'#3b5260',light:'#69808b',deep:'#253746',shade:'#283c49',milk:'#fff3db',collar:'#d18829',iris:'#bc8c30'},
  {ink:'#443731',fur:'#f9eeda',light:'#fff9e9',deep:'#3c4449',shade:'#cbb598',milk:'#fff6e5',collar:'#b43725',iris:'#4f867a'}
];
function cat(g,i,t,x,y,scale,opts={}){
  const {path,oval,stroke,grad}=painter(g),p=coats[i],{ink,fur,light,deep,shade,milk,collar,iris}=p;
  const {walk=0,nap=0,stretch=0,happy=0,look=0,phase=t*1.21,flip=false,blink=0}=opts;
  const stride=phase*tau,breath=S(t*2.18)*.72,step=walk*Math.abs(S(stride))*2.2;
  const yaw=look*3.2-walk*3.6,bob=-step+breath*(1-walk);
  g.save();g.translate(x,y);g.scale((flip?-1:1)*scale,scale);
  oval(3,0,30+walk*6,5.4,'#50312037');oval(1,-1.5,22,3.1,'#45221b35');
  const back=7+walk*9+stretch*7+nap*3;
  const high=-14+bob-8*walk-9*stretch+nap*4;
  // The tail bends along a centreline; the band positions follow the same curve.
  const tipX=34+S(t*1.7)*6+walk*10-19*nap,tipY=-28-13*walk+4*C(t*2.2)+22*nap;
  const tail=[[back,high],[back+24,high+23],[tipX+10,tipY+6],[tipX,tipY]];
  function spline(v){
    const u=1-v;
    return [0,1].map(k=>tail[0][k]*u**3+3*tail[1][k]*u*u*v+3*tail[2][k]*u*v*v+tail[3][k]*v**3);
  }
  let curve='M'+tail[0]+'C'+tail.slice(1).join(' ');
  stroke(curve,ink,12.7);stroke(curve,i===2?deep:fur,10);
  for(let j=0;j<3;j++){
    const [a,b]=spline(.52+j*.138),[u,v]=spline(.54+j*.138);
    stroke('M'+a+' '+b+'L'+u+' '+v,i===2?'#6e6b64':deep,9.4);
  }
  oval(tipX,tipY,5,5,i===1?milk:i===2?'#d4924b':'#ffe3a5');
  // Four legs with stance and lift phases, diagonally offset. A planted paw travels backwards.
  function leg(front,far){
    const angle=stride+(front?Math.PI:0)+(far?Math.PI:0);
    const knee=front?-9-6*walk:back+2;
    const px=knee+8*C(angle)*walk+(far?-4:3)-stretch*(front?17:-3);
    const py=-3-(far?1:0)-Math.max(0,S(angle))*6*walk;
    const hip=front?-17-4*walk+stretch*9+nap*8:high;
    const d='M'+knee+' '+hip+'Q'+(knee+(front?2:-5))+' '+(hip*.6)+' '+px+' '+py;
    stroke(d,ink,10.5);stroke(d,far?shade:fur,8.2);
    oval(px-1,py,5.7,3.35,far?'#e3c79a':milk,ink,1.05);
    if(!far)stroke('M'+(px-3)+' '+(py+.6)+'l0 1.3','#b4865e',.8)
  }
  leg(true,true);leg(false,true);
  const chest=-10-walk*5,cy=-17+bob+nap*7+stretch*7-4*walk;
  const body='M'+chest+' '+(cy-15)+' C'+(back-4)+' '+(high-18)+' '+(back+17)+' '+(high-19)+' '+(back+17)+' '+high+
    ' Q'+(back+15)+' '+(high+14)+' '+back+' '+(high+12)+' L'+chest+' '+(cy+11)+' Q'+(chest-18)+' '+cy+' '+chest+' '+(cy-15)+'Z';
  path(body,grad(0,high-16,0,high+15,light,fur,shade),ink,1.6);
  if(!i)for(let n=0;n<3;n++)stroke('M'+(back-1+n*5)+' '+(high-14+n)+'q1 4 -3 7',deep,2.7);
  if(i===2)oval(back+5,high-7,8,5.6,'#d49048');
  oval(chest+2,cy+1,10,12,milk);
  leg(false,false);leg(true,false);
  const hx=-5-walk*12-stretch*10-nap*4;
  const hy=-44+nap*24+stretch*21+walk*8+bob+1.4*C(t*1.25)-happy*2;
  if(nap<.7){
    const band='M'+(hx-12)+' '+(hy+16)+'q13 8 24 1';
    stroke(band,ink,5.6);stroke(band,collar,4.1);
    if(i===1)path('M'+(hx-11)+' '+(hy+16)+'l10 12 12-11z','#e1a03a',ink,1);
    oval(hx+1,hy+22.7,3.15,3.15,'#f7bc55',ink,1);
    oval(hx,hy+21.7,1,1,'#fff7be');
    if(i===2)stroke('M'+(hx+2)+' '+(hy+23)+'l2 5',collar,2.8)
  }
  if(nap>.01){
    g.save();g.globalAlpha*=nap;
    const d='M24 -12C29 1 6 3 -7 -3';
    stroke(d,ink,9.2);stroke(d,i===2?deep:fur,7.1);
    stroke('M8 -5L6 1M14 -6L13 1',i===2?'#796451':deep,2.3);
    oval(-6,-3,4,3.4,milk);g.restore()
  }
  g.translate(hx,hy);g.rotate(.04*S(t*1.67)-.10*happy+.09*look+nap*.13);
  const flick=span(.1,.19,.21,.46,t%4.9)*.22;
  for(const side of [-1,1]){
    g.save();g.translate(14*side,-10);g.scale(side,1);g.rotate(side===1?flick:-flick*.6);
    path('M-11 -1 Q-5 -11 6 -16 Q9 -17 9 -12 Q11 -2 9 11Z',i===2?(side<0?deep:'#d18948'):fur,ink,1.6);
    path('M-5 -2 L5 -12 Q8 -5 6 3Z','#e8997e');g.restore()
  }
  const face='M-22 -7 Q-15 -17 0 -16 Q17 -16 22 -6 Q26 1 24 6 L26 8 L23 8 Q20 19 0 19 Q-19 19 -23 9 L-26 8 L-23 6 Q-26 0 -22 -7Z';
  path(face,grad(-10,-14,3,18,light,fur,fur,milk),ink,1.5);
  if(i===0){
    path('M-9 -14 Q-6 -3 -5 -3 L-4 -15 M-2 -15 Q1 1 3 -15 M6 -15 Q7 -3 10 -14',deep);
    for(let sign of [-1,1]){g.save();g.scale(sign,1);path('M22 -4 l-6 4 7 -1 M23 2 l-6 3 6 0',deep);g.restore()}
  }
  if(i===2){
    path('M-22 -6 Q-15 -17 0 -15 Q-5 -1 -15 1 Q-23 4 -23 0Z',deep);
    path('M4 -15 Q18 -14 22 -6 L23 2 Q15 5 10 -3Z','#e5a15b');
  }
  g.translate(yaw,0);
  path('M-18 9 Q-12 7 -8 6 Q-5 5 -3 '+(i===1?-3:2)+' Q0 '+(i===1?-8:-1)+' 4 3 Q6 7 17 9 Q14 18 0 18 Q-14 18 -18 9Z',milk);
  for(let sign of [-1,1]){
    g.save();g.scale(sign,1);
    oval(15.5,7.5,4.1,2.3,'#ea836a82');
    let lid=Math.max(nap,happy,blink,stretch*.86);
    if(lid>.78)stroke('M6 3 Q10 '+(nap>.5?7:-2)+' 14 3','#392820',1.95);
    else{
      g.save();g.translate(10,2.1);g.scale(1,1-lid);
      oval(0,0,3.9,4.7,iris,'#3a2822',1.2);oval(-.3+sign*look*.8,-.9,2.9,3.65,'#31251e');
      oval(-1.1*sign,-2.1,1.22,1.27,'#fff8df');oval(1,2.2,.67,.65,'#ffe8a2');g.restore()
    }
    stroke('M16 8 L27 6 M16 10 L25 12','#523528c7',.83);g.restore()
  }
  path('M-2.5 6 Q0 4.4 2.5 6 Q0 10 -2.5 6','#8d4b40');
  stroke('M0 7 Q-1 11 -4 9 M0 7 Q1 11 4 9','#54362d',1.15);
  if(happy>.5)path('M-2 10Q0 14 2 10','#e58b78');
  g.restore()
}
