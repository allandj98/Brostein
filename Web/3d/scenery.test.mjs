// Optional developer check. Install @napi-rs/canvas locally or expose the
// package via NODE_PATH. Run node --test Web/3d/scenery.test.mjs from the repo.
// Tests real scene generation, object transforms and material setup in Node.
// Hardware rendering and browser frame rate still need separate checks.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {createRequire} from 'node:module';
import {test} from 'node:test';
import * as T from './vendor/three.module.min.js';

const require=createRequire(import.meta.url);
let canvas;
try { canvas=require('@napi-rs/canvas') } catch(error) {
  if(error.code!=='MODULE_NOT_FOUND')throw error;
}
const read=path=>readFileSync(new URL(path,import.meta.url));
const text=path=>read(path).toString('utf8');

function simulation(){
  const terrain=read('../../DRIV-Beta/Content/DrivData/oslo-horizon.bin');
  assert.equal(terrain.subarray(0,4).toString(),'OSL1');
  const nx=terrain.readUInt32LE(4),nz=terrain.readUInt32LE(8);
  assert.deepEqual([nx,nz],[696,546]);
  const grid=terrain.subarray(16,16+2*nx*nz).toString('base64');
  const embedded=text('../DRIV-Nett.html').match(/<script\b[^>]*>([\s\S]*?)<\/script>/i)[1];
  const files=['course','nature','places','rider.pack','rider','road','traffic','summit'];
  const source=files.map(name=>text(name+'.js')).join('\n').replace('__ELEVATION__',grid);
  const noop=()=>{};
  const node=()=>({style:{},querySelector:()=>({focus:noop}),replaceChildren:noop});
  const el=new Map([['world',canvas.createCanvas(1366,768)]]);
  const document={
    createElement:tag=>tag==='canvas'?canvas.createCanvas(1,1):node(),
    getElementById(id){if(!el.has(id))el.set(id,node());return el.get(id)},
    addEventListener:noop, documentElement:{},body:{classList:{toggle:noop}}
  };
  const env={document,window:{addEventListener:noop},innerWidth:1366,innerHeight:768,devicePixelRatio:1,
    location:{search:''},addEventListener:noop,requestAnimationFrame:noop,
    localStorage:{getItem:()=>null,setItem:noop},T};
  env.parent=env.window;
  const expose='return {routes, makeDrivRoad,makeDrivPlaces,makeDrivNature,makeDrivRider,makeDrivTraffic,makeDrivSummit,'+
    'select(i,leg,scene,cam,sun,quality){idx=i;trip={m:0,sec:0};options.season=i%4;options.weather=(i+1)%4;'+
    'return driv3Course(T,scene,cam,leg.id,leg,quality,sun,{gravel:false})}}';
  return Function(...Object.keys(env),embedded+'\n'+source+'\n'+expose)(...Object.values(env));
}

function validate(scene,label){
  scene.updateMatrixWorld(true);
  const seen=new Set();
  let triangles=0;
  scene.traverse(mesh=>{
    assert.ok(mesh.matrixWorld.elements.every(Number.isFinite),label+' transform '+mesh.name);
    if(!mesh.isMesh)return;
    const geo=mesh.geometry;
    const n=geo.attributes.position.count;
    for(const mat of [mesh.material].flat()){
      assert.ok(mat?.isMaterial,label+' material');
      if(mat.map?.isCanvasTexture)assert.ok(mat.map.image.width&&mat.map.image.height,label+' canvas');
    }
    assert.ok(n>0,label+' empty geometry');
    if(!seen.has(geo)){
      seen.add(geo);
      for(const [key,attribute] of Object.entries(geo.attributes)){
        assert.equal(attribute.count,n,label+' '+key);
        assert.ok(attribute.array.every(Number.isFinite),label+' non-finite '+key+' '+mesh.name);
      }
      if(geo.index)assert.ok(geo.index.array.every(i=>i<n),label+' invalid index');
      geo.computeBoundingSphere();
      assert.ok(Number.isFinite(geo.boundingSphere.radius),label+' bounds');
    }
    triangles+=(geo.index?.count??n)/3;
  });
  assert.ok(triangles>40000,label+' missing player or terrain');
  return Math.round(triangles);
}

