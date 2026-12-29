function axPreview(r,i){
 const points=i?r.z.filter((_,k)=>k%25===0).map((z,k)=>[k,-z]):r.xy.map(([n,e])=>[e,-n]);
 const scale=j=>{const v=points.map(p=>p[j]),lo=Math.min(...v),hi=Math.max(...v);return x=>Math.round(25+(x-lo)*(j?255:590)/(hi-lo))};
 const x=scale(0),y=scale(1);
 return '<svg viewBox="0 0 640 320" role="img" aria-label="'+r.n+'"><rect width="640" height="320" fill="#103349"/><polyline fill="none" stroke="'+(i?'#ffbf74':'#74eedf')+'" stroke-width="6" points="'+points.map(p=>x(p[0])+','+y(p[1])).join(' ')+'"/><circle fill="white" r="10" cx="'+x(points[0][0])+'" cy="'+y(points[0][1])+'"/></svg>';
}

// A single coordinate system for roadside lots on either side of travel.
// Text is part of the mesh so the offline course data also contains the signs.
const axLetters = {
 A:[14,17,17,31,17,17,17],B:[30,17,17,30,17,17,30],C:[15,16,16,16,16,16,15],
 D:[30,17,17,17,17,17,30],E:[31,16,16,30,16,16,31],F:[31,16,16,30,16,16,16],
 G:[15,16,16,23,17,17,14],H:[17,17,17,31,17,17,17],I:[14,4,4,4,4,4,14],
 J:[7,2,2,2,2,18,12],K:[17,18,20,24,20,18,17],L:[16,16,16,16,16,16,31],
 M:[17,27,21,21,17,17,17],N:[17,25,25,21,19,19,17],O:[14,17,17,17,17,17,14],
 P:[30,17,17,30,16,16,16],Q:[14,17,17,17,21,18,13],R:[30,17,17,30,20,18,17],
 S:[15,16,16,14,1,1,30],T:[31,4,4,4,4,4,4],U:[17,17,17,17,17,17,14],
 V:[17,17,17,17,17,10,4],W:[17,17,17,21,21,21,10],X:[17,17,10,4,10,17,17],
 Y:[17,17,10,4,4,4,4],Z:[31,1,2,4,8,16,31],
 0:[14,17,19,21,25,17,14],1:[4,12,4,4,4,4,14],2:[14,17,1,2,4,8,31],
 3:[30,1,1,14,1,1,30],4:[2,6,10,18,31,2,2],5:[31,16,16,30,1,1,30],
 6:[14,16,16,30,17,17,14],7:[31,1,2,4,8,8,8],8:[14,17,17,14,17,17,14],
 9:[14,17,17,15,1,1,14],'-':[0,0,0,14],'.':[0,0,0,0,0,0,4],'·':[0,0,0,4],
 '+':[0,4,4,31,4,4],'/':[1,1,2,4,8,16,16],'&':[12,18,20,8,21,18,13]
};
function axSector(T,api,g){
 const {sample}=api, {sin,cos}=Math;
 const boxes=[],eggs=[],faces=[],tints=[],colors=new Map();
 const anchor=new T.Matrix4(),tmp=new T.Object3D(),a=new T.Vector3(),b=new T.Vector3(),up=new T.Vector3(0,1,0);
 function tint(c){
  if(!colors.has(c))colors.set(c,new T.Color(c));
  return colors.get(c)
 }
 function triangle(c,v1,v2,v3){
  const tone=tint(c);
  faces.push(...v1,...v2,...v3);
  for(let i=0;i<3;i++)tints.push(tone.r,tone.g,tone.b);
 }
 function lot(s,side,dist,lift=0,salt=0){
  const p=sample(s),cs=cos(p.yaw),sn=sin(p.yaw);
  const x=p.x+side*dist*cs,y=p.y+lift,z=p.z-side*dist*sn;
  let seed=Math.imul((Math.round(s*100)+side*313+salt*127)|0,1597334677)>>>0;
  const rnd=()=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)/4294967296);
  const frame=anchor.clone().set(side*cs,0,sn,x, 0,1,0,y, -side*sn,0,cs,z, 0,0,0,1);
  function push(list,c){
   tmp.updateMatrix();
   const m=new T.Matrix4().multiplyMatrices(frame,tmp.matrix);
   // Both primitives have reflection symmetry. Keep all instance scales positive.
   if(side<0){const e=m.elements;e[0]*=-1;e[1]*=-1;e[2]*=-1}
   list.push([m,tint(c)]);
  }
  const piece=list=>(c,x,y,z,w,h,d,t=0,r=0,u=0)=>{
   tmp.position.set(x,y,z);tmp.rotation.set(u,r,t,'YXZ');tmp.scale.set(w,h,d);
   push(list,c);
  };
  const box=piece(boxes),oval=piece(eggs);
  function beam(c,x,y,z,i,j,k,t){
   a.set(x,y,z);b.set(i,j,k).sub(a);
   const len=b.length();
   if(len<.001)return;
   tmp.position.copy(a).addScaledVector(b,.5);
   tmp.quaternion.setFromUnitVectors(up,b.normalize());tmp.scale.set(t,len,t);
   push(boxes,c)
  }
  const point=(i,j,k)=>[x+cs*i*side+sn*k,y+j,z-sn*i*side+cs*k];
  function tri(c,i,j,k,l,m,n,o,p,q){triangle(c,point(i,j,k),point(l,m,n),point(o,p,q))}
  function sign(text,i,j,k,w,h,fg,bg,face='road'){
   const front=face==='front',str=text.toUpperCase().normalize('NFD').replace(/[\u0300-\u036f]/g,'');
   box(bg,i,j,k,front?w:.07,h,front?.07:w);
   const u=Math.min(.91*w/(6*str.length-1),.113*h);
   function vertex(col,row){
    const dx=(col-(6*str.length-1)/2)*u,dy=(3.5-row)*u;
    return front?point(i+dx*side,j+dy,k+.045):point(i-.045,j+dy,k+dx*side)
   }
   for(let ch=0;ch<str.length;ch++){
    const rows=axLetters[str[ch]];if(!rows)continue;
    for(let v=0;v<rows.length;v++){
     for(let l=0;l<5;l++){
      if(!(rows[v]&(16>>l)))continue;
      const left=6*ch+l;
      while(l<4&&(rows[v]&(8>>l)))l++;
      const right=6*ch+l+1,A=vertex(left,v),B=vertex(right,v),C=vertex(right,v+1.02),D=vertex(left,v+1.02);
      triangle(fg,A,C,B);triangle(fg,A,D,C)
     }
    }
   }
  }
  return {s,side,seed,rnd,box,oval,beam,tri,sign}
 }
 function flush(){
  const geo=new T.BufferGeometry();
  geo.setAttribute('position',new T.Float32BufferAttribute(faces,3));
  geo.setAttribute('color',new T.Float32BufferAttribute(tints,3));geo.computeVertexNormals();
  const mesh=new T.Mesh(geo,new T.MeshStandardMaterial({vertexColors:true,side:T.DoubleSide,roughness:.91}));
  mesh.receiveShadow=true;mesh.castShadow=true;g.add(mesh);
  for(const list of [eggs,boxes]){
   if(!list.length)continue;
   const shape=list===eggs?new T.IcosahedronGeometry(.5,1):new T.BoxGeometry();
   const inst=new T.InstancedMesh(shape,new T.MeshStandardMaterial({roughness:.84}),list.length);
   list.forEach(([matrix,color],i)=>{inst.setMatrixAt(i,matrix);inst.setColorAt(i,color)});
   inst.castShadow=true;inst.receiveShadow=true;
   g.add(inst);
  }
 }
 return {lot,triangle,flush}
}


