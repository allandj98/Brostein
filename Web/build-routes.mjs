// Rebuild the offline HTML bundle from the same riding lines and photographs
// as the Windows version. Run node Web/build-routes.mjs from any directory.
// The inactive island profiles are held in archive/solerna-routes.json.
// Keys 2–10 belong to these old rides permanently, including in local diaries.
import assert from 'node:assert/strict';
import {readFileSync,writeFileSync} from 'node:fs';
import {join,resolve} from 'node:path';
import {alpineHud} from './alpine-hud.mjs';
import {buildClimbs} from './mountains/routes.mjs';
const root=resolve(import.meta.dirname,'..');
const target=join(import.meta.dirname,'DRIV-Nett.html');
const archive=JSON.parse(readFileSync(join(import.meta.dirname,'archive/solerna-routes.json'),'utf8'));
const photos=join(root,'DRIV-UE-Kilde','RoutePhotos');
function z(id){
 const world=id==='kongsveien'?'DRIV-Kongsveien':'DRIV-Beta';
 const csv=readFileSync(join(root,world,'Content','DrivData',id+'.csv'),'utf8');
 const points=csv.trim().split(/\r?\n/).map(row=>Number(row.split(',')[2]));
 assert.ok(points.length>1 && points.every(Number.isFinite), 'Bad elevation data for '+id);
 return points
}
function profile(values){
 const rise=values.slice(1).reduce((sum,v,i)=>sum+Math.max(0,v-values[i]),0);
 let peak=0;
 for(let j=0;j<values.length;j++){
  const a=Math.max(0,j-3),b=Math.min(values.length-1,j+3);
  peak=Math.max(peak,(values[b]-values[a])/(2*(b-a)));
 }
 return {m:(values.length-1)*2,h:Math.round(rise),peak:Math.min(.25,peak),z:values.map(v=>Math.round(v*10000)/10000)}
}
function tower(id){
 const line=z(id);
 return line.concat(z('tryvann-tarn').slice(1,212).map(v=>v+line.at(-1)))
}
const fjord=z('lysebotn');
const routes=[];
function add(key,id,n,nb,en,values=z(id),extra={}){
 routes.push({key,id,n,guide:[nb,en],...profile(values),...extra})
}
add(0,'tryvann','Tryvann',
 'Start ved Gressbanen. Hold igjen forbi Holmenkollbakken og spar krefter til de siste meterne opp til tårnet.',
 'Start at Gressbanen. Pace yourself past the ski jump and save something for the final push up to the tower.',tower('tryvann'));
add(1,'kongsveien','Kongsveien',
 'Fra Operaen følger du Kongsveien opp til Ekeberg. Ta med deg farten ned igjen til Bjørvika.',
 'From the Opera House, climb Kongsveien to Ekeberg before the descent back to Bjørvika.');
add(11,'sorkedalen','Sørkedalen – Tryvann',
 'Fra Bogstad går turen inn til Skansebakken og tilbake. Etter Olaf Bulls vei venter klatringen til Tryvannstårnet.',
 'Head from Bogstad to Skansebakken and back. Climb Olaf Bulls vei before the long ascent to Tryvann tower.',tower('sorkedalen'));
add(12,'maridalen','Maridalen – lang runde',
 'Fra Teknisk museum går runden til Skar og tilbake via Kirkeby. Ny runde starter automatisk. Avslutt fra pausemenyen.',
 'Ride from the Technical Museum to Skar and back via Kirkeby. Laps repeat automatically. Finish from the pause menu.',z('maridalen'),{en:'Maridalen - long loop',loop:true});
add(13,'ring3','Gressbanen – Maridalen',
 'Fra Gressbanen går spillets trasé gjennom Smestadtunnelen og Tåsentunnelen. Mål ved Teknisk museum.',
 'The virtual course heads from Gressbanen through the Smestad and Tåsen tunnels to the Technical Museum.');
add(14,'oslo-3-kings','Oslo 3 kings',
 'Klatre Olaf Bulls vei og Tryvann. Etter Ring 3 starter siste bakke ved Muselunden. Klokka stopper på Grefsenkollen.',
 'Climb Olaf Bulls vei and Tryvann. After Ring 3, the final climb starts at Muselunden. The clock stops on Grefsenkollen.',
 z('oslo-3-kings'),{back:profile(z('oslo-3-kings-retur')),peaks:[1304,10950,36074]});
