// DRV2 player mesh. Keep a shared read-only pose cache across route changes.
// Positions are original 0.1 mm samples, normals are signed bytes. The axis
// transform (forward, right, up) -> (right, up, -forward) also fixes winding.
let drivWebClip;
function loadDrivWebClip() {
  if (drivWebClip) return drivWebClip;
  return drivWebClip = (async () => {
    const compressed = Uint8Array.from(atob(DRIV_RIDER_PACK), s => s.charCodeAt(0));
    const stream = new Blob([compressed]).stream().pipeThrough(new DecompressionStream('gzip'));
    const raw = await new Response(stream).arrayBuffer();
    const bytes = new Uint8Array(raw);
    const [frames, vertices, corners, rear, front, shirt, split, moving] = new Uint32Array(raw, 0, 8);
    if (frames !== 16 || vertices !== 23563 || corners !== 122874 || rear !== 3170 ||
        front !== 6340 || shirt !== 22804 || split !== 118650 || moving < front || moving > shirt) {
      throw Error('DRIV rider asset does not match decoder');
    }
    const rgb = bytes.slice(32, 32 + vertices*3);
    let cursor = 32 + vertices*3;
    const view = new DataView(raw);
    const uv = new Float32Array(2*(vertices-front));
    for (let i = 2*(shirt-front); i < uv.length; i++, cursor += 2) {
      uv[i] = view.getUint16(cursor, true)/65535;
    }
    const indices = new Uint16Array(corners);
    let id = 0;
    for (let i = 0; i < corners; i++, cursor += 2) {
      id = (id + view.getUint16(cursor, true)) & 65535;
      if (id >= vertices) throw Error('Invalid DRIV rider index');
      indices[i] = id;
    }
    const poses = [];
    for (let f = 0; f < frames*2; f++) {
      const first = f === 0 ? 0 : moving;
      const n = vertices - first;
      const pos = new Int16Array(n*3), nor = new Int8Array(n*3);
      for (let k = 0; k < 6; k++) {
        const coord = k < 3;
        const dest = coord ? pos : nor;
        const prev = f && (coord ? poses[f-1].pos : poses[f-1].nor);
        const old = f === 1 ? moving*3 : 0;
        let delta = 0;
        for (let j = k%3; j < n*3; j += 3, cursor++) {
          delta += bytes[cursor] + (coord ? bytes[cursor+n]*256 : 0);
          dest[j] = delta + (prev ? prev[j+old] : 0);
        }
        if (coord) cursor += n;
      }
      poses.push({pos, nor});
    }
    if (cursor !== raw.byteLength) throw Error('Truncated DRIV rider asset');
    const rest = poses[0];
    poses[0] = {pos:rest.pos.subarray(3*moving), nor:rest.nor.subarray(3*moving)};
    return {frames, vertices, indices, rear, front, shirt, split, moving, uv, rgb, rest, poses};
  })();
}