// Ground origin, metres. Variations use the lot's own random stream so a plant
// looks the same when its sector streams in again, including on the next lap.
function axFlora(ctx, type, scale=1) {
  const {rnd}=ctx, {sin,cos}=Math;
  const k=scale, phase=rnd()*Math.PI*2, golden=2.39996323;
  const crown=(c,x,y,z,w,h,d,tilt=0,yaw=0)=>
    ctx.oval(c,x*k,y*k,z*k,w*k,h*k,d*k,tilt,yaw);
  const limb=(c,x,y,z,u,v,w,d)=>
    ctx.beam(c,x*k,y*k,z*k,u*k,v*k,w*k,d*k);
  const face=(c,a,b,d)=>ctx.tri(c,a[0]*k,a[1]*k,a[2]*k,
    b[0]*k,b[1]*k,b[2]*k,d[0]*k,d[1]*k,d[2]*k);
  if (type==='palm') {
    // Canary Island date palm. Slight outward bow below a crown of cut leaf bases.
    const h=4.85+rnd()*1.93, dx=cos(phase)*.42, dz=sin(phase)*.42;
    const bark=[0x876045,0x9c7352,0x946546,0xac8057,0x8f6546];
    for(let j=0;j<5;j++) {
      const a=j/5,b=(j+1)/5,u=a*(2-a),v=b*(2-b);
      limb(bark[j],u*dx,h*a-(j?.06:.33),u*dz,v*dx,h*b,v*dz,
        .45+(j===0?.14:j===4?.08:0));
    }
    crown(0x795638,dx,h-.05,dz,.94,1.18,.94);
    for(let j=0;j<5;j++) {
      const a=phase+j*1.257;
      crown(j%2?0x99672d:0xb8803d,dx+.38*cos(a),h+.09,dz+.38*sin(a),
        .32,.85,.36,-.55,-a);
    }
    // Seven nodal edges on either side of a curved spine. Separate shades
    // on its two faces keep the fold visible in both direct sun and shade.
    for(let j=0;j<13;j++) {
      const t=j/12, a=phase+j*golden+.18*rnd(), ux=cos(a),uz=sin(a);
      const len=2.45+.58*rnd()+.64*sin(t*3.14)-1.16*t*t;
      const tip=-1.98+4.02*t+.35*rnd(),bow=1.43-.67*t+.23*rnd();
      const span=.41+rnd()*.17, bend=.40*(rnd()-.5);
      function leaf(u,v) {
        const off=span*v+bend*u*u;
        return [dx+ux*len*u-uz*off,h+.23+tip*u+4*bow*u*(1-u)-.23*Math.abs(v),
          dz+uz*len*u+ux*off];
      }
      const c0=leaf(0,0),c1=leaf(.26,0),c2=leaf(.52,0),c3=leaf(.77,0),c4=leaf(1,0);
      for(const side of [-1,1]) {
        const light=side>0;
        const mid=t<.28?(light?0x637735:0x3e5e32):
            t<.70?(light?0x699043:0x3e7139):(light?0x8eac44:0x63903f);
        const end=t<.28?(light?0x929046:0x667334):
            t<.70?(light?0x84a34b:0x527f39):(light?0xaabe53:0x82a945);
        const p=leaf(.32,side*.85),q=leaf(.57,side*.97),r=leaf(.83,side*.59);
        face(mid,c0,p,c1);face(mid,c1,p,q);face(mid,c1,q,c2);
        face(end,c2,q,r);face(mid,c2,r,c3);face(end,c3,r,c4);
        // Split outer pinna droops below the tip of the central blade.
        face(end,leaf(.42,side*.65),leaf(.72,side*1.14),leaf(.57,side*.65));
      }
    }
    return;
  }
  if(type==='pine') {
    const h=4.35+1.7*rnd(), x=.58*cos(phase),z=.58*sin(phase);
    limb(0x754a35,0,-.38,0,x*.74,h*.59,z*.74,.48);
    limb(0x865336,x*.74,h*.53,z*.74,x,h,z,.34);
    crown(0x274d32,x,h+.15,z,5.55,1.64,5.02,-.03,phase);
    for(let i=0;i<5;i++) {
      const a=phase+i*1.257,r=1.54+.68*rnd(),u=x+cos(a)*r,v=z+sin(a)*r;
      const y=h+.27+rnd()*.69;
      limb(0x69452e,x*.78,h*(.60+.03*i),z*.78,u,y-.18,v,.17);
      crown(i%2?0x436839:0x335d39,u,y,v,3+rnd(),1.52+.41*rnd(),2.75,.04,-a);
    }
    crown(0x59793b,x,h+1.26,z,4.09,1.57,3.63,-.06,phase);
    crown(0x64853f,x-.94,h+1.13,z+.96,2.52,1.29,2.54);
    return;
  }
  if(type==='olive') {
    const x=.26*cos(phase),z=.26*sin(phase);
    limb(0x745841,0,-.3,0,x,.92,z,.56);
    limb(0x675140,x,.70,z,-x,1.65,-z,.43);
    crown(0x687949,-x,2.26,-z,2.89,1.99,2.72);
    for(let i=0;i<4;i++) {
      const a=phase+i*1.57+.32*rnd(),r=.97+.55*rnd(),y=1.97+.82*rnd();
      const u=cos(a)*r,v=sin(a)*r;
      limb(0x735940,i%2?x:-x,i%2?.82:1.34,i%2?z:-z,u,y+.08,v,.21);
      crown(i%2?0x697e50:0x788857,u,y,v,2.17,.98+.66*rnd(),1.98,.1,-a);
      crown(i%2?0x94a36c:0x98a77a,u*.81,y+.44,v*.81,1.74,1.03,1.73,-.12,-a);
    }
    crown(0x849663,-x,3.01,-z,2.15,1.02,2.14,.09);
    return;
  }
  if(type==='cypress') {
    const h=5.43+3.35*rnd(),d=1.02+.75*rnd(),t=.042*cos(phase);
    limb(0x715033,0,-.25,0,0,1.39,0,.27);
    crown(0x234934,0,.46*h,0,d,h*.79,d*.96,t);
    crown(0x30573a,-t*h*.24,.64*h,0,d*.77,h*.68,d*.75,t);
    crown(0x46683a,-t*h*.43,.81*h,0,d*.49,h*.44,d*.5,t);
    crown(0x3d6536,d*.24,.43*h,d*.13,d*.59,h*.58,d*.63,-.04);
    return;
  }
  if(type==='citrus') {
    const h=2.09+.51*rnd();
    limb(0x875435,0,-.32,0,0,h,.28,.23);
    crown(0x33572c,0,h,0,2.98,2.57,2.81);
    for(let i=0;i<4;i++) {
      const a=phase+i*1.57;
      crown(i%2?0x588331:0x447334,.72*cos(a),h+.21*rnd(),.72*sin(a),
        2.01,2.08,1.91,.12,-a);
    }
    crown(0x699236,.1,h+.83,0,2.52,1.47,2.46);
    for(let i=0;i<10;i++) {
      const a=phase+golden*i,y=rnd()*1.30-.64;
      const r=1.62-.46*y*y;
      crown(i%3?0xff8b18:0xffb51e,r*cos(a),h+y,r*sin(a),.17,.19,.17);
    }
    return;
  }
  if(type==='agave') {
    if(rnd()<.24) {
      // Prickly pear with young green pads and red fruit.
      crown(0x49734c,0,.25,0,.48,.79,.29,-.12,phase);
      for(const side of [-1,1]) {
        const a=phase+side*.29,dx=cos(a)*side,dz=sin(a)*side;
        const h=.56+.26*rnd();
        crown(0x598754,dx*.24,h,dz*.24,.44,.73,.23,-.64*side,-a);
        crown(0x78a060,dx*.46,h+.43,dz*.46,.38,.61,.21,-.14*side,-a);
        crown(0xc94741,dx*.49,h+.72,dz*.49,.095,.14,.095);
      }
    } else {
      for(let i=0;i<11;i++) {
        const a=phase+i*golden,u=cos(a),v=sin(a),t=i/10,r=.76-.62*t;
        const y=.28+t*.66+.17*rnd(),w=.16-.07*t;
        const base=[0,-.13,0],tip=[u*r,y,v*r],spine=[u*r*.37,y*.62,v*r*.37];
        for(const f of [-1,1]) {
          const flank=[u*r*.45-f*v*w,y*.49,v*r*.45+f*u*w];
          face(f>0?0x42695b:0x577969,base,flank,spine);
          face(f>0?0x618b7a:0x87a989,spine,flank,tip);
        }
      }
    }
    return;
  }
  const flowers=type==='flowers',height=.53+.32*rnd();
  const bloom=rnd()<.58?0xd23472:0xf06b42;
  crown(flowers?0x3e672e:0x627039,0,height*.4,0,1.73,height*1.43,1.32);
  for(let i=0;i<3;i++) {
    const a=phase+i*2.09,x=.52*cos(a),z=.44*sin(a),y=height*(.53+.41*rnd());
    crown(flowers?0x517d34:0x82904a,x,y,z,.93,height,.86,.16,-a);
    if(flowers) {
      crown(bloom,x*1.14,y+.19,z*1.14,.75,.51,.69,.26,-a);
      crown(bloom===0xd23472?0xf15e9e:0xff9867,x,y+.39,z,.49,.31,.46);
    }
  }
}


