import { readFileSync } from 'node:fs';
import { runInNewContext } from 'node:vm';
import assert from 'node:assert/strict';
import test from 'node:test';

const load = name => readFileSync(new URL(name, import.meta.url));
const raw = load('../../DRIV-Beta/Content/DrivData/rider.drv');
const [nf,nv,nc,rear,front,shirt] = Array.from({length:6},(_,i)=>raw.readUInt32LE(4+i*4));
const ix = 32+nv*3+8*(nv-shirt), base = ix+4*nc;
const source = load('rider.pack.js')+'\n'+load('rider.js');
const drawing = new Proxy({}, {get:()=>()=>drawing});
const env = {atob, Blob, Response, DecompressionStream, document:{createElement:()=>({getContext:()=>drawing})}};
runInNewContext(source,env);

test('The packed poses reproduce every sampled Windows vertex and triangle', async () => {
  const clip = await env.loadDrivWebClip();
  const map = Array(nv).fill(-1);
  for(let i=0;i<nc;i++){
    const a = raw.readUInt32LE(ix+i*4), b=clip.indices[i];
    if(map[b]!==-1) assert.equal(a,map[b]);
    map[b]=a;
    assert.equal(b<rear,i<16674);
    assert.equal(b<front,i<33348);
  }
  assert.equal(new Set(map).size,nv);
  assert.ok(!map.includes(-1));
  for(let f=0;f<2*clip.frames;f++) {
    for(let i=0;i<nv;i++){
      const v=map[i], sample=base+9*((v<front ? 0 : f*nf/clip.frames)*nv+v);
      const frame=i<clip.moving ? clip.rest : clip.poses[f];
      const first=3*(i<clip.moving ? i : i-clip.moving);
      for(let d=0;d<3;d++){
        assert.equal(frame.pos[first+d],raw.readInt16LE(sample+d*2));
        assert.equal(frame.nor[first+d],raw.readInt8(sample+d+6));
        if(!f) assert.equal(clip.rgb[3*i+d],raw[32+3*v+d]);
      }
    }
  }
});

// Minimal Three geometry harness for offline CI. No browser/GPU required.
class Resource {
  constructor(){this.position={set(){}};this.rotation={};this.children=[];this.attributes={}}
  add(obj){this.children.push(obj)}
  clear(){this.children=[]}
  setUsage(){}
  setIndex(ix){this.index=ix}
  setAttribute(name,attr){this.attributes[name]=attr}
  addGroup(){}
  addUpdateRange(){}
  clearUpdateRanges(){}
  dispose(){this.disposed=true}
}
const three = {
  Group:Resource, CanvasTexture:Resource, MeshStandardMaterial:Resource,
  BufferGeometry:Resource, Vector3:Resource, Sphere:Resource,
  Mesh:class extends Resource { constructor(g){super();this.geometry=g} },
  BufferAttribute:class extends Resource {constructor(a){super();this.array=a}},
  Color:class { setHex(){this.r=.8} setRGB(){} toArray(){} copy(){return this} multiplyScalar(){} }
};
test('Three wheel transforms are independent of cadence and poses blend without a jump', async ()=>{
  for(const bike of [0,1,2]){
    const rider=env.makeDrivRider(three,{bike});
    await rider.ready;
    const [rig]=rider.root.children, [rearWheel,frontWheel,body]=rig.children;
    for(const part of rig.children){
      const geo=part.geometry, xyz=geo.attributes.position.array;
      assert.ok(xyz.every(Number.isFinite));
      assert.ok(geo.index.array.every(i=>i*3<xyz.length));
    }
    const pos=body.geometry.attributes.position.array, normals=body.geometry.attributes.normal.array;
    const sample=(p,t,r=0)=>{
      rider.update(p,.025,10,t,r);
      assert.ok(pos.every(Number.isFinite) && normals.every(Number.isFinite));
      return pos.slice();
    };
    const still=sample(0,0);
    assert.deepEqual(still,sample(0,.07));
    assert.ok(Math.abs(rearWheel.rotation.x+.7/.34)<1e-6);
    assert.equal(rearWheel.rotation.x,frontWheel.rotation.x);
    assert.equal(rig.rotation.z,-.025);
    assert.deepEqual(still,sample(2*Math.PI,.1));
    const left=sample(-.0001,.2),right=sample(.0001,.3);
    assert.ok(left.every((v,j)=>Math.abs(v-right[j])<.0002));
    const up=sample(.7,.4,1),down=sample(.7,.5),half=sample(.7,.6,.5);
    assert.ok(half.every((v,j)=>Math.abs(v-(up[j]+down[j])*.5)<1e-6));
    assert.ok(up.some((v,j)=>Math.abs(v-down[j])>.06));
    rider.dispose();rider.dispose();
    assert.equal(rider.root.children.length,0);
    assert.ok(body.geometry.disposed);
  }
});