add(15,'oslo-spesial','Oslo spesial',
 'Start ved Operaen. Kongsveien og Ekebergbakken kommer først, så Grefsenkollen og Tryvann. Mål på toppen av Olaf Bulls vei.',
 'Leave the Opera House for Kongsveien and Ekebergbakken. Climb Grefsenkollen and Tryvann before finishing atop Olaf Bulls vei.',
 z('oslo-spesial'),{back:profile(z('oslo-spesial-retur')),peaks:[3476,7248,21326,46244,56096]});
add(21,'dawn-patrol','Oslo Dawn Patrol',
 'Start ved Dildonissen. Klatre Kongsveien, ta runden om Kolbotn og Svartskog og følg Ingierstrand og Solveien tilbake.',
 'Start at Dildonissen. Climb Kongsveien, loop through Kolbotn and Svartskog and return via Ingierstrand and Solveien.',
 z('dawn-patrol'),{loop:true,peaks:[1936]});
add(16,'lysebotn-sirdal','Lysebotn – Sirdal',
 'Fra Lysefjorden går det bratt opp til Øygardstøl. Spar litt til bakkene over høyfjellet før du slipper deg ned til Sirdal.',
 'Start by Lysefjorden and climb steeply to Øygardstøl. Keep something in reserve for the high plateau before descending to Sirdal.',fjord);
add(17,'sirdal-lysebotn','Sirdal – Lysebotn',
 'Følg fjellveien fra Sirdal over høyfjellet. De siste kilometerne går ned hårnålssvingene mot Lysefjorden.',
 'Take the mountain road out of Sirdal. The last few kilometres wind down the hairpins to Lysefjorden.',fjord.slice().reverse());
add(18,'lysebotn-opp','Lysebotn Opp',
 'Hele klatringen fra fjorden til Øygardstøl på én tur. Finn en jevn rytme tidlig og hold den gjennom hårnålssvingene.',
 'Ride the climb from the fjord to Øygardstøl. Settle into a steady rhythm early and hold it through the hairpins.',fjord.slice(0,3751));
add(19,'ghettodromen','Ghettodromen',
 'En flat runde på 250 meter på Valle Hovin. Ta så mange runder du vil, og avslutt fra pausemenyen.',
 'Ride as many flat 250-metre laps at Valle Hovin as you like. Finish from the pause menu.',Array(126).fill(90),{track:true,loop:true});
add(20,'kopparen','Kopparen',
 'Fra Fosenhallen går turen via Botngård. Ved 4,67 km går asfalt over i grus, og det blir bratt opp mot toppen.',
 'Start at Fosenhallen and pass through Botngård. Asphalt gives way to gravel at 4.67 km before the steep climb to the top.',z('kopparen'),{gravelAt:4672});
