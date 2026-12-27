// Local overlays only. The ground stays cached even while the wind is blowing.
function orchardExtras(tracks){
  function add(name,w,h,count,draw,y=h/2){
    tracks.push({name,w,h,count,draw,x:w/2,y});
  }
  function leaf(g,x,y,angle,sz,pale){
    const {path,stroke,grad}=painter(g);
    g.save();g.translate(x,y);g.rotate(angle);g.scale(sz,sz);
    path('M0 0Q6 -9 16 -3Q12 5 0 0',grad(5,-6,8,3,...(pale?
      ['#fff68c','#e5b22e','#b48721']:['#ebdc51','#96a431','#64731a'])),'#83702088',.55);
    stroke('M0 0Q7 -3 14 -3M6 -1L8 -4M9 -2L11 0','#fff6a592',.64);
    g.restore();
  }
  add('Sprig',54,36,13,(g,k)=>{
    const f=k/6-1;
    g.rotate(.21*f);
    painter(g).stroke('M-18 -5 Q-6 3 13 3','#775424',1.25);
    leaf(g,-11,-2,.84+.22*f,1,false);
    leaf(g,-4,1,-.7+.12*f,.87,true);
    leaf(g,3,3,.63+.23*f,1.05,true);
    leaf(g,9,3,-.29+.11*f,.92,false);
  });
  add('Drift',22,22,16,(g,k)=>{
    const a=tau*k/16;
    g.rotate(a);g.scale(1,.35+.65*Math.abs(C(a)));
    leaf(g,-8,2,0,1,true);
  });
  add('OrchardApple',28,28,13,(g,k)=>{
    const {path,stroke,oval,grad}=painter(g);
    g.translate(0,2);g.rotate(.63*(k/6-1));
    path('M0 -7 C-12 -11 -10 5 -4 7 Q0 8 4 7 C11 3 11 -11 0 -7Z',
      grad(-5,-7,6,6,'#ffc240','#ee4d24','#ad2513','#8d2719'),'#8d321d',.85);
    stroke('M0 -5 Q0 -9 -2 -11','#623119',1.5);
    leaf(g,-1,-8,-.1,.54,false);
    oval(-4,-3,1.5,2.35,'#fff9c9bf',null,0,.5);
    stroke('M3 6Q6 5 7 2','#ffa445',.72);
  });
  add('AppleShade',26,8,1,g=>painter(g).oval(0,0,10,2.8,'#60351496'));
  // Eyes lead the head; ears and chin follow the bounce with a short lag.
  add('FollowApple',120,96,38,(g,k)=>{
    const u=k/37;
    malt(g,{t:tau*u,look:-span(0,.15,.68,1,u),scan:-span(0,.08,.65,.92,u),
      ear:span(.02,.12,.16,.29,u),earFar:span(.12,.22,.24,.34,u),
      track:span(.01,.14,.21,.43,u)-.81*span(.26,.45,.64,.87,u),
      blink:span(.39,.45,.46,.53,u),happy:.9*span(.64,.77,.82,.97,u)});
  },84);
}