function discard(group){
  group.removeFromParent();
  group.traverse(mesh=>{
    if(!mesh.isMesh)return;
    if(!mesh.geometry.userData.shared)mesh.geometry.dispose();
    const list=Array.isArray(mesh.material)?mesh.material:[mesh.material];
    for(const mat of list)if(!mat.userData.shared){
      if(mat.map&&!mat.map.userData.shared)mat.map.dispose();
      mat.dispose();
    }
  });
}

test('Kongshavn platform follows the grade and leaves room for the tram in both quality modes',
  {skip:!canvas},()=>{
    const game=simulation(),i=game.routes.findIndex(r=>r.id==='kongsveien');
    for(const quality of [1,2]){
      const scene=new T.Scene(),cam=new T.PerspectiveCamera();
      const api=game.select(i,game.routes[i],scene,cam,new T.Vector3(0,1,0),quality);
      const places=game.makeDrivPlaces(T,api),group=new T.Group();
      scene.add(group);
      const {stopAt,offset}=api.tram;
      places.build(group,2080,2240);
      group.updateMatrixWorld(true);
      assert.ok(api.occupied(stopAt,offset-4));
      for(const delta of [-9,0,9]){
        const s=stopAt+delta,y=api.sample(s).y;
        for(const lateral of [-2.5,-1.6,0,1.6]){
          const p=api.sample(s,offset+lateral);
          const ray=new T.Raycaster(new T.Vector3(p.x,y+5,p.z),new T.Vector3(0,-1,0),0,7);
          const hit=ray.intersectObject(group,true)[0];
          assert.ok(hit,'surface at '+s);
          const height=hit.point.y-y;
          if(lateral===-2.5)assert.ok(Math.abs(height-.89)<.1,'platform at '+s);
          else assert.ok(height<.63,'clear track at '+s);
        }
      }
      discard(group);places.dispose();
    }
  });