// Keep the two-metre altitude samples for physics. Maps use ten-metre
// centreline samples, including the exact end of each road.
function columns(id){
 const world=id==='kongsveien'?'DRIV-Kongsveien':'DRIV-Beta';
 return readFileSync(join(root,world,'Content','DrivData',id+'.csv'),'utf8').trim().split(/\r?\n/).map(row=>row.split(','))
}
function xy(rows){
 return rows.filter((_,j)=>j%5===0||j===rows.length-1).map(([n,e])=>[Math.round(n*10)/10,Math.round(e*10)/10])
}
const nodes=columns('oslo-free-nodes').map(([,name])=>name);
const points=columns('oslo-free');
const worldLines={};
const edges=columns('oslo-free-edges').map(([i,a,b,tag,start,count])=>{
 const rows=points.slice(+start,+start + +count);
 worldLines[i]=rows;
 assert.equal(rows.length,+count);
 return {i:+i,a:+a,b:+b,tag,m:2*(count-1),xy:xy(rows),z:rows.map(p=>+p[2])}
});
const maps={};
for(const r of routes){
 if(r.track){
  maps[r.id]=xy(r.z.map((_,j)=>[40*Math.sin(2*Math.PI*j/125),-40*Math.cos(2*Math.PI*j/125)]));
  continue
 }
 const rows=columns(r.id.includes('lysebotn')?'lysebotn':r.id);
 if(r.id==='sirdal-lysebotn')rows.reverse();
 if(['tryvann','sorkedalen'].includes(r.id)){
  const [n,e]=rows.at(-1).map(Number);
  for(const [x,y] of columns('tryvann-tarn').slice(1,212))rows.push([n + +x,e + +y])
 }
 // The separate Kongsveien export has a local origin at the Opera House.
 if(r.id==='kongsveien')for(const row of rows){row[0]=Number(row[0])-4971.665;row[1]=Number(row[1])+4259.7872}
 maps[r.id]=xy(rows.slice(0,r.z.length));
 if(!/lysebotn|kopparen/.test(r.id))worldLines[r.id]=rows;
 assert.equal(maps[r.id].length,Math.ceil(r.m/10)+1);
 if(r.back){
  const id=r.id+'-retur';
  worldLines[id]=columns(id);
  maps[id]=xy(worldLines[id])
 }
}
// Project the shared Oslo survey onto the road axis. Keep both passes on an
// out-and-back course, avoiding duplicate props on neighbouring samples.
const cells=new Map(),buildingCells=new Map(),cell=(x,y)=>Math.floor(x/100)*10000+Math.floor(y/100);
function readScenery(id){
 cells.clear();buildingCells.clear();
 const halfWidths=[];
 for(const line of readFileSync(join(root,'DRIV-Beta','Content','DrivData',id+'-scene.csv'),'utf8').split(/\r?\n/)){
  if(!line||line.startsWith('19,'))continue;
  if(line.startsWith('0,')){
   const [,,i,w]=line.split(',');
   halfWidths[+i]=Number(w);
   continue
  }
  const p=line.split(','),k=Number(p[0]),x=Number(p[1]),y=Number(p[2]);
  if(![1,2,3,4,5,6,7,10,13,15,20,21,24,30].includes(k))continue;
  const key=cell(x,y);
  const index=k>=4&&k<=7?buildingCells:cells;
  if(!index.has(key))index.set(key,[]);
  index.get(key).push({x,y,k,yaw:+p[4],w:+p[5],depth:+p[6],h:+p[7],name:(p[8]||'').replace(/[<>&]/g,'')})
 }
 return halfWidths;
}
function places(path,range=94){
 const hits=[],recent=new Map(),lastVisit=new Map(),buildingRadius=Math.ceil((range+10)/100);
 for(let i=0;i<path.length-1;i++){
  const [x,y]=path[i],dx=path[i+1][0]-x,dy=path[i+1][1]-y,len=Math.hypot(dx,dy);
  if(len<1)continue;
  for(let a=-1;a<=1;a++)for(let b=-1;b<=1;b++){
   for(const p of cells.get(cell(x,y)+10000*a+b)||[]){
    const u=p.x-x,v=p.y-y,s=(dx*u+dy*v)/len,d=(dx*v-dy*u)/len;
    if(s<0||s>=len||Math.abs(d)>94||Math.abs(d)<3.55)continue;
    const prev=recent.get(p);
    if(prev&&i*10-prev[0]<220){
     if(Math.abs(prev[1])<Math.abs(d))continue;
     prev[2]=0
    }
    const row=[i*10+Math.round(s),Math.round(d*2)/2,p.k];
    if(p.k===20)row.push(Math.round(p.w),Math.round(p.h));
    if(p.k===10)row.push(p.w);
    if(p.k===13||p.k===24||p.k===30)row.push(p.name);
    hits.push(row);recent.set(p,row)
   }
  }
  // A footprint on the outside of a bend may project past both adjacent
  // segments. Test their end points too, keeping the closest point per pass.
  for(let a=-buildingRadius;a<=buildingRadius;a++)for(let b=-buildingRadius;b<=buildingRadius;b++){
   for(const p of buildingCells.get(cell(x,y)+10000*a+b)||[]){
    const u=p.x-x,v=p.y-y,s=Math.max(0,Math.min(len,(dx*u+dy*v)/len));
    const dist=Math.hypot(u-dx*s/len,v-dy*s/len);
    if(dist>range||dist<3.55)continue;
    // Keep one nearest point while the building remains in range around
    // a bend. A later, separate visit can show it on the return journey.
    const prev=recent.get(p),last=lastVisit.get(p);
    lastVisit.set(p,i);
    if(prev&&i-last<6){
     if(Math.abs(prev[1])<=dist)continue;
     prev[2]=0
    }
    // Scene yaw follows the long axis, unlike the named-shop survey.
    const angle=p.yaw-Math.atan2(dy,dx),c=Math.abs(Math.cos(angle)),t=Math.abs(Math.sin(angle));
    const w=Math.round(c*p.w+t*p.depth),depth=Math.round(c*p.depth+t*p.w);
    const offset=Math.sign(dx*v-dy*u||1)*dist;
    const row=[i*10+Math.round(s),offset,p.k,w,Math.round(p.h),depth];
    hits.push(row);recent.set(p,row)
   }
  }
 }
 for(const row of hits)if(row[2]>=4&&row[2]<=7)row[1]=Math.round(row[1]*2)/2;
 return hits.filter(p=>p[2]).sort((a,b)=>a[0]-b[0])
}
const art={};
readScenery('oslo-free');
for(const e of edges)art[e.i]=places(e.xy);
for(const [id,path]of Object.entries(maps))if(!/lysebotn|kopparen|ghettodromen/.test(id))art[id]=places(path);
add(22,'oslo-free','Oslo Free Ride',
 'Velg startsted og retning i hvert kryss. Snu når du vil. Avslutt fra pausemenyen.',
 'Pick a starting point and choose a road at each junction. Turn around any time. Finish from the pause menu.',
 edges[0].z,{free:true,comingSoon:true,loop:true,network:edges.reduce((m,e)=>m+e.m,0)});
