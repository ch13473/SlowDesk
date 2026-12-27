// RC4. The same planted foot origin and 120x96 slots as Malt.
// Painted in joint-local coordinates. The fixed strokes move with the skin.
function paintFriend(g,kind,o){
  const dog=kind===1,wool=kind===2,bun=kind===3;
  const {t=0,turn=0,look=0,walk=0,sniff=0,chew=0,blink=0,carry=0,sway=0,wave=0,nap=0,stretch=0,happy=0,ear=0,earFar=0,phase=0,scan=0,notice=0}=o;
  const {oval,path,stroke,grad}=painter(g);
  const edge=dog?'#7a381a':wool?'#ad7447':'#995336',milk='#fff5dc',dark='#522a1b';
  const fur=dog?'#ee9a36':wool?'#fffdf5':'#ffecc6',shadow=dog?'#c56320':wool?'#efc593':'#edb36e';
  const scarf=dog?'#24786e':wool?'#ce4026':'#9861aa',rim=dog?'#154745':wool?'#93351c':'#633965';
  const f=phase*tau,breath=S(t-.12)*.95+.18*S(2*t),hop=bun?walk*Math.max(0,S(f))**2:0;
  const bounce=walk*(bun?6*hop:1.5*(1-C(2*f))),side=1-turn;
  const back=side*(7+walk*6+stretch*6+nap*4)+2*sway,front=-side*(7+walk*5+nap*3);
  const by=-16-bounce-5*walk+nap*5-3*stretch,cy=-19+breath-bounce+nap*8+stretch*9-carry*3;
  function curl(x,y,r){
    oval(x,y,r,r*.94,grad(x,y-r,x+2,y+r,'#fffef7','#fff8e8','#f3c480'),'#bf8258',.67);
    stroke('M'+(x-r*.48)+' '+y+'q1 -4 4 -2','#fffffc',1.23);
  }
  function tuft(x,y,col,tilt=0){
    g.save();g.translate(x,y);g.rotate(tilt);
    path('M-3 -2Q-3 1 -4 3L-1 2L1 5L2 1L4 3L3 -1Z',col);
    stroke('M-2 -1L-2 1 M0 0L1 2','#fffcdfaa',.66);g.restore();
  }
  g.save();g.globalAlpha=1-carry;
  oval(1,-1,29+walk*5-hop*6,4.7,'#48280f48');
  oval(2,-1,19,2.75,'#54281146');g.restore();
  // Tail swings from its root. A second delayed bend travels to the tip.
  if(dog){
    const wag=(1-.85*nap)*(S(3*t-.5)+.28*S(6*t));
    const dx=side*(32+6*wag+walk*5+2*sway),dy=by-6-7*C(3*t)*(1-.87*nap)-6*happy-6*wave+8*nap+6*carry;
    let tail='M'+back+' '+by+' Q'+(back+27*side)+' '+(by+14)+' '+dx+' '+dy;
    stroke(tail,edge,12);stroke(tail,grad(dx,dy,back,by,milk,fur,shadow),10);
    oval(dx,dy,5,5.3,milk);tuft(dx,dy-2,milk,2.7);
  }else curl(back+16*side,by+2,6.5);
  function leg(i){
    const fore=i<2,near=i%2,shake=dog&&i===0?wave:0;
    const a=(phase+(fore?.44:0)+.5*near)%1;
    const u=clamp((a-.56)/.44);
    const stride=bun?(fore?-1:1)*S(f+.55)*7:a<.56?30*a-8.4:8.4-16.8*smooth(u);
    const root=fore?front:back+5*side;
    const ax=root+(near?4:-5),ay=fore?cy:by;
    const x=ax+stride*walk+(fore?-11:4)*stretch+5*sway-17*shake+2*S(3*t)*shake;
    const y=-3.6-(near?0:1)-(bun?hop*6:6*walk*S(Math.PI*u))+carry*(near?6:4)-23*shake;
    const limb='M'+ax+' '+ay+' Q'+(ax+(fore?1:5))+' '+(ay*.55-2*shake)+' '+x+' '+y;
    stroke(limb,edge,11);stroke(limb,grad(ax,ay,x,y,shadow,fur,milk),9);
    if(wool)curl(x,y-5,5.6);
    g.save();g.translate(x,y);g.rotate(-shake*.56);
    oval(0,0,bun?6.8:5.4,3.5+2.95*shake,wool?'#865138':milk,edge,1.02);
    stroke('M-1 0L-1 3',wool?'#48231c':'#c58151',1);
    if(shake>.04){
      g.globalAlpha=shake;oval(0,1,2.4,2,'#eb7753');
      for(let j=-1;j<=1;j++)oval(j*2.6,-2.3+j*j,1,1.18,'#ec8467');
    }
    g.restore();
  }
  leg(3);leg(1);
  oval((front+back)/2,(by+cy)/2,14+(back-front)/2,14.8+breath*.45,
    grad(0,cy-15,4,by+15,milk,fur,shadow),edge,1.3);
  oval(back+6*side,by+3,10,11,grad(back,by-10,back+5,by+12,fur,shadow),edge,1);
  oval(front,cy+2,10,12,milk);
  tuft(front,cy+9,milk);
  if(wool)for(let j=0;j<10;j++){
    let a=j*tau/10;curl((front+back)/2+(10+(back-front)/2)*C(a),by+9*S(a)+breath*.45,5.6);
  }
  leg(2);
  if(!dog)leg(0);
  const nod=wool?wave*(7+2.7*S(t*2)):0;
  const hx=front-4*walk-6*stretch+look*1.8+2*sway-3*sniff;
  const hy=cy-25+13*nap+11*stretch+6*walk+5*sniff+2*chew-2*happy+nod+.63*S(t-.7)-2*notice;
  g.save();g.translate(hx,hy+17);
  g.rotate(.06*S(t-.32)-.09*happy);
  path('M8 -1Q23 -7 20 0L16 3Q23 9 21 11Q13 11 9 3Z',scarf,rim,.95);
  path('M-13 -2Q0 2 13 -2Q12 3 0 8Q-12 5 -13 -2',scarf,rim,1.15);
  stroke('M-10 0Q-3 4 3 3','#fff3b778',1.2);
  g.translate(2.1*S(f-.5)*walk+1.5*S(t-.3)+2*sway,7+.63*C(2*t));
  if(bun)for(let j=0;j<5;j++)oval(2*S(tau*j/5),2*C(tau*j/5),1.85,1.85,'#ffbf41','#aa541b',.55);
  oval(0,0,bun?1.85:3.65,bun?1.85:3.65,grad(0,-3,0,4,'#fff7a7','#ffc335','#b45f21'),'#803e14',.86);
  if(!bun)stroke(wool?'M-3 1Q0 0 3 1M0 1v2':'M-1 1q1 -2 2 0M-2 -1h.2M0 -2h.2M2 -1h.2',edge,1.1);
  g.restore();
  g.save();g.translate(hx,hy);
  g.rotate(.05*S(t)+look*.09+.12*sway+.15*nap-.16*happy+wave*(dog?-.19:bun?.19:.09)-.09*sniff);
  for(const d of [-1,1]){
    const lag=.09*S(t-.6*d)+.16*walk*S((bun?1:2)*f-d*.64)+.16*sway;
    const twitch=d===1?ear:earFar;
    const angle=(bun?.34:wool?.97:.28)+lag+twitch*.22+.2*happy+notice*.14+wave*(bun&&d>0?1.35:wool?.29:.08);
    g.save();g.translate(d*(wool?12:bun?11:14),wool?-6:-9);g.scale(d,1);g.rotate(-angle);
    const h=bun?36:wool?22:27;
    g.scale(1,h/28);
    path('M-2 -3Q7 1 10 16C13 29 1 32 -4 24Q-10 16 -2 -3Z',
      grad(0,0,4,28,...(dog?['#cf7432','#a45022','#713315']:wool?['#ffd79b',milk,'#e2a068']:['#ffe4aa','#f6bd79','#d6884e'])),edge,1.26);
    if(!dog)path('M-2 5Q5 8 6 21Q4 29 -2 22Q-5 16 -2 5',grad(0,5,0,25,'#df8063','#ffb7a1','#ffdbba'));
    stroke('M2 4Q7 9 8 16M1 7Q4 10 5 14','#fff3c67d',.94);
    g.restore();
  }
  const head='M-20 -2C-20 -24 17 -25 20 -4Q25 17 0 18Q-24 18 -20 -2Z';
  path(head,grad(-7,-17,3,20,milk,fur,fur,wool?'#f3d8ae':shadow),edge,1.25);
  // Short strokes move with the local cheek and forehead.
  g.save();g.clip(new Path2D(head));
  for(let i=0;i<94;i++){
    const x=i*37%43-21,y=i*51%37-18;
    stroke('M'+x+' '+y+'l'+(x*.088)+' 2.25',i%4===0?'#cc742626':'#fff9db6e',.58);
  }
  g.restore();
  stroke('M-17 -7 Q-11 -17 0 -16','#fff6d9b6',1.52);
  if(dog)path('M-5 -16Q1 -6 -3 1L-8 7H8L3 1Q0 -5 4 -16Z',milk);
  else if(wool){
    for(let j=-3;j<=3;j++)curl(5.8*j,-17+1.21*j*j,6.4+.6*S(3*j));
    for(let j=-2;j<=2;j++)curl(5.8*j,-12+1.13*j*j,5.1+.6*C(2*j));
  }else tuft(-5,-16,milk,2.85);
  g.translate(look*2.3-2.9*walk,1.4*sniff+.27*nod-1.3*notice);
  oval(0,9,12,7.85,milk);
  const closed=clamp(Math.max(nap*1.35,blink,stretch,happy,wave*1.26));
  for(const d of [-1,1]){
    g.save();g.translate(9*d,1);
    oval(4*d,5.7,3.8,1.93,'#f78c6978');
    if(closed>.82){
      stroke('M-4 1Q0 '+(nap>.4?5:-4)+' 4 1',dark,1.94);
    }else{
      g.scale(1,1-closed);
      oval(0,0,4.38,5.16,grad(0,-4,0,5,dark,'#923f16','#ffb624'),dark,1);
      oval(look+scan*.56,-.7+sniff+chew*.34-.92*notice,3.16,3.83,'#381e12');
      oval(-1.4,-2.24,1.36,1.36,'#fffef8');oval(1.2,2.47,.73,.66,'#ffeda3');
    }
    g.restore();
    if(bun)stroke('M'+(d*12)+' 7l'+(d*9)+' -1M'+(d*12)+' 9l'+(d*8)+' 2','#ad7046a1',.7);
  }
  const grin=clamp(Math.max(wave,happy,chew));
  if(grin>.03){
    oval(0,10.2,2.95,3.44*grin,'#833731');oval(0,10.2+1.44*grin,2.15,1.71*grin,'#ff907b');
  }
  path('M-2.9 5Q0 3 2.9 5Q2 7 0 7.5Q-2 7 -2.9 5',dog?dark:'#ee8d75',edge,.72);
  oval(-1,5,.85,.52,'#fff3c9');
  stroke('M0 7Q-1 12 -5 9M0 7Q1 12 5 9',dark,1.12);
  g.restore();
  if(dog)leg(0);
}
