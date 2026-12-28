'use strict';
// One source of truth. Coordinates in metres east / south / ASL. Each
// edge is authored once and is rideable (and reversible) across all tours.
const fs=require('node:fs'),assert=require('node:assert/strict'),path=require('node:path');
process.chdir(__dirname);
const out='../../Content/DrivData/Solerna/';
fs.mkdirSync(out,{recursive:true});
const {PI:p,sin,cos,hypot,round,abs,max,min}=Math;
const nodes=[], edges=[], routes=[], coast=[];
const q=x=>round(x*1000)/1000, mix=(a,b,t)=>a+(b-a)*t;
const polar=(r,a)=>[r*cos(a+p/2),r*sin(a+p/2)];
const at=(f,n=1000)=>Array.from({length:n+1},(_,i)=>f(i/n));
const dist=(a,b)=>hypot(b[0]-a[0],b[1]-a[1]);
function measure(arr){
 let ds=[0];for(let i=1;i<arr.length;i++)ds.push(ds[i-1]+dist(arr[i-1],arr[i]));
 return ds;
}
function node(name,xy,z){return nodes.push({name,x:q(xy[0]),y:q(xy[1]),z})-1;}
const pos=i=>[nodes[i].x,nodes[i].y];
function coastR(a){
 return 11500+900*sin(3*a-.4)+470*cos(5*a+.9)+590*sin(7*a+1.8)+280*cos(11*a)
 +175*sin(17*a+.4)+125*sin(24*a-1)+62*cos(35*a-.3)+30*sin(63*a)+10*sin(98*a);
}
const scale=80000/measure(at(t=>polar(coastR(2*p*t),2*p*t),45000)).at(-1);
const rim=a=>scale*coastR(a);
const coastPt=a=>polar(rim(a),a);
const innerR=a=>6580+sin(a)**2*(260*cos(5*a+.4)+185*sin(7*a+.6)+125*sin(11*a)-55*sin(16*a)+80*sin(19*a));
const coastNames=['Porto Sole','Cala Perla','Salina','Faro Azul','Costa Brava','Belmonte','Riva Alta','Punta Nera','Porto Nord','Isola Verde','Marea','Cala Luna','Levante','Arcadia','Las Palmas','Marina'];
const hills=['Limoneto','Vigna','Valle Rosa','Casale','Lago Blu','Cipressi','Piana','Oliva'];
const ring=['Alta Vista','Terrazza','San Luca','Pietra','Nido','Valle Oro','Bosco','Stella'];
const seaHeights=[8,12,7,23,55,32,39,66,12,28,46,8,13,26,29,7];
for(let i=0;i<16;i++)node(coastNames[i],coastPt(i*p/8),seaHeights[i]);
for(let i=0;i<8;i++){
 let a=i*p/4+.078+.022*sin(i*8);
 node(hills[i],polar(mix(rim(a),innerR(a),.46),a),[143,130,215,198,162,148,209,182][i]);
}
for(let i=0;i<8;i++)node(ring[i],polar(innerR(i*p/4),i*p/4),[449,378,465,514,438,386,501,421][i]);
for(let i=0;i<1440;i++){let a=i*p/720;coast.push(polar(rim(a)+100+50*cos(20*a-.5)+18*sin(55*a+1),a).map(q));}
// Round all four-way junctions on a level apron. Distribute elevation
// changes by distance, independently of bend density or traversal direction.
function edge(a,b,name,kind,xy,bumps=0,tunnelSpecs=[]){
 xy[0]=pos(a);xy[xy.length-1]=pos(b);
 let ds=measure(xy), total=ds.at(-1), n=round(total/2);
 let z0=nodes[a].z,z1=nodes[b].z,idx=0;
 const from=d=>d<18?0:d<48?(d-18)**2/60:d-33;
 let points=at(t=>{
   const length=total*t;
   while(idx<xy.length-2 && ds[idx+1]<length)idx++;
   const f=(length-ds[idx])/(ds[idx+1]-ds[idx]);
   let [x,y]=xy[idx].map((v,i)=>mix(v,xy[idx+1][i],f));
   const u=from(length)/(from(length)+from(total-length));
   let z=mix(z0,z1,u),dd=u*(total-66),dZ=z1-z0;
   const gain=abs(dZ)/(total-66);
   if(kind===3){
     z+=dZ/(2*p)*(.18*sin(4*p*u)/2+.12*sin(10*p*u)/5+.057*sin(38*p*u)/19);
   }else{
     const amp=min(bumps,max(0,(.106-gain)*total/15));
     z+=amp*(.62*(1-cos(2*p*u))+.34*(1-cos(6*p*u))+.13*(1-cos(10*p*u)));
     z+=min(.44,max(0,(.108-gain)*5))*sin(.019*dd)*sin(p*u)**2;
   }
   return [q(x),q(y),q(z)];
 },n);
 const tunnels=tunnelSpecs.map(([t,length])=>{let m=2*round(t*n-length/4);return [m,m+length]});
 return edges.push({a,b,name,kind,points,tunnels});
}
const outer=[],spoke=[],upper=[],village=[],inner=[],links=[];
for(let i=0;i<16;i++){
 let t=[2,6,10,14].includes(i)?[[.42,[286,468,670,354][(i-2)/4]]]:[];
 outer.push(edge(i,(i+1)%16,'Via Marina',0,at(u=>coastPt((i+u)*p/8)),[4,3,10,12,17,5,9,11,5,7,12,4,3,10,6,4][i],t));
}
function trail(a,b,name,k,w,h,ts=[]){
 let i=b>=24?b-24:b-16, odd=a<16&&a%2,top=b>=24;
 let mid=.078+.022*sin(i*8),A=i*p/4+(top?mid:odd?p/8:0),B=i*p/4+(top?0:mid);
 return edge(a,b,name,k,at(t=>{
   let v=w*(.66*sin((a%2?2:3)*p*t)+.39*sin(6*p*t)+.17*sin(11*p*t)+.04*sin(17*p*t))*sin(p*t)**1.25;
   let r=mix(top?.46:0,top?1:.46,t);
   let ang=mix(A,B,odd?t*t*(2-t):t)+v/9600;
   return polar(mix(rim(ang),innerR(ang),r),ang);
 }),h,ts);
}
for(let i=0;i<8;i++){
 spoke.push(trail(i*2,i+16,'Via '+hills[i],1,i%2?253:-200,10));
 upper.push(trail(16+i,i+24,'Salita di '+ring[i],2,i%2?-326:370,12,i===3||i===6?[[.54,440]]:[]));
 village.push(trail(2*i+1,16+i,'Strada '+coastNames[2*i+1],1,195,15));
 inner.push(edge(24+i,24+(i+1)%8,'Strada Panoramica',4,at(u=>{let a=(i+u)*p/4;return polar(innerR(a),a)}),27,[1,4,7].includes(i)?[[.59,612]]:[]));
}
// Terraced contour roads cut across the main approaches.
for(let i of [0,2,5,6]){
 let A=i*p/4+.078+.022*sin(i*8), B=(i+1)*p/4+.078+.022*sin((i+1)*8);
 links[i]=edge(16+i,17+i,'Via degli Ulivi',1,at(t=>{
   let a=mix(A,B,t), r=mix(rim(a),innerR(a),.46)-740*sin(p*t)+(127*sin(6*p*t)+60*sin(10*p*t))*sin(p*t);
   return polar(r,a);
 }),18);
}
// Two distinct summit faces. Smooth radial hairpins and traverse the
// ridges without ever crossing the other approach at a different height.
const summit=node('Monte Solerna',[0,0],2200), climb=[];
for(let f=0;f<2;f++){
 let angle=f*p, ini=24+4*f, start=innerR(angle);
 const mountain=(t)=>{
   let r=mix(start,0,t);
   let a=angle+5.75*(t+.18*t*(1-t))+.20*sin(15*p*t+f*2)*sin(p*t)**.65+.07*sin(29*p*t)*sin(p*t);
   // Lead in along the radius and run out in a straight line at the summit.
   let e=min(1,t/.087,(1-t)/.042);e=e*e*(3-2*e);
   a=mix(angle+(t<.5?0:5.75),a,e);
   return polar(r,a);
 };
 let mid=node(f?'Passo Nord':'Passo Sole',mountain(.32),f?1270:1285);
 let name=f?'Scala Nord':'Via del Sole';
 let arm=[edge(ini,mid,name,3,at(u=>mountain(u*.32),4000),0,[[.37,528]]),
          edge(mid,summit,name,3,at(u=>mountain(.32+.68*u),6800),0,[[.31,318],[.68,238]])];
 climb.push(arm);
}
const [ps,pn]=[33,34];
let aa=i=>Math.atan2(nodes[i].y,nodes[i].x)-p/2;
let ra=i=>hypot(...pos(i));
let ridge=edge(ps,pn,'Galleria delle Stelle',2,at(t=>{
 let end=aa(pn);while(end<aa(ps)) end+=p*2;
 let a=mix(aa(ps),end,t), r=mix(ra(ps),ra(pn),t)-7400*t*Math.exp(-t*45)+sin(p*t)*(45*sin(19*p*t)+136*sin(5*p*t));
 return polar(r,a);
},3200),62,[[.2,820],[.53,1400],[.85,564]]);
const rev=arr=>arr.slice().reverse().map(x=>-x);
const get=i=>edges[abs(i)-1];
function route(title,type,description,ids){
 let xyz=[], last=-1,gain=0;
 for(let id of ids){
   let {a,b,points}=get(id);
   if(id<0){[a,b]=[b,a];points=points.slice().reverse()}
   if(last>=0){assert.equal(a,last);xyz.pop()}
   xyz.push(...points); last=b;
 }
 for(let i=1;i<xyz.length;i++)gain+=max(0,xyz[i][2]-xyz[i-1][2]);
 let free=!routes.length;
 routes.push({id:11+routes.length,title,type,description,path:ids,length:free?0:2*(xyz.length-1),ascent:free?0:round(gain)});
}
route('Free Ride','Fritt valg','Start i Porto Sole. Velg vei med talltastene og snu i neste kryss med U.',outer);
route('Øya rundt','Kyst','Én runde langs hele kysten fra Porto Sole, med havet på venstre side.',outer);
let south=[spoke[0],upper[0],...climb[0]], north=[spoke[4],upper[4],...climb[1]];
route('Monte Solerna','Fjell','Fra havna i Porto Sole til observatoriet på 2 200 moh.',south);
route('Perlerunden','Småkupert','Forbi stranda i Cala Perla og opp i sitruslundene ved Limoneto.',[outer[0],village[0],-spoke[0]]);
route('Panorama','Kupert','Hele den indre fjellveien fra Alta Vista, med utsikt mot havet.',inner);
route('Nordveggen','Fjell','Start i Porto Nord og følg nordsiden til toppen på 2 200 moh.',north);
route('Olivenveien','Kupert','Fra Marea til Las Palmas over åsene. Retur langs østkysten.',[spoke[5],links[5],links[6],-spoke[7],...rev(outer.slice(10,14))]);
route('Stjernepasset','Fjell','Fra San Luca via begge fjellpassene og den lange tunnelen tilbake.',[-inner[1],-inner[0],climb[0][0],ridge,-climb[1][0],-inner[3],-inner[2]]);
route('Hav til hav','Fjell','Over Monte Solerna fra sør til nord. Følg vestkysten hjem.',[...south,...rev(north),...rev(outer.slice(0,8))]);
route('Vestkysten','Kupert','Fra Faro Azul via gårdene i vest til Punta Nera og fyrveien hjem.',[outer[3],spoke[2],links[2],-village[3],...rev(outer.slice(3,7))]);
const bytes=[];
const num=x=>{assert(Number.isInteger(x));let b=Buffer.alloc(4);b.writeInt32LE(x);bytes.push(b)};
const str=s=>{let b=Buffer.from(s);num(b.length);bytes.push(b)};
num(0x314e4c53);num(nodes.length);num(edges.length);num(routes.length);
for(const n of nodes)str(n.name);
let worst=0,road=0,tunnelTotal=0;
for(const [i,e] of edges.entries()){
 num(e.a);num(e.b);num(e.kind);str(e.name);num(e.tunnels.length);
 for(let [x,y] of e.tunnels){assert(x>40&&y<(e.points.length-1)*2-40);num(x/2);num(y/2);tunnelTotal+=y-x}
 num(e.points.length);let g=0;
 for(let j=0;j<e.points.length;j++){
   let pt=e.points[j];pt.forEach(x=>num(round(x*1000)));
   if(!j)continue;
   assert(abs(2-dist(pt,e.points[j-1]))<.018);
   g=max(g,abs(pt[2]-e.points[j-1][2])*50);
 }
 if(g>12 || e.kind===3) console.log(i+1,e.name,(e.points.length-1)*2,q(g)+'%');
 worst=max(worst,g);road+=2*(e.points.length-1);
}
for(let r of routes){str(r.title);num(r.length);num(r.ascent);num(r.path.length);r.path.forEach(num)}
const pick=(a,step)=>a.filter((_,i)=>i%step===0||i===a.length-1);
const menu=routes.map(({path,...r})=>{
 const pts=path.flatMap(i=>i<0?get(i).points.slice().reverse():get(i).points);
 let xyz=at(t=>pts[round(t*(pts.length-1))],500);
 return {...r,xyz,...(r.id===11?{networkMetres:road,lines:edges.map(e=>pick(e.points,32).map(p=>p.slice(0,2)))}:{})};
});
console.table(routes.map(({id,title,length,ascent})=>({id,title,length,ascent})));
console.log({road,worst:q(worst),nodes:nodes.length,edges:edges.length,tunnels:edges.flatMap(e=>e.tunnels).length,tunnelTotal});
fs.writeFileSync(out+'roads.bin',Buffer.concat(bytes));
fs.writeFileSync(out+'menu.json',JSON.stringify(menu));
fs.writeFileSync('network.json',JSON.stringify({nodes,edges,routes,coast}));