const widths=readScenery('enebakk'),raceLine=columns('enebakk').map(row=>row.map(Number));
maps.enebakk=xy(raceLine);
worldLines.enebakk=raceLine;
art.enebakk=places(maps.enebakk,181);
// Signs can stand outside a bend at the junction between two map segments.
// Use the nearest full-resolution road sample to keep all the village names.
const towns=[];
for(const group of cells.values())for(const p of group){
 if(p.k!==24)continue;
 let at=0,best=Infinity;
 for(let j=0;j<raceLine.length;j++){
  const [x,y]=raceLine[j],d=(x-p.x)**2+(y-p.y)**2;
  if(d<best){best=d;at=2*j}
 }
 towns.push([at,p.name])
}
const signStops=new Set(columns('enebakk-stops').map(([s])=>Number(s)));
const roadside=columns('enebakk-roadside').map(([kind,station,offset,yaw,...rest],i)=>{
 const at=Number(station),side=Number(offset),heading=Number(yaw),label=rest.join(',').replace(/[<>]/g,'').trim();
 if(!['bus','place','municipality','sport','food','shop','metro'].includes(kind)||
    ![at,side,heading].every(Number.isFinite)||at<0||at>2*(raceLine.length-1)||!label)
  throw new Error('Invalid enebakk-roadside.csv row '+(i+1));
 return {kind,at,side,heading,label,signOnly:kind==='bus'&&signStops.has(at)}
}).sort((a,b)=>a.at-b.at);
for(const {kind,at,side,label} of roadside){
 if(kind!=='place')continue;
 const name=label.toUpperCase();
 const j=towns.findIndex(([,l,offset])=>offset===undefined&&l.toUpperCase()===name);
 if(j>=0)towns[j]=[at,name,side];
 else towns.push([at,name,side])
}
// The race survey supersedes old, approximate scene plates at junctions.
for(let i=towns.length-1;i>=0;i--){
 const [at,,offset]=towns[i];
 if(offset===undefined&&roadside.some(m=>['municipality','place'].includes(m.kind)&&Math.abs(at-m.at)<30))towns.splice(i,1)
}
towns.sort((a,b)=>a[0]-b[0]);
add(23,'enebakk','Enebakk Rundt',
 'Bilfri konkurranseløype fra Skullerud via Lørenskog og Enebakk. Spar krefter til bakkene mot mål på Skullerud.',
 'A car-free race from Skullerud via Lørenskog and Enebakk. Save energy for the climbs before the finish at Skullerud.',
 raceLine.map(p=>p[2]),{race:true,solo:true,towns,widths,roadside});
