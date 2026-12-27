// Export the actual articulated ellipsoid rigs as independent glTF 2.0 models.
const fs=require('node:fs'),path=require('node:path'),{companion}=require('./friends.js');
const folder=path.resolve(__dirname,'../../dist/Cloud051');
fs.mkdirSync(folder,{recursive:true});
function model(kind,name){
  const gltf={asset:{version:'2.0',generator:'SlowDesk seasons'},scene:0,scenes:[{nodes:[0]}],
    nodes:[{name,scale:[.01,.01,.01],children:[]}],meshes:[],materials:[],buffers:[],bufferViews:[],accessors:[],animations:[]};
  const chunks=[];let offset=0;
  function accessor(array,n,floats=true,range=false){
    const bytes=Buffer.from((floats?new Float32Array(array):new Uint16Array(array)).buffer);
    const a={bufferView:gltf.bufferViews.length,componentType:floats?5126:5123,count:array.length/n,type:['','SCALAR','VEC2','VEC3','VEC4'][n]};
    if(range){
      let cols=Array.from({length:n},(_,i)=>array.filter((_,j)=>j%n===i));
      a.min=cols.map(col=>Math.fround(Math.min(...col)));a.max=cols.map(col=>Math.fround(Math.max(...col)));
    }
    gltf.bufferViews.push({buffer:0,byteOffset:offset,byteLength:bytes.length});
    chunks.push(bytes);offset+=bytes.length;
    if(offset%4){chunks.push(Buffer.alloc(4-offset%4));offset+=4-offset%4}
    return gltf.accessors.push(a)-1
  }
  const coords=[],tri=[],sides=28,rows=18;
  for(let j=0;j<=rows;j++)for(let i=0;i<sides;i++){
    const a=i*2*Math.PI/sides,b=j*Math.PI/rows;
    coords.push(Math.sin(b)*Math.cos(a),Math.cos(b),Math.sin(b)*Math.sin(a));
    let u=i+j*sides,v=(i+1)%sides+j*sides;
    if(j&&j<rows)tri.push(u,v,u+sides);
    if(j<rows-1)tri.push(v,v+sides,u+sides)
  }
  const pos=accessor(coords,3,true,true),ind=accessor(tri,1,false);
  const mats=new Map(),base=companion(kind);
  for(const p of base){
    if(!mats.has(p.col)){
      const rgb=p.col.slice(1).match(/../g).map(v=>Math.pow(parseInt(v,16)/255,2.2));
      const material=gltf.materials.push({name:p.col,pbrMetallicRoughness:{baseColorFactor:[...rgb,1],metallicFactor:0,roughnessFactor:.72}})-1;
      mats.set(p.col,gltf.meshes.push({primitives:[{attributes:{POSITION:pos,NORMAL:pos},indices:ind,material}]})-1);
    }
    gltf.nodes[0].children.push(gltf.nodes.length);
    gltf.nodes.push({mesh:mats.get(p.col),name:p.id,translation:p.p,rotation:p.r,scale:p.size});
  }
  const sin=Math.sin,pi=Math.PI;
  for(const [id,seconds,func] of [
    ['Idle',4,(a,t)=>({t,look:.68*sin(t),blink:Math.pow(Math.max(0,sin(t)),85),ear:Math.pow(Math.max(0,-sin(t)),18)})],
    ['Walk',1,(a,t)=>({t,phase:a,walk:1,look:-.6})],
    ['Stretch',2,(a,t)=>({t,stretch:sin(pi*a)**2})],
    ['Pat',1.6,(a,t)=>({t,happy:sin(pi*a)**2,look:-.52*sin(t)})],
    ['Rest',4,(a,t)=>({t,nap:1,ear:Math.pow(Math.max(0,sin(t)),12)*.3})],
    ['LieDown',1,(a,t)=>({t,nap:a*a*(3-2*a)})]
  ]){
    const n=Math.ceil(seconds*16),times=Array.from({length:n+1},(_,j)=>j/n*seconds);
    const frames=times.map(v=>companion(kind,func(v/seconds,v/seconds*2*pi)));
    const input=accessor(times,1,true,true);
    const anim={name:id,channels:[],samplers:[]};
    base.forEach((p,index)=>{
      for(const [prop,key] of [['translation','p'],['rotation','r'],['scale','size']]){
        let values=frames.map(f=>f[index][key]);
        if(!values.some(v=>v.some((x,i)=>Math.abs(x-p[key][i])>1e-6)))continue;
        const output=accessor(values.flat(),values[0].length);
        anim.channels.push({sampler:anim.samplers.length,target:{node:index+1,path:prop}});
        anim.samplers.push({input,output,interpolation:'LINEAR'});
      }
    });
    gltf.animations.push(anim)
  }
  gltf.buffers=[{byteLength:offset}];
  let json=Buffer.from(JSON.stringify(gltf));
  json=Buffer.concat([json,Buffer.alloc((4-json.length%4)%4,32)]);
  const header=arr=>Buffer.from(new Uint32Array(arr).buffer);
  const glb=Buffer.concat([header([0x46546c67,2,28+json.length+offset,json.length,0x4e4f534a]),json,header([offset,0x004e4942]),...chunks]);
  fs.writeFileSync(path.join(folder,name+'.glb'),glb);console.log(name,base.length,'parts',glb.length,'bytes');
}
['Toffee','Cloud','Mochi'].forEach((name,k)=>model(k+1,name));
