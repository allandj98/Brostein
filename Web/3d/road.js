// Metric strip mesh. Road markings run continuously across sector seams.
function makeDrivRoad(T,api){
 const {sample,route,width,ring}=api;
 const stock=[];
 function material(v){v.userData.shared=true;stock.push(v);return v}
 // Repeat the original aggregate twice. Match the stock tile at each end
 // so the transition at a multiple of 14 metres has no transverse seam.
 function schoolAsphalt(){
   const base=mat[0],tile=document.createElement('canvas');
   tile.width=512;tile.height=1024;
   const ctx=tile.getContext('2d');
   for(const y of [0,512])ctx.drawImage(base.map.image,0,y);
   const pixels=ctx.getImageData(0,0,512,1024),d=pixels.data;
   let seed=2278;
   const rng=()=>((seed=Math.imul(seed,1664525)+1013904223|0)>>>0)/4294967296;
   for(let y=0;y<1024;y++){
     const fade=min(1,y/64,(1023-y)/64);
     const drift=4*sin(y*.009)+2*sin(y*.041);
     for(let x=0;x<512;x++){
       const i=4*(y*512+x),edge=min(x,511-x);
       const path=abs((x%256)-128-drift)-54;
       const worn=Math.exp(-path*path/850);
       const patch=sin(x*.062+sin(y*.031))+cos(y*.052+x*.023)+sin(x*.19-y*.11);
       const grit=(rng()+rng()-1)*31+(rng()<.053?49:0);
       const dust=Math.exp(-edge/22);
       const change=fade*(6+23*worn+2.6*patch+grit+14*dust);
       d[i]+=change+fade*(5+9*dust);
       d[i+1]+=change+fade*3;
       d[i+2]+=change-fade*4*dust;
     }
   }
   ctx.putImageData(pixels,0,0);
   const asphalt=material(base.clone());
   asphalt.name="Kongshavn asphalt";
   asphalt.map=material(new T.CanvasTexture(tile));
   const {colorSpace,anisotropy,wrapS,wrapT}=base.map;
   Object.assign(asphalt.map,{colorSpace,anisotropy,wrapS,wrapT});
   return asphalt;
 }
 function surface(gravel,slabs=false){
   const tile=document.createElement('canvas');tile.width=tile.height=512;
   const ctx=tile.getContext('2d'),buff=ctx.createImageData(512,512),d=buff.data;
   let seed=517;
   const rng=()=>((seed=Math.imul(seed,1664525)+1013904223|0)>>>0)/4294967296;
   // Four polished wheel paths, a cold joint, scattered aggregate and grit.
   const wear=new Float32Array(512);
   for(let i=0;i<512;i++){
     const edge=min(i,511-i),dist=abs((i%256)-128)-54;
     wear[i]=-13*Math.exp(-dist*dist/570)-31*Math.exp(-edge/10)-(abs(i-256)<1.3?13:0);
   }
   for(let j=0;j<512;j++)for(let i=0;i<512;i++){
     const p=4*(i+512*j);
     const streak=sin(i*.012271846*4)*2+cos(i*.012271846*10)*1.8+sin(i*.012271846*17);
     let value=128+(rng()+rng()+rng()-1.5)*(gravel?43:28)+streak+cos(.012271846*j*3)*1.8;
     if(slabs){
       const row=j>>6,col=(i+64*(row%2))%128,b=min(col,127-col,j%64,63-j%64);
       value=194+sin(row*17+floor((i+64*(row%2))/128)*29)*6+24*(rng()-.5)-(b<1?69:b<3?14:0);
     }else if(route.track)value=147+(rng()-.5)*12+sin(i*.012271846*57)*6-(i%16===0?38:0);
     else if(!gravel)value+=wear[i]+(rng()<.083?(rng()-.42)*93:0)+sin(i*.11+sin(j*.012271846)*.62)*2;
     d[p]=value;d[p+1]=value;d[p+2]=value;d[p+3]=255;
   }
   ctx.putImageData(buff,0,0);
   if(!route.track&&!slabs){
     ctx.fillStyle=gravel?'#fff9e985':'#d5e1ec6e';
     for(let i=0;i<(gravel?5100:3200);i++)ctx.fillRect(rng()*512,rng()*512,rng()*(gravel?2.7:1.3),.8);
     if(!gravel)for(let j=0;j<4;j++){
       ctx.lineWidth=.38;ctx.strokeStyle='#101b2736';ctx.beginPath();
       let x=60+380*rng(),y=120+220*rng();ctx.moveTo(x,y);
       for(let i=0;i<16;i++)ctx.lineTo(x+=rng()*5-2,y+=rng()*8);ctx.stroke()
     }
   }
   const map=material(new T.CanvasTexture(tile));map.colorSpace=T.SRGBColorSpace;
   map.anisotropy=4;map.wrapS=map.wrapT=T.RepeatWrapping;
   if(slabs)return material(new T.MeshLambertMaterial({map,vertexColors:true,side:T.DoubleSide}));
   const wet=!route.track&&!gravel&&options.weather===1&&options.season!==2;
   return material(new T.MeshStandardMaterial({map,color:route.track?0xffcf8c:gravel?0xffdb9f:wet?0x737d87:0x9b9da2,roughness:gravel?.99:wet?.37:.82}))
 }
 const mat=[surface(false),surface(true),material(new T.MeshLambertMaterial({vertexColors:true,side:T.DoubleSide})),material(new T.MeshBasicMaterial({vertexColors:true,side:T.DoubleSide})),null];
 const schoolSlot=mat.length;
 if(api.id==='kongsveien'&&options.season!==2)mat.push(schoolAsphalt());
 // At Homlong and Grande the out-and-back follows one surveyed road. The
 // renderer can hold up to five 160 m sectors on both sides of a turnaround.
 // Build those approaches once, including the short split around the island.
 const turns=route.alpine?.turns||[],quay=turns.length?sample(0):null;
 const loops=turns.map(t=>({lo:t-448,hi:t+450,mid:t+1}));
 const joins=new Map();
 for(const {lo,hi} of loops){
   const a=sample(lo),b=sample(hi);
   const p={x:(a.x+b.x)*.5,y:(a.y+b.y)*.5,z:(a.z+b.z)*.5,yaw:a.yaw};
   joins.set(lo,p);joins.set(hi,{...p,yaw:p.yaw+Math.PI});
 }
 const atQuay=p=>quay&&Math.hypot(p.x-quay.x,p.z-quay.z)<16;
 const insideLoop=s=>loops.some(t=>s>=t.lo&&s<t.hi);
 const returning=s=>loops.some((t,i)=>s>t.hi&&s<(i===0?2*t.mid:route.alpine.warmup));
 // The next traverse can be less than 100 m away across a ravine, despite
 // being kilometres away along the road. Retain a low-cost road and rock
 // shoulder in those gaps, beneath the detailed foreground surface.
 const distant=[];
 if(route.alpine){
   const asphalt=material(new T.MeshLambertMaterial({vertexColors:true,side:T.DoubleSide}));
   const tones=[0x807e71,0x656971,0x656971,0x807e71].map(n=>new T.Color(n));
   for(let a=0;a<route.m;a+=512){
     const b=min(a+512,route.m),xyz=[],colors=[],faces=[];
     for(let s=a;;s=min(b,s+4)){
       const p=sample(s),w=width(s),base=xyz.length/3;
       // Both traversals meet at the quay at slightly different grades.
       // Keep the second, lower-detail ribbon out of the live junction.
       const draw=!quay||!insideLoop(s-2)&&!returning(s-2)&&!atQuay(p);
       for(const [j,l] of [-w-.66,-w,w,w+.66].entries()){
         const h=j===0||j===3?-1.1:-.28,cc=tones[j];
         xyz.push(p.x+cos(p.yaw)*l,p.y+h,p.z-sin(p.yaw)*l);
         colors.push(cc.r,cc.g,cc.b);
         const k=base+j;
         if(draw&&base&&j)faces.push(k-5,k-4,k,k-5,k,k-1);
       }
       if(s===b)break;
     }
     if(!faces.length)continue;
     const geom=new T.BufferGeometry();
     geom.setAttribute('position',new T.Float32BufferAttribute(xyz,3));
     geom.setAttribute('color',new T.Float32BufferAttribute(colors,3));
     geom.setIndex(faces);geom.computeVertexNormals();geom.computeBoundingSphere();
     const mesh=new T.Mesh(geom,asphalt);
     mesh.name='Mountain road '+a;mesh.visible=false;
     distant.push(mesh);api.scene.add(mesh)
   }
 }
 function update(){
   for(const mesh of distant){
     const sphere=mesh.geometry.boundingSphere;
     mesh.visible=api.camera.position.distanceTo(sphere.center)<api.scene.fog.far+sphere.radius;
   }
 }
 function build(group,from,to,loop=null){
   const batches=mat.map(()=>({p:[],uv:[],colors:[],idx:[]}));
   // Continue the mesh behind the preview and drone cameras. Keep the
   // extrapolated approach clear of the terrain without extending the ride.
   const rows=new Map();
   function position(s,l,h){
     let p=rows.get(s);
     if(!p){
       p=joins.get(s)||sample(s,0);
       if(!route.loop&&(s<0||s>route.m)){
         const edge=sample(clamp(s,0,route.m)),ground=api.field(p.x,p.z);
         p.y=max(edge.y+clamp(p.y-edge.y,-.065,.16),Number.isFinite(ground)?ground+.15:-Infinity)
       }
       rows.set(s,p);
     }
     const y=p.y+h+(route.track?max(0,-l+2.5)*(.10+.35*Math.pow(sin(s*Math.PI/125),2)):-.014*min(abs(l),5.4));
     return [p.x+cos(p.yaw)*l,y,p.z-sin(p.yaw)*l]
   }
   const colors=new Map();
   function quad(k,color,a,b,c,d,u=1,v=1,v0=0,u0=0){
     const m=batches[k],i=m.p.length/3;
     m.p.push(...a,...b,...c,...d);m.idx.push(i,i+1,i+2,i,i+2,i+3);
     if(k<2||k===4||k===schoolSlot)m.uv.push(u0,v0,u,v0,u,v,u0,v);
     if(k>=2&&k!==schoolSlot){
       if(!colors.has(color))colors.set(color,new T.Color(color));
       const C=colors.get(color);
       for(let j=0;j<4;j++)m.colors.push(C.r,C.g,C.b);
     }
   }
   function strip(k,c,s,end,l1,l2,h=0,h2=h,b1=l1,b2=l2,u0=0,u=1){
     const tile=k===4?2.6:k===schoolSlot?14:7;
     quad(k,c,position(s,l1,h),position(s,l2,h2),position(end,b2,h2),position(end,b1,h),u,end/tile,s/tile,u0);
   }
   function box(s,l,h,w,d,t,c,lit=false){
     const a=s-d/2,b=s+d/2,x=l-w/2,y=l+w/2,k=lit?3:2;
     strip(k,c,a,b,x,y,h+t);strip(k,c,a,b,x,x,h,h+t);strip(k,c,a,b,y,y,h,h+t);
     for(const j of [a,b])quad(k,c,position(j,x,h),position(j,y,h),position(j,y,h+t),position(j,x,h+t));
   }
   function lamp(s,l,side){
     box(s,l,-.8,.105,.105,7.32,0x46515c);
     box(s,l,0,.18,.18,.43,0x6e7374);
     box(s,l-side*.84,6.46,1.75,.08,.09,0x505b61);
     box(s,l-side*1.71,6.37,.82,.26,.17,0x4b575e);
     box(s,l-side*1.71,6.36,.66,.25,.04,0xfff7d4,true)
   }
   const alpine=route.alpine;
   // Pick the exposed edge in short coherent sections. Never place a parapet
   // across another switchback or over the custom Stigfossen bridge.
   const exposure=new Map();
   function edge(s){
     const block=floor(s/32),mid=min(route.m,block*32+16);
     if(exposure.has(block))return exposure.get(block);
     const delta=sample(mid,13).y-sample(mid,-13).y;
     const side=abs(delta)<1.6?0:delta<0?1:-1;
     exposure.set(block,side);return side;
   }
   function mountainEdge(s,end,sign,w,w2){
     const {sites,warmup}=alpine;
     if(s<warmup||s>route.m-95||abs(s-sites.stigfossen)<70||abs(s-sites.toll)<40||api.zone(s).urban)return;
     if(sign!==edge(s))return;
     const l=sign*(w+.16),b=sign*(w2+.16);
     if(api.id==='trollstigen'||s>=sites.toll){
       // Weathered granite blocks. The small seams also break up a long wall.
       const tint=[0x918e84,0xa19d94,0x888881,0x999891,0x89877f][floor(s/2)%5];
       const last=min(end,s+1.96);
       strip(2,tint,s,last,l,l,-.42,.55,b,b);
       strip(2,0xb5b3a9,s,last,l,l+sign*.34,.55,.55,b,b+sign*.34);
       strip(2,0x716e65,s,last,l+sign*.34,l+sign*.34,-.6,.55,b+sign*.34,b+sign*.34);
       if(s%20===0)box(s+.3,l+sign*.13,.53,.125,.1,.18,0xf4efe0);
     }else{
       strip(2,0x8b9496,s,end,l,l,.42,.66,b,b);
       strip(2,0xd4d5ce,s,end,l,l+sign*.12,.66,.68,b,b+sign*.12);
       if(s%4===0)box(s,l+sign*.08,-.54,.1,.11,1.21,0x677179);
     }
   }
   // The paired stations are sampled independently at 2 m. Weld their
   // inside edges to one common seam rather than stacking two road decks.
   function seam(s,w){
     const delta=abs(s-loop.mid);
     if(delta<55)return position(s,-w,0);
     const a=position(s,0,0),b=position(2*loop.mid-s,0,0);
     return a.map((v,i)=>(v+b[i])*.5);
   }
   if(!route.loop){if(from===0)from=-14;if(to===route.m)to+=32}
   for(let s=from;s<to;s+=2){
     if(!loop&&quay&&insideLoop(s))continue;
     const at=clamp(s,0,route.m),end=min(to,s+2),rr=ring(at),tunnel=rr&&ringTunnel(rr.s),dual=rr&&rr.blend>.5;
     const urban=api.zone(at).urban,gravel=api.gravel(at),w=width(at),w2=width(clamp(end,0,route.m));
     const school=mat[schoolSlot]&&s>=2184&&s<2380;
     const crown=route.track?2.5:0,mid=.5+crown/(2*w),k=gravel?1:school?schoolSlot:0;
     const arc=loop?abs(s+1-loop.mid):0;
     if(arc>=54){
       const a=seam(s,w),b=seam(end,w2);
       quad(k,0,a,position(s,w,0),position(end,w2,0),b,1,end/7,s/7,clamp((arc-54)/52,0,.5));
     }else{
       strip(k,0,s,end,-w,crown,0,0,-w2,crown,0,mid);
       strip(k,0,s,end,crown,w,0,0,crown,w2,mid,1);
     }
     if(quay&&s<alpine.warmup+40&&atQuay(sample(at))){
       for(const sign of [-1,1])strip(2,0x777676,s,end,sign*w,sign*w,0,-.55,sign*w2,sign*w2);
       continue;
     }
     if(route.track){
       for(const [l,c]of [[-3.9,0x294767],[-2,0xdb473d],[2.15,0x232527],[3.15,0x7ba4cc]])
         strip(2,c,s,end,l,l+.1,.018);
       strip(2,0x84b3dd,s,end,3.26,w,.014);
       strip(2,0xcee4ed,s,end,-w,-w,-.15,1.1);
       strip(2,0x31536b,s,end,-w,-w,1.1,1.2);
       strip(2,0x546a76,s,end,w,w,0,.49);
       if(s===0){strip(2,0xffffff,s,s+.16,-w,crown,.035);strip(2,0xffffff,s,s+.16,crown,w,.035)}
       if(s%16===0)lamp(s,-5,-1);
       continue;
     }
     if(!gravel&&(!loop||arc>=82&&s<loop.mid)){
       if(dual){if(s%8<4)strip(2,0xf9f9f4,s,end,-.075,.075,.019)}
       else if((!alpine||s<alpine.warmup&&w>=3.3)&&(s%6===0||route.race&&s%12<4))strip(2,route.spain?0xfffbee:0xffc33d,s,min(s+1.85,end),-.067,.067,.019);
     }
     for(const sign of [-1,1]){
       if(sign<0&&arc>=46)continue;
       const a=sign*w,b=sign*w2;
       if(alpine)mountainEdge(s,end,sign,w,w2);
       if(!gravel)strip(2,0xeaece6,s,end,a-sign*.34,a-sign*.226,.02,.02,b-sign*.34,b-sign*.226);
       if(tunnel)continue;
       const winter=options.season===2;
       if(urban&&!dual&&!gravel){
         if(!mat[4])mat[4]=surface(false,true);
         strip(2,0x44484b,s,end,a-sign*.17,a,.006,.006,b-sign*.17,b);
         strip(2,0x777676,s,end,a,a,0,.108,b,b);
         strip(2,0xd0cdc5,s,end,a,a+sign*.035,.108,.14,b,b+sign*.035);
         strip(2,s%6===0?0xbdbeb8:0xb3b5b3,s,end,a+sign*.035,a+sign*.22,.14,.14,b+sign*.035,b+sign*.22);
         strip(4,winter?0xf1f8ff:0xc4c4bf,s,end,a+sign*.22,a+sign*1.93,.14,.11,b+sign*.22,b+sign*1.93);
         if(quay){
           // Retain the sloping quayside all the way down to local ground,
           // including the visible transverse faces at the junction.
           const outer=(at,edge)=>{
             const p=position(at,edge+sign*1.93,.11);
             const floor=min(p[1]-.82,api.field(p[0],p[2])-.42);
             return [p,[p[0],floor,p[2]]]
           };
           const [pa,da]=outer(s,a),[pb,db]=outer(end,b);
           quad(2,0x70777a,pa,da,db,pb);
           function cap(at,edge,top,base){
             const lip=position(at,edge,.11),foot=position(at,edge,-.62);
             foot[1]=min(foot[1],api.field(foot[0],foot[2])-.32);
             quad(2,0x777776,lip,top,base,foot);
           }
           const boundary=at=>atQuay(sample(at))||!api.zone(at).urban;
           if(boundary(s-2))cap(s,a,pa,da);
           if(boundary(end))cap(end,b,pb,db);
           strip(2,0x6f7070,s,end,a,a,0,-.61,b,b);
         }else strip(2,0x70777a,s,end,a+sign*1.93,a+sign*1.93,.11,-.78,b+sign*1.93,b+sign*1.93);
         if(s%32===12&&w===w2){
           strip(2,0x262d33,s,s+.5,a-sign*.19,a,.015);
           for(let j=0;j<7;j++)strip(2,0x697074,s+.02+j*.07,s+.043+j*.07,a-sign*.18,a-sign*.01,.02)
         }
       }else if(api.id==='kongsveien'&&!winter&&!gravel&&s>=2180&&s<2370){
         // Shared endpoints across chunks. Taper into the regular shoulder at both ends.
         const rim=x=>{
           const blend=clamp(min(x-2180,2370-x)/12,0,1);
           return sign*(.425+.062*sin(x*.81)+.063*cos(x*.55)+
             blend*(.17+.105*sin(x*.47+sign)+.08*cos(x*1.23-sign)));
         };
         const u=a+rim(s),v=b+rim(end),lo=a+sign*.12,hi=b+sign*.12;
         strip(2,0x575958,s,end,a,lo,0,-.018,b,hi);
         // Reuse the gravel texture, winding both shoulders towards the sky.
         if(sign>0)strip(1,0,s,end,lo,u,-.018,-.044,hi,v,0,.23);
         else strip(1,0,s,end,u,lo,-.044,-.018,v,hi,0,.23);
         strip(2,options.season===1?0x928153:0x6b743e,s,end,u,a+sign*1.1,-.044,-.33,v,b+sign*1.1);
       }else{
         const rim=x=>sign*(.425+.062*sin(x*.81)+.063*cos(x*.55)),u=a+rim(s),v=b+rim(end);
         strip(2,gravel?0x928366:0x575958,s,end,a,a+sign*.12,0,-.018,b,b+sign*.12);
         strip(2,winter?0xbeccd5:gravel?0xac986f:0x888175,s,end,a+sign*.12,u,-.018,winter?.09:-.044,b+sign*.12,v);
         strip(2,winter?0xe0ebf4:dual?0x686764:options.season===1?0x928153:0x6b743e,s,end,u,a+sign*1.1,winter?.09:-.044,-.33,v,b+sign*1.1);
       }
       if(sign===1&&api.portalVerge?.(s,a,.8))continue;
       if(s%44===0&&(urban||dual)&&sign===1)lamp(s,a+.86,sign);
       if(!urban&&!dual&&!gravel&&s%56===0){
         box(s,a+sign*.68,-.35,.11,.08,1.17,0xeff3ee);
         box(s,a+sign*.68,.56,.12,.09,.18,0x213241);
         box(s,a+sign*.68,.61,.073,.105,.069,0xf5df99,true)
       }
     }
     if(dual&&!tunnel){
       strip(0,0,s,end,-14,-5,-.03);
       for(const l of [-13.6,-5.6,-9.7])if(l!==-9.7||s%8<4)strip(2,0xe5ebef,s,end,l,l+.12,.003);
       strip(2,0x9ba5ac,s,end,-4.23,-4.23,.43,.73);
       strip(2,0xbfccd2,s,end,-4.52,-4.23,.73);
       if(s%4===0)box(s,-4.31,-.4,.11,.11,1.03,0x555d63)
     }
     if(tunnel){
       const tone=s%14<4?0x47515d:0x393e49;
       for(const sign of [-1,1]){
         strip(2,0x787e83,s,end,sign*4.6,sign*4.6,-.3,1.23);
         strip(2,tone,s,end,sign*4.6,sign*4.6,1.23,3.7);
         strip(2,tone,s,end,sign*4.6,sign*3,3.7,5.6);
         if(s%10===0)box(s,2.5*sign,5.32,.21,1.6,.14,0xffddb9,true)
       }
       strip(2,0x252f3c,s,end,-3,3,5.6)
     }
   }
   batches.forEach(({p,uv,colors,idx},k)=>{
     if(!p.length)return;
     const g=new T.BufferGeometry();
     g.setAttribute('position',new T.Float32BufferAttribute(p,3));
     if(colors.length)g.setAttribute('color',new T.Float32BufferAttribute(colors,3));
     if(uv.length)g.setAttribute('uv',new T.Float32BufferAttribute(uv,2));
     g.setIndex(idx);g.computeVertexNormals();g.computeBoundingSphere();
     const m=new T.Mesh(g,mat[k]);m.receiveShadow=true;group.add(m);
   })
 }
 for(const loop of loops){
   const group=new T.Group();
   build(group,loop.lo,loop.hi,loop);
   for(const mesh of [...group.children]){
     mesh.name='Fjord turnaround '+loop.mid;
     distant.push(mesh);api.scene.add(mesh);
   }
 }
 return {build,update,dispose(){
   for(const mesh of distant){mesh.removeFromParent();mesh.geometry.dispose()}
   distant.length=0;stock.forEach(r=>r.dispose())
 }}
}