assert.equal(widths.length,routes.at(-1).z.length);
assert.ok(Array.from(widths).every(w=>w>2.5&&w<5));
// Named buildings come from a shared survey. Search both traversals of a
// road, including bends where neither adjacent segment projects inside itself.
cells.clear();
for(const [kind,x,y,z,yaw,width,depth,height,...tail]of columns('oslo-places')){
 const label=tail.join(',').replace(/[<>]/g,'').trim();
 const [n,e,h,angle,w,d,rise]=[x,y,z,yaw,width,depth,height].map(Number);
 assert.ok(+kind===31&&label&&[n,e,h,angle,w,d,rise].every(Number.isFinite));
 const key=cell(n,e);
 if(!cells.has(key))cells.set(key,[]);
 cells.get(key).push({n,e,h,angle,w,d,rise,label})
}
// Lower Tryvann's additional residential footprints use the same signed
// lateral offset as the roadside camera. Convert once to the common frame.
for(const row of columns('tryvann-lots')){
 const [at,offset,w,d]=row.map(Number),path=worldLines.tryvann,i=at/2;
 if(!path[i]||!at)continue;
 const a=path[Math.max(0,i-1)],b=path[i+1];
 const t=Math.atan2(b[1]-a[1],b[0]-a[0]);
 const n=+path[i][0]-Math.sin(t)*offset,e=+path[i][1]+Math.cos(t)*offset;
 const key=cell(n,e);
 if(!cells.has(key))cells.set(key,[]);
 cells.get(key).push({n,e,w,d,villa:true})
}
for(const [id,path]of Object.entries(worldLines)){
 const visits=new Map();
 const radius=id==='enebakk'?3:1;
 for(let i=0;i<path.length;i++){
  const n=+path[i][0],e=+path[i][1],key=cell(n,e);
  for(let a=-radius;a<=radius;a++)for(let b=-radius;b<=radius;b++){
   for(const p of cells.get(key+10000*a+b)||[]){
    const dist=(p.n-n)**2+(p.e-e)**2;
    const rural=radius===3&&p.e>19000&&/^(SK|SV):/.test(p.label);
    if(dist>(p.villa?65:rural?260:98)**2)continue;
    if(!visits.has(p))visits.set(p,[]);
    const passes=visits.get(p),last=passes.at(-1);
    if(!last||i-last.i>112)passes.push({i,dist});
    else if(dist<last.dist){last.i=i;last.dist=dist}
   }
  }
 }
 const named=[],extras=[];
 for(const [p,passes]of visits)for(const {i,dist}of passes){
  const start=path[Math.max(0,i-3)],end=path[Math.min(i+3,path.length-1)];
  const heading=Math.atan2(end[1]-start[1],end[0]-start[0]);
  const n=p.n-path[i][0],e=p.e-path[i][1],dir=Math.sign(e*Math.cos(heading)-n*Math.sin(heading));
  if(!dir||Math.abs(n*Math.cos(heading)+e*Math.sin(heading))>19)continue;
  const offset=dir*Math.round(2*Math.sqrt(dist))/2;
  if(p.villa){
   if(dist<11.5**2)continue;
   const near=([at,x,k])=>k>=4&&k<=7&&Math.abs(at-2*i)<10&&Math.abs(x-offset)<10;
   if(!art[id].some(near)&&!extras.some(near))extras.push([2*i,offset,4,Math.round(p.w),p.w*p.d>150?6:4,Math.round(p.d)]);
   continue
  }
  // Survey yaw points out of the facade, i.e. along the depth axis.
  const c=Math.abs(Math.cos(p.angle-heading)),s=Math.abs(Math.sin(p.angle-heading));
  const w=Math.round(s*p.w+c*p.d),d=Math.round(c*p.w+s*p.d);
  const ground=Number(path[i][2])+(id==='tryvann'?139.5:0);
  const alt=id==='tryvann'&&i>=2796?0:Math.round(p.h-ground);
  named.push([2*i,offset,31,p.label,w,d,Math.round(p.rise),alt]);
 }
 // Replace ordinary survey buildings at the same footprint. Retain nearby
 // nature, except trunks in the front wall itself or directly in a doorway.
 const covered=new Map();
 for(const p of named){
  const radius=Math.min(38,Math.max(12,p[4]/2+6));
  for(let k=Math.floor((p[0]-radius)/10);k<=Math.floor((p[0]+radius)/10);k++){
   if(!covered.has(k))covered.set(k,[]);
   covered.get(k).push(p)
  }
 }
 art[id]=art[id].concat(extras).filter(([m,x,k])=>(k>7&&k!==21&&k!==15)||!(covered.get(Math.floor(m/10))||[]).some(p=>
  x*p[1]>0&&Math.abs(x-p[1])<Math.max(9,p[5]/2+6)&&Math.abs(m-p[0])<Math.max(9,p[4]/2+4)
 )).concat(named).sort((a,b)=>a[0]-b[0]);
}
// The alpine routes use local coordinates and separate terrain rasters.
// Do not intersect these roads with the shared Oslo scenery database.
for(const {id,name,key,nb,en,points,alpine,dem} of buildClimbs()){
 const xy2=points.map(([n,e])=>[Math.round(n*100)/100,Math.round(e*100)/100]);
 const heights=points.map(p=>p[2]);
 maps[id]=xy(points);
 add(key,id,name,nb,en,heights,{alpine:{...alpine,xy:xy2},dem});
 const route=routes.at(-1);
 assert.equal(maps[id].length,Math.ceil(route.m/10)+1);
 if(process.argv.includes('--alpine-cards')){
   const {renderCards}=await import('./mountains/cards.mjs');
   renderCards(route);
 }
}
const html=readFileSync(target,'utf8');
const pattern=/\/\/ BEGIN GENERATED NORWAY[\s\S]*?\/\/ END GENERATED NORWAY/;
assert.match(html,pattern);
const graph='const cityGraph='+JSON.stringify({nodes,edges,maps,art})+';';
if(process.argv.includes('--race-photos')){
 const {renderRace}=await import('./race-photos.mjs');
 const script=html.replace(pattern,()=>['const routes='+JSON.stringify(routes.map(r=>({...r,shots:[]})))+';',
  graph,'const musicSrc="",photos={},archivedNames={};'].join('\n'));
 renderRace(script);
}
const images={};
for(const r of routes){
 r.shots=[1,2].map(i=>{
  const key=r.id+'-'+i;
  // Keep the embedded web build reproducible when desktop artwork changes independently.
  const previewDir=['enebakk','ghettodromen','hamar-gasbu'].includes(r.id)?join(import.meta.dirname,'route-archive'):photos;
  const bytes=readFileSync(join(r.alpine?join(import.meta.dirname,'mountains'):r.race?import.meta.dirname:previewDir,key+'.jpg'));
  assert.equal(bytes.readUInt16BE(0),0xffd8);
  images[key]=bytes.toString('base64');
  return key
 })
}
assert.equal(new Set(Object.values(images)).size,routes.length*2);
const retired=Object.fromEntries(archive.map((r,i)=>[i+2,{n:r.n,en:r.en}]));
for(const r of routes)assert.ok(!(r.key in retired));
const song=readFileSync(join(import.meta.dirname,'Oslo.wav'));
assert.equal(song.toString('ascii',0,4),'RIFF','Expected a WAV container');
assert.equal(song.toString('ascii',8,12),'WAVE','Expected WAV audio');
assert.equal(song.readUInt32LE(4)+8,song.length,'Incomplete WAV file');
const musicSrc='data:audio/wav;base64,'+song.toString('base64');
const bundle=['// BEGIN GENERATED NORWAY','const routes='+JSON.stringify(routes)+';',
 graph,
 'const musicSrc='+JSON.stringify(musicSrc)+';',
 'const photos='+JSON.stringify(images)+';','const archivedNames='+JSON.stringify(retired)+';',
 '// END GENERATED NORWAY'].join('\n');
const rebuilt=alpineHud(html.replace(pattern,()=>bundle));
if(process.argv.includes('--check'))assert.ok(rebuilt===html,'Run node Web/build-routes.mjs to refresh the game data.');
else if(rebuilt!==html)writeFileSync(target,rebuilt);
console.log('Web Norway:',routes.length,'routes and',Object.keys(images).length,'photographs.');