// The UV seam runs along the chest. Paint pockets and a curved back print
// directly onto the jersey, so they stay attached during every pedal stroke.
function drivWebJersey(T, kit) {
  const s = document.createElement('canvas');
  s.width = 1024; s.height = 768;
  const c = s.getContext('2d');
  const shade = (kit >> 16 & 255)*.23 + (kit >> 8 & 255)*.69 + (kit & 255)*.08;
  const ink = '#102036', cream = '#fcfaf2';
  c.fillStyle = '#' + kit.toString(16).padStart(6, '0');
  c.fillRect(0,0,s.width,s.height);
  c.fillStyle = ink;
  c.fillRect(0,0,1024,40);
  c.fillRect(0,703,1024,65);
  c.fillRect(0,53,1024,5);
  c.fillRect(0,680,1024,10);
  c.fillRect(0,694,1024,5);
  c.fillStyle = cream;
  c.fillRect(0,41,1024,9);
  c.fillRect(0,686,1024,6);
  c.fillRect(0,23,1024,4);
  for (const side of [-1,1]) {
    c.save();
    c.translate(512,0); c.scale(side,1);
    c.beginPath(); c.moveTo(216,86); c.lineTo(330,150);
    c.lineTo(326,704); c.lineTo(178,704); c.lineTo(176,400); c.closePath();
    c.fillStyle=ink; c.fill();
    c.strokeStyle='rgba(255,255,255,.35)'; c.lineWidth=3; c.stroke();
    c.fillStyle=cream;
    c.fillRect(192,420,10,225);
    c.restore();
  }
  c.textAlign='center'; c.textBaseline='middle';
  c.fillStyle=shade<70 ? cream : ink;
  c.font='italic 1000 119px Arial, sans-serif';
  c.save(); c.translate(512,270); c.scale(1,1.24);
  c.fillText('DRIV',0,0,279); c.restore();
  c.fillStyle=shade<70 ? cream : ink;
  for(let j=0;j<3;j++) {
    c.beginPath(); c.moveTo(474+27*j,121); c.lineTo(489+27*j,121);
    c.lineTo(503+27*j,91); c.lineTo(488+27*j,91); c.fill();
  }
  c.fillStyle='rgba(0,0,0,.18)';
  c.fillRect(361,447,302,200);
  const fade=c.createLinearGradient(0,450,0,650);
  fade.addColorStop(0,'rgba(255,255,255,.15)');
  fade.addColorStop(.25,'rgba(0,0,0,.12)');
  fade.addColorStop(1,'rgba(0,0,0,.48)');
  for(let j=0;j<3;j++) {
    c.fillStyle=fade; c.fillRect(364+100*j,452,96,195);
    c.fillStyle=ink; c.fillRect(364+100*j,440,96,14);
    c.fillStyle=cream; c.fillRect(367+100*j,454,90,4);
    c.fillRect(387+100*j,615,50,8);
  }
  const texture = new T.CanvasTexture(s);
  texture.flipY = false;
  texture.colorSpace = T.SRGBColorSpace;
  texture.anisotropy = 4;
  return texture;
}