// Street frontage in metres. The caller supplies a road-relative coordinate
// frame, a seeded random stream and the renderer for each building lot.
function axTown({s, style, shop, width, box, oval, beam, sign, rnd}) {
  const pick = choices => choices[Math.floor(rnd()*choices.length)];
  const coast = style === 'coast', camp = style === 'camp';
  const modern = coast && rnd() < .68;
  const white = 0xfff8e9, iron = 0x243c42, wood = 0x744431, plaster = 0xe7d3bb;
  const wall = pick(modern ?
    [0xfff9e8,0xfff4e2,0xfffaf3,0xfff3cb,0xffe0bd] :
    [0xfffaeb,0xfff6e7,0xfff9f0,0xfaf4ea,0xfff9ed,0xffe8bc,0xf9ded0]);
  const tile = pick([0xb44b33,0xce6846,0xa7492c,0xbb5936]);
  const trim = pick([0x116370,0x254d78,0x54705b,0x236459,0x744634,0x367e9b]);
  const glass = pick([0x275264,0x204558,0x446479,0x355265]);
  const flower = pick([0xd22353,0xd72b7d,0xe83846,0xa42975]);
  const extra = modern ? 2 + Math.floor(rnd()*3) : camp ? 1 :
    1 + Number(rnd() < (style==='village' ? .32 : .67));
  const bay = 3.28, base = shop ? 3.95 : 3.24, top = base + extra*bay;
  const half = width*.5 - .24, span = half*2;
  // Lower the foundation below the downhill corner on steep village streets.
  box(wall,4.4,top*.5-.73,0,8.8,top+1.46,span);
  box(shop ? plaster : trim,4.38,-.43,0,8.95,1.72,span+.08);
  box(white,4.32,base-.08,0,9.1,.21,span+.18);
  box(white,4.29,top,0,9.24,.24,span+.25);
  if (modern || rnd()<.28) {
    // Flat roof, shaded roof terrace with an access stair and an open pergola.
    box(wall,4.4,top+.35,0,8.8,.55,span);
    box(white,4.4,top+.65,0,8.93,.1,span+.15);
    box(wall,6,top+1.38,-half*.36,3.8,2.3,span*.38);
    box(modern ? white : tile,6,top+2.55,-half*.36,4.15,.18,span*.39);
    if (modern) {
      for (const z of [-half+.5,.15,half-.5])
        box(white,.52,top+1.62,z,.22,2.18,.22);
      for (const x of [.34,1.3,2.26,3.22,4.18])
        box(wood,x,top+2.71,0,.28,.18,span-.5);
      box(white,2.21,top+2.55,half-.5,4.25,.16,.23);
      box(white,2.21,top+2.55,-half+.5,4.25,.16,.23);
    }
  } else {
    // Terracotta eaves, a whitewashed chimney and a sun terrace behind.
    box(wall,5.28,top+.48,0,6.94,1.08,span);
    box(tile,5.28,top+1.03,0,7.18,.12,span+.19);
    box(tile,.63,top+.49,0,2.87,.19,span+.38,.38);
    box(0x98452d,-.67,top-.01,0,.15,.19,span+.39);
    box(0xf2895d,1.94,top+1.03,0,.21,.15,span+.38);
    box(white,4.1,top+1.73,half*.49,.76,1.52,.84);
    box(iron,4.1,top+2.5,half*.49,.6,.29,.72);
    box(tile,4.1,top+2.71,half*.49,.97,.18,1.05);
  }

  function flowers(x,y,z) {
    box(tile,x,y,z,.33,.26,1.12);
    oval(0x3c653a,x-.08,y+.18,z,.55,.43,1.29);
    for (let i=-1;i<=1;i++)
      oval(flower,x-.26,y+.27+rnd()*.15,z+i*.36,.32,.27+rnd()*.27,.48);
  }
  function balcony(y,z,w) {
    box(plaster,-.54,y,z,1.24,.17,w+.16);
    box(iron,-1.12,y+1.13,z,.075,.082,w);
    box(iron,-1.12,y+.27,z,.055,.055,w);
    const bars = Math.ceil(w/.36);
    for (let j=0;j<=bars;j++)
      box(iron,-1.12,y+.59,z+w*(j/bars-.5),.039,1.06,.047);
    for (const side of [-1,1]) box(iron,-.55,y+1.12,z+side*w/2,1.13,.068,.06);
  }
  const count = span > 13.3 ? 4 : 3;
  const spacing = span / count;
  for (let level=0;level<extra;level++) {
    const bottom = base + bay*level;
    if (modern) {
      // Recessed looking full-height windows behind a continuous balcony.
      box(glass,-.04,bottom+1.47,0,.14,2.79,span-.86);
      box(0x7192a0,-.124,bottom+2.13,0,.04,1.03,span-.89);
      for(let j=0;j<=count;j++) {
        const z = (span-.82)*(j/count-.5);
        box(wall,-.15,bottom+1.53,z,.39,3.14,.29);
        if(j<count) box(white,-.145,bottom+1.49,z+(span-.82)/count*.5,.065,2.78,.08);
      }
      box(white,-.76,bottom,0,1.68,.22,span-.21);
      box(0x57898e,-1.47,bottom+.63,0,.07,1.08,span-.51);
      box(white,-1.47,bottom+1.16,0,.12,.09,span-.39);
      for (let j=0;j<=count;j++)
        box(white,-1.49,bottom+.66,(span-.5)*(j/count-.5),.09,1.06,.082);
      for(const f of [-1,1]) box(wall,-.7,bottom+1.48,f*(half-.17),1.62,3.01,.24);
      if (level===0 || (level===1 && rnd()<.45))
        flowers(-1.48,bottom+1.14,spacing*(rnd()>.5?1:-1));
    } else {
      const focus = level ? count-1 : 1;
      for(let j=0;j<count;j++) {
        const z = spacing*(j-(count-1)/2), porch = j===focus;
        const y = bottom + (porch ? 1.34 : 1.68);
        const h = porch ? 2.53 : 1.79;
        box(plaster,-.052,y,z,.18,h+.28,1.7);
        box(glass,-.166,y,z,.09,h,1.44);
        box(white,-.23,y,z,.07,h,.062);
        for(const f of [-1,1]) box(trim,-.21,y,z+f*.998,.105,h+.04,.49);
        if(porch) {
          balcony(bottom+.04,z,2.67);
          if(!level || rnd()<.52) flowers(-1.19,bottom+1.07,z+.42);
        } else {
          box(white,-.21,bottom+.737,z,.48,.105,1.86);
          if(!level && j===count-1) flowers(-.4,bottom+.91,z);
        }
      }
    }
    // The wall facing the approach remains visible at gaps and side streets.
    for(const x of [2.16,6.23]) {
      box(plaster,x,bottom+1.65,half+.035,1.73,2.1,.08);
      box(glass,x,bottom+1.66,half+.09,1.47,1.8,.06);
      box(white,x,bottom+.72,half+.1,1.9,.11,.26);
    }
  }

  if (!shop) {
    // Arched entrance with a fanlight, old timber doors and a ceramic surround.
    oval(plaster,-.09,2.02,0,.21,2.02,2.04);
    oval(trim,-.16,2.02,0,.17,1.73,1.78);
    oval(0x223a43,-.23,2.02,0,.16,1.46,1.47);
    box(trim,-.12,.91,0,.27,2.38,1.81);
    box(wood,-.26,.94,0,.085,2.17,1.5);
    box(iron,-.32,.97,0,.045,2.08,.044);
    for(const f of [-1,1]){
      box(0xc89958,-.35,1.06,f*.14,.09,.13,.078);
      const z = half*f*.6;
      box(white,-.07,1.62,z,.25,1.99,2.08);
      box(glass,-.21,1.58,z,.08,1.7,1.8);
      box(trim,-.32,.68,z,.55,.13,2.22);
      for(let j=-2;j<=2;j++) box(iron,-.34,1.58,z+j*.35,.044,1.75,.041);
      box(iron,-.34,1.3,z,.05,.05,1.97);
      box(iron,-.34,2.14,z,.05,.05,1.97);
    }
    box(tile,-.64,.02,0,1.4,.17,2.51);
    oval(tile,-.66,.28,1.67,.66,.76,.66);
    oval(0x3c673b,-.66,.99,1.67,.81,.99,.81);
    return;
  }

  // Shop palettes pair the long street-facing name with a short blade sign
  // over the pavement so the business can still be read on approach.
  const stores = [
    ['LA MARINA','TAPAS',0x125d74],['PANADERIA','PAN',0xb35729],
    ['CAFE SOL','CAFE',0xa73729],['FARMACIA','',0x048558],
    ['HELADERIA','HELADOS',0xcb4664],['LA PLAZA','BAR',0x244c43],
    ['CICLOS SUR','BICI',0x17416a],['FRUTERIA','FRUTA',0x588338],
    ['ARENA SUR','SURF',0x117884],['BRISA','MAR',0x2956a1]
  ];
  const choice = camp && s<65 ? ['EL PINO','CAMP',0x21664b] :
    stores[Math.floor(rnd()*(coast?stores.length:8))];
  const [name,blade,brand] = choice;
  const w = span - 1.03;
  box(brand,-.067,1.63,0,.22,3.28,w);
  const bayW = (w-2.29)/2;
  for(const f of [-1,1]){
    const z = f*(1.03+bayW/2);
    box(0x1d3842,-.196,1.51,z,.12,2.39,bayW);
    box(0x56808a,-.269,2.16,z,.05,.94,bayW-.12);
    box(white,-.3,1.13,z,.07,.08,bayW);
    box(brand,-.336,1.53,z,.07,2.38,.09);
    box(white,-.31,1.64,f*.88,.3,3.25,.12);
    box(0x2c5261,-.194,1.21,f*.414,.18,2.56,.788);
    box(white,-.31,1.2,f*.128,.08,.39,.056);
  }
  box(brand,-.15,3.45,0,.33,.81,w+.08);
  sign(name,-.331,3.46,0,Math.min(6.2,w*.73),.698,white,brand);
  const bladeZ = half-.49;
  box(iron,-1.19,3.95,bladeZ,2.49,.1,.105);
  box(iron,-1.37,3.71,bladeZ,.07,.55,.07);
  if(blade){
    box(white,-1.39,3.16,bladeZ,2.23,.94,.14);
    sign(blade,-1.39,3.16,bladeZ+.081,2.1,.8,white,brand,'front');
  } else {
    box(brand,-1.39,3.21,bladeZ,.49,1.29,.18);
    box(brand,-1.39,3.21,bladeZ,1.29,.49,.18);
    box(0x9dfd88,-1.39,3.21,bladeZ+.11,.24,1.1,.055);
    box(0x9dfd88,-1.39,3.21,bladeZ+.11,1.1,.24,.055);
  }
  const shade = w-.4, bands = 2*Math.round(shade/1.34)+1;
  box(brand,-1.05,2.86,0,1.93,.1,shade,.244);
  box(brand,-1.96,2.51,0,.12,.28,shade);
  for(let i=1;i<bands;i+=2){
    const z = shade*((i+.5)/bands-.5);
    box(white,-1.05,2.87,z,1.94,.12,shade/bands,.244);
    box(white,-1.972,2.51,z,.13,.28,shade/bands);
  }
  for(const f of [-1,1]) beam(iron,-.25,2.26,f*(shade/2-.1),-1.93,2.61,f*(shade/2-.1),.042);
  if(blade==='FRUTA'){
    for(const f of [-1,1]){
      const z = f*half*.54;
      box(wood,-.92,.46,z,.91,.82,2.5);
      box(0xc89153,-.92,.88,z,.97,.24,2.6,.17);
      for(let j=0;j<4;j++) oval([0xd5422d,0xff9f14,0xe8d22e,0x82a52e][j],-.97,1.04,z+(j-1.5)*.59,.73,.34,.56);
    }
  } else if(['BAR','CAFE','HELADOS','TAPAS','MAR'].includes(blade)){
    for(const f of [-1,1]){
      const z = f*half*.56;
      box(iron,-1.07,.38,z,.1,.86,.1);
      box(white,-1.07,.83,z,.75,.075,.75);
      for(const j of [-1,1]) {
        box(brand,-1.07,.42,z+j*.72,.52,.11,.49);
        box(iron,-1.07,.21,z+j*.72,.14,.44,.14);
        box(brand,-1.07,.657,z+j*.941,.49,.55,.07);
      }
    }
  }
}


