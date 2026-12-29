// Hamar prototype. Local north/east metres and approximate elevations.
// Smooth each survey control polygon and sample by distance.
function hamarRoutes(long){
 const points=[[0,0,128],[150,0,128],[240,0,128],
 ...(long?[[450,160,130],[120,570,133],[-740,420,132],[-1750,-340,137],[-2900,-200,156],[-4100,690,177],[-5700,1430,184],[-7100,2540,214],[-8400,2690,222,'Stange'],[-9990,2300,212],[-12200,3110,250],[-13700,2870,229],[-15500,3610,196],[-17300,3870,174],[-18900,4750,148],[-19600,5570,141,'Tangen'],[-19100,6680,168],[-16900,6900,216],[-15300,7800,255],[-13100,7540,238],[-10900,8420,263],[-9100,9710,253],[-6900,10600,239],[-5400,9880,232,'Romedal'],[-3900,8020,225],[-2570,7400,198],[-1120,5710,175],[430,4800,162],[1150,3300,169,'Ridabu'],[2900,3650,194],[4140,2540,216]]:
 [[830,230,144],[1190,1300,158],[1760,2240,172],[3180,1840,199],[4280,2150,217]]),
 [4880,2200,229],[4975,2200,230],[4990,2190,230],[5000,2189,230,'Ingeberg'],[5012,2200,230],[5070,2200,232],
 [5730,2270,251],[6430,2610,280],[7130,2480,302],[7920,2690,347],[8650,3080,377],[9100,3110,401],[9730,3550,426],[10480,3590,472],[11100,3890,500],[11900,3970,542],[12400,4280,566],[13000,4380,590,'Gåsbu'],[13200,4290,590],[12950,3900,576],[11950,3120,533],[11000,2900,490],[9900,2120,451],[8600,1910,389],[7450,1140,322],[6240,380,287],[5350,-680,250],[4170,-870,208],[3350,-1630,182],[2230,-1860,164],[1160,-1510,149],[120,-1170,135],[-520,-770,131],[-610,-240,129],[-320,0,128],[-150,0,128],[0,0,128]];
 const xy=[],z=[],marks={};
 let dist=0,prev=points[0],h=0,peak=0;
 for(let i=0;i<points.length-1;i++){
   const b=points[i],c=points[i+1],a=points[i-1]||b,d=points[i+2]||c;
   if(b[3])marks[b[3]]=Math.round(dist);
   const len=(u,v)=>Math.hypot(u[0]-v[0],u[1]-v[1]),L=len(b,c),steps=Math.ceil(L/2);
   for(let j=1;j<=steps;j++){
     const t=j/steps,u=1-t;
     const q=[0,1,2].map(k=>b[k]*u*u*(1+2*t)+c[k]*t*t*(1+2*u)+t*u*L*(u*(c[k]-a[k])/(L+len(a,b))-t*(d[k]-b[k])/(L+len(c,d))));
     const delta=len(prev,q);
     while(z.length*2<=dist+delta){
       const f=(z.length*2-dist)/delta,v=q.map((x,k)=>prev[k]+f*(x-prev[k]));
       if(z.length%5===0)xy.push(v.slice(0,2));
       const rise=v[2]-(z.at(-1)??v[2]);h+=Math.max(0,rise);peak=Math.max(peak,rise/2);z.push(v[2]);
     }
     dist+=delta;prev=q;
   }
 }
 if((z.length-1)%5)xy.push([0,0]);else xy[xy.length-1]=[0,0];
 z[z.length-1]=128;
 return {id:long?'hamar-tangen':'hamar-gasbu',key:long?4102:4101,n:long?'Hamar · Tangenrunden + Gåsbu':'Hamar · Gåsbubakken',hamar:marks,xy,z,m:2*(z.length-1),h:Math.round(h),peak,shots:[0,1],guide:[long?'Vikingskipet via Stange, Tangen og Romedal til Gåsbu og tilbake.':'Fra Vikingskipet til Ingeberg. Velg ny stigning eller hjem ved Gåsbu.','Vikingskipet · '+(long?'Stange · Tangen · Romedal · ':'')+'Ingeberg · Gåsbu · Vikingskipet']};
}
function hamarCard(r,i){
 const pts=i?r.z.filter((_,j)=>j%50===0).map((v,j)=>[30+580*j*100/r.m,280-(v-128)*.49]):r.xy.filter((_,j)=>j%5===0).map(([n,e])=>[260+e*(r.m>50000?.008:.017),r.m>50000?125-n*.008:255-n*.017]);
 return '<svg viewBox="0 0 640 320" width="100%" style="background:#102a40"><polyline fill="none" stroke="#cbfa83" stroke-width="4" points="'+pts.join(' ')+'"/><text x="22" y="32" fill="white" font-size="19">'+(i?'Høydeprofil':'Hamar · rutekart')+'</text></svg>'
}
function hamarLayer(T,api,root,own,vehicle,bodyMat){
 const r=api.route,M=r.hamar,arena=new T.Group();root.add(arena);
 const origin=api.sample(0);
 arena.position.set(origin.x,origin.y,origin.z);
 const cube=own(new T.BoxGeometry()),mats=new Map();
 function box(parent,x,y,z,w,h,d,color){
   if(!mats.has(color))mats.set(color,own(new T.MeshBasicMaterial({color})));
   const o=new T.Mesh(cube,mats.get(color));parent.add(o);o.position.set(x,y,z);o.scale.set(w,h,d);return o
 }
 function label(parent,msg,y,width){
   const c=document.createElement('canvas');c.width=1024;c.height=128;
   const ctx=c.getContext('2d');ctx.fillStyle='#f5fbff';ctx.beginPath();ctx.roundRect(0,0,1024,128,42);ctx.fill();
   ctx.fillStyle='#102743';ctx.font='bold 43px sans-serif';ctx.textAlign='center';ctx.fillText(msg,512,80,988);
   const map=own(new T.CanvasTexture(c));map.colorSpace=T.SRGBColorSpace;
   const tag=new T.Sprite(own(new T.SpriteMaterial({map,transparent:true})));tag.scale.set(width,width/8,1);tag.position.y=y;parent.add(tag);return tag
 }
 // The road passes beside the oval. Leave both gables open in the road lane.
 box(arena,-42,.04,0,94,.16,224,0xc0e5f6);
 for(const side of [-1,1]){
   box(arena,-42,10,side*114,93,23,2,0x21364d);
   for(let j=0;j<7;j++)box(arena,side===1?8+j*1.6:-88-j*1.6,1+j,0,1.7,2,225,j%2?0x22558c:0x183458);
 }
 for(let k=-10;k<=10;k++){
   const x=k*5.6,y=30-15*(k/11)**2;
   box(arena,x-40,y,0,5.9,.7,232,0x34495c).rotation.z=Math.atan(-30*k/678);
   for(let j=-110;j<=110;j+=22)box(arena,x-40,y-.8,j,6,.65,1,0xca9265).rotation.z=Math.atan(-30*k/678);
   if(k%4===0)box(arena,x-40,y-1.3,0,.45,.24,221,0xfffbea)
 }
 function oval(d,radius){
   const arc=Math.PI*radius,half=112+arc;
   d%=2*half;const side=d<half?1:-1;d%=half;
   const a=Math.max(0,d-112)/radius;
   return [-40+side*radius*Math.cos(a),side*(56-Math.min(112,d)-radius*Math.sin(a)),a+(side<0?Math.PI:0)]
 }
 for(const radius of [28,32,36]){
   const L=224+2*Math.PI*radius;
   for(let j=0;j<100;j++){
     const [x,z,a]=oval((j+.5)*L/100,radius);
     box(arena,x,.14,z,.17,.04,L/99,0xc73740).rotation.y=a
   }
 }
 label(arena,'VIKINGSKIPET     •     1500 M     /     PAR 08',8,25).position.x=-18;
 const racers=[0,1].map(i=>{
   const g=new T.Group();arena.add(g);
   const suit=i?0x12419a:0xd52436;
   box(g,0,.94,-.24,.42,.32,.79,suit).rotation.x=-.38;
   box(g,0,1.16,-.67,.25,.25,.29,0x1e293b);
   const legs=[-1,1].map(side=>{
     const leg=new T.Group();g.add(leg);leg.position.set(.13*side,.86,0);
     box(leg,0,-.22,-.12,.17,.53,.18,suit).rotation.x=.55;
     box(leg,0,-.6,-.08,.15,.46,.16,0x152941).rotation.x=-.7;
     box(leg,0,-.81,.03,.07,.07,.47,0x687582);return leg});
   return {g,legs}
 });
 const rider=makeDrivRider(T,{bike:0,kit:0xd61831,height:1.84});root.add(rider.root);
 rider.root.visible=false;rider.ready.catch(console.warn);
 const flag=new T.Group();rider.root.add(flag);flag.position.set(0,1.8,0);
 box(flag,0,0,0,.42,.28,.01,0xdc1835);
 for(const [w,c,z] of [[.08,0xffffff,.012],[.04,0x00205b,.023]]){
   box(flag,-.06,0,z,w,.28,.01,c);box(flag,0,0,z,.42,w,.01,c)
 }
 label(rider.root,'god tur, hilsen Team Eitrem',2.56,3.7);
 label(rider.root,'Sander',2.13,1.9);
 const cars=[1,-1].map((dir,i)=>{
   const car=new T.Mesh(vehicle(i?'red':'van',i?0xdf2735:0x287ba7),bodyMat);root.add(car);
   const arm=new T.Group();car.add(arm);arm.position.set(.91,1.14,0);
   box(arm,.16,0,0,.38,.1,.1,0xe7ad83);box(arm,.34,.08,0,.11,.19,.12,0xe7ad83);
   box(arm,.34,.22,0,.045,.16,.045,0xe7ad83);
   const spray=Array.from({length:24},()=>box(car,0,0,0,.045,.045,.12,0x97e8ff));
   return {dir,car,arm,spray}
 });
 const island=api.sample(M.Ingeberg,0);
 const disk=new T.Mesh(own(new T.CylinderGeometry(7,7,.45,32)),own(new T.MeshBasicMaterial({color:0x649653})));
 disk.position.set(island.x+11,island.y+.1,island.z);root.add(disk);
 for(const [name,at] of Object.entries(M)){
   const p=api.sample(at,0),g=new T.Group();root.add(g);
   g.position.set(p.x+4.6*Math.cos(p.yaw),p.y,p.z-4.6*Math.sin(p.yaw));
   box(g,0,1,0,.1,2,.1,0x64748b);label(g,name,2.25,5)
 }
 const panel=document.createElement('div');
 panel.style.cssText='position:fixed;bottom:22%;left:50%;transform:translateX(-50%);z-index:85;background:#092640;color:white;padding:14px;border-radius:18px;text-align:center';
 panel.innerHTML='<strong>Gåsbu</strong>　<button>Gjenta bakken</button>　<button>Til Vikingskipet</button>';
 panel.hidden=true;document.body.append(panel);
 panel.children[1].onclick=()=>{if(trip){trip.hamarRepeat=true;panel.hidden=true}};
 panel.children[2].onclick=()=>{if(trip){trip.hamarHome=true;panel.hidden=true}};
 let next=0,meet=-100,owner;
 function update(time,s){
   const t=trip?.sec??time;
   if(owner!==trip){owner=trip;next=t+40+Math.random()*180;meet=-100}
   panel.hidden=!(trip&&state==='play'&&r.id==='hamar-gasbu'&&s>=M.Gåsbu-200&&s<M.Gåsbu&&!trip.hamarRepeat&&!trip.hamarHome);
   arena.visible=s<430||s>r.m-430;
   racers.forEach(({g,legs},i)=>{
     const [x,z,a]=oval(42+i*6+t*13.4,30+i*4);
     g.position.set(x,.18,z);g.rotation.y=a;
     legs.forEach((leg,j)=>leg.rotation.z=(j?1:-1)*(.35+.35*Math.sin(t*8+j*Math.PI)))
   });
   const outside=s>260&&s<r.m-260;
   if(outside&&t>next){meet=t;next=t+180+Math.random()*360}
   const dt=t-meet;rider.root.visible=outside&&dt>=0&&dt<18;
   if(rider.root.visible){
     const p=api.sample(s+3+dt*.7,.42);
     rider.root.position.set(p.x,p.y+.02,p.z);rider.root.rotation.set(Math.atan(p.grade||0),p.yaw,0,'YXZ');
     rider.update(t*9,0,9,t)
   }
   cars.forEach(({dir,car,arm,spray},i)=>{
     const period=i?31:46,cycle=Math.floor(t/period),gap=dir*((t%period)-7)*(i?22:8);
     car.visible=outside&&gap>-28&&gap<170&&s+gap>200&&s+gap<r.m-200;
     if(!car.visible)return;
     const p=api.sample(s+gap,dir===1?-.35:-1.9);
     car.position.set(p.x,p.y+.02,p.z);car.rotation.set(dir*Math.atan(p.grade||0),p.yaw+(i?Math.PI:0),0,'YXZ');
     arm.visible=!i&&cycle%4===1&&Math.abs(gap)<12;
     spray.forEach((o,j)=>{
       o.visible=!i&&cycle%3===2&&gap>0&&gap<16;
       if(o.visible){const f=(t*1.7+j/24)%1;o.position.set(.3+f*(1.4+j%5*.19),1.25+5*f*(1-f)-f,5*f-1)}
     })
   })
 }
 return {update,dispose(){panel.remove();rider.dispose()}}
}