test('Kongsveien keeps the school lamps clear of the road and runs one continuous tram',
  {skip:!canvas},()=>{
    const game=simulation(),i=game.routes.findIndex(r=>r.id==='kongsveien');
    const scene=new T.Scene(),cam=new T.PerspectiveCamera();
    const api=game.select(i,game.routes[i],scene,cam,new T.Vector3(0,1,0),2);
    const places=game.makeDrivPlaces(T,api);
    const school=new T.Group();
    scene.add(school);
    places.build(school,2140,2430);
    const lamps=api.geo.art.kongsveien.filter(([s,,kind])=>kind===15&&s>=2140&&s<2430);
    assert.equal(lamps.length,6);
    for(const [s,l] of lamps){
      const side=Math.sign(l),p=api.sample(s,0);
      const ray=new T.Raycaster(new T.Vector3(p.x,p.y+3,p.z),
        new T.Vector3(side*Math.cos(p.yaw),0,-side*Math.sin(p.yaw)),0,7);
      const hit=ray.intersectObject(school,true)[0];
      assert.ok(hit&&hit.distance>api.width(s)+1,'clear lamp at '+s);
    }
    discard(school);
    const train=scene.getObjectByName('Ekebergbanen');
    assert.equal(train.children.length,3);
    const [rear,middle,front]=train.children;
    const road=[];
    for(let s=1816;s<=2874;s+=2)road.push(api.sample(s,0));
    let previous,station=2240,stopped=0;
    const stops=new Set(),crossings=new Set();
    const visits=[];
    for(const car of train.children){
      for(const door of car.doors){
        door.geometry.computeBoundingBox();
        assert.ok(door.geometry.boundingBox.max.x<-1.5,'platform side only');
      }
    }
    for(let tick=0;tick<=1280;tick++){
      places.update(tick/4,station);
      assert.ok(train.visible);
      const p=middle.position;
      let nearest=Infinity;
      for(const [i,q] of road.entries()){
        const distance=Math.hypot(p.x-q.x,p.z-q.z);
        if(distance<nearest){nearest=distance;station=1816+i*2}
      }
      assert.ok(nearest>api.width(station)+2,'tram clearance at '+station);
      assert.notEqual(front.lamps.getHex(),rear.lamps.getHex());
      const destination=front.lamps.getHex()===0xffefa3?'13  Ljabru':'13  Øraker';
      for(const cab of [front,rear]){
        const visible=cab.signs.filter(sign=>sign.visible);
        assert.equal(visible.length,1);
        assert.equal(visible[0].name,destination);
        assert.ok(visible[0].position.z*(cab===front?-1:1)>7);
      }
      if(station>=2240&&station<=2260)crossings.add(front.lamps.getHex());
      if(previous){
        const delta=p.distanceTo(previous);
        assert.ok(delta<2.55,'continuous travel at '+station);
        stopped=delta<.0001?stopped+1:0;
        const schoolStop=Math.abs(station-api.tram.stopAt)<=2;
        if(stopped>=16)stops.add(station<1850?'start':station>2840?'end':schoolStop?'school':'unexpected');
        const slide=middle.doors[1].position.z;
        for(const car of train.children){
          assert.equal(car.doors[0].position.z,-slide);
          assert.equal(car.doors[1].position.z,slide);
        }
        assert.ok(slide>=0&&slide<=.73);
        if(slide>0)assert.ok(schoolStop&&delta===0,'doors only open at rest at school');
        if(schoolStop&&delta===0){
          if(stopped===1)visits.push({destination,positions:[]});
          visits.at(-1).positions.push(slide);
        }
      }
      previous=p.clone();
    }
    assert.deepEqual(stops,new Set(['start','school','end']));
    assert.deepEqual(visits.map(v=>v.destination),['13  Ljabru','13  Øraker','13  Ljabru']);
    for(const {positions} of visits){
      assert.ok(positions.length>=31&&positions.length<=32,'eight seconds at school');
      assert.equal(positions[0],0);
      assert.equal(positions.at(-1),0);
      assert.ok(positions.filter(x=>x===.73).length>=20,'five seconds fully open');
      assert.ok(positions.some(x=>x>0&&x<.73),'sliding doors');
    }
    assert.equal(crossings.size,2);
    places.dispose();
    assert.equal(train.parent,null);
  });