// Street and hill scenes. Units are metres in the verge frame. Positive X is inland
// from the kerb and positive Z is the direction of the approaching camera.
function axLife(ctx,type) {
  const {box,oval,beam,rnd,sign,tri}=ctx;
  const pick=a=>a[Math.floor(rnd()*a.length)];
  const ivory=0xfff3d5,ink=0x1a2531,steel=0xb5bec1,teal=0x087c80;
  const poppy=0xe14234,gold=0xfcb437,timber=0x97603d,straw=0xe8b96b;
  const shirts=[0x139f9e,0xec694a,0x456eab,0xf4af27,0xeff0dd,0xb03f5e];
  const sides=[-1,1];

  // A walking or standing pose. Offset the feet and hands in opposite phases.
  function person(x,z,scale,shirt,hat,step=0,wetsuit=false) {
    const skin=pick([0xc98055,0xe09c6d,0x9c6042,0xeab486]);
    const hair=pick([0x33261d,0x673823,0x936032]);
    const shorts=wetsuit?ink:pick([0x354054,0x325171,0x796549]);
    const shape=(c,a,b,d,w,h,l)=>oval(c,x+scale*a,b*scale,z+d*scale,w*scale,h*scale,l*scale);
    const limb=(c,a,b,d,e,f,g,r)=>beam(c,x+a*scale,b*scale,z+d*scale,x+e*scale,f*scale,z+g*scale,r*scale);
    shape(shorts,0,.861,0,.366,.3,.264);
    shape(shirt,0,1.166,0,.435,.656,.313);
    shape(shirt,0,1.356,0,.51,.238,.29);
    for (const t of sides) {
      const stride=t*step,knee=stride*.44+.052;
      shape(wetsuit?ink:ivory,t*.137,.064,stride+.046,.136,.123,.283);
      limb(wetsuit?ink:skin,t*.137,.102,stride,t*.116,.483,knee,.104);
      limb(shorts,t*.116,.467,knee,t*.094,.87,0,.151);
      limb(shirt,t*.203,1.384,0,t*.267,1.188,-stride*.42,.137);
      limb(wetsuit?ink:skin,t*.267,1.207,-stride*.42,t*.277,.911,-stride+.072,.096);
      shape(skin,t*.277,.9,-stride+.072,.104,.143,.111);
    }
    shape(skin,0,1.465,.009,.155,.218,.159);
    shape(skin,0,1.626,.025,.288,.352,.297);
    shape(hair,0,1.713,-.017,.313,.229,.314);
    if (hat) {
      shape(straw,0,1.755,0,.544,.048,.533);
      shape(straw,0,1.786,0,.336,.16,.335);
      shape(timber,0,1.769,0,.347,.048,.346);
    } else if (!wetsuit) {
      shape(ink,0,1.651,.141,.305,.073,.089);
      limb(timber,-.184,1.409,.113,.181,.921,.14,.039);
      shape(0xbb7237,.19,.89,.124,.21,.204,.15);
    }
  }

  if(type==='couple') {
    person(-.335,.225,.93,pick(shirts),true,.162);
    person(.375,-.186,1.01,pick(shirts),false,-.18);
    return;
  }

  if(type==='car'||type==='van') {
    const van=type==='van',coat=pick([0xe8e6da,0x2a7186,0xb94135,0xabc4ca,0x3f546c,0xe8ac3d,0xdbded7]);
    const glass=0x284353,glint=0x526e7d,L=van?2.36:2.055,tyre=0x1a2026;
    const roof=van?2.15:1.49;
    box(tyre,0,.35,0,1.55,.18,2*L-.18);
    box(coat,0,.642,0,1.754,.575,2*L-.12);
    box(coat,0,.856,L-.444,1.737,.24,.835);
    box(coat,0,roof-.035,van?-.427:-.198,1.59,.104,van?3.68:2.09);
    box(glint,0,(roof+.893)*.5,van?1.647:1.112,1.54,van?1.28:.821,.09,0,0,van?-.375:-.785);
    box(van?ivory:glass,0,(roof+.895)*.5,van?-2.28:-1.536,1.6,van?1.229:.795,.099,0,0,van?0:.787);
    if(van) {
      box(ivory,0,1.525,-1.067,1.644,1.251,2.457);
      box(0x174964,0,1.61,-2.32,1.44,.681,.082);
    }
    for(const t of sides) {
      const x=t*.806;
      box(glass,x,van?1.45:1.17,van?.787:-.179,.056,van?1.02:.481,van?1.255:2.132);
      if(van) {
        box(coat,x,1.026,-.541,.074,.18,2.84);
        box(glass,x*1.026,1.609,-.595,.047,.629,1.15);
      }
      box(coat,x,van?1.473:1.188,van?.113:-.04,.079,roof-.934,.102);
      beam(coat,x,.904,van?1.895:1.412,x,roof-.055,van?1.412:.818,.085);
      beam(van?ivory:coat,x,.883,van?-2.262:-1.824,x,roof-.055,van?-2.262:-1.232,.103);
      box(coat,x*1.088,1.016,van?1.377:.941,.125,.122,.201);
      box(steel,x*1.096,.802,.1,.044,.055,.214);
      for(const j of sides) {
        const z=j*(L-.655);
        oval(tyre,t*.788,.346,z,.265,.704,.704);
        oval(steel,t*.902,.346,z,.064,.415,.415);
        oval(0x455060,t*.921,.346,z,.042,.208,.208);
      }
      box(0xffedbc,t*.616,.774,L-.016,.396,.15,.069);
      box(0xbf3026,t*.683,.784,-L+.042,.304,.193,.061);
      box(ink,0,.428,t*(L-.027),1.69,.113,.115);
      box(ivory,0,.474,t*L,.458,.127,.086);
    }
    box(0x25333a,0,.698,L-.021,.79,.192,.061);
    box(steel,0,.727,L+.013,.66,.027,.02);
    return;
  }

  if(type==='scooter') {
    const coat=pick([0xdf4224,0xf8be39,0x2ba19c,0xe3eadc]);
    for(const z of [-.604,.628]){
      oval(ink,0,.242,z,.161,.484,.484);
      oval(steel,0,.242,z,.182,.273,.273);
    }
    box(coat,0,.276,-.049,.38,.135,1.05);
    oval(coat,0,.464,-.432,.5,.477,.893);
    oval(ink,0,.755,-.356,.413,.204,.837);
    oval(coat,0,.637,.398,.499,.862,.207,-.04,0,.256);
    oval(coat,0,.443,.659,.269,.148,.546);
    beam(steel,0,.267,.593,0,1.044,.408,.083);
    beam(ink,-.373,1.065,.447,.373,1.065,.447,.057);
    oval(coat,0,1.064,.425,.357,.293,.339);
    oval(ivory,0,1.063,.575,.235,.229,.102);
    for(const t of sides) {
      beam(steel,t*.25,1.08,.452,t*.303,1.297,.448,.023);
      oval(ink,t*.303,1.297,.448,.16,.115,.06);
      oval(gold,t*.191,.848,.471,.072,.084,.086);
    }
    beam(ink,-.097,.268,-.19,-.295,.014,-.253,.033);
    oval(poppy,0,.555,-.843,.193,.116,.094);
    return;
  }

  if(type==='kiosk') {
    const dark=0x075057;
    box(timber,0,.039,0,2.53,.133,3.64);
    box(dark,.984,1.264,0,.164,2.472,3.41);
    box(teal,-.897,.51,0,.642,1.002,3.45);
    box(timber,-.936,1.029,0,.872,.128,3.563);
    for(const j of sides) {
      box(teal,.118,.503,j*1.659,1.856,1,.147);
      box(timber,.134,1.029,j*1.639,1.684,.131,.289);
      for(const k of sides)box(ivory,k*1.069,1.349,j*1.642,.109,2.641,.109);
    }
    for(let i=-4;i<=4;i++)box(ivory,-1.222,.527,i*.375,.025,.806,.031);
    for(let i=-5;i<=5;i++) {
      const c=i%2===0?poppy:ivory;
      box(c,0,2.683,i*.353,3.155,.108,.355,.12);
      box(c,-1.567,2.399,i*.353,.07,.244,.355);
    }
    for(let i=-2;i<=2;i++) {
      const x=-1.113,z=-.758+i*.202;
      box(poppy,x,1.216,z,.139,.239,.139);
      box(ivory,x,1.216,z,.144,.047,.144);
      box(steel,x,1.341,z,.141,.017,.141);
    }
    box(0xdef3ee,-1.116,1.219,.874,.364,.252,.7);
    for(let i=0;i<4;i++)oval(gold,-1.141,1.357,.621+i*.167,.169,.186,.177);
    box(timber,.725,1.446,-.655,.381,.081,1.553);
    for(let i=0;i<6;i++)box(i%2?gold:0x59bfcf,.72,1.668,-1.32+i*.224,.129,.371,.146);
    box(ivory,0,2.974,0,.156,.684,3.448);
    sign('COLA  ·  AGUA',-.087,2.975,0,3.344,.588,ivory,0xca2b20,'road');
    sign('BEBIDAS',.105,2.001,1.713,2.015,.45,ivory,dark,'front');
    person(.042,.467,1.067,ivory,true);
    return;
  }

  if(type==='cafe') {
    const accent=pick([0x156588,0xb44d37,0x176957]);
    box(timber,0,.783,0,.797,.086,.786);
    box(ink,0,.409,0,.09,.752,.09);
    box(ink,0,.05,0,.477,.085,.474);
    for(const t of sides) {
      const z=t*.748;
      box(accent,0,.468,z,.467,.068,.437);
      for(const k of sides) {
        beam(timber,k*.187,.021,t*.957,k*.187,.883,t*1.026,.044);
        beam(timber,k*.187,.021,t*.53,k*.187,.451,t*.589,.044);
      }
      box(accent,0,.807,t*1.029,.459,.182,.056);
      box(ivory,0,.845,t*.227,.199,.032,.193);
      oval(ivory,0,.902,t*.227,.127,.135,.124);
    }
    oval(0xdf7345,0,.891,0,.138,.209,.131);
    oval(0xd23168,0,1.019,0,.201,.151,.173);
    return;
  }

  if(type==='parasol') {
    const fabric=pick([0xfa6444,0x148ea2,0xffb433,0x3983b2]),n=12,r=1.463;
    beam(timber,0,0,0,0,2.394,0,.065);
    oval(timber,0,2.476,0,.108,.211,.109);
    for(let i=0;i<n;i++) {
      const a=i*Math.PI*2/n,b=(i+1)*Math.PI*2/n,c=i%2?fabric:ivory;
      const x=r*Math.cos(a),z=r*Math.sin(a),u=r*Math.cos(b),v=r*Math.sin(b);
      tri(c,0,2.471,0,x,2.021,z,u,2.021,v);
      tri(c,x,2.021,z,u,2.021,v,(x+u)*.5,1.817,(z+v)*.5);
    }
    for (const k of sides) {
      box(ivory,-.25,.351,k*.672,1.454,.135,.623);
      box(fabric,.735,.54,k*.672,.813,.139,.627,.55);
      box(fabric,-.336,.431,k*.672,.787,.033,.6);
      for(const t of sides)box(timber,-.219+t*.531,.15,k*.672,.073,.323,.49);
    }
    return;
  }

  if(type==='surfer') {
    person(-.312,.068,1.018,pick([0x204358,0x0a818b,0xdc5f33]),false,.073,true);
    const c=pick([0xff8043,0x18bdb8,0xf6ae16]);
    oval(c,.34,1.053,.084,.643,2.287,.136,-.19,-.33);
    oval(ivory,.328,1.053,.145,.08,2.088,.025,-.19,-.33);
    oval(0x252934,.225,.516,.139,.348,.495,.047,-.19,-.33);
    return;
  }

  if(type==='goats') {
    for(let i=0;i<3;i++){
      const x=i===1?.572:-.386,z=(i-1)*1.058,k=i===2?.703:1;
      const fur=pick([0xffebc3,0x9e6d47,0xf4f0df]),patch=pick([0x644235,0x965d32]);
      oval(fur,x,.609*k,z,1.097*k,.591*k,.444*k);
      for(const j of sides) {
        for(const t of sides) beam(patch,x+t*.325*k,.458*k,z+j*.119*k,x+t*.373*k,.008,z+j*.136*k,.072*k);
        beam(patch,x-.61*k,1.05*k,z+j*.08*k,x-.433*k,1.32*k,z+j*.127*k,.046*k);
        oval(fur,x-.544*k,.982*k,z+j*.158*k,.165*k,.106*k,.19*k);
        oval(ink,x-.736*k,.947*k,z+j*.123*k,.052*k,.049*k,.031*k);
      }
      oval(fur,x-.385*k,.779*k,z,.353*k,.525*k,.38*k,.34);
      oval(patch,x-.641*k,.923*k,z,.398*k,.33*k,.278*k,.36);
      oval(ink,x-.809*k,.843*k,z,.144*k,.131*k,.216*k);
      oval(fur,x+.528*k,.721*k,z,.264*k,.132*k,.129*k,.723);
    }
    return;
  }

  if(type==='dig') {
    const bone=0xffedbd,soil=0xc88d5a,brown=0x674531;
    box(soil,0,.001,0,5.955,.234,7.651);
    box(0xd8a66d,0,.109,0,5.623,.084,7.32);
    for(const j of sides){
      for(const t of sides)box(timber,j*2.933,.485,t*3.758,.134,1.139,.134);
      box(ivory,j*2.933,.819,0,.035,.055,7.512);
      box(ivory,0,.819,j*3.757,5.86,.055,.035);
    }
    // Exposed vertebrae with curved pairs of ribs and a hollow fossil skull.
    for(let i=-5;i<=5;i++) {
      const z=i*.476-.557,x=.34*Math.sin(i*.384),rib=1-i*i*.023;
      oval(bone,x,.487,z,.443,.509,.457);
      for(const k of sides) {
        beam(bone,x,.542,z,x+k*rib*.825,.894,z-.094,.155);
        beam(bone,x+k*rib*.825,.894,z-.094,x+k*rib*1.246,.237,z+.138,.145);
      }
    }
    oval(bone,.092,.791,2.434,1.825,1.41,1.534);
    oval(bone,-.259,.585,3.03,1.378,.687,1.208);
    for(const k of sides) {
      oval(brown,.092+k*.587,1.012,2.797,.59,.56,.48);
      oval(brown,-.259+k*.266,.726,3.48,.205,.213,.304);
      for(let j=0;j<4;j++)box(bone,-.261+k*(.096+j*.138),.246,3.553-j*.045,.095,.193,.132);
    }
    person(-1.905,1.33,1.063,0xcda071,true);
    person(1.877,-1.55,1.033,0xe4c787,true);
    beam(timber,-1.522,.166,1.891,-1.685,1.694,1.295,.052);
    box(0x57616c,-1.522,.323,1.897,.314,.372,.047,.04,0,-.39);
    box(timber,2.018,.377,1.19,.851,.448,1.204);
    box(0x304246,2.018,.604,1.19,.737,.021,1.08);
    for(const k of sides)box(timber,1.396+k*.873,1.054,3.634,.109,2.124,.107);
    sign('FÓSILES',1.396,1.735,3.694,2.269,.598,ivory,0x176263,'front');
    return;
  }

  if(type==='dino') {
    const [hide,mark,belly]=pick([[0x548366,0x305845,0xd6b77c],[0xb26339,0x703b2c,0xf7c783],[0x628b8b,0x325963,0xd6d093]]);
    // Tapered neck and tail. A frame pointing across the spine keeps each
    // elliptical ring perpendicular to the line through its neighbours.
    function tube(path) {
      const n=9;
      let prev;
      path.forEach(([x,y,z,r],i)=>{
        const a=path[Math.max(0,i-1)],b=path[Math.min(i+1,path.length-1)];
        const dx=b[0]-a[0],dy=b[1]-a[1],dz=b[2]-a[2];
        const l=Math.hypot(dx,dy,dz),d=Math.hypot(dy,dz);
        const circle=[];
        for(let j=0;j<n;j++) {
          const angle=j*Math.PI*2/n,u=r*Math.cos(angle),v=r*Math.sin(angle);
          circle.push([x+u*d/l,y-u*dx*dy/(l*d)-v*dz/d,z-u*dx*dz/(l*d)+v*dy/d]);
        }
        if(prev)for(let j=0;j<n;j++){
          const k=(j+1)%n,mid=(j+.5)*Math.PI*2/n;
          const c=Math.sin(mid)*Math.sign(dz)>.68?belly:Math.sin(mid)*Math.sign(dz)<-.79?mark:hide;
          tri(c,...prev[j],...prev[k],...circle[j]);tri(c,...circle[j],...prev[k],...circle[k]);
        }
        prev=circle;
      });
    }
    oval(hide,0,2.973,.308,3.117,3.151,5.066);
    oval(belly,0,2.128,.454,2.456,1.604,4.004);
    for(const k of sides) {
      for(const t of sides) {
        const x=t*.941,z=.371+k*1.387;
        oval(hide,x,2.323,z,1.007,2.355,1.325);
        oval(hide,x,1.143,z+t*.158,.789,2.417,.86);
        oval(mark,x,.241,z+t*.203,.947,.615,1.116);
        for(const j of [-1,0,1])oval(belly,x+j*.231,.163,z+t*.203+.411,.219,.253,.274);
      }
      for(let j=-2;j<=2;j++)oval(mark,k*(1.309-.074*j*j),3.496,.261+j*.61,.439,.438+(j%2===0?.307:0),.424);
    }
    tube([[0,3.25,-.988,1.245],[0,3.193,-2.292,.806],[.13,2.767,-3.548,.565],[.384,2.39,-4.812,.343],[.819,2.375,-5.94,.157],[1.313,2.651,-6.688,.024]]);
    tube([[0,3.23,1.441,1.136],[0,4.063,2.317,.832],[-.137,5.132,2.871,.679],[-.37,6.46,3.11,.568],[-.888,7.437,3.463,.492],[-1.441,7.866,3.825,.442]]);
    oval(hide,-1.439,7.883,3.804,1.142,1.109,1.289);
    oval(hide,-1.736,7.802,4.296,1.049,.693,1.175,0,-.425);
    oval(belly,-1.748,7.568,4.338,.955,.312,1.149,0,-.425);
    for(const k of sides){
      oval(gold,-1.525+k*.449,8.067,3.959+k*.118,.204,.224,.238);
      oval(ink,-1.547+k*.496,8.075,4.001+k*.118,.146,.171,.134);
      oval(mark,-1.902+k*.254,7.976,4.677+k*.108,.102,.08,.139);
    }
  }
}