export const registration=';const buildHamar='+hamarRoutes.toString()+';routes.push(buildHamar(false),buildHamar(true));\n';
export function installHamar(sub){
 sub('function routePhoto(r,i){','function routePhoto(r,i){if(r.hamar)return hamarCard(r,i);');
 sub('course.loop?r.m%course.m:r.m','course.loop?r.m%course.m:r.m-(r.hamarExtra||0)');
 sub('end=offset+c.m;', 'end=offset+c.m+(r.hamarExtra||0);');
 sub('const next=station(),current=activeLeg();',`if(c.hamar&&r.hamarRepeat&&station()>=c.hamar.Gåsbu){
   r.hamarExtra=(r.hamarExtra||0)+c.hamar.Gåsbu-c.hamar.Ingeberg;
   r.hamarRepeat=false;
 }
 const next=station(),current=activeLeg();`);
 sub('r.h+=next<d?', 'r.h+=c.hamar&&next<d?max(0,elevation(c,c.hamar.Gåsbu)-elevation(c,d))+max(0,elevation(c,next)-elevation(c,c.hamar.Ingeberg)):next<d?');
 sub('completed:!r.nav&&from===0&&r.m>=route.m','completed:!r.nav&&from===0&&r.m>=route.m+(r.hamarExtra||0)');
}
export function addHamarScene(src){
 const hook='function update(time,s,riders,trip){';
 if(!src.includes(hook)||!src.includes('api.scene.remove(root);'))throw Error('DRIV traffic changed');
 return hamarCard.toString()+'\n'+hamarLayer.toString()+'\n'+src.replace(hook,
 'const hamar=api.route.hamar?hamarLayer(T,api,root,own,vehicle,bodyMat):null;\n  '+hook+'\n    hamar?.update(time,s);')
 .replace('api.scene.remove(root);','hamar?.dispose();api.scene.remove(root);');
}
