// Malt's feet are the local origin. All angles and secondary movement loop in phase.
function malt(g,opts){
  const i=0,track=opts.track||0,{t=0,ear=0,turn=0,wave=0,groom=0,wipe=0,study=0,scan=0,earFar=0,carry=0,sway=0}=opts;
  const {path,oval,stroke,grad}=painter(g),p={...coats[i],ink:'#77351a',milk:'#fff3da',deep:'#b44a1b',fur:'#f89733',light:'#ffcd70',shade:'#c56821',iris:'#502c1d',collar:'#26755a'},{ink,fur,light,deep,shade,milk,collar,iris}=p;
  const {sniff=0,chew=0,walk=0,nap=0,stretch=0,happy=0,look=0,phase=0,blink=0}=opts;
  const stride=phase*tau,breath=S(t)*1.06,step=walk*(1-C(2*stride))*.95;
  // Deterministic short tapered strokes in local skin space (no frame noise).
  function furWash(shape,x,y,w,h,n){
    g.save();g.clip(new Path2D(shape));
    for(let j=0;j<n;j++){
      const u=((j*73)%101)/101,v=((j*43)%97)/97;
      const dx=3.2*(u-.5),dy=1.3+v*1.6;
      path('M'+(x+w*u)+' '+(y+h*v)+'l'+dx+' '+dy+'l.73 -1Z',
           j%3?'#fff4b950':'#a4351323');
    }
    g.restore();
  }
  const yaw=look*3.2-walk*3.6,bob=-step+breath*(1-walk)*(1-.52*nap);
  const twitch=nap*Math.pow(Math.max(0,C(t-.88)),11);
  const washX=-6-10*groom-3*wipe,washY=-3-19*groom-13*wipe;
  g.save();
  g.save();g.globalAlpha*=1-carry;
  const shadeGround=g.createRadialGradient(0,0,1,0,0,39);
  shadeGround.addColorStop(0,'#471e10a1');shadeGround.addColorStop(1,'#44251100');
  g.save();g.scale(1+.1*walk,.22);oval(1,-1,39,39,shadeGround);g.restore();
  oval(1,-1.5,22,3.1,'#45221b35');
  g.restore();
  const back=7*(1-turn)+walk*9+stretch*7+nap*3+sway*3;
  // The lifted chest leads, hips and relaxed paws lag under gravity.
  const high=-14+bob-8*walk-9*stretch+nap*4-carry*1.2;
  // The tail bends along a centreline; the band positions follow the same curve.
  const tipX=(34+S(t)*5+S(t*2)*2+walk*7-19*nap-8*carry+8*sway)*(1-turn),tipY=-28+17*carry-13*walk+4*C(t*2)*(1-.77*nap)+21*nap+happy*4-3.8*twitch;
  const tail=[[back,high],[back+24*(1-turn),high+19-18*turn],[tipX+10*(1-turn),tipY+6],[tipX,tipY]];
  function spline(v){
    const u=1-v;
    return [0,1].map(k=>tail[0][k]*u**3+3*tail[1][k]*u*u*v+3*tail[2][k]*u*v*v+tail[3][k]*v**3);
  }
  let curve='M'+tail[0]+'C'+tail.slice(1).join(' ');
  stroke(curve,ink,14);stroke(curve,grad(0,tipY,0,0,light,fur,shade),12);
  stroke(curve,'#ffc46570',6);
  for(let j=0;j<3;j++){
    const [a,b]=spline(.52+j*.138),[u,v]=spline(.54+j*.138);
    stroke('M'+a+' '+b+'L'+u+' '+v,i===2?'#6e6b64':deep,9.4);
  }
  oval(tipX,tipY,5.84,5.84,grad(tipX-4,tipY-4,tipX+4,tipY+4,'#ffffed',milk,'#ffcf80'));
  // Four legs with stance and lift phases, diagonally offset. A planted paw travels backwards.
  function leg(front,far){
    if(front&&!far&&(groom>0||wave>0))return;
    const f=(phase+(front?.44:0)+(far?.5:0))%1;
    // 56% planted at the speed of the ground, then the paw swings forward.
    const u=clamp((f-.56)/.44), reach=f<.56?f*30-8.4:8.4-16.8*smooth(u);
    const knee=front?-9-6*walk+turn*(far?4:14):back+2;
    const paw=front&&!far?wave:0;
    const px=knee-14*paw+reach*walk+(far?-4:3)-stretch*(front?17:-3)+carry*(front?-2:-4)+sway*(front?5:7);
    const py=-3-16*paw-(far?1:0)-S(Math.PI*u)*6.2*walk+carry*(front?4:7)+sway*(far?-1:1);
    const hip=front?-17-4*walk+stretch*9+nap*8:high;
    const d='M'+knee+' '+hip+'Q'+(knee+(front?2:-5))+' '+(hip*.6+4*paw)+' '+px+' '+py;
    stroke(d,ink,10.5);stroke(d,far?shade:fur,8.2);
    oval(px-1,py,5.7,3.35,far?'#e3c79a':milk,ink,1.05);
    if(!far)stroke('M'+(px-3)+' '+(py+.6)+'l0 1.3','#b4865e',.8)
  }
  leg(true,true);leg(false,true);
  const chest=-10-walk*5+turn*8,cy=-17+bob+nap*7+stretch*7-4*walk-2*carry;
  const body='M'+chest+' '+(cy-15)+' C'+(back-4)+' '+(high-18)+' '+(back+17)+' '+(high-19)+' '+(back+17)+' '+high+
    ' Q'+(back+15)+' '+(high+14)+' '+back+' '+(high+12)+' L'+chest+' '+(cy+11)+' Q'+(chest-18)+' '+cy+' '+chest+' '+(cy-15)+'Z';
  path(body,grad(0,high-16,0,high+15,light,fur,shade),ink,1.6);
  if(!i)for(let n=0;n<3;n++)stroke('M'+(back-1+n*5)+' '+(high-14+n)+'q1 4 -3 7',deep,2.7);
  furWash(body,chest-8,high-17,44,32,96);
  if(i===2)oval(back+5,high-7,8,5.6,'#d49048');
  oval(chest+2,cy+1,10,12,milk);
  leg(false,false);leg(true,false);
  // Small broken edges at the ruff and a moving bell.
  if(nap<.4)path('M'+(chest-8)+' '+(cy-5)+'l-4 5 4-1-2 5 6-4',milk);
  g.save();g.translate(chest+2,cy);
  path('M-9 -6Q-13 -2 -13 3L-10 1L-11 6L-8 4L-4 10L-3 7L1 11L4 7L6 9L9 4L11 5L9 1L12 2L9 -6Z',
    grad(0,-6,0,11,'#e99941',milk,'#fffef2'));
  stroke('M-8 -1l1 4 M-3 1l2 5 M6 -2l-2 5','#ebbd80',.75);
  g.restore();
  const hx=-4*sniff+1.1*chew-5*(1-turn)-walk*12-stretch*10-nap*4+look*1.3-4.7*study-3.3*groom;
  const hy=-2*track-1.8*wave+5*sniff+2.1*chew-44+nap*24+stretch*21+walk*8+bob+.68*S(t-.25)-happy*3.2+9.7*study+7.8*groom-3*wipe;
  if(nap<.7){
    g.save();g.globalAlpha*=1-ramp(.25,.7,nap);
    const band='M'+(hx-12)+' '+(hy+16)+'q13 8 24 1';
    stroke(band,ink,5.6);stroke(band,collar,4.1);
    if(i===1)path('M'+(hx-11)+' '+(hy+16)+'l10 12 12-11z','#e1a03a',ink,1);
    g.translate(walk*2.2*S(stride-.3)+happy*1.5+4*sway,1.5*carry);
    oval(hx+1,hy+22.7,3.15,3.15,grad(hx,hy+19,hx,hy+26,'#fff6ac','#ffb941','#b95e23'),ink,1);
    stroke('M'+(hx+1)+' '+(hy+24)+'v1.5',ink,.9);
    oval(hx,hy+21.7,1,1,'#fff7be');
    g.restore();
  }
  if(nap>.01){
    g.save();g.globalAlpha*=nap;
    const d='M24 -12C29 1 6 3 -7 -3';
    stroke(d,ink,9.2);stroke(d,i===2?deep:fur,7.1);
    stroke('M8 -5L6 1M14 -6L13 1',i===2?'#796451':deep,2.3);
    oval(-6-1.4*twitch,-3-.6*twitch,4,3.4,milk);g.restore()
  }
  g.save();
  g.translate(hx,hy);g.rotate(.041*S(t)-.16*happy-.21*wave+.105*track+.09*look+nap*.13-.14*study-.23*groom+.17*wipe-.08*sway-.1*sniff+.07*chew);
  const flick=ear*.24;
  for(const side of [-1,1]){
    g.save();g.translate(14*side,-10);g.scale(side,1);g.rotate(side===1?flick:-flick*.36-.21*earFar);
    path('M-11 -1 Q-5 -11 6 -16 Q9 -17 9 -12 Q11 -2 9 11Z',i===2?(side<0?deep:'#d18948'):fur,ink,1.6);
    path('M-6 -2 Q0 -10 5 -12 Q8 -5 6 3Z',grad(4,-12,4,1,'#c86340','#faad94','#ffdeac'));
    stroke('M-1 -4L4 -7M0 -3L5 -4M3 -1L5 -2','#fff1c8',.85);
    stroke('M-4 -10Q3 -16 6 -15','#ffe99e',.9);g.restore()
  }
  const face='M-22 -7 Q-15 -17 0 -16 Q17 -16 22 -6 Q26 1 24 6 L26 8 L23 8 Q20 19 0 19 Q-19 19 -23 9 L-26 8 L-23 6 Q-26 0 -22 -7Z';
  path(face,grad(-10,-14,3,18,light,fur,fur,milk),ink,1.5);
  furWash(face,-24,-16,48,34,174);
  stroke('M-19 -8 Q-13 -15 -3 -15','#ffeba471',1.6);
  if(i===0){
    path('M-9 -14 Q-6 -3 -5 -3 L-4 -15 M-2 -15 Q1 1 3 -15 M6 -15 Q7 -3 10 -14',deep);
    for(let sign of [-1,1]){g.save();g.scale(sign,1);path('M22 -4 l-6 4 7 -1 M23 2 l-6 3 6 0',deep);g.restore()}
  }
  if(i===2){
    path('M-22 -6 Q-15 -17 0 -15 Q-5 -1 -15 1 Q-23 4 -23 0Z',deep);
    path('M4 -15 Q18 -14 22 -6 L23 2 Q15 5 10 -3Z','#e5a15b');
  }
  g.translate(yaw,study*2+groom-track*1.65);
  path('M-21 9 Q-15 9 -11 6 L-12 8 Q-5 6 0 0 Q6 7 13 7 L11 6 Q16 8 21 9 Q14 19 0 18 Q-15 18 -21 9',milk);
  path('M-18 9 Q-12 7 -8 6 Q-5 5 -3 '+(i===1?-3:2)+' Q0 '+(i===1?-8:-1)+' 4 3 Q6 7 17 9 Q14 18 0 18 Q-14 18 -18 9Z',milk);
  for(let sign of [-1,1]){
    g.save();g.scale(sign,1);
    oval(15.5,7.5,4.1,2.3,'#ea836a82');
    for(const [x1,y1] of [[8,10],[11,9],[10,11]])oval(x1,y1,.48,.45,'#98513199');
    stroke('M7 -5Q9 -7 11 -6','#ffde8e',1.7);
    let lid=Math.max(nap,happy,blink,stretch*.86,smooth(wave*1.3));
    if(lid>.78)stroke('M5 3 Q10 '+(nap>.5?7:-3.5)+' 15 3','#392820',1.95);
    else{
      g.save();g.translate(10,2.1);g.scale(1,(1-lid)*(1-.12*study));
      oval(0,0,4.92,5.63,grad(0,-5,0,5,iris,'#954313','#ffbf41'),'#3a2822',1.2);oval(-.3+sign*(look*.87+scan*.62),-.65-1.1*track+1.5*study+.85*groom+.85*sniff,3.46,4.04,'#301c17');
      oval(-1.65*sign,-2.37,1.46,1.54,'#fff8df');oval(1,2.2,.67,.65,'#ffe8a2');g.restore()
    }
    const sweep=.82*S(t-.21)*sign+.81*nap+1.74*groom;
    stroke('M16 8 Q21 6 27 '+(6+sweep)+' M16 10 Q22 10 26 '+(13+sweep),'#643120b0',1.06);
    stroke('M16 7.7 Q21 5.7 28 '+(5+sweep)+' M16 9.7 Q23 10 28 '+(12+sweep),'#fff2ce',.65);g.restore()
  }
  path('M-2.5 6 Q0 4.4 2.5 6 Q0 10 -2.5 6','#8d4b40');
  stroke('M0 7 Q-1 11 -4 9 M0 7 Q1 11 4 9','#54362d',1.15);
  if(chew>.01){
    oval(0,10,2.5,2.6*chew,'#723e36');
    oval(0,10+1.4*chew,1.7,.96*chew,'#f69483');
  }
  if(happy>.5||wave>.44){
    path('M-3 10Q0 17 3 10L0 8Z','#954035');
    oval(0,11.3,1.74,1.3,'#ff9584');
  }
  if(groom>.45&&wipe<.2)oval(-1,10,1.93,1.9*(groom-wipe),'#e58b78');
  g.restore();
  if(wave>0){
    // The wrist follows the elbow and rolls outward to reveal the pads.
    const w=wave,px=-7-17*w+2.6*w*S(t*3-.52),py=-3-29*w;
    const arm='M-9 -17 Q'+(-7-6*w)+' '+(-10-1*w)+' '+px+' '+py;
    stroke(arm,ink,11);stroke(arm,grad(px,py,-9,-17,light,fur,shade),9);
    g.save();g.translate(px,py);g.rotate(-.45*w+.25*w*S(3*t));
    oval(0,0,5.8,3.35+3.2*w,milk,ink,1.1);
    g.globalAlpha*=smooth(w);
    oval(0,1.6,2.74,2.25,'#e67554');
    for(let j=-1;j<2;j++)oval(j*2.8,-3+.98*j*j,1.02,1.32,'#f8896b');
    g.restore();
  }
  // Lift the near elbow, lick the paw, sweep over the cheek, then replant.
  if(groom>0){
    const leg='M-9 -17 Q'+(-7+5*groom)+' '+(-10-2*groom)+' '+washX+' '+washY;
    stroke(leg,ink,10.5);stroke(leg,fur,8.2);
    oval(washX-1,washY,5.7,3.35+1.5*groom,milk,ink,1.05,-.55*groom);
    stroke('M'+(washX-3)+' '+(washY+.6)+'l0 1.3','#b4865e',.8);
  }
  g.restore()
}