// Landmarks are centred on the lot anchor. The camp gateway faces +z.
function axLandmark({box,oval,beam,tri,sign},type) {
  const white=0xfffaef, plaster=0xf0dfc4, clay=0xb2452b, copper=0xd87143,
    lime=0xfff0d8, ochre=0xd79b50, iron=0x223638, black=0x152833, glow=0xffd67b;
  const {PI,sin,cos}=Math;
  const quad=(c,a,b,d,e)=>{tri(c,...a,...b,...d);tri(c,...a,...d,...e)};
  const both=[-1,1];
  if(type==='camp'){
    // Thin vault over the full two-lane road, with alternating stone voussoirs.
    const curve=(j,r,z)=>[r*cos(PI*j/18),5.31+(r-3.17)*sin(PI*j/18),z];
    for(let j=0;j<18;j++){
      const a=curve(j,4.5,.71), b=curve(j+1,4.5,.71);
      quad(plaster,a,b,curve(j+1,4.5,-.71),curve(j,4.5,-.71));
      for(const side of both){
        const z=side*.71;
        quad(white,curve(j,4.5,z),curve(j+1,4.5,z),[b[0],8.08,z],[a[0],8.08,z]);
        quad(j%2?0xe4bb82:0xefcc9a,curve(j,4.5,z*1.025),curve(j+1,4.5,z*1.025),
          curve(j+1,4.75,z*1.025),curve(j,4.75,z*1.025));
      }
    }
    for(const f of both){
      const x=f*5.12;
      box(white,x,3.54,0,1.26,9.09,1.42);
      box(plaster,x,.13,0,1.55,2.14,1.76);
      box(ochre,x,1.2,0,1.53,.13,1.76);
      box(0x1d6660,x,1.35,0,1.35,.18,1.56);
      box(plaster,x,5.11,0,1.53,.27,1.69);
      box(ochre,x,5.29,0,1.55,.11,1.76);
      box(iron,x,3.25,.82,.19,.69,.25);
      beam(iron,x,3.52,.85,x,3.52,1.25,.08);
      box(glow,x,3.17,1.19,.3,.46,.31);
      for(const edge of [-.25,.25])box(iron,x,3.17+edge,1.19,.39,.08,.41);
      for(const t of both)box(iron,x+.14*t,3.17,1.35,.045,.5,.045);
      // Terracotta hanging planter and two trailing sprays of bougainvillea.
      box(clay,x,5.56,.94,1.05,.48,.51);
      for(let i=0;i<5;i++){
        const dx=(i-2)*.245,y=5.97-dx*dx*2.72;
        oval(0x396b3b,x+dx,y,1.1,.57,.9,.53);
        oval(i%2?0xef448b:0xb21b62,x+dx,y+.13,1.32,.46,.53,.31);
        oval(0xcd246f,x+dx,y-.25,1.35,.32,.29,.31);
      }
      // Flagstaffs and two small waving Spanish tricolour bands.
      const mast=4.23*f;
      box(iron,mast,9.81,0,.069,2.76,.069);
      oval(ochre,mast,11.21,0,.13,.13,.13);
      const flag=(i,t)=>[mast+i*.25,11.06-.96*t+.055*sin(i*1.6)-.015*i,.16*sin(i*1.25)];
      for(let i=0;i<6;i++)for(const [v,w,c] of [[0,.25,0xb61126],[.25,.75,0xffc61f],[.75,1,0xb61126]])
        quad(c,flag(i,v),flag(i+1,v),flag(i+1,w),flag(i,w));
      box(clay,0,8.37,f*.59,11.94,.18,1.36,0,0,f*.35);
      box(copper,0,8.14,f*1.22,11.92,.14,.15);
    }
    box(plaster,0,8.03,0,11.77,.24,1.8);
    box(copper,0,8.64,0,11.98,.21,.2);
    box(0x974729,0,7.48,.83,9.74,1.19,.23);
    box(0xfcd990,0,7.48,.97,9.56,1.07,.095);
    sign('CAMPING EL PINO',0,7.48,1.033,9.46,.986,white,0x125a52,'front');
    return;
  }

  if(type==='tower'){
    // Nave, white gables and an ochre cornice below the tiled pitched roof.
    box(white,0,2.83,-2.3,11.42,10.42,10.4);
    box(plaster,0,-.3,-2.3,11.58,3.44,10.61);
    box(ochre,0,7.95,-2.3,11.76,.26,10.64);
    for(const f of both){
      tri(white,-5.75,8,-2.3+f*5.2,5.75,8,-2.3+f*5.2,0,10.47,-2.3+f*5.2);
      box(clay,3.01*f,9.22,-2.3,6.58,.26,10.97,-.40*f);
      box(copper,6*f,8.04,-2.3,.16,.24,11);
      for(const z of [-6.46,-3.42,-.42,2.04]){
        box(plaster,5.74*f,4,z,.34,7.89,.41);
        if(z>1)continue;
        for(const [r,c] of [[.68,ochre],[.48,black]]){
          const x=(5.73+(r<.5?.05:0))*f;
          box(c,x,5.26,z+1.38,.15,2.12,2*r);
          oval(c,x,6.32,z+1.38,.15,2*r,2*r);
        }
      }
    }
    box(copper,0,10.51,-2.3,.28,.22,11);
    const center=3.7;
    box(white,0,4.9,center,5.12,14.18,5.12);
    for(const f of both) for(const t of both)
      box(plaster,f*2.43,6.04,center+t*2.43,.38,11.16,.38);
    for(const [level,w,c] of [[.4,5.39,plaster],[5.76,5.46,ochre],[6.04,5.37,plaster],
      [11.23,5.42,ochre],[11.55,5.77,plaster],[11.86,5.96,clay],
      [16.45,5.18,ochre],[16.74,5.58,white],[17.04,5.93,copper]])
      box(c,0,level,center,w,level===.4?1.82:.32,w);
    box(white,0,14.24,center,4.88,4.54,4.88);
    // Rotate the clock face and the open bell arches onto all four sides.
    for(let j=0;j<4;j++){
      const a=j*PI/2;
      function field(shape,c,x,y,z,w,h,d,tilt=0){
        shape(c,x*cos(a)+z*sin(a),y,center+z*cos(a)-x*sin(a),w,h,d,tilt,a);
      }
      for(const [z,r,c] of [[2.58,1.65,ochre],[2.66,1.4,iron],[2.73,1.3,white]])
        field(oval,c,0,8.69,z,r*2,r*2,.17);
      for(let i=0;i<12;i++){
        const t=i*PI/6;
        field(box,iron,1.1*sin(t),8.69+1.1*cos(t),2.827,.092,.26,.075,-t);
      }
      field(box,iron,-.31,8.86,2.88,.1,.82,.082,1.07);
      field(box,iron,.38,9.04,2.89,.091,1.07,.093,-.84);
      for(const [z,r,c] of [[2.46,1.53,ochre],[2.53,1.28,black]]){
        field(box,c,0,13.48,z,r*2,2.4,.14);
        field(oval,c,0,14.64,z,2*r,2*r,.14);
      }
      field(box,iron,0,14.48,2.64,.15,1.73,.14);
      field(oval,0xaa7139,0,13.88,2.67,1.09,1.7,.41);
      field(box,ochre,0,13.35,2.72,1.5,.21,.42);
      field(oval,clay,0,13.09,2.74,.25,.32,.28);
      const hip=t=>[2.91*(cos(t)+sin(t)),17.12,center+2.91*(cos(t)-sin(t))];
      tri(j%2?clay:copper,...hip(a),...hip(a+PI/2),0,19.45,center);
      beam(ochre,...hip(a),0,19.45,center,.12);
    }
    box(iron,0,20.09,center,.14,1.82,.14);
    box(iron,0,20.51,center,1.13,.14,.14);
    for(const [z,r,c] of [[6.39,1.78,ochre],[6.5,1.44,0x743b25]]){
      box(c,0,1.58,z,2*r,3.22,.27);
      oval(c,0,3.15,z,2*r,2*r,.27);
    }
    box(iron,0,1.64,6.65,.07,2.93,.09);
    box(plaster,0,.14,7.06,4.35,.42,1.36);
    return;
  }

  if(type==='faro'){
    // Lightkeeper's house and tapered tower with a glazed lantern gallery.
    box(lime,0,.73,-2.52,8.47,6.15,5.24);
    box(ochre,0,3.77,-2.52,8.63,.3,5.42);
    for(const f of both){
      box(clay,0,4.31,-2.52+f*1.35,8.82,.24,3,0,0,f*.36);
      box(ochre,f*3.12,1.89,.13,1.54,2.01,.17);
      box(0x2d666f,f*3.12,1.89,.24,1.2,1.63,.11);
      box(white,f*3.12,1.89,.33,.087,1.65,.07);
    }
    function ring(i,r,y){
      const a=i*PI/8;
      return [r*sin(a),y,1.83+r*cos(a)];
    }
    for(let i=0;i<16;i++){
      for(const [y,r,h,t,c] of [[-1.9,2.24,1.45,2.24,plaster],[1.45,2.1,13.89,1.39,white],
        [13.89,1.44,14.45,2.1,ochre],[14.45,2.15,14.86,2.15,iron],
        [14.86,1.39,15.61,1.39,white],[15.61,1.35,17.54,1.35,i%3?0xffde8a:0xffefc9],
        [17.54,1.62,17.81,1.62,iron],[17.81,1.63,18.96,.03,0x375558]])
        quad(c,ring(i,r,y),ring(i+1,r,y),ring(i+1,t,h),ring(i,t,h));
      quad(iron,ring(i,2.15,14.86),ring(i+1,2.15,14.86),ring(i+1,1.35,14.86),ring(i,1.35,14.86));
      beam(iron,...ring(i,2.1,14.84),...ring(i,2.1,15.88),.056);
      beam(iron,...ring(i,2.1,15.88),...ring(i+1,2.1,15.88),.071);
      if(i%2===0) beam(iron,...ring(i,1.35,15.56),...ring(i,1.35,17.58),.1);
    }
    box(iron,0,19.52,1.83,.09,1.48,.09);
    oval(ochre,0,19.05,1.83,.29,.29,.29);
    for(const h of [3.2,7.39,11.2]){
      const z=3.95-(h-1.45)*.057;
      box(ochre,0,h,z,.88,1.33,.18);
      box(black,0,h,z+.13,.51,1.05,.11);
    }
  }
}


