// Browser renderer for the same ride simulation, storage and controls as the
// lightweight edition. WebGL loss must never discard an in-progress workout.
function createDrivRenderer(T,output,fail){
 const renderer=new T.WebGLRenderer({canvas:output,antialias:true,powerPreference:'high-performance',alpha:false});
 renderer.outputColorSpace=T.SRGBColorSpace;
 renderer.shadowMap.type=T.PCFShadowMap;
 const scene=new T.Scene(),camera=new T.PerspectiveCamera(53,1,.075,5400);
 scene.background=new T.Color(0xaccfdc);
 scene.fog=new T.Fog(0xb9d8e4,100,530);
 const hemi=new T.HemisphereLight(0xdcecff,0xe7c89c,1.55);
 const key=new T.DirectionalLight(0xffebcc,2.22);
 const lightDir=new T.Vector3(.47,.62,-.77).normalize();
 const sunRight=new T.Vector3(),sunUp=new T.Vector3();
 const summerSun=new T.Color(0xffdfb3);
 const fill=new T.DirectionalLight(0xd6eaff,.40);
 fill.position.set(-12,16,15);
 scene.add(hemi,key,key.target,fill);
 key.castShadow=true;
 key.shadow.mapSize.set(2048,2048);
 Object.assign(key.shadow.camera,{near:.5,far:154,left:-34,right:34,bottom:-34,top:34});
 key.shadow.camera.updateProjectionMatrix();
 key.shadow.normalBias=.022;
 key.shadow.bias=-.00012;
 key.shadow.radius=1.4;
 const shadow=new T.Mesh(new T.PlaneGeometry(.59,1.95),new T.MeshBasicMaterial({color:0x121c26,transparent:true,opacity:.4,depthWrite:false}));
 const ink=document.createElement('canvas');ink.width=ink.height=128;
 const paint=ink.getContext('2d'),fade=paint.createRadialGradient(64,64,0,64,64,64);
 fade.addColorStop(0,'#fff');fade.addColorStop(.56,'#ffffff8c');fade.addColorStop(1,'#ffffff00');
 paint.fillStyle=fade;paint.fillRect(0,0,128,128);shadow.material.map=new T.CanvasTexture(ink);
 scene.add(shadow);
 let signature='',app,nature,places,road,traffic,summit,rider,bike=-1,currentKit,playing=false,lastW=0,lastH=0,scale=1,prev=0,slow=0,fast=0,average=17,lastPos=-1;
 const chunks=new Map(),step=160,focus=new T.Vector3(),target=new T.Vector3();
 function release(g){
   g.removeFromParent();
   const resources=new Set();
   g.traverse(o=>{
     if(o.isInstancedMesh)o.dispose();
     if(o.geometry)resources.add(o.geometry);
     if(o.material)for(const m of (Array.isArray(o.material)?o.material:[o.material])){
       resources.add(m);if(m.map)resources.add(m.map)
     }
   });
   for(const r of resources)if(!r.userData?.shared)r.dispose();
   g.clear()
 }
 function reset(){
   for(const g of chunks.values())release(g);
   chunks.clear();
   for(const layer of [nature,places,road,traffic,summit])layer?.dispose();
   nature=places=road=traffic=summit=null;
   lastPos=-1;signature=''
 }
 function load(id,route,mode,setup){
   reset();
   const quality=mode==='high'?2:1;
   renderer.shadowMap.enabled=quality===2;
   // DrivLight.cpp. Unreal north/east/up becomes east/up/south here.
   const [bearing,alt]=route.track?[-65,69]:id==='dawn-patrol'?[-78,16.5]:
     id==='maridalen'?[-51,24]:id==='ring3'||id.startsWith('oslo-')?[57,29]:
     id.includes('lysebotn')?[25,42]:id==='kopparen'?[-77,28]:
     id==='sorkedalen'?[-57,28]:[-52,22];
   const az=bearing*PI/180,el=alt*PI/180*(options.season===2&&!route.track?.69:1);
   lightDir.set(-sin(az)*cos(el),sin(el),cos(az)*cos(el));
   sunRight.crossVectors(key.up,lightDir).normalize();
   sunUp.crossVectors(lightDir,sunRight);
   scale=1;slow=fast=0;average=17;
   app=driv3Course(T,scene,camera,id,route,quality,lightDir,setup);
   nature=route.spain?axWorld(T,app):makeDrivNature(T,app);
   places=route.spain?{build(){},update(){},dispose(){}}:makeDrivPlaces(T,app);
   road=makeDrivRoad(T,app);
   traffic=makeDrivTraffic(T,app);
   summit=makeDrivSummit(T,app);
 }
 function refresh(s,initial){
   const r=app.route,loop=r.loop&&!trip?.nav,limit=Math.ceil(r.m/step),center=floor(s/step);
   const need=new Set();
   for(let i=center-1;i<=center+(app.quality===2?3:2);i++){
     if(loop)need.add((i+limit)%limit);
     else if(i>=0&&i<limit)need.add(i);
   }
   for(const [k,g] of chunks)if(!need.has(k)){release(g);chunks.delete(k)}
   for(const i of need)if(!chunks.has(i)){
     const g=new T.Group();g.name='DRIV '+i*step+'m';scene.add(g);chunks.set(i,g);
     const a=i*step,b=min(r.m,a+step);
     road.build(g,a,b);nature.build(g,a,b);places.build(g,a,b);
   }
 }
 function draw(clock,mode,kit){
   const ride=trip||null,r=activeLeg(),s=ride?station():0,active=state==='play',base=routes[idx];
   const id=ride?.nav?r.i:base.id+(ride?.returning?'-retur':'');
   const setup=ride||player;
   if(!setup||r.free||!(r.xy||cityGraph.maps[id]))return false;
   const code=[id,mode,options.season,options.weather,r.reverse,setup.gravel,summitStations().length>0].join('/');
   if(code!==signature){load(id,r,mode,setup);signature=code}
   const liveTime=ride?.sec??clock/1000,drone=ride?.drone&&active;
   const view=active?(drone?3:ride.cameraMode||0):-1,eyes=view===1,wide=view===2;
   if(bike!==setup.bikeType||currentKit!==kit||!rider){
     if(rider){scene.remove(rider.root);rider.dispose()}
     currentKit=kit;bike=setup.bikeType;rider=makeDrivRider(T,{bike,brostein:kit==='brostein',kit:0xf95316,height:1.85});
     rider.ready.catch(fail);scene.add(rider.root)
   }
   const elapsed=clock-prev;prev=clock;
   if(active&&playing&&elapsed>0&&elapsed<5000){
     average+=.08*(min(250,elapsed)-average);
     slow=average>30?slow+min(250,elapsed):0;fast=average<18?fast+elapsed:0;
     if(slow>=1000){
       // Slow GPUs previously never adapted when frames took over 150 ms.
       // Scale the 3D world separately from the map and instrument panel.
       scale=average>70?max(.5,scale*.72):min(scale,max(.64,scale*.89));
       if(average>70&&key.shadow.mapSize.width>1024){
         key.shadow.mapSize.set(1024,1024);
         key.shadow.map?.dispose();key.shadow.map=null;
       }
       slow=0;
     }
     if(fast>=4000){
       scale=min(1,scale+.06);fast=0;
       if(scale===1&&key.shadow.mapSize.width<2048){
         key.shadow.mapSize.set(2048,2048);
         key.shadow.map?.dispose();key.shadow.map=null;
       }
     }
   }
   const ratio=min((devicePixelRatio||1)*(mode==='high'?1.18:1),1.75,Math.sqrt((mode==='high'?3250000:1250000)/max(W*H,1)))*scale;
   const w=max(1,round(W*ratio)),h=max(1,round(H*ratio));
   const small=W<760;
   if(w!==lastW||h!==lastH||playing!==active){
     renderer.setSize(w,h,false);lastW=w;lastH=h;
     camera.aspect=w/h;
     camera.clearViewOffset();
     if(!active&&!small)camera.setViewOffset(w,h,-round(w*.207),0,w,h);
     camera.updateProjectionMatrix()
   }
   playing=active;
   const weather=options.weather===3?[0,1,2,0][floor(liveTime/105)%4]:options.weather;
   const ease=(a,b)=>{const u=clamp((s-a)/(b-a),0,1);return u*u*(3-2*u)};
   // Fade by distance, never by screen brightness under passing tree cover.
   const school=id==='kongsveien'&&options.season===0&&options.weather===0
     ?ease(2140,2220)*(1-ease(2350,2430)):0;
   const night=id==='dawn-patrol',dark=app.ring(s)&&ringTunnel(app.ring(s).s);
   key.intensity=dark?.26:weather===1?.84:weather===2?1.55:night?3.45:r.track?2.25:3.8;
   key.color.set(night?0xffbc7e:weather===1?0xd7e8ff:0xffeacc);
   hemi.intensity=dark?.87:weather===1?1.65:night?1.14:1.54;
   fill.intensity=dark?.10:night?.22:.40;
   scene.fog.near=weather===2?12:r.alpine?155:95;
   scene.fog.far=weather===2?139:r.alpine?(mode==='high'?1450:970):mode==='high'?490:350;
   shadow.material.opacity=.4+.22*school;
   key.shadow.radius=1.4+.55*school;
   if(school){
     key.color.lerp(summerSun,school);
     key.intensity+=.65*school;
     hemi.intensity+=.12*school;
     fill.intensity-=.10*school;
     scene.fog.near-=47*school;
     scene.fog.far-=(mode==='high'?115:35)*school;
   }
   const lane=app.lane(s),p=app.sample(s,lane),front=app.sample(s+3,lane),rear=app.sample(s-3,lane);
   const yaw=p.yaw,grade=Math.atan(p.grade),lean=clamp(-Math.sin(front.yaw-rear.yaw)*(ride?.v||0)*.08,-.43,.43);
   const bank=r.track?max(0,-lane+2.5)*(.10+.35*Math.pow(sin(s*PI/125),2)):0;
   const height=p.y+bank+(r.track?.018:.008);
   rider.root.position.set(p.x,height,p.z);rider.root.rotation.set(grade,yaw,0,'YXZ');
   rider.update(ride?.phase??0,lean,ride?.v??0,liveTime,ride&&ride.w>500?clamp((ride.w-500)/170,0,1):0);
   shadow.position.set(p.x,height+.014,p.z);shadow.rotation.set(grade-PI/2,yaw,0,'YXZ');
   rider.root.visible=shadow.visible=!eyes;
   // Match DrivCamera.h. The wide framing eases in near Holmenkollen
   // and the final viewpoint. Portrait screens need a larger vertical FOV.
   const open=id==='tryvann'&&view===0?max(ease(5180,5350)*(1-ease(5620,5840)),.7*ease(2420,2590)*(1-ease(2960,3150))):0;
   const hfov=eyes?83:wide?73:drone?84:64+11*open;
   const fov=!active?(small?62:48):2*Math.atan(Math.tan(hfov*PI/360)/clamp(W/H,1.14,1.78))*180/PI;
   if(abs(camera.fov-fov)>.001){camera.fov=fov;camera.updateProjectionMatrix()}
   const back=app.sample(s-9,lane),ahead=app.sample(s+9,lane);
   const dx=p.x-back.x,dz=p.z-back.z,fx=ahead.x-p.x,fz=ahead.z-p.z;
   const cross=2*(dx*fz-dz*fx),k=.028*Math.hypot(dx,dz)*Math.hypot(fx,fz)*Math.hypot(dx+fx,dz+fz);
   const arc=k>1e-8?cross*cross/(cross*cross+k*k):0;
   const distance=!active?4.15:drone?10.4:eyes?-.31:wide?7:5.65+.78*open;
   // In a hairpin the road ahead can be beside the camera. Shorten the
   // sight line in portrait and in the drone view to keep the rider in shot.
   const aim=!active?.6:eyes?13-4*arc:r.alpine&&drone?(W<H?2:4):
     r.alpine&&W<H?1.5:drone?10:wide?4:2.75;
   const cam=app.sample(s-distance,lane+(active?0:1.78));
   const eye=!active?1.23:drone?6.55:eyes?1.56:wide?2.95:1.98;
   camera.position.set(cam.x,cam.y+eye+bank,cam.z);
   const look=app.sample(s+aim,lane);
   if(active&&!eyes&&!drone){
     look.x+=.8*arc*(p.x+(p.x-cam.x)*aim/distance-look.x);
     look.z+=.8*arc*(p.z+(p.z-cam.z)*aim/distance-look.z);
   }
   focus.set(look.x,look.y+(!active?1.02:drone?.25:eyes?1.56-.046*aim:wide?1.24:1.16+.39*open)+bank,look.z);
   // Damp the view direction, keeping the wheel firmly at the road contact point.
   // Smooth direction only. Smoothing world positions makes a fast
   // descent move the look target towards the camera.
   focus.sub(camera.position).normalize();
   if(lastPos<0||abs(s-lastPos)>4||!active||elapsed>120||camera.userData.view!==view)target.copy(focus);
   else target.lerp(focus,1-Math.exp(-max(0,elapsed)*.024));
   camera.userData.view=view;camera.lookAt(focus.copy(camera.position).add(target));lastPos=s;
   key.target.position.set(ahead.x,ahead.y,ahead.z);
   if(school&&renderer.shadowMap.enabled){
     // Anchor the shadow map to whole texels in the light's view plane.
     const texel=(key.shadow.camera.right-key.shadow.camera.left)/key.shadow.mapSize.width;
     for(const axis of [sunRight,sunUp]){
       const d=key.target.position.dot(axis);
       key.target.position.addScaledVector(axis,(round(d/texel)*texel-d)*school);
     }
   }
   key.position.copy(key.target.position).addScaledVector(lightDir,75);
   refresh(s);
   nature.update(liveTime,s);road.update();places.update(liveTime,s);
   summit.update(liveTime,s,ride?summitStations():[],portalKeyForRide());
   if(ride)traffic.update(liveTime,s,nearby(),ride);else traffic.update(liveTime,s,[],{m:s,sec:liveTime});
   renderer.render(scene,camera);
   return true
 }
 function destroy(){
   reset();if(rider){scene.remove(rider.root);rider.dispose();rider=null}
   release(shadow);key.shadow.dispose();renderer.dispose()
 }
 return {draw,destroy,hitSummit:(x,y)=>summit?.hit(2*x/W-1,1-2*y/H)||false}
}
const drivGraphics=(()=>{
 let mode='high',engine=null,lib=null,loading=null,failed=false;
 const glCanvas=$('driv3d');
 const kits=['driv','brostein'];
 let kit='driv';
 try{if(localStorage.getItem('driv.kit.1')==='brostein')kit='brostein'}catch{}
 const choices=['high','balanced','classic'];
 try{const s=localStorage.getItem('driv.render.1');if(choices.includes(s))mode=s;
   else if(matchMedia('(pointer:coarse)').matches||navigator.hardwareConcurrency<=4)mode='balanced'
 }catch{}
 if(new URLSearchParams(location.search).get('graphics')==='classic')mode='classic';
 function fallBack(error){
   console.warn('DRIV 3D',error);
   if(failed)return;
   failed=true;glCanvas.hidden=true;
   if(engine){engine.destroy();engine=null}
   if(online){toast(t('3D er utilgjengelig. Lett grafikk er aktiv.','3D unavailable. Using lightweight graphics.'));if(state!=='play')render()}
 }
 glCanvas.addEventListener('webglcontextlost',event=>{event.preventDefault();fallBack(Error('WebGL context lost'))});
 function start(){
   if(loading||mode==='classic'||failed)return;
   loading=import('./vendor/three.module.min.js').then(T=>{
     lib=T;if(mode!=='classic')engine=createDrivRenderer(lib,glCanvas,fallBack)
   }).catch(fallBack).finally(()=>{loading=null})
 }
 function controls(){
   return '<div class="drivQuality" role="group" aria-label="'+t('Grafikk','Graphics')+'">'+choices.map((q,i)=>
    '<button data-a="graphics:'+q+'" aria-pressed="'+((failed?'classic':mode)===q)+'">'+[t('3D · Høy','3D · High'),t('3D · Normal','3D · Medium'),t('Lett','Light')][i]+'</button>').join('')+'</div>'+
    (mode==='classic'||failed?'':'<div class="drivQuality" role="group" aria-label="'+t('Drakt','Kit')+'">'+kits.map(k=>
     '<button data-a="graphics:'+k+'" aria-pressed="'+(kit===k)+'">'+k.toUpperCase()+'</button>').join('')+'</div>')
 }
 function choose(q){
   if(kits.includes(q)){
     kit=q;
     try{localStorage.setItem('driv.kit.1',kit)}catch{}
     render();return
   }
   if(!choices.includes(q))return;
   mode=q;failed=false;
   try{localStorage.setItem('driv.render.1',q)}catch{}
   if(mode==='classic'){glCanvas.hidden=true;if(engine){engine.destroy();engine=null}}
   else if(!engine)start();
   render()
 }
 function draw(clock){
   if(!engine||mode==='classic'||failed||!player||state==='init')return false;
   try{
     const ok=engine.draw(clock,mode,kit);
     glCanvas.hidden=!ok;
     if(ok){c.clearRect(0,0,W,H);if(state==='play')liveOverlay()}
     return ok
   }catch(error){fallBack(error);return false}
 }
 start();
 function hitSummit(x,y){
   return state==='play'&&!glCanvas.hidden&&engine?.hitSummit(x,y)||false
 }
 return {controls,choose,draw,hitSummit,active:()=>!!engine&&!failed&&mode!=='classic'}
})();