test('Three clickable destination arches with nameplates stand beyond the right shoulder',
  {skip:!canvas},()=>{
    const game=simulation();
    const i=game.routes.findIndex(r=>r.id==='oslo-3-kings'),leg=game.routes[i];
    const scene=new T.Scene(),cam=new T.PerspectiveCamera(53,16/9,.075,5400);
    const api=game.select(i,leg,scene,cam,new T.Vector3(0,1,0),1);
    const choices=[{id:'kopparen',title:'Kopparen'},{id:'lysebotn-opp',title:'Lysebotn Opp'},
      {id:'grefsenkollen',title:'Grefsenkollen'}];
    const summit=game.makeDrivSummit(T,api,()=>choices),peak=leg.peaks[1];
    summit.update(0,peak-900,leg.peaks);
    assert.equal(scene.children.length,0);
    summit.update(1,peak-40,leg.peaks);
    const terrace=scene.getObjectByName('DRIV summit'),p=api.sample(peak);
    assert.deepEqual(terrace.position.toArray(),[p.x,p.y,p.z]);
    assert.equal(terrace.rotation.y,p.yaw);
    assert.equal(terrace.children.length,3);
    scene.updateMatrixWorld(true);
    const local=(x,y,z)=>terrace.localToWorld(new T.Vector3(x,y,z));
    const hit=point=>{
      const q=point.project(cam);
      assert.ok(Math.abs(q.x)<1&&Math.abs(q.y)<1);
      return summit.hit(q.x,q.y);
    };
    let disposed=0,resources=0;
    const hues=new Set();
    for(const [index,gate] of terrace.children.entries()){
      assert.equal(gate.userData.portal,choices[index].id);
      hues.add(gate.getObjectByName('Crystal').material.color.getHex());
      for(const m of gate.children){
        for(const attr of Object.values(m.geometry.attributes))assert.ok(attr.array.every(Number.isFinite));
        const bounds=new T.Box3().setFromBufferAttribute(m.geometry.attributes.position);
        bounds.applyMatrix4(m.matrix).applyMatrix4(gate.matrix);
        assert.ok(bounds.min.x>api.width(peak)+.25,m.name+' encroaches on shoulder');
        for(const r of [m.geometry,m.material,m.material.map].filter(Boolean)){
          r.addEventListener('dispose',()=>disposed++);resources++;
        }
      }
    }
    assert.equal(hues.size,3);
    for(const [x,y,z] of [[1.3,1.83,24],[-2,6.55,35]]){
      cam.position.copy(local(x,y,z));
      cam.lookAt(local(1,1,0));
      cam.updateMatrixWorld();
      for(const [i,gate] of terrace.children.entries()){
        const center=gate.localToWorld(new T.Vector3(0,2.45,0));
        const plate=gate.getObjectByName('Destination').getWorldPosition(new T.Vector3());
        assert.equal(hit(center),choices[i].id);
        assert.equal(hit(plate),choices[i].id);
        assert.equal(hit(gate.localToWorld(new T.Vector3(0,-4,2))),false);
      }
      assert.equal(hit(local(1,1,0)),false);
    }
    const veil=terrace.getObjectByName('Portal surface'),texture=veil.material.map;
    const version=texture.version;
    summit.update(1.01,peak-20,leg.peaks);
    assert.equal(texture.version,version);
    summit.update(2,peak-4,leg.peaks,'kopparen');
    assert.equal(veil.material.map,texture);
    assert.ok(texture.version>version);
    assert.ok(veil.material.opacity>terrace.children[1].getObjectByName('Portal surface').material.opacity);
    summit.update(3,peak+30,leg.peaks);
    assert.equal(scene.children.length,0);
    assert.equal(summit.hit(0,0),false);
    assert.equal(disposed,resources);
    summit.update(4,leg.m-10,leg.peaks);
    assert.equal(scene.children.length,1);
    summit.dispose();
    assert.equal(scene.children.length,0);
  });