// Local points of interest. Each model has its own ground-height anchor.
function axLocal({box,oval,beam,tri,sign,rnd},type){
 const {sin,cos,PI}=Math;
 const both=[-1,1],ivory=0xfff8e6,white=0xfafaf6,green=0x235f44,iron=0x243a42,
       blue=0x175497,teal=0x138b90,clay=0xb75738,sun=0xf7bc3d,red=0xd5332d;
 const panel=(c,a,b,d,e)=>{tri(c,...a,...b,...d);tri(c,...a,...d,...e)};
 function pot(x,y,z){
  oval(clay,x,y+.36,z,.63,.77,.63);
  oval(0xd47a4d,x,y+.61,z,.71,.19,.71);
  for(let i=0;i<7;i++){
   const a=i*2*PI/7;
   oval(i%2?0x4d7935:0x73994b,x+.18*cos(a),y+.88,z+.18*sin(a),.22,.81,.17,-.56,-a);
   if(i%2)oval(0xd62268,x+.22*cos(a),y+1.24,z+.22*sin(a),.27,.28,.28);
  }
 }
 if(type==='hut'){
  // Stained timber reception bungalow with a covered porch.
  const oak=0x904d2b,wood=0x673823,glass=0x254658;
  box(wood,0,.88,-.74,5.33,4.09,5.72);
  for(let j=0;j<14;j++)
   box([oak,0x9e5b36,0x864320,0x985431][j%4],0,.19+j*.207,-.74,5.38,.196,5.76);
  box(0xb07747,0,.025,.01,5.6,.3,7.5);
  for(let i=0;i<7;i++)box(0xcd925d,0,.17,2.21+i*.227,5.58,.055,.208);
  for(const f of both){
   for(const z of [-3.53,2.09,3.45])box(wood,f*2.58,1.57,z,.189,3.06,.19);
   beam(wood,2.56*f,2.23,3.45,1.82*f,2.97,3.45,.14);
   // Front and rear gables, pine framing, standing seam roof and fascia.
   tri(oak,-2.72,2.87,f*3.54,2.72,2.87,f*3.54,0,4.52,f*3.54);
   box(green,1.454*f,3.65,0,3.38,.145,7.61,-f*.529);
   box(0x1b4836,1.454*f,3.61,3.82,3.37,.215,.126,-f*.529);
   for(let j=0;j<12;j++)box(0x3d7653,1.47*f,3.738,-3.59+j*.65,3.35,.04,.046,-f*.529);
   box(white,1.58*f,1.65,2.171,1.53,1.59,.088);
   box(glass,1.58*f,1.66,2.224,1.36,1.41,.06);
   box(white,1.58*f,1.67,2.28,.063,1.48,.05);
   box(white,1.58*f,1.84,2.28,1.38,.055,.05);
   box(white,1.58*f,.867,2.31,1.67,.097,.32);
   for(const z of [-2.01,.41]){
    box(white,f*2.71,1.69,z,.091,1.58,1.76);
    box(glass,f*2.77,1.69,z,.07,1.41,1.59);
    box(white,f*2.83,1.69,z,.065,1.42,.053);
    box(white,f*2.83,1.78,z,.065,.055,1.59);
   }
   pot(1.95*f,.17,3.24);
  }
  box(0x26533a,0,4.53,0,.18,.12,7.78);
  box(white,0,1.43,2.2,1.27,2.51,.14);
  box(green,0,1.39,2.28,1.09,2.41,.097);
  box(glass,0,1.77,2.35,.84,1.24,.066);
  box(sun,.38,1.22,2.414,.084,.18,.08);
  box(wood,0,2.96,3.54,5.74,.22,.27);
  box(ivory,0,3.33,3.682,3.28,.764,.131);
  sign('EL PINO',0,3.33,3.774,3.18,.66,ivory,green,'front');
  sign('RECEPCION',-2.717,2.72,-.83,3.55,.5,ivory,green);
  return;
 }
 if(type==='watch'){
  // Coastal masonry watchtower. Vary joints, taper and rock colours by course.
  const stone=[0xab8c6c,0xb99b7c,0x92785f,0xccae8c,0xa28468,0xa38b71];
  for(let i=0;i<12;i++){
   const a=PI*i/6;
   oval(stone[i%6],2.42*cos(a),-.19,2.42*sin(a),2.5+rnd(),1.85+rnd(),2.57,.13*sin(i),a);
  }
  const pt=(j,y,r)=>[r*sin(j*PI/8),y,r*cos(j*PI/8)];
  for(let k=0;k<22;k++){
   const y=.44+k*.41,h=y+.41,r=3.19-.047*k,t=r-.047,o=(k%2)*.16,u=.16-o;
   for(let i=0;i<16;i++)
    panel(stone[Math.floor(rnd()*6)],pt(i+o,y,r),pt(i+1+o,y,r),pt(i+1+u,h,t),pt(i+u,h,t));
  }
  for(let j=0;j<16;j++){
   const a=j*PI/8;
   panel(0x927654,pt(j,9.36,2.29),pt(j+1,9.36,2.29),pt(j+1,9.59,2.29),pt(j,9.59,2.29));
   tri(0x93775a,...pt(j,9.59,2.29),...pt(j+1,9.59,2.29),0,9.59,0);
   if(j%2===0)box(0x987354,2*sin(a),9.84,2*cos(a),.89,.57,.54,0,a);
  }
  for(let j=0;j<4;j++){
   const a=j*PI/2;
   for(const [c,r,w] of [[clay,2.48,1.05],[0x28231f,2.54,.69]]){
    box(c,r*sin(a),6.84,r*cos(a),w,1.36,.17,0,a,-.11);
    oval(c,(r-.07)*sin(a),7.49,(r-.07)*cos(a),w,w,.23,0,a);
   }
  }
  return;
 }
 if(type==='boat'){
  // Keel, strakes and gunwale along an asymmetric, upswept bow.
  const hull=[[-3.86,.18,.39],[-3.39,1.08,.18],[-1.9,1.51,.06],[.4,1.64,0],[1.86,1.34,.09],[3.24,.69,.35],[3.93,0,.76]];
  for(const f of both){
   for(let i=0;i<hull.length-1;i++){
    function p(k,y,r){const [x,w,l]=hull[k];return [x*(.84+.16*r),.64+y+l*r,w*f*r]}
    for(const [c,b,r,h,t] of [[0x173455,0,0,.31,.65],[blue,.31,.65,.79,.91],
       [white,.79,.91,1.15,.98],[0x0673b1,1.15,.98,1.27,1],[white,1.27,1,1.41,1]])
     panel(c,p(i,b,r),p(i+1,b,r),p(i+1,h,t),p(i,h,t));
    panel(0xb28762,p(i,1.41,1),p(i+1,1.41,1),[hull[i+1][0],2.05+hull[i+1][2],0],[hull[i][0],2.05+hull[i][2],0]);
    beam(iron,...p(i,1.41,1),...p(i+1,1.41,1),.076);
   }
   for(const x of [-2.81,-2.1,1.45,2.32]){
    const z=f*(x>2?1.22:x<-2.3?1.31:1.52);
    beam(0xd4b793,x,2.14,z,x,1.82,z+.08*f,.037);
    oval(iron,x,1.67,z+.082*f,.44,.47,.16);
    oval(0xe1ded5,x,1.67,z+.15*f,.23,.23,.085);
   }
   box(white,-.44,2.77,.753*f,2.02,1.58,.093);
   box(0x204d64,-.44,2.92,.812*f,1.68,.74,.046);
   box(white,-.44,2.91,.85*f,.083,.76,.045);
   box(blue,-.44,2.37,.85*f,1.96,.16,.044);
   beam(iron,.77,4.84,0,2.81,2.52,.38*f,.035);
  }
  box(white,-.44,2.77,0,2,1.56,1.46);
  box(0x163952,.58,2.89,0,.062,.76,1.28);
  box(blue,-.44,3.58,0,2.34,.17,1.87);
  box(iron,.77,3.61,0,.11,3.46,.11);
  box(iron,.77,4.66,0,1.95,.084,.08);
  oval(sun,.77,5.36,0,.26,.28,.26);
  for(const x of [-2.05,1.91])box(iron,x,.47,0,.29,1.07,.45);
  box(white,0,.045,0,6.68,.77,3.74);
  sign('ALGARROBO',0,.5,1.91,5.5,.86,white,blue,'front');
  return;
 }
 if(type==='mirador'){
  // The street is on -x. Leave two open gaps to walk through to the railing.
  box(ivory,0,-.53,0,5.86,1.13,11.81);
  box(clay,0,.044,0,5.92,.1,11.84);
  for(const f of both){
   box(white,0,.54,f*5.44,5.83,1.11,.56);
   box(clay,0,1.14,f*5.44,5.89,.15,.67);
   for(const x of [-2.48,2.48]){
    box(white,x,.83,f*5.44,.79,1.7,.8);
    box(clay,x,1.7,f*5.44,.91,.14,.86);
    oval(blue,x,2.04,f*5.44,.56,.53,.56);
   }
   for(let j=-3;j<=3;j++){
    box(j%2?teal:blue,j*.56,.65,f*5.744,.381,.381,.07,PI/4);
    box(j%2?sun:white,j*.56,.65,f*5.788,.19,.19,.03,PI/4);
   }
   pot(-1.86,.092,f*4.28);
   pot(1.75,.092,f*4.54);
   box(white,-.45,.31,f*4.69,2.07,.48,.55);
   box(clay,-.45,.59,f*4.69,2.21,.1,.62);
  }
  box(white,2.6,.36,0,.49,.62,10.63);
  box(clay,2.6,.69,0,.57,.12,10.5);
  box(iron,2.6,1.31,0,.083,.081,10.42);
  for(let i=-12;i<=12;i++)box(iron,2.6,.988,i*.4,.058,.66,.055);
  box(white,-2.36,.69,0,.53,1.41,5.53);
  box(clay,-2.36,1.43,0,.67,.133,5.74);
  sign('MIRADOR',-2.68,.87,0,4.96,.87,white,blue);
  for(let j=-6;j<=6;j++)box(j%2?teal:blue,-2.665,.281,j*.38,.11,.18,.18,0,0,PI/4);
  return;
 }
}


