function axPreview(r,i){
 const points=i?r.z.filter((_,k)=>k%25===0).map((z,k)=>[k,-z]):r.xy.map(([n,e])=>[e,-n]);
 const scale=j=>{const v=points.map(p=>p[j]),lo=Math.min(...v),hi=Math.max(...v);return x=>Math.round(25+(x-lo)*(j?255:590)/(hi-lo))};
 const x=scale(0),y=scale(1);
 return '<svg viewBox="0 0 640 320" role="img" aria-label="'+r.n+'"><rect width="640" height="320" fill="#103349"/><polyline fill="none" stroke="'+(i?'#ffbf74':'#74eedf')+'" stroke-width="6" points="'+points.map(p=>x(p[0])+','+y(p[1])).join(' ')+'"/><circle fill="white" r="10" cx="'+x(points[0][0])+'" cy="'+y(points[0][1])+'"/></svg>';
}
function axWorld(T,api){
 const {route:r,sample}=api,west=r.key===27,sea=west?-1:1;
 const empty={dispose(){},update(){},build(){}};
 function build(g,a,b){
  const batches={},mat=new T.MeshStandardMaterial({roughness:.87});
  const o=new T.Object3D(),p=new T.Vector3();
  let origin;
  function at(s,l=0){origin=sample(s);origin.x+=l*Math.cos(origin.yaw);origin.z-=l*Math.sin(origin.yaw)}
  function part(color,x,y,z,w,h,d,tilt=0,kind='box',turn=0){
   p.set(x,y,z).applyAxisAngle(T.Object3D.DEFAULT_UP,origin.yaw);
   o.position.set(p.x+origin.x,p.y+origin.y,p.z+origin.z);
   o.rotation.set(0,origin.yaw+turn,tilt,'YXZ');o.scale.set(w,h,d);o.updateMatrix();
   (batches[kind]??=[]).push([o.matrix.clone(),new T.Color(color)]);
  }
  const oval=(c,x,y,z,w,h,d,t=0)=>part(c,x,y,z,w,h,d,t,'egg');
  const cream=0xfff2d9,red=0xd83223,blue=0x165477,skin=0xc58658,wood=0x855635;
  function label(txt,y,w){
   const canvas=document.createElement('canvas');canvas.width=512;canvas.height=96;
   const ctx=canvas.getContext('2d');ctx.fillStyle='#125057';ctx.fillRect(0,0,512,96);
   ctx.fillStyle='white';ctx.textAlign='center';ctx.font='bold 56px sans-serif';ctx.fillText(txt,256,68,489);
   const map=new T.CanvasTexture(canvas);map.colorSpace=T.SRGBColorSpace;
   const m=new T.Mesh(new T.PlaneGeometry(w,w*96/512),new T.MeshBasicMaterial({map,side:T.DoubleSide}));
   m.position.set(origin.x,origin.y+y,origin.z);m.rotation.y=origin.yaw;g.add(m)
  }
  function person(x,z,c,hat=false){
   for(const f of [-1,1]){
    part(blue,x+f*.14,.39,z,.16,.83,.19,f*.12);
    part(skin,x+f*.32,1.12,z,.13,.63,.15,f*.29)
   }
   part(c,x,1.1,z,.51,.69,.34);oval(skin,x,1.64,z,.36,.42,.37);
   oval(hat?0xebba73:0x462c24,x,1.81,z,hat?.68:.38,.15,hat?.65:.39)
  }
  // Continuous ribbons share boundary vertices between streamed sectors.
  const vertices=[],colors=[];
  function edge(s,l){
   const q=sample(s),coast=s>1050&&s<8400&&l*sea>0;
   const d=Math.abs(l),y=d<=10?-.15:coast?-Math.min(3,(d-10)*.18):
    (d-10)*(.28+.24*Math.sin(s*.009+l*.02)+.23*Math.cos(s*.004));
   if(d>10&&s>8370&&s<9030){const shrink=Math.min(1,Math.abs(s-8700)/330);l=Math.sign(l)*(10+(d-10)*shrink**4)}
   return [q.x+l*Math.cos(q.yaw),q.y+y,q.z-l*Math.sin(q.yaw)]
  }
  for(let s=a;s<b;s+=5)for(const f of [-1,1]){
   const coast=s>=1050&&s<8400&&f===sea;
   const widths=[0,5,10,19,26,50,110,240,470];
   const palette=coast?[0xb79a76,0xdec18d,0xf6d899,0x85ddce,0x32b8be,0x188ea9,0x126f99,0x115f8a]:
    [0xb79876,0xc6a372,0xb4995c,0x9a954d,0x918947,0x93814c,0x93815e,0x837d67];
   for(let j=0;j<8;j++){
    const x=f*widths[j],y=f*widths[j+1],e=Math.min(b,s+5);
    const A=edge(s,x),B=edge(s,y),C=edge(e,x),D=edge(e,y);
    vertices.push(...A,...B,...C,...C,...B,...D);
    const color=new T.Color(palette[j]);for(let k=0;k<6;k++)colors.push(...color.toArray());
   }
  }
  const geo=new T.BufferGeometry();
  geo.setAttribute('position',new T.Float32BufferAttribute(vertices,3));
  geo.setAttribute('color',new T.Float32BufferAttribute(colors,3));geo.computeVertexNormals();
  const ground=new T.Mesh(geo,new T.MeshStandardMaterial({side:T.DoubleSide,vertexColors:true,flatShading:true}));
  ground.receiveShadow=true;g.add(ground);
  if(!west&&a<=8600&&b>8600){
   origin={x:7306,z:103,y:23,yaw:0};
   part(cream,0,.17,0,52,.56,52,0,'can');
   part(0x77934c,0,.47,0,50,.17,50,0,'can');
   part(wood,0,4,0,.7,8,.7);
   for(let j=0;j<9;j++)part(0x498145,0,8,0,9,.32,1.2,.3,'egg',j*.7);
  }
  for(const [s,name] of r.marks)if(s>=a&&s<b){
   at(s,6);part(wood,0,1,0,.13,2.5,.13);label(name,2.3,4);
  }
  for(let s=a+10;s<b;s+=20){
   const coast=s>1050&&s<8400,town=r.marks.some(([m])=>Math.abs(m-s)<365)||s>r.m-300;
   const n=Math.floor(s/20),f=coast?-sea:n%2?1:-1;
   at(s,f*8);
   if((!west&&s>8490&&s<8800)||[560,3350,8100,west?27420:13800,r.m-625,13700,21700,30200,36800,11400,16100,20200,...r.marks.map(m=>m[0])].some(k=>Math.abs(k-s)<12))continue;
   if(town){
    const height=5+n%4;
    part(cream,0,height/2-1,0,6,height+2,8);part(0xbc5934,0,height,0,6.5,.39,8.5);
    for(const j of [-1,1])for(const y of [1.5,4])part(blue,-f*3.02,y,j*2,.12,1.41,1.1);
    part(wood,-f*3.03,1,0,.14,2.4,1.35);oval(0xde4078,-f*3.25,3.2,2,.7,.7,2);
    if(n%3===0)person(-f*2,5,red)
   }else if(coast){
    part(wood,0,2.5,0,.4,5.6,.4,.07);
    for(let j=0;j<8;j++)part(0x498145,0,5,0,5,.19,.65,.25,'egg',j*.78)
   }else{
    part(wood,0,1,0,.44,2.6,.45);
    oval(0x647644,0,2.6,0,4,2.7,3.8);
    oval(0x828747,1,3.1,0,3,2,3);
    at(s,-f*9);oval(0xb99876,0,0,0,5,2+n%6,6,.21)
   }
   if(coast&&n%27===0){
    at(s,sea*12);person(0,0,blue);oval(0xffac21,.65,1.04,0,.57,2.6,.18,-.25);
    at(s,sea*22);origin.y-=2;oval(cream,0,0,0,2.7,.21,.7);person(0,0,0x173240);
    for(let i=0;i<5;i++)oval(cream,i*.53,.05,i*.4,.8,.16,.53)
   }
   if(!town&&!coast&&n%19===0){
    at(s+6,6);oval(cream,0,.61,0,1,.53,.46);oval(wood,.48,.99,0,.41,.45,.36);
    for(const j of [-1,1]){part(wood,.42,1.26,j*.12,.06,.35,.06,.34);
     for(const k of [-1,1])part(wood,.3*j,.25,.16*k,.085,.64,.09)}
   }
  }
  for(const s of [560,3350,8100,west?27420:13800,r.m-625])if(a<=s&&s<b){
   at(s,7);part(blue,0,.45,0,3,1.1,1.5);
   for(const f of [-1,1])part(wood,f*1.4,1.25,0,.12,2.7,.12);
   for(let j=-4;j<=4;j++){part(j%2?red:cream,j*.4,2.6,0,.4,.18,2.6);
    part(red,j*.2,1.14,.58,.13,.29,.13,0,'can');part(cream,j*.2,1.14,.58,.14,.05,.14,0,'can')}
   label('COLA · AGUA',2.94,3.6);person(0,-1,cream,true);person(-1,1.6,red)
  }
  for(const s of (west?[13700,21700,30200,36800]:[11400,16100,20200]))if(a<=s&&s<b){
   at(s,9);
   if(s==21700||s==16100){
    part(0xe2ba82,0,0,0,7,.22,9);
    for(let j=-5;j<=5;j++){
     oval(cream,0,.33,j*.61,.48,.48,.64);
     for(const f of [-1,1])part(cream,f*.73,.68,j*.61,.18,1.78,.2,f*.94)
    }
    oval(cream,0,.79,3.7,1.56,1.25,1.9);oval(0x473524,-.51,.97,4.3,.38,.43,.42);
    person(-2,2,0xc48f45,true);person(2,-2,cream,true);label('FÓSILES',3,4);
   }else{
    const c=west?0x778b41:0xb46538;
    oval(c,0,2.8,0,4.6,3,2.7);oval(c,-1.82,5,0,1.32,5.7,1.22,.32);
    oval(c,-2.9,7.7,0,2,1.15,1.25);oval(0x142022,-3,7.87,.57,.22,.24,.17);
    oval(c,3,2.3,0,6,1.12,1.1,-.22);
    for(const f of [-1,1])for(const j of [-1,1])oval(c,f*1.29,1.27,j*.76,.89,3.4,.86)
   }
  }
  for(const [kind,list] of Object.entries(batches)){
   const shape=kind==='box'?new T.BoxGeometry():kind==='can'?new T.CylinderGeometry(.5,.5,1,10):new T.SphereGeometry(.5,10,7);
   const mesh=new T.InstancedMesh(shape,mat,list.length);
   list.forEach(([matrix,color],i)=>{mesh.setMatrixAt(i,matrix);mesh.setColorAt(i,color)});
   mesh.castShadow=true;g.add(mesh)
  }
 }
 return {...empty,build}
}
