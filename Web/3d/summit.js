// Local +X is the verge on the right; +Z points back towards approaching riders.
function makeDrivSummit(T,api,destinations=portalDestinations){
  const base=1.70,R=3.76,top=base+R;
  let at=null,terrace,portals=[],lastFrame;
  const raycaster=new T.Raycaster();
  function build(station,seconds){
    const point=api.sample(station),yaw=-.62;
    terrace=new T.Group();
    terrace.name='DRIV summit';
    terrace.position.set(point.x,point.y,point.z);
    terrace.rotation.y=point.yaw;
    api.scene.add(terrace);
    const width=Math.max(...[0,2,4,6,8].map(d=>api.width(station-d)));
    // Fan the arcade towards the camera, with each plinth slightly closer to
    // the rider. A small setback keeps even the first step off the asphalt.
    let height=.45;
    for(const [i,option] of destinations(station).slice(0,3).entries()){
      const gate=new T.Group(),pitch=3.31*i;
      gate.name=option.title;
      gate.userData.portal=option.id;
      gate.rotation.y=yaw;
      gate.scale.set(.31,.38,.31);
      gate.position.set(width+2.66+pitch*Math.cos(yaw),0,.12-pitch*Math.sin(yaw));
      terrace.add(gate);
      // Sample the footprint rather than the road height on steep slopes.
      for(const x of [-5,0,5])for(const z of [-1,1.7,3]){
        const p=gate.localToWorld(new T.Vector3(x,0,z)),ground=api.field(p.x,p.z);
        if(Number.isFinite(ground))height=Math.max(height,ground-point.y+.25);
      }
      gate.position.y=height;
      height+=.12;
      portals.push(buildPortal(gate,option,seconds));
    }
  }
  function buildPortal(gate,{id,title},seconds){
    const hue=portalHue(id);
    // Separate hard-edged stone, self-lit inlays and soft additive light.
    // All the blocks and bevels are batched, independent of the draw distance.
    const batch=()=>({pos:[],rgba:[],idx:[]});
    const stone=batch(),lit=batch(),glow=batch(),colors=new Map();
    const bronze=0x895329,gold=0xe2a550,highlight=0xffda82,joint=0x34394d,slate=0x52637a;
    const granite=[0xb7c7d8,0x9eafc7,0xc4d1de,0xa7bbcf,0xb3c3d2];
    function face(dest,points,color,opacity,light=1){
      if(!colors.has(color))colors.set(color,new T.Color(color));
      const c=colors.get(color),n=dest.pos.length/3;
      points.forEach((p,i)=>{
        dest.pos.push(...p);
        dest.rgba.push(c.r*light,c.g*light,c.b*light,opacity?.[i]??1);
        if(i>=2)dest.idx.push(n,n+i-1,n+i);
      });
    }
    const flat=(shape,z)=>shape.map(([x,y])=>[x,y,z]);
    const rect=(x,y,w,h)=>[[x-w/2,y-h/2],[x+w/2,y-h/2],[x+w/2,y+h/2],[x-w/2,y+h/2]];
    const diamond=(x,y,w,h)=>[[x,y+h],[x+w,y],[x,y-h],[x-w,y]];
    // Roll the front corners of each block into a ring of chiselled facets.
    function block(shape,back,front,color,bevel=.065){
      const center=shape.reduce(([x,y],[a,b])=>[x+a/shape.length,y+b/shape.length],[0,0]);
      const inner=shape.map(([x,y])=>{
        const t=Math.min(.34,bevel*1.4/Math.hypot(center[0]-x,center[1]-y));
        return [x+(center[0]-x)*t,y+(center[1]-y)*t,front];
      });
      const foot=flat(shape,back),outer=flat(shape,front-bevel);
      face(stone,inner,color);
      face(stone,[...foot].reverse(),color);
      for(let i=0;i<shape.length;i++){
        const j=(i+1)%shape.length;
        face(stone,[foot[i],foot[j],outer[j],outer[i]],color,null,.76);
        face(stone,[outer[i],outer[j],inner[j],inner[i]],color,null,1.08);
      }
    }
    function shine(x,y,z,w,h){
      const corners=flat(rect(x,y,w*2,h*2),z);
      for(let i=0;i<4;i++)face(glow,[[x,y,z],corners[i],corners[(i+1)%4]],0xffffff,[.92,0,0]);
    }
    function jewel(x,y,z,size){
      const cut=(k,d)=>flat(diamond(x,y,.34*k*size,.46*k*size),z+d*size);
      block(diamond(x,y,.46*size,.57*size),z-.10*size,z+.05*size,gold,.055*size);
      face(lit,cut(1.13,.055),0x201e39);
      const rim=cut(1,.07),table=cut(.51,.25);
      // Contrasting crown facets surround the small tilted face of the gem.
      const shades=[.87,.44,.60,1];
      for(let i=0;i<4;i++){
        const j=(i+1)%4;
        face(lit,[rim[i],rim[j],table[i]],0xffffff,null,shades[i]);
        face(lit,[table[i],rim[j],table[j]],0xffffff,null,i===3?3:shades[i]*.45);
      }
      face(lit,table,0xffffff,null,1.65);
      shine(x,y,z+.27*size,.82*size,.86*size);
    }
    function glyph(angle,z,variant){
      const s=Math.sin(angle),c=Math.cos(angle);
      const xy=(u,v)=>[(R+.48+v)*s+u*c,base+(R+.48+v)*c-u*s];
      for(const [d,w,col] of [[.01,.071,0x17213c],[.023,.032,0xffffff]]){
        if(variant){
          face(lit,flat(rect(0,0,2*w,.39+w).map(p=>xy(...p)),z+d),col);
          for(const k of [-1,1])face(lit,flat([xy(0,.02-w),xy(k*(.14+w),.16),
            xy(k*.14,.16+w),xy(0,.02+w)],z+d),col);
        }else{
          const loop=t=>diamond(0,0,.15+t,.21+1.3*t).map(p=>[...xy(...p),z+d]);
          const outer=loop(w),inner=loop(-w);
          for(let i=0;i<4;i++){
            const j=(i+1)%4;
            face(lit,[outer[i],outer[j],inner[j],inner[i]],col);
          }
        }
      }
      shine(...xy(0,0),z+.029,.34,.33);
    }

    // Stone landing with a deep footing, contrasting treads and gold nosing.
    block(rect(0,-8.56,10.55,15.2),-1.75,3.44,slate,.08);
    for(let j=0;j<3;j++){
      const y=-.84+.34*j,z=3.55-j*.82;
      block(rect(0,y,10.57,.34),-1.76,z,granite[1+j],.064);
      block(rect(0,y+.083,10.41,.047),z-.035,z+.025,gold,.009);
    }
    face(glow,[[-R,.03,0],[R,.03,0],[R,.03,1.87],[-R,.03,1.87]],0xffffff,[.82,.82,0,0]);
    for(const side of [-1,1]){
      const x=side*(R+.54);
      function tier(y0,y1,width,depth,color,b=.045){
        block(rect(x,(y0+y1)*.5,width,y1-y0),-depth,depth,color,b);
      }
      tier(-.76,.21,1.08,.71,slate);
      tier(.21,.34,1.04,.66,granite[2]);
      tier(.34,.45,.99,.62,gold,.035);
      tier(.45,1.33,.88,.51,granite[1],.09);
      block(rect(side*(R+.05),.89,.10,.97),-.40,.4,gold,.022);
      face(glow,flat([[side*R,0],[side*R,base],[side*(R-.53),base],[side*(R-.53),0]],.60),
        0xffffff,[.7,.7,0,0]);
      block(rect(x,.89,.58,.78),.50,.565,slate,.04);
      jewel(x,.89,.57,.58);
      tier(1.33,1.44,.96,.59,bronze,.024);
      tier(1.44,1.53,1.08,.65,highlight,.025);
      tier(1.53,base,1.08,.69,granite[2]);
    }
    const arc=(a,d)=>[(R+d)*Math.sin(a),base+(R+d)*Math.cos(a)];
    const wedge=(a,b,r0,r1)=>[arc(a,r0),arc(b,r0),arc(b,r1),arc(a,r1)];
    const half=Math.PI/2,cap=.14,step=(half-cap)/8;
    // Recessed mortar, gold reveal and a coloured line of reflected light.
    for(let i=-48;i<48;i++){
      const a=i*half/48,b=(i+1)*half/48;
      const strip=(dest,d,e,z,k,color,fade)=>face(dest,[
        [...arc(a,d),z],[...arc(b,d),z],[...arc(b,e),k],[...arc(a,e),k]],color,fade);
      strip(stone,.001,.81,.32,.32,joint);
      strip(stone,.012,.012,.54,-.42,bronze);
      strip(stone,.012,.048,.54,.58,highlight);
      strip(stone,.048,.115,.58,.52,gold);
      strip(lit,.001,.001,.49,.36,0xffffff);
      strip(glow,.015,-.53,.6,.6,0xffffff,[.7,.7,0,0]);
    }
    for(const sign of [-1,1])for(let i=0;i<8;i++){
      const angle=sign*(cap+(i+.5)*step);
      const a=angle-step/2+.004,b=angle+step/2-.004;
      const depth=.49+[.01,.06,.02,.05,0][i%5];
      const h=.91+[0,.055,-.025,.025][i%4];
      block(wedge(a,b,.10,h),-.49,depth,granite[(i*3+(sign>0?1:0))%5]);
      if(i===1||i===4||i===6)glyph(angle,depth,i===4);
      if(i===2||i===7){
        // Bronze straps wrap over the rim, with a raised centre rib.
        block(wedge(angle-.036,angle+.036,.08,h+.045),-.51,.60,bronze,.028);
        block(wedge(angle-.023,angle+.023,.09,h+.03),.58,.63,gold,.016);
        for(const d of [.23,h-.13])block(diamond(...arc(angle,d),.061,.061),.63,.658,highlight,.012);
      }
    }
    const key=(a,b,t)=>[[-a,top+.015],[a,top+.015],[b,top+t],[-b,top+t]];
    block(key(.53,.754,1.23),-.64,.65,slate,.085);
    block(key(.47,.67,1.16),.63,.72,granite[2],.055);
    block(rect(0,top+1.24,1.63,.16),-.68,.755,gold,.035);
    jewel(0,top+.60,.73,1);

    function mesh(data,material,name){
      const geo=new T.BufferGeometry();
      geo.setAttribute('position',new T.Float32BufferAttribute(data.pos,3));
      geo.setAttribute('color',new T.Float32BufferAttribute(data.rgba,4));
      geo.setIndex(data.idx);
      if(material.isMeshLambertMaterial)geo.computeVertexNormals();
      const object=new T.Mesh(geo,material);
      object.name=name;
      gate.add(object);
      return object;
    }
    const opts={side:T.DoubleSide,vertexColors:true};
    const walls=mesh(stone,new T.MeshLambertMaterial(opts),'Granite');
    walls.castShadow=walls.receiveShadow=api.quality===2;
    mesh(lit,new T.MeshBasicMaterial({...opts,color:hue}),'Crystal');
    const halo=mesh(glow,new T.MeshBasicMaterial({...opts,color:hue,transparent:true,depthWrite:false,
      forceSinglePass:true,blending:T.AdditiveBlending}),'Light spill');
    halo.renderOrder=2;

    // The texture's spring line is 64% from the top. Map that exactly to
    // 1.70 m for any road width, with a flat surface through the arch centre.
    const surface=new T.PlaneGeometry(2*R,top,1,2);
    const pos=surface.attributes.position,uv=surface.attributes.uv;
    for(let i=0;i<6;i++){
      const row=Math.floor(i/2);
      pos.setY(i,[top,base,0][row]);
      uv.setY(i,[1,.36,0][row]);
    }
    const texture=new T.CanvasTexture(portalSurface(seconds,id));
    texture.colorSpace=T.SRGBColorSpace;
    texture.minFilter=T.LinearFilter;
    texture.generateMipmaps=false;
    const veil=new T.Mesh(surface,new T.MeshBasicMaterial({map:texture,transparent:true,depthWrite:false}));
    veil.name='Portal surface';
    veil.renderOrder=1;
    gate.add(veil);

    const plaque=document.createElement('canvas');
    plaque.width=768;plaque.height=160;
    const g=plaque.getContext('2d'),bg=g.createLinearGradient(0,0,0,160);
    bg.addColorStop(0,'#203c5d');bg.addColorStop(1,'#06152e');
    const label=new T.CanvasTexture(plaque);
    label.colorSpace=T.SRGBColorSpace;
    let marked;
    function highlightPlate(active){
      if(marked===active)return;
      marked=active;
      g.clearRect(0,0,768,160);
      g.beginPath();
      for(const [x,y] of [[5,80],[32,6],[736,6],[763,80],[736,154],[32,154]])g.lineTo(x,y);
      g.closePath();g.fillStyle=active?'#ffd678':bg;g.fill();
      g.strokeStyle=active?'#15162b':'#d39e57';g.lineWidth=9;g.stroke();
      if(active){
        g.beginPath();g.moveTo(58,79);g.lineTo(85,105);g.lineTo(128,53);
        g.lineWidth=16;g.stroke();
      }else{
        g.fillStyle=hue;g.fillRect(190,144,388,9);
        for(const x of [53,715]){
          g.beginPath();g.moveTo(x,57);g.lineTo(x+14,80);g.lineTo(x,103);g.lineTo(x-14,80);
          g.closePath();g.fill();
        }
      }
      g.font='bold 93px "Segoe UI",Arial,sans-serif';
      g.textAlign='center';g.textBaseline='middle';g.fillStyle=active?'#15162b':'white';
      g.fillText(title,active?427:384,80,active?555:605);
      label.needsUpdate=true;
    }
    const plate=new T.Mesh(new T.PlaneGeometry(10.5,1.86),new T.MeshBasicMaterial({map:label,alphaTest:.33}));
    plate.name='Destination';
    plate.position.set(0,top+2.48,.3);
    gate.add(plate);
    return {id,halo,veil,texture,highlightPlate};
  }
  function dispose(){
    if(!terrace)return;
    terrace.removeFromParent();
    terrace.traverse(mesh=>{
      if(!mesh.isMesh)return;
      mesh.geometry.dispose();
      mesh.material.map?.dispose();
      mesh.material.dispose();
    });
    terrace=at=lastFrame=null;
    portals=[];
  }
  function update(seconds,s,stations,selectedKey='default'){
    const next=stations.find(m=>m>=s-16&&m<=s+320)??null;
    if(next!==at){
      dispose();
      at=next;
      if(next!==null)build(next,seconds);
    }
    if(!terrace)return;
    const frame=stillPortal?0:Math.floor(seconds*(at-s>65?6:24));
    for(const [i,{id,halo,veil,texture,highlightPlate}] of portals.entries()){
      const active=id===selectedKey;
      halo.material.opacity=(active?.88:.50)+(stillPortal?0:.08*Math.sin(seconds*2.4+i));
      veil.material.opacity=active?.98:.85;
      highlightPlate(active);
      if(lastFrame!==frame){
        texture.image=portalSurface(seconds,id);
        texture.needsUpdate=true;
      }
    }
    lastFrame=frame;
  }
  function hit(ndcX,ndcY){
    if(!terrace)return false;
    terrace.updateMatrixWorld(true);
    raycaster.setFromCamera({x:ndcX,y:ndcY},api.camera);
    const hits=raycaster.intersectObjects(terrace.children,true);
    for(const {object,point} of hits){
      // Ignore the light spill and the part of the footing under the ground.
      const gate=object.parent;
      if(object.name!=='Light spill'&&gate.worldToLocal(point).y>=0)return gate.userData.portal;
    }
    return false;
  }
  return {update,hit,dispose};
}