// Districts follow the stationing of each loop. The approach, the Mediterranean
// side of the promenade and the return to El Pino are distinct on each coast.
function axWorld(T,api){
 const {route:r,sample}=api,west=r.id==='torrox-competa',sea=west?-1:1;
 const {sin,cos,abs,floor,min,max}=Math;
 const grand=r.id==='torrox-gran-vuelta',hasEast=!west,hasWest=west||grand;
 const flip=s=>grand?r.m-s:s;
 const ew=s=>grand&&s>31120?r.m-s:s;
 const western=s=>west||(grand&&s>31120);
 const inTown=s=>{
  const u=ew(s);
  const areas=western(s)?
   [[2180,5880],[6450,8120],[9360,10000],[10900,13500],[15990,17270],[21700,22780],[28800,31150],[43550,44950]]:
   [[1820,3320],[5920,6360],[7200,9550],[14430,15810],[30310,31730]];
  return areas.some(([a,b])=>u>=a&&u<=b);
 };
 const sites=[...(hasEast?[[12600,'dino'],[17800,'dig'],[24900,'dino']]:[]),
  ...(hasWest?[[18740,'dino'],[23900,'dig'],[33700,'dino'],[39200,'dig']].map(([i,k])=>[flip(i),k]):[])];
 const kiosk=[565,...(hasEast?[3350,7480,14400]:[]),...(hasWest?[4450,9450,28600,31805].map(flip):[]),r.m-625];
 const towns=r.marks.filter(([,name])=>['Torrox Pueblo','Frigiliana','Sayalonga','Algarrobo','Cómpeta'].includes(name)).map(x=>x[0]);
 const shore=s=>{
  const u=ew(s);
  return western(s)?u>1830&&u<12500:u>1830&&u<7660;
 };
 const bluff=s=>shore(s)&&(western(s)?ew(s)>8100&&ew(s)<9220:ew(s)>3390&&ew(s)<5780);
 const village=s=>s<500||s>r.m-380||inTown(s);
 const isStreet=s=>village(s)||shore(s)&&!bluff(s);
 const nearNerja=s=>(hasEast&&abs(s-8300)<36)||(hasWest&&abs(s-flip(12650))<36);
 const style=s=>s<500||s>r.m-380?'camp':shore(s)?'coast':abs(s-(west?44310:31120))<850?'pueblo':'village';
 const highSide=s=>sin(s*.00165+.7)>0?-1:1;
 const ridge=(s,f,d)=>{
   if(d<10)return -.12;
   if(shore(s)&&f===sea)return -min(2.4,.11+(d-11)*.175);
   const a=sin(s*.00165+.7)*-f;
   const pitch=shore(s)?.36:.08+.37*a;
   const rise=max(0,d-13);
   return -.12+rise*(pitch+.105*cos(s*.021+d*.08)+.088*sin(s*.037+d*.14));
 };
 // Own paving avoids overlaps with the generic raised Oslo footway.
 api.zone=s=>({urban:false,city:village(s)?1:0,side:sea,shore:shore(s)});
 function build(group,from,to){
  const {triangle,lot,flush}=axSector(T,api,group);
  const quad=(c,a,b,d,e)=>{triangle(c,a,b,d);triangle(c,a,d,e)};
  const point=(p,d,h)=>[p.x+d*cos(p.yaw),p.y+h,p.z-d*sin(p.yaw)];
  function line(s,u,f,d,e,h,k,c){
   const p=sample(s),q=sample(u);
   quad(c,point(p,f*d,h),point(p,f*e,k),point(q,f*e,k),point(q,f*d,h))
  }
  function feature(s){return s>=from&&s<to}
  function lamp(ctx){
   const {box,beam}=ctx;
   box(0x263d45,0,2.86,0,.108,5.9,.108);
   box(0x2c434e,0,.34,0,.22,.81,.22);
   beam(0x35464d,0,5.53,0,-1.17,5.94,0,.077);
   box(0x293c47,-1.4,5.94,0,.83,.13,.31);
   box(0xffebbd,-1.4,5.858,0,.69,.05,.26);
   box(0x0b7986,.4,3.73,0,.74,1.56,.045);
   box(0xf3b83e,.4,3.07,0,.74,.22,.055);
   box(0xfff5de,.4,4.02,0,.38,.38,.066,.79);
  }
  function villa(s,f,d,lift,rows){
   const {box,rnd}=lot(s,f,d,lift,65);
   const w=6+3*rnd(),h=rows*2.96;
   box(0xfff3df,0,h*.5-3,0,7,h+6,w);
   box(rnd()<.3?0xfff5e2:0xb75635,0,h,0,7.5,.36,w+.48);
   box(0xf2debb,1,h+.6,1,1.13,1.55,1.3);
   for(let k=0;k<rows;k++){
    for(const q of [-1,1]){
     box(0x356070,-3.52,k*2.96+1.43,w*q*.25,.14,1.4,1.13);
     box(0x2a4f55,1.65*q,k*2.96+1.43,w*.5,1.32,1.5,.11);
    }
   }
  }
  // Terrain bands share station samples at each stream boundary. Keep the
  // outer bank below the centreline on tight turns, never over the rider.
  for(let s=from;s<to;s+=5){
   const u=min(to,s+5),p=sample(s),q=sample(u),street=isStreet(s),beach=shore(s);
   const widths=[0,4.4,9,11,14,18,23,27,31,40,55,72];
   for(const f of [-1,1]){
    const water=beach&&sea===f;
    const earth=water&&bluff(s)?[0x887e68,0x817966,0x9b8d7d,0xad9f8b,0x898179,0x857e70,0x79b8b9,0x409fb4,0x248e9c,0x147e9b,0x146d91]:water?[0xbb9a72,0xd2b37f,0xe1bf86,0xf1d59d,0xeac68a,0xefd39b,0x90dcd0,0x48bdbd,0x22a2b3,0x168eaa,0x117ea1]:
     [0xaa9672,0xb9a373,0xb5a065,0x9d994e,0xaaa255,0x8a903f,0x95984c,0x93954c,0x9d9a54,0x82884e,0x898f54];
    function pt(v,a,d){
     const coast=shore(a)&&f===sea;
     const tight=nearNerja(a)||abs(sin(sample(a+10).yaw-sample(a-10).yaw))>.34;
     const radius=d>23&&coast?23+(d-23)*3:d;
     const l=tight?min(13,radius):radius;
     const h=coast&&d>=27?-2.42+.042*sin(a*.67+d):ridge(a,f,l);
     return point(v,l*f,h);
    }
    for(let j=0;j<widths.length-1;j++){
     const d=widths[j],e=widths[j+1];
     quad(earth[j],pt(p,s,d),pt(p,s,e),pt(q,u,e),pt(q,u,d));
    }
    if(water&&s%10===0){
     line(s,s+4.7,f,25,25.32,-2.32,-2.32,0xf2f5d9);
     line(s,s+3,f,32,32.12,-2.33,-2.33,0xade6df);
    }
    if(street){
     line(s,u,f,3.7,3.7,-.22,.079,0xb7b1a4);
     line(s,u,f,3.7,3.95,.079,.079,0xf1e7d6);
     line(s,u,f,3.95,10.9,.075,.049,s%20===0?0xd3bda4:0xd8c6b0);
     line(s,u,f,5.6,5.78,.086,.086,0xb67b59);
     line(s,u,f,3.98,10.9,.088,.068,0xb9a689); // overwritten below by courtyard joints
     line(s+.055,u,f,3.98,5.59,.092,.092,0xd0b695);
     line(s+.055,u,f,5.8,10.9,.092,.09,0xe0ccad);
     if(water){
      line(s,u,f,10.66,10.66,-.45,.29,0xb79474);
      line(s,u,f,10.66,11,.29,.29,0xfaf2df);
      line(s,u,f,11,11,.29,-.45,0xb99873);
     }
    }else if(!nearNerja(s)&&highSide(s)!==f&&!beach&&s>8500&&s<r.m-3450&&s%1000>145){
     line(s,u,f,4.95,4.95,.4,.63,0x899899);line(s,u,f,4.95,5.12,.63,.68,0xced0c6);
     lot(s,f,5.07).box(0x68757b,0,.18,0,.11,.94,.13);
    }
   }
  }
  // A small pedestrian crossing on arrival in each town.
  for(const [s,name] of r.marks){
   if(feature(s)&&s>0){
    const ctx=lot(s,1,5.76,.03);
    ctx.box(0x46545a,0,1.44,0,.1,3,.1);
    ctx.sign(name,0,2.9,0,3.35,.77,0xfffaf1,0x10576a,'front');
    if(!nearNerja(s))for(let i=-4;i<=4;i++)line(s+4,s+6.7,1,i*.74-.21,i*.74+.21,.035-.01*abs(i),.035-.01*abs(i),0xf6f2dd);
   }
  }
  if(feature(28))axLandmark(lot(28,1,0),'camp');
  if(hasWest&&feature(flip(3560)))axLandmark(lot(flip(3560),sea,16,-.93),'faro');
  for(const s of towns)if(feature(s))axLandmark(lot(s,-1,28,ridge(s,-1,28)-.6),'tower');
  // Small wooden cottages, tree shade and a low wall at Torrox Park.
  for(let s=8;s<188;s+=20)if(feature(s)){
   const x=lot(s,-1,9.4,.02);
   axFlora(x,s%40===8?'pine':'palm',1.22);
   x.box(0xe9d5b4,-1.7,.4,0,.33,1.36,20.45);
   x.box(0xad5636,-1.7,1.1,0,.55,.11,20.45);
   axFlora(lot(s+3,-1,6.37,.09),'flowers',1.3);
   if(s<55)axLocal(lot(s,-1,15.4,.04),'hut');
  }
  if(feature(43))axLocal(lot(43,1,9,.07),'hut');
  const poi=[...(hasEast?[[4270,-1,'watch'],[6230,-1,'watch']]:[]),
   ...(hasWest?[[flip(8530),sea,'watch'],[flip(22390),-sea,'mirador'],[flip(31650),-sea,'mirador']]:[])];
  for(const [s,f,k] of poi)if(feature(s))axLocal(lot(s,f,k==='watch'?13:9.1,k==='watch'?-.53:-.13),k);
  for(const [s,name] of [[hasEast?8300:-1,'NERJA'],[hasWest?flip(12650):-1,'ALGARROBO']]){
   if(!feature(s))continue;
   const ctx=lot(s,-1,13.5,-.1);
   ctx.oval(0xe1d1b0,0,-.32,0,16,1.22,16);
   ctx.oval(0x61783d,0,.12,0,15,1.08,15);
   if(name==='ALGARROBO')axLocal(lot(s,-1,13.5,.53),'boat');
   else{
    axFlora(lot(s,-1,13.5,.42),'palm',1.24);
    ctx.sign(name,0,1.8,4,5.7,1.15,0xffffff,0x11677c,'front');
   }
  }
  const signs=[...(hasEast?[[1770,'N-340'],[8890,'FRIGILIANA'],[11350,'MA-5105'],[17240,'EL ACEBUCHAL'],[19560,'TORROX']]:[]),
   ...(hasWest?[[flip(3780),'N-340'],[flip(13010),'A-7206'],[flip(16860),'AV. DE KARAT'],[flip(33360),'A-7207']]:[])];
  for(const [s,label] of signs)if(feature(s)){
   const ctx=lot(s,1,5.55);
   ctx.box(0x495552,0,1.26,0,.1,2.8,.1);
   ctx.sign(label,0,2.66,0,3.05,.67,0xfff7df,label==='N-340'?0xb73f29:0x157357,'front');
  }
  const busy=(s,radius=12)=>poi.some(([a])=>abs(a-s)<radius)||sites.some(([a])=>abs(a-s)<radius)||kiosk.some(a=>abs(a-s)<radius);
  for(const [s,kind] of sites)if(feature(s))axLife(lot(s,1,9.35,-.11),kind);
  for(const s of kiosk)if(feature(s))axLife(lot(s,shore(s)?sea:1,8.35,isStreet(s)?.09:-.12),'kiosk');
  for(let s=from+8;s<to;s+=16){
   const i=floor(s/16),beach=shore(s),town=village(s),street=town||beach;
   if(nearNerja(s))continue;
   for(const f of [-1,1]){
    const j=i+(f>0?7:0),water=beach&&f===sea;
    const slot=lot(s,f,8.7,.09);
    const {rnd}=slot;
    const steep=abs(sin(sample(s+10).yaw-sample(s-10).yaw))>.37;
    const open=busy(s)||s<66||r.m-s<24||steep;
    const hasHouse=town&&!water&&!open&&j%9!==0&&!(s<190&&f<0);
    if(hasHouse){
     slot.style=style(s);slot.width=13.2+rnd()*2.2;
     slot.shop=j%5!==1&&j%7!==0;
     axTown(slot);
    }
    if(street){
     if(water){
      if(i%4===0&&abs(s-flip(3560))>10)axLife(lot(s,f,16.3,-1.1),'parasol');
      if(i%11===0)axLife(lot(s+4,f,13.2,-.51),'surfer');
      if(i%9===1&&!open)axLife(lot(s-3,f,8.1,.09),'cafe');
      if(i%5===0){
       const bench=lot(s+4,f,9.86,.08);
       bench.box(0x896045,0,.51,0,.66,.11,1.96);
       bench.box(0xb17a52,-.29,.88,0,.085,.64,1.95);
       for(const k of [-.73,.73])bench.box(0x1c3438,0,.23,k,.45,.49,.07);
      }
     }
     if(s>55&&r.m-s>15){
      if(j%3===0)lamp(lot(s-5,f,4.21,.07));
      if(j%3===1&&!open&&!water)axLife(lot(s-2,f,4.99,.09),j%4===0?'van':j%4===1?'scooter':'car');
      if(j%4===0&&!open)axLife(lot(s+1,f,6,.1),'couple');
      if(water||j%2===0||!hasHouse){
       const l=water?9.5:4.63;
       const tree=lot(s+5.5,f,l,.1);
       tree.box(0x987853,0,.017,0,1.19,.06,1.34);
       axFlora(tree,beach?'palm':s<500?'pine':j%4===0?'citrus':'cypress',water?1+.16*rnd():.7+.16*rnd());
      }
      if(j%2===1)axFlora(lot(s+5.4,f,6.28,.13),'flowers',.8);
     }
     if(!water&&!hasHouse&&!open&&!(s<190&&f<0)){
      axFlora(lot(s,f,10,.05),beach?'palm':'pine',1.2);
      axFlora(lot(s-3,f,9.5,.05),'flowers',1.4);
     }
    }
    if(water&&bluff(s)){
     const rock=lot(s,f,15,-1.3);
     rock.oval(0x8d847b,0,0,0,8,3.4,12);
     rock.oval(0xb0a28f,-3,.1,6,4,2.6,6);
    }
    if(water||steep)continue;
    const uphill=highSide(s)===f;
    if(!street&&!open){
     const near=5.3+rnd()*2;
     axFlora(lot(s-4,f,near,-.11),j%4===0?'flowers':j%3===1?'agave':'bush',.8+rnd()*.8);
     if(j%3===0&&j%2===0)axFlora(lot(s+1,f,6.9,-.11),'flowers',.72);
     if(j%27===0)axLife(lot(s+3,f,8.72,-.1),'goats');
     else if(uphill||j%3===1){
      axFlora(lot(s+3,f,9.5,-.2),j%7===0?'cypress':j%4===0?'pine':j%3===0?'citrus':'olive',.76+.65*rnd());
     }
     if(uphill&&j%4<2){
      const bank=lot(s,f,12,-.29);
      for(let k=0;k<5;k++)bank.oval(k%2===0?0xb5a078:0x997c5b,1.1,.32,-6.4+k*3.19,3.4,1.9+rnd(),4.8,.23*rnd());
     }
    }
    if(!town&&j%8===0&&!open) villa(s,f,22,ridge(s,f,22),1+j%3);
    if(town&&s>95&&j%3===0&&towns.every(m=>abs(m-s)>18))villa(s,f,27,ridge(s,f,27),2+j%4);
    if(j%3!==0){
     const d=town?22:16;
     axFlora(lot(s-2,f,d,ridge(s-2,f,d)-.3),j%3===1?'pine':'cypress',1.1+rnd()*.6);
    }
    if(!town&&uphill&&!beach){
     for(let k=0;k<3;k++){
      const d=23+8*k;
      const t=lot(s,f,d,ridge(s,f,d)-.45,k);
      t.box(0xbb965e,0,-1.12,0,6,2.3,16.2);
      for(const z of [-4,4]){
       t.box(0x765436,0,.75,z,.31,2.2,.31);
       t.oval(k%2===1?0x627331:0x617d43,0,2.13,z,4.4,3.2,4.56);
       t.oval(0x91a451,.32,2.74,z+.53,3.4,2.4,3.53)
      }
     }
    }
    if(!town&&!beach&&j%6===0){
     // Offset limestone ridges with tree silhouettes behind the terraces.
     const d=50;
     const h=ridge(s,f,d);
     const hill=lot(s,f,d,h-9);
     const n=hill.rnd();
     hill.oval(0x858555,5,0,0,44,28+n*18,95,.03);
     hill.oval(0x858363,9,-3,32,42,38+19*n,72,.12);
     const cypress=lot(s,f,38,ridge(s,f,38)-.8);
     for(let k=-2;k<=2;k++)cypress.oval(0x37563c,k,3,k*4.7,2.2,11+k,2.6);
    }
    if(j%4===0){
     const d=44;
     const c=lot(s,f,d,ridge(s,f,d)-2.7);
     for(let i=0;i<6;i++)c.oval(i%2?0x526839:0x647949,rnd()*9,1+rnd()*3,i*8-19,10,10+rnd()*6,12);
    }
   }
  }
  flush();
 }
 return {build,update(){},dispose(){}}
}

