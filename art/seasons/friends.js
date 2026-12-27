// Joint coordinates in design pixels. Y up, Z towards the viewer. Positive yaw turns right.
function companion(kind,o={}){
  const dog=kind===1,lamb=kind===2,rabbit=kind===3;
  const {t=0,turn=0,look=0,walk=0,sniff=0,chew=0,blink=0,carry=0,sway=0,wave=0,nap=0,stretch=0,happy=0,ear=0,phase=0}=o;
  const s=Math.sin,c=Math.cos,pi=Math.PI,f=phase*2*pi,items=[];
  const milk='#fff1d5',white='#fff9eb',ink='#402932',pink='#ed9483';
  const coat=dog?'#e89b48':lamb?'#fffdfa':'#eee2db',mark=dog?'#aa5432':lamb?'#fce3c5':'#b69489';
  const cloth=dog?'#297c8a':lamb?'#bb5444':'#9274ac';
  function mul([x,y,z,w],[a,b,c,d]){
    return [w*a+x*d+y*c-z*b,w*b-x*c+y*d+z*a,w*c+x*b-y*a+z*d,w*d-x*a-y*b-z*c];
  }
  const q=(a=0,b=0,d=0)=>mul(mul([0,s(b/2),0,c(b/2)],[s(a/2),0,0,c(a/2)]),[0,0,s(d/2),c(d/2)]);
  function rotate(v,r){
    return mul(mul(r,[...v,0]),[-r[0],-r[1],-r[2],r[3]]).slice(0,3)
  }
  const plus=(a,b)=>a.map((x,i)=>x+b[i]);
  const yaw=-(1-turn)*(.67+walk*.58),base=q(0,yaw);
  let pivot=[0,0,0],rot=base;
  const shape=(id,col,x,y,z,a,b,d,r=q())=>{
    items.push({id,col,p:plus(pivot,rotate([x,y,z],rot)),r:mul(rot,r),size:[a,b,d]})
  };
  const breath=.72*s(t),hop=rabbit?Math.max(0,s(f))*walk:0;
  const lift=hop*6+(1-rabbit)*walk*1.15*(1-c(2*f));
  const back=17-1.3*carry+walk*2-nap*6+lift+stretch*4;
  const front=21+2.5*carry+lift-nap*9-stretch*9+breath;
  const len=13+walk*5;
  shape('Torso',coat,0,(front+back)/2,-3,14.8,14.6+breath*.5,len+7,q((back-front)/36));
  shape('Chest',milk,0,front-1,8,11,12,10);
  // Lamb wool attaches to the rib cage. Stagger the rounded locks and use the
  // same object order at every pose so the GLB can key each clump independently.
  if(lamb){
    for(let i=0;i<3;i++)for(let j=0;j<8;j++){
      const a=(j+i*.47)*pi/4,r=5.4+.8*c(i+2*j);
      shape('Wool'+i+'_'+j,coat,11.9*c(a),(back+front)/2+3+(10.6+.28*breath)*s(a),
        (-.74+.68*i)*len-4, r, r+.7, r+1.45);
    }
    for(const side of [-1,1])shape('Rump'+side,coat,7*side,back+3,-len-3,8.4,9,7);
  }
  for(let i=0;i<4;i++){
    const fore=i<2,k=i%2?1:-1;
    const cycle=(phase+(fore?.45:0)+(k===1?.5:0))%1;
    const u=Math.max(0,(cycle-.56)/.44);
    const step=rabbit?(fore?1:-1)*s(f)*6:cycle<.56?8.4-cycle*30:16.8*u*u*(3-2*u)-8.4;
    const raise=i===1&&dog?wave:0;
    const px=k*(fore?7:9)+sway*4,py=3.5-carry*(fore?4:6)+sway*k+raise*10+(rabbit?hop*8:walk*6*s(pi*u));
    const hip=(fore?front:back)-2,z=fore?10:-11;
    const foot=z+raise*13+walk*step+(fore?11*stretch+6*nap:4-5*walk)-carry*(fore?3:4)-sway*5;
    const a=Math.atan2(foot-z,hip-py);
    shape('Leg'+i,lamb?'#ffead3':coat,px,(py+hip)/2,(foot+z)/2,4.6,Math.hypot(foot-z,hip-py)/2+2,5,q(-a));
    if(lamb){
      for(const side of [-1,1])shape('Hoof'+i+'_'+side,'#9b6857',px+1.75*side,py,foot+1,2.96,3.45,4.9,q(0,.07*side));
      shape('Cuff'+i,coat,px,py+(hip-py)*.36,foot+(z-foot)*.36,5.25,4.7,5.3,q(-a));
    }else shape('Foot'+i,white,px,py,foot+1,4.95,3.55,rabbit?7.4:5.4);
    if(!fore)shape('Haunch'+i,coat,px,back-3,-10,7.6,9.6,9)
  }
  if(dog){
    const wag=s(t*(walk?2:3))*(.58+.29*happy)*(1-nap);
    for(let i=0;i<7;i++){
      const a=i/6;
      shape('Tail'+i,i<5?coat:milk,19*wag*a,back+3+(1-c(a*1.65))*14*(1-nap)-6*nap*a,-len-3-14*s(1.65*a),4.3,4.4,4.3)
    }
  }else shape('Pom',white,0,back+2,-len-6,6.2,6.2,6.2);
  const neck=front+7;
  shape('Scarf',cloth,0,neck,10,14,4,12);
  shape('Knot',cloth,8,neck-2,19,4,4,3);
  shape('Ribbon',cloth,10+sway*4,neck-6,18,3,7,2.5,q(0,0,.45));
  shape('Charm','#f9b844',0,neck-4,22,3.2,3.6,2.1);
  shape('Glint',white,-.8,neck-3,24,.75,.9,.4);
  const headY=-3*sniff-1.8*chew+front+22+(lamb?-5:2)*wave-13*nap-8*stretch+2*happy+.5*s(t+.4);
  pivot=rotate([0,headY,12+sniff*4+walk*4+stretch*7+nap*8],base);
  rot=q(.055+.15*sniff+.062*chew+(lamb?.31:-.045)*wave+.16*nap-.14*happy,(1-turn)*(-.20-.63*walk)+look*.23,.042*s(t)+.11*sway+.18*happy+.14*nap+(dog?.28:rabbit?-.33:.08)*wave);
  if(chew>.01)shape('Nibble','#a64f4b',0,-10-chew, dog?21:19.5,2.31,2.13*chew,.85);
  const lid=Math.min(1,Math.max(blink,nap*1.24,stretch,happy));
  if(lamb){
    // Cloud: a warm, almost white face recessed inside a cooler fleece bonnet.
    shape('Skull','#fff0dc',0,0,1,18.65,17.3,16.4);
    shape('Chin','#fff5e7',0,-7,4,15,10,13);
    shape('Bonnet',coat,0,5,-5,22.2,19.8,16.8);
    for(let j=0;j<16;j++){
      const h=(j+.5)/16,ring=Math.sqrt(1-h*h),u=j*2.4;
      shape('Nape'+j,coat,17*ring*c(u),5+15*ring*s(u),-4.1-14*h,6.8,6.83,6.94);
    }
    for(let i=0;i<13;i++){
      const a=(i-6)*.36,r=6.5+.85*c(3.52*i);
      shape('Crown'+i,coat,s(a)*16.9,3+15.5*c(a),3.9+4.2*c(a),r+1,r+1.3,r+.7);
    }
    for(let i=0;i<5;i++){
      const a=(i-2)*.52,r=i===2?6.9:5.45;
      shape('Forelock'+i,coat,s(a)*16.7,9.2+c(a)*3.6+1.12*s(i*4),7+7*c(a),r+.4,r,r-.2);
    }
    // Split fringe, drooping rose-lined ears, tiny dimples and the two halves of the muzzle.
    for(const side of [-1,1]){
      const flick=ear*(side>0?.25:-.16)+.08*walk*s(f-.65)+.08*wave;
      const ang=side*(1.18+.11*nap+.19*happy+flick),rotEar=q(0,.16*side,ang);
      const ex=side*(16.8+8*s(Math.abs(ang))),ey=3-8*c(ang);
      shape('Ear'+side,mark,ex,ey,3,5.4,11.45,4.8,rotEar);
      shape('Petal'+side,'#f79c96',ex+.8*side,ey-.6,6.5,3.4,8.5,2.13,rotEar);
      shape('Brow'+side,'#ca967c',side*8,4.8,14.9,2.24,.7,.86,q(0,side*.28,-side*.17));
      const x=side*8;
      shape('Eye'+side,'#402632',x,-1.45,15.7,2.85,3.79-3.12*lid,1.89-.78*lid,q(0,.29*side,side*.13*lid));
      const shine=Math.max(.001,1-lid*1.15);
      shape('Spark'+side,'#fffef7',x-.72,-.17,17.25,shine,shine*1.11,.55*shine);
      shape('Fleck'+side,'#ffcd92',x+.78,-2.87,17.35,.42*shine,.46*shine,.31*shine);
      shape('Blush'+side,'#ffad9f',side*11.6,-6.22,12.92,3.48,1.92,1.39,q(0,.58*side,side*.11));
      shape('Muzzle'+side,'#fffaf1',side*3,-7.35,15.35,5.2,4.6,4.2);
      shape('Smile'+side,'#804736',side*1.59,-9.22,19.13,2.02,.62,.48,q(0,.09*side,.37*side));
      shape('Nose'+side,'#ce786e',side*1.13,-6.7,19.44,2.01,1.53,1.4,q(0,0,side*.41));
    }
    shape('Gleam','#ffdac2',-.98,-6.15,20.8,.68,.4,.27);
    shape('Lip','#804736',0,-8.61,19.42,.61,1.25,.45);
    return items;
  }
  shape('Skull',coat,0,1,0,20.4,17.9,17.5);
  shape('Chin',white,0,-7,4,16.8,10,13);
  if(dog){
    shape('Blaze',milk,0,4,14,4.5,10.5,3.8);
    shape('Muzzle',milk,0,-6,15,10,6.8,6.1)
  }
  for(const side of [-1,1]){
    const suffix=side===1?'R':'L';
    const flap=side*(ear*.29+wave*(rabbit?.63:.1)+walk*.19*s(f+.8)+happy*.08);
    const ex=21,ey=dog?1:-2,ez=lamb?1:0;
    const er=dog?.24:.29;
    const angle=side*er+flap;
    shape('Ear'+suffix,mark,ex*side,ey+2*s(f)*walk+ear*side*2,ez,dog?7.6:6.2,rabbit?18:14.2,6.6,q(0,.04,angle));
    if(!dog)shape('Shell'+suffix,'#f2bab1',ex*side,ey-1+2*s(f)*walk+ear*side*2,ez+4.5,3.55,rabbit?13:7.5,2.5,q(0,.04,angle));
    if(dog)shape('Brow'+suffix,'#ffdda0',side*9,6,14.5,3.5,1.7,1.5,q(0,0,.18*side));
    const px=side*8.3;
    shape('Eye'+suffix,ink,px,-.8,15.75,3.02,3.95-3.31*lid,1.96-.84*lid,q(0,side*.28,side*.09*lid));
    const shine=Math.max(.001,1-lid*1.1);
    shape('Spark'+suffix,white,px-.65,.55,17.53,shine,shine*1.1,.42*shine);
    shape('Sparkle'+suffix,'#ffd699',px+.7,-2,17.6,.44*shine,.45*shine,.25*shine);
    shape('Cheek'+suffix,pink,12.5*side,-5,12.6,3.5,1.7,1.4,q(0,.48*side,0));
    if(!dog)shape('Snout'+suffix,white,side*3,-6.5,16,5.3,4.5,3.8);
    shape('Smile'+suffix,ink,1.5*side,-8.8,dog?20.6:19.25,2,.48,.43,q(0,0,.32*side))
  }
  shape('Nose',rabbit?'#bf736a':'#402d33',0,-5.5,dog?21:19.5,dog?3.5:2.45,dog?2.43:1.6,1.8);
  shape('Dew','#ffe6d5',-.7,-5,dog?22.7:21.1,.57,.34,.25);
  if(dog)shape('Tongue','#e87773',0,-10.5,20,2.13,2.53*(1-nap)*(1-.95*sniff)+.1,1);
  return items;
}
// Orthographic software renderer. Each joint is an ellipsoid, with exact surface normals,
// soft ambient occlusion in camera space and a contact shadow beneath the feet.
function renderFriend(g,kind,params,zoom=2,angle=0){
  const objects=companion(kind,params);
  const W=120*zoom,H=96*zoom,N=W*H;
  const depth=new Float32Array(N).fill(-1000),colors=new Uint32Array(N),shade=new Float32Array(N);
  const cp=Math.cos(.13),sp=Math.sin(.13),ca=Math.cos(angle),sa=Math.sin(angle);
  function view([x,y,z]){
    const d=z*ca-x*sa;
    return [x*ca+z*sa,y*cp-d*sp,y*sp+d*cp]
  }
  for(const obj of objects){
    const [cx,cy,cz]=view(obj.p),[a,b,c]=obj.size,[x,y,z,w]=obj.r;
    const A=view([1-2*(y*y+z*z),2*(x*y+z*w),2*(x*z-y*w)]).map(v=>v/a);
    const B=view([2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w)]).map(v=>v/b);
    const C=view([2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y)]).map(v=>v/c);
    const co=(i,j)=>A[i]*A[j]+B[i]*B[j]+C[i]*C[j];
    const xx=co(0,0),xy=co(0,1),xz=co(0,2),yy=co(1,1),yz=co(1,2),zz=co(2,2);
    const r=Math.max(a,b,c)+.6,cc=parseInt(obj.col.slice(1),16);
    for(let j=Math.max(0,Math.floor((81-cy-r)*zoom));j<Math.min(H,(81-cy+r)*zoom);j++){
      const v=81-(j+.5)/zoom-cy;
      for(let i=Math.max(0,Math.floor((60+cx-r)*zoom));i<Math.min(W,(60+cx+r)*zoom);i++){
        const u=(i+.5)/zoom-60-cx,k=u*xz+v*yz;
        const disc=k*k-zz*(xx*u*u+2*xy*u*v+yy*v*v-1);
        if(disc<=0)continue;
        const d=(Math.sqrt(disc)-k)/zz,m=j*W+i;
        if(cz+d<=depth[m])continue;
        depth[m]=cz+d;colors[m]=cc;
        let nx=xx*u+xy*v+xz*d,ny=xy*u+yy*v+yz*d,nz=k+zz*d;
        const f=1/Math.sqrt(nx*nx+ny*ny+nz*nz);
        const light=(-.47*nx+.72*ny+.5*nz)*f;
        shade[m]=kind===2?.855+.195*light+.03*Math.max(0,light)**6-.055*(1-nz*f):.82+.25*light+.09*Math.max(0,light)**6+.055*(1-nz*f)
      }
    }
  }
  const im=g.createImageData(W,H),data=im.data;
  for(let j=1;j<H-1;j++)for(let i=1;i<W-1;i++){
    const m=j*W+i;
    if(depth[m]<-500)continue;
    let occ=0,outline=0;
    for(const step of [-1,1,-W,W]){
      let dz=depth[m+step]-depth[m];
      if(dz< -500||dz>6)outline++;
      for(let f=1;f<=3;f++){
        let d=depth[m+step*f*zoom]-depth[m];
        if(d>1.2*f&&d<20)occ+=.022
      }
    }
    const c=colors[m],k=shade[m]*(1-occ)*(outline?(kind===2?.59:.68):1);
    data[4*m]=(c>>16)*k+7;data[4*m+1]=(c>>8&255)*k+2;data[4*m+2]=(c&255)*k+3;data[4*m+3]=255;
  }
  g.putImageData(im,0,0);
  g.save();g.globalAlpha*=1-(params.carry||0);g.globalCompositeOperation='destination-over';g.scale(1,.23);
  const shadow=g.createRadialGradient(0,-11,0,0,-11,37);
  shadow.addColorStop(0,'#55291398');shadow.addColorStop(1,'#46210800');
  g.fillStyle=shadow;g.fillRect(-38,-50,76,76);g.restore()
}
if(typeof module!=='undefined')module.exports={companion};