function makeDrivRider(T, config={}) {
  const root = new T.Group(), rig = new T.Group();
  root.name = 'DRIV cyclist';
  root.add(rig);
  const bike = [1,2].includes(config.bike) ? config.bike : 0;
  const kit = config.brostein ? 0x181818 : (config.kit ?? 0xfa531c) & 0xffffff;
  const tall = Math.max(-.12,Math.min(.12,(Number(config.height)||1.85)-1.85));
  const resources = [];
  let animate = null, alive = true, rotation = 0, lastTime;
  let phase = 0, slope = 0, clock = 0, rise = 0;
  const keep = item => (resources.push(item),item);
  const ready = loadDrivWebClip().then(async clip => {
    const logos = config.brostein && await Promise.all(['__BROSTEIN_LOGO__','__BROSTEIN_B__'].map(async src=>{
      const image = new Image();
      image.src = src;
      await image.decode();
      return image;
    }));
    if (!alive) return;
    const {frames, vertices, indices, rear, front, shirt, split, moving, uv, rgb, rest, poses} = clip;
    const bodyUV = logos ? uv.slice() : uv;
    function artwork(bib) {
      const canvas=document.createElement('canvas');
      canvas.width=1024; canvas.height=768;
      const ctx=canvas.getContext('2d');
      ctx.fillStyle='#fff';ctx.fillRect(0,0,1024,768);
      ctx.fillStyle='#181818';ctx.fillRect(bib?64:0,0,1024,768);
      if(bib) ctx.drawImage(logos[1],370,110,330,530);
      else ctx.drawImage(logos[0],369,145,286,306);
      const map=new T.CanvasTexture(canvas);
      map.flipY=false; map.colorSpace=T.SRGBColorSpace; map.anisotropy=4;
      return map;
    }
    const paint = new Float32Array(vertices*3);
    const work = new T.Color(), jersey = new T.Color(kit);
    const skin = config.skin == null ? null : new T.Color(config.skin);
    const accent = [0x16aabb,0xde8a43,0x6058e8][bike];
    const tube = [0x08354a,0x4b3027,0x1a1839][bike];
    // The DRV2 topology separates frame, rider, jersey and each wheel.
    // DRV2 arm grids: include both cuff bands, stopping before bare skin.
    const sleeves = logos && new Set();
    if (logos) for (const arm of [102054,112992]) {
      for (let k=arm; k<arm+15*18*6; k++) sleeves.add(indices[k]);
    }
    const bicycle = new Uint8Array(vertices);
    for (let k=0;k<55050;k++) bicycle[indices[k]]=1;
    for (let i=0;i<vertices;i++) {
      const j=i*3, r=rgb[j], g=rgb[j+1], b=rgb[j+2];
      const color = (r<<16)|(g<<8)|b;
      work.setHex(color);
      if (bicycle[i]) {
        if (color===0x72dddc) work.setHex(accent);
        if (color===0x57acab || color===0x183349) work.setHex(tube);
      } else if (logos && sleeves.has(i)) {
        work.copy(jersey);
      } else if (logos && i>=19052 && i<19596) {
        work.setHex(0xffffff);
        const u=2*(i-front);
        bodyUV[u]=Math.max(.1,Math.min(.96,.52+(rest.pos[j+1])/1660));
        bodyUV[u+1]=rest.pos[j]<-2600 ? Math.max(.02,Math.min(.98,.5+(11750-rest.pos[j+2])/1160)) : .02;
      } else if (logos && ((i>=19700 && i<20000)||(i>=21250 && i<21500)) && b>r && b<80) {
        work.copy(jersey);
      } else if (i >= shirt) {
        // Keep the baked occlusion but let the texture select the dye.
        const ao = r > g*1.8 ? .3 + .7*work.r : .095;
        work.setRGB(ao,ao,ao);
      } else if (r>120 && r>g*2 && g<120 && b<92) {
        work.copy(jersey).multiplyScalar(r/255);
      } else if (skin && r>140 && g>80 && g<r*.86 && b<g*.92) {
        work.copy(skin).multiplyScalar((r/226)**2);
      }
      work.toArray(paint,j);
    }
    const opaque = keep(new T.MeshStandardMaterial({vertexColors:true, map:logos?keep(artwork(true)):null, roughness:.69, metalness:.035}));
    const jerseyMap = keep(logos?artwork(false):drivWebJersey(T,kit));
    const jerseyMaterial = keep(new T.MeshStandardMaterial({
      vertexColors:true, map:jerseyMap, roughness:.83, metalness:0
    }));
    const components = [];
    const mesh = (start,end,faceStart,faceEnd,materials) => {
      const size=(end-start)*3;
      const positions = new Float32Array(size), normals = new Float32Array(size);
      for (let j=0;j<size;j+=3) {
        const k=3*start+j;
        positions[j]=rest.pos[k+1]*.0001;
        positions[j+1]=rest.pos[k+2]*.0001;
        positions[j+2]=-rest.pos[k]*.0001;
        normals[j]=rest.nor[k+1]/127;
        normals[j+1]=rest.nor[k+2]/127;
        normals[j+2]=-rest.nor[k]/127;
      }
      const geometry=keep(new T.BufferGeometry());
      const local=indices.slice(faceStart,faceEnd);
      for(let j=0;j<local.length;j++) local[j]-=start;
      geometry.setIndex(new T.BufferAttribute(local,1));
      geometry.setAttribute('position',new T.BufferAttribute(positions,3));
      geometry.setAttribute('normal',new T.BufferAttribute(normals,3));
      geometry.setAttribute('color',new T.BufferAttribute(paint.subarray(start*3,end*3),3));
      const part = new T.Mesh(geometry,materials);
      part.castShadow = part.receiveShadow = true;
      rig.add(part);
      components.push(part);
      return part;
    };
    const wheels = [
      mesh(0,rear,0,16674,opaque),
      mesh(rear,front,16674,33348,opaque)
    ];
    wheels.forEach((part,i) => {
      const z = i ? -.514 : .514;
      part.name = i ? 'Front wheel' : 'Rear wheel';
      part.position.set(0,.34,z);
      const p = part.geometry.attributes.position.array;
      // Fit each rim in hub space, preserving the 340 mm rolling radius.
      const depth = bike===1 ? .030 : bike===2 ? (i?.068:.085) : .045;
      for(let j=0;j<p.length;j+=3){
        const y=p[j+1]-.34, x=p[j+2]-z, radius=Math.hypot(x,y);
        const fit=radius>.1 ? 1+(.05-depth)*Math.min(1,Math.max(0,(.315-radius)/.05))/radius : 1;
        p[j+1]=y*fit; p[j+2]=x*fit;
        if(bike===1) p[j]*=1+.5*Math.max(0,Math.min(1,(radius-.315)/.012));
      }
    });
    const body=mesh(front,vertices,33348,indices.length,[opaque,jerseyMaterial]);
    body.name='DRIV road rig';
    const geom=body.geometry;
    geom.setAttribute('uv',new T.BufferAttribute(bodyUV,2));
    geom.addGroup(0,split-33348,0);
    geom.addGroup(split-33348,indices.length-split,1);
    geom.boundingSphere=new T.Sphere(new T.Vector3(0,.9,0),1.25);
    const coords=geom.attributes.position, norms=geom.attributes.normal;
    coords.setUsage(T.DynamicDrawUsage); norms.setUsage(T.DynamicDrawUsage);
    const points=coords.array, directions=norms.array;
    const begin=3*(moving-front), length=3*(vertices-moving);
    const shift=new Float32Array(length/3);
    for(let v=moving;v<vertices;v++){
      const y=rest.pos[v*3+2]*.0001;
      const w=Math.max(0,Math.min(1,(y-.99)/.45));
      shift[v-moving]=bicycle[v] ? 0 : tall*.40*w*w*(3-2*w);
    }
    const pose=(f,stand)=>poses[(f+frames)%frames+stand*frames];
    let previousPhase,previousRise;
    animate = () => {
      for (const wheel of wheels) wheel.rotation.x=-rotation;
      rig.rotation.z = -slope;
      if (phase===previousPhase && rise===previousRise) return;
      previousPhase=phase; previousRise=rise;
      const turn=phase/(2*Math.PI);
      const step=(turn-Math.floor(turn))*frames;
      const f=Math.floor(step), a=step-f, b=a*a, d=b*a;
      // Same periodic cubic weights as the native DRV2 sampler. Blend the
      // normals linearly; the vertex shader handles their normalization.
      const w0=.5*(-a+2*b-d), w1=.5*(2-5*b+3*d);
      const w2=.5*(a+4*b-3*d), w3=.5*(-b+d);
      for(let stand=rise===1?1:0;stand<=(rise>0?1:0);stand++){
        const l=pose(f-1,stand), m=pose(f,stand), n=pose(f+1,stand), h=pose(f+2,stand);
        const q=.0001*(stand?rise:1-rise), u=(stand?rise:1-rise)/127;
        const c0=w0*q,c1=w1*q,c2=w2*q,c3=w3*q, n0=(1-a)*u, n1=a*u;
        const combine=stand && rise<1;
        for(let j=0;j<length;j+=3){
          const k=j+begin;
          const x=c0*l.pos[j]+c1*m.pos[j]+c2*n.pos[j]+c3*h.pos[j];
          const y=c0*l.pos[j+1]+c1*m.pos[j+1]+c2*n.pos[j+1]+c3*h.pos[j+1];
          const z=c0*l.pos[j+2]+c1*m.pos[j+2]+c2*n.pos[j+2]+c3*h.pos[j+2];
          points[k]=(combine?points[k]:0)+y;
          points[k+1]=(combine?points[k+1]:shift[j/3])+z;
          points[k+2]=(combine?points[k+2]:0)-x;
          directions[k]=(combine?directions[k]:0)+n0*m.nor[j+1]+n1*n.nor[j+1];
          directions[k+1]=(combine?directions[k+1]:0)+n0*m.nor[j+2]+n1*n.nor[j+2];
          directions[k+2]=(combine?directions[k+2]:0)-n0*m.nor[j]-n1*n.nor[j];
        }
      }
      for(const attr of [coords,norms]){
        attr.clearUpdateRanges(); attr.addUpdateRange(begin,length); attr.needsUpdate=true;
      }
    };
    animate();
  });
  function update(crank,lean,speed,time,standing=0) {
    if(!alive) return;
    phase=crank||0; slope=lean||0; clock=time||0;
    rise=Math.max(0,Math.min(1,standing||0));
    if (lastTime != null) rotation=(rotation+(speed||0)*Math.max(0,clock-lastTime)/.34)%(Math.PI*2);
    lastTime=clock;
    if (animate) animate();
  }
  function dispose(){
    if(!alive) return;
    alive=false; animate=null;
    for(const r of resources) r.dispose();
    resources.length=0; rig.clear(); root.clear();
  }
  return {root,ready,update,dispose};
}