test('Three r180 builds DRIV roads, scenery, rider poses and traffic on the complete route catalog',
  {skip:canvas?false:'Optional @napi-rs/canvas not installed'},async()=>{
    assert.equal(T.REVISION,'180');
    const game=simulation();
    const checks={
      enebakk:[0,6940,12702,15798,25350,35290,38895,48375,58648,73484,83450],
      tryvann:[0,1550,2760,3690],ring3:[5028,6600,7290,10800],
      'dawn-patrol':[0,420,20325,33900],kongsveien:[0,1960,2120,2240,2300,2730],
      'oslo-spesial':[0,21326,42990,46244]
    };
    let total=0,legs=0;
    for(const [i,route] of game.routes.entries()){
      if(route.comingSoon)continue;
      const paths=[route];
      if(route.back)paths.push({...route.back,id:route.id+'-retur'});
      for(const leg of paths){
        const scene=new T.Scene(),cam=new T.PerspectiveCamera(54,16/9,.075,5400);
        const sun=new T.Vector3(.47,.62,-.77).normalize();
        const api=game.select(i,leg,scene,cam,sun,i%2?1:2);
        const nature=game.makeDrivNature(T,api),places=game.makeDrivPlaces(T,api);
        const road=game.makeDrivRoad(T,api),traffic=game.makeDrivTraffic(T,api);
        const rider=game.makeDrivRider(T,{bike:i%3,kit:0xe46a25,height:1.85});
        scene.add(rider.root);await rider.ready;
        const markers=leg.roadside||[];
        const points=[...(checks[leg.id]||[0,leg.m/2]),leg.m-4];
        if(leg.alpine)points.push(leg.alpine.warmup,...leg.alpine.bends,...leg.alpine.turns,...Object.values(leg.alpine.sites));
        if(leg.id==='enebakk'){
          points.push(24520,34590,43280,leg.m-10000,leg.m-1000);
          points.push(...markers.map(mark=>mark.at));
          assert.ok(markers.some(mark=>mark.kind==='metro'));
        }
        const stations=new Map(points.map(s=>[Math.floor(s/160),s]));
        let peak=0;
        for(const distance of stations.values()){
          const s=Math.max(0,Math.min(leg.m-1,distance)),start=Math.floor(s/160)*160;
          const group=new T.Group();scene.add(group);
          const end=Math.min(start+160,leg.m);
          const point=api.sample(s,api.lane(s));
          const label=leg.id+' at '+s+' m';
          rider.root.position.set(point.x,point.y,point.z);
          cam.position.set(point.x,point.y+2,point.z+4);
          for(const part of [road,nature,places])part.build(group,start,end);
          if(leg.id==='kongsveien'&&start===2240){
            const deck=group.children.filter(o=>o.isMesh&&o.material.isMeshStandardMaterial);
            for(const station of [2278,2296,2376,2379.9,2380.1,2384]){
              const p=api.sample(station,api.lane(station));
              const ray=new T.Raycaster(new T.Vector3(p.x,p.y+1,p.z),new T.Vector3(0,-1,0),0,1.1);
              const hit=ray.intersectObjects(deck,false)[0];
              assert.ok(hit&&Math.abs(hit.point.y-p.y)<.05,'Kongshavn surface at '+station);
              assert.equal(hit.object.material.name==='Kongshavn asphalt',station<2380);
            }
            const gravel=group.children.filter(o=>o.isMesh&&o.material.roughness===.99);
            const down=new T.Vector3(0,-1,0);
            for(const station of [2241,2281])for(const side of [-1,1]){
              const p=api.sample(station,side*(api.width(station)+.21));
              const ray=new T.Raycaster(new T.Vector3(p.x,p.y+1,p.z),down,0,1.5);
              assert.ok(ray.intersectObjects(gravel,false).length,'Kongshavn shoulder '+station+' / '+side);
            }
          }
          if(start===0&&!leg.loop){
            // The timing line is station zero. The tyre and chase camera
            // both sit behind that line while waiting for the rider to start.
            const deck=group.children.find(o=>o.isMesh && o.material.isMeshStandardMaterial);
            assert.ok(deck,label+' rideable start');
            const ray=new T.Raycaster();
            for(const behind of [.51,2,5.65,10.4]){
              const pos=api.sample(-behind,api.lane(0));
              ray.set(new T.Vector3(pos.x,pos.y+8,pos.z),new T.Vector3(0,-1,0));
              const hit=ray.intersectObject(deck,false)[0];
              assert.ok(hit,label+' road missing '+behind+' m behind timing line');
            }
          }
          const metro=markers.some(mark=>mark.kind==='metro'&&mark.at>=start&&mark.at<end);
          const before=metro?group.children.map(o=>o.position.clone()):null;
          const riders=[{gap:7,lane:.3,pace:31},{gap:21,lane:-.5,pace:33},{gap:34,lane:.1,pace:29}];
          if(i===0)riders.push({gap:2,ghost:true});
          for(const seconds of [0,13,127]){
            rider.update(seconds*.3,0,9,seconds,seconds===13?1:0);
            nature.update(seconds,s);places.update(seconds,s);
            traffic.update(seconds,s,riders,{m:s,sec:seconds});
          }
          if(metro){
            const moving=group.children.filter((o,i)=>o.position.distanceTo(before[i])>.02);
            assert.ok(moving.length>=3,label+' moving train');
          }
          const actors=scene.getObjectByName('DRIV traffic');
          if(leg.race||leg.id==='enebakk'||leg.solo)assert.equal(actors,undefined,label);
          else assert.ok(actors?.children.length>=riders.length,label+' group ride');
          peak=Math.max(peak,validate(scene,label));
          discard(group);total++;
        }
        rider.dispose();rider.root.removeFromParent();
        for(const part of [traffic,road,places,nature])part.dispose();
        assert.equal(scene.children.length,0,leg.id+' leaked objects');
        console.log(leg.id,stations.size,'sections,',peak,'peak triangles');
        legs++;
      }
    }
    assert.ok(legs>=16&&total>=45);
    console.log(total,'sections on',legs,'legs');
  });
