// Exercise the assembled /driv/ files in their actual script order. Stub only
// the GPU and browser services here; validate pixels in a browser separately.
import {test} from 'node:test';
import assert from 'node:assert/strict';
import {createRequire} from 'node:module';
import {execFileSync} from 'node:child_process';
import {readFileSync, mkdtempSync, rmSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {fileURLToPath,pathToFileURL} from 'node:url';
import {createContext,runInContext} from 'node:vm';
import {createHash} from 'node:crypto';

const require=createRequire(import.meta.url);
let canvas;
try{canvas=require('@napi-rs/canvas')}catch(error){if(error.code!=='MODULE_NOT_FOUND')throw error}

test('Deployed files, guest handshake, 16 rides, pause and graphics fallback', {skip:!canvas},async t=>{
  const dir=mkdtempSync(join(tmpdir(),'driv-web-test-'));
  t.after(()=>rmSync(dir,{recursive:true,force:true}));
  execFileSync(process.execPath,[fileURLToPath(new URL('../build-3d.mjs',import.meta.url)),dir]);
  const read=name=>readFileSync(join(dir,name),'utf8');
  for(const line of read('checksums.txt').trim().split('\n')){
    const [digest,name]=line.split('  ');
    assert.equal(createHash('sha256').update(readFileSync(join(dir,name))).digest('hex'),digest,name);
  }
  const page=read('DRIV-Nett.html');
  const data=read(page.match(/<script src="([^"]+)"/)[1]);
  const main=page.match(/<script>([\s\S]*?)<\/script>/)[1];
  const three=await import(pathToFileURL(join(dir,'vendor/three.module.min.js')));
  let frames=0,lastView,pixelWidth,lighting;
  class TestRenderer {
    shadowMap={};
    setSize(w){pixelWidth=w}
    render(scene,camera){
      scene.updateMatrixWorld(true);
      camera.updateMatrixWorld(true);
      assert.ok(camera.projectionMatrix.elements.every(Number.isFinite));
      assert.ok(camera.matrixWorld.elements.every(Number.isFinite));
      lastView={mode:camera.userData.view,rider:scene.getObjectByName('DRIV cyclist')?.visible,fov:camera.fov};
      const sun=scene.children.find(o=>o.isDirectionalLight&&o.castShadow);
      lighting=[sun.intensity,sun.color.getHex(),sun.shadow.radius,scene.fog.near,scene.fog.far];
      const rider=scene.getObjectByName('DRIV cyclist');
      if(rider?.visible)lastView.centre=rider.position.clone().add(new three.Vector3(0,.94,0)).project(camera);
      assert.ok(scene.children.length>6);
      frames++;
    }
    dispose(){}
  }
  const noop=()=>{},listeners=new Map(),messages=[],prefs=new Map(),warnings=[];
  const on=(name,fn)=>listeners.set(name,fn);
  const elements=new Map([['world',canvas.createCanvas(1366,768)]]);
  const node=()=>({innerHTML:'',style:{},replaceChildren:noop,remove:noop,
    querySelector:()=>({focus:noop}),addEventListener:on});
  const document={
    getElementById(id){
      if(['kg','watts','liveW'].includes(id))return null;
      if(!elements.has(id))elements.set(id,node());
      return elements.get(id);
    },
    addEventListener:on,createElement:tag=>tag==='canvas'?canvas.createCanvas(1,1):node(),
    documentElement:{},body:{classList:{toggle:noop}}
  };
  const env=createContext({
    document,URLSearchParams,atob,Blob,Response,DecompressionStream,performance,
    console:{warn:(label,error)=>warnings.push(error.message)},requestAnimationFrame:noop,
    innerWidth:1366,innerHeight:768,devicePixelRatio:1,matchMedia:()=>({matches:false}),
    navigator:{hardwareConcurrency:10},location:{protocol:'https:',search:'',origin:'https://driv.example'},
    setTimeout:noop,clearTimeout:noop,setInterval:noop,clearInterval:noop,addEventListener:on,
    parent:{postMessage:m=>messages.push(m.type)},T:{...three,WebGLRenderer:TestRenderer},
    localStorage:{getItem:k=>prefs.get(k)??null,setItem:(k,v)=>prefs.set(k,v)}
  });
  const run=s=>runInContext(s,env);
  run('window=globalThis');
  run(data);
  run(main.replace("import('./vendor/three.module.min.js')","Promise.resolve(T)"));
  await new Promise(resolve=>setImmediate(resolve));
  assert.deepEqual(messages,['driv:ready']);
  const init=origin=>listeners.get('message')({data:{type:'driv:init',lang:'nb',userId:''},source:env.parent,origin});
  init('https://elsewhere.example');
  assert.equal(run('online'),false);
  init(env.location.origin);
  run('scene(123)');
  await run('loadDrivWebClip()');
  function draw(code){
    const old=frames;
    run(code);
    assert.deepEqual(warnings,[]);
    assert.equal(elements.get('driv3d').hidden,false);
    assert.equal(frames,old+1);
  }
  const rides=run('routes.map((r,i)=>r.comingSoon?-1:i).filter(i=>i>=0)');
  assert.equal(rides.length,16);
  for(const i of rides){
    run("handle('ride');handle('route:"+i+"');player.watts=251;handle('start');advance(.03)");
    assert.equal(run('idx'),i);
    assert.ok(run('Number.isFinite(station())&&trip.w===251'));
    draw('updateHud();scene(250)');
    if(i===0){
      assert.equal(lastView.mode,0);
      assert.equal(lastView.rider,true);
      assert.match(elements.get('meters').innerHTML,/251[\s\S]*W\/kg/);
      assert.match(elements.get('liveTools').innerHTML,/data-a="camera"/);
      const base=lastView.fov;
      for(const [key,mode] of [['camera',1],['camera',2],['drone',3],['drone',2],['camera',0]]){
        draw("handle('"+key+"');scene(310)");
        assert.equal(lastView.mode,mode);
        assert.equal(lastView.rider,mode!==1);
        assert.ok(mode===0?lastView.fov===base:lastView.fov>base);
      }
      draw('trip.m=5400;scene(380)');
      assert.ok(lastView.fov>base);
      draw('W=390;H=765;updateHud();scene(410)');
      assert.doesNotMatch(elements.get('meters').innerHTML,/W\/kg/);
      draw('W=1366;H=768;updateHud();scene(470)');
      const width=pixelWidth;
      for(let f=1;f<=5;f++)draw('scene('+(470+f*400)+')');
      assert.ok(pixelWidth<width,'Persistent slow frames lower drawing resolution');
      const before=run('trip.sec'),distance=run('trip.m'),energy=run('trip.j');
      run('syncRideClock(last+850);syncRideClock(last-250);syncRideClock(last+1150)');
      assert.ok(Math.abs(run('trip.sec')-before-2)<1e-8);
      assert.ok(Math.abs(run('trip.j')-energy-502)<1e-6);
      assert.ok(run('trip.m')>distance);
      run("handle('pause');syncRideClock(last+3100)");
      assert.ok(Math.abs(run('trip.sec')-before-2)<1e-8);
      run("handle('resume');syncRideClock(last+6000)");
      assert.equal(run('state'),'pause');
      assert.ok(Math.abs(run('trip.sec')-before-2)<1e-8);
      run("handle('resume')");
    }
    if(run("routes[idx].id==='kongsveien'")){
      const normal=lighting;
      draw('trip.m=2180;scene(300)');
      const approach=lighting;
      draw('trip.m=2240;scene(330)');
      const school=lighting;
      assert.ok(normal[0]<approach[0]&&approach[0]<school[0]);
      assert.ok(school[3]<normal[3]&&school[4]<normal[4]);
      draw('trip.m=2280;scene(360)');
      assert.deepEqual(lighting,school);
      draw('trip.m=2430;scene(390)');
      assert.deepEqual(lighting,normal);
      draw('options.season=2;trip.m=2240;scene(410)');
      assert.deepEqual(lighting,normal);
      draw('options.season=0;options.weather=2;scene(430)');
      assert.equal(lighting[3],12);
      draw('options.weather=0;scene(450)');
      assert.deepEqual(lighting,school);
    }
    if(run("routes[idx].id==='enebakk'")){
      for(const distance of [6940,12702,38895,74980])draw('trip.m='+distance+';scene(460)');
    }
    if(run('!!routes[idx].alpine')){
      for(const distance of run('Object.values(routes[idx].alpine.sites).concat([routes[idx].m-7])')){
        draw('trip.m='+distance+';scene(480)');
      }
      for(const distance of run('routes[idx].alpine.bends.concat(routes[idx].alpine.turns)')){
        for(const drone of [false,true]){
          draw('W=390;H=844;trip.m='+distance+';trip.drone='+drone+';scene(497)');
          const {x,y,z}=lastView.centre;
          assert.ok(Math.abs(x)<.89&&Math.abs(y)<.9&&z>0&&z<1,'Rider outside portrait frame '+distance+' m '+JSON.stringify(lastView));
        }
      }
      draw('trip.drone=false;W=1366;H=768;scene(551)');
    }
    draw("handle('pause');scene(580)");
    run("handle('drop')");
  }
  run("handle('route:0');handle('start');advance(.03);scene(800)");
  const old=run('trip.m');
  listeners.get('webglcontextlost')({preventDefault:noop});
  run('advance(.03);scene(950)');
  assert.ok(run('trip.m')>old);
  assert.equal(elements.get('driv3d').hidden,true);
  assert.deepEqual(warnings,['WebGL context lost']);
  assert.equal(prefs.size,0);
});
