// node build.cjs         rebuild roads, catalogue and timing report
// node build.cjs --test  validate and ride the existing CSV files
// No third-party dependencies. Mirrors DrivGameMode.cpp and DrivRide.cpp.
'use strict';
const fs=require('node:fs');
const path=require('node:path');
const assert=require('node:assert/strict');
const {plans,design}=require('./design.cjs');
const folder=path.resolve(__dirname,'../../Content/DrivData/Solara');
const {max,min,abs,sqrt,round}=Math;
const clamp=(n,lo,hi)=>max(lo,min(hi,n));
const fmt=n=>Number(n.toFixed(3));

function lane({x,y,z}) {
  const end=x.length-1, u=x.slice(), v=y.slice();
  for(let i=0;i<=end;i++) {
    const a=max(0,i-1), b=min(end,i+1);
    const dx=x[b]-x[a],dy=y[b]-y[a],w=1.52/sqrt(dx*dx+dy*dy);
    u[i]-=w*dy;
    v[i]+=w*dx;
  }
  // The constant crown correction cancels from all differences.
  return {u,v,z,end};
}

function at(a,s) {
  const t=s*.5, i=clamp(Math.floor(t),0,a.length-2);
  return a[i]+(a[i+1]-a[i])*(t-i);
}

function curvature({u,v},s) {
  const x=at(u,s), y=at(v,s);
  const ax=x-at(u,s-5),ay=y-at(v,s-5),bx=at(u,s+5)-x,by=at(v,s+5)-y;
  return 2*abs(ax*by-ay*bx)/max(1,sqrt((ax*ax+ay*ay)*(bx*bx+by*by)*
    ((ax+bx)*(ax+bx)+(ay+by)*(ay+by))));
}

function ride(road,exact,samples=0) {
  const track=lane(road),{u,v,z,end}=track;
  const dt=exact?1/60:1/6;
  const m=90+9, power=220;
  let s=0,speed=0,steps=0,peak=0,gain=0,distance=0;
  const trace=[];
  while(s<2*end) {
    const a=max(0,s-9),b=min(2*end,s+9),g=(at(z,b)-at(z,a))/(b-a);
    if(samples && s>=trace.length*2*end/samples) {
      // Preserve actual timestamps through climbs and bends for the atlas.
      trace.push([at(road.x,s),at(road.y,s),at(z,s),100*g,steps*dt,speed*3.6,distance,s]);
    }
    const drag=m*9.80665*(g+.004)/sqrt(1+g*g)+.5*1.21*.34*speed*speed;
    let accel=(.972*power/max(1.25,speed)-drag)/(m+1.6);
    const dx=at(u,s+1)-at(u,s-1),dy=at(v,s+1)-at(v,s-1),dz=at(z,s+1)-at(z,s-1);
    const scale=clamp(sqrt(dx*dx+dy*dy+dz*dz)*.5,.70,1.30);
    if(exact && speed>4) {
      let limit=24;
      for(let ahead=0;ahead<=110;ahead+=2) {
        const k=curvature(track,s+ahead);
        if(k>=.007) limit=min(limit,sqrt(3.8/k+2*2.35*ahead*.85));
      }
      accel=min(accel,3*(limit-speed));
    }
    speed=clamp(speed+dt*clamp(accel,-5.2,3.5),0,24);
    const prev=s;
    s=min(s+speed*dt/scale,2*end);
    distance+=(s-prev)*scale;
    gain+=max(0,at(z,s)-at(z,prev));
    peak=max(peak,speed);
    if(++steps*dt>20000) throw Error('Ride did not finish');
  }
  if(samples) return trace.concat([[road.x[end],road.y[end],z[end],
    100*(z[end]-at(z,s-9))/9,steps*dt,speed*3.6,distance,s]]);
  return {seconds:fmt(steps*dt),riddenM:fmt(distance),climbedM:fmt(gain),maxKmh:fmt(peak*3.6)};
}

function csv({x,y,z}) {
  const rows=[];
  for(let i=0;i<x.length;i++)
    rows.push([x[i].toFixed(4),y[i].toFixed(4),z[i].toFixed(5)].join(','));
  return rows.join('\n')+'\n';
}

function read(data) {
  const rows=data.trimEnd().split(/\r?\n/);
  const x=new Float64Array(rows.length), y=x.slice(), z=x.slice();
  rows.forEach((row,i)=>{
    const a=row.split(',').map(Number);
    assert(a.length===3&&a.every(Number.isFinite),'Invalid CSV positions');
    [x[i],y[i],z[i]]=a;
  });
  return {x,y,z};
}

function calibrate(p) {
  // First solve at reduced frequency with no braking. Refine by secant
  // steps using the full game simulation and the serialized coordinates.
  const target=p.hours*3600;
  let a=18000,b=150000;
  while(b-a>2) {
    const d=round((a+b)/4)*2;
    if(ride(design(p,d),false).seconds<target) a=d;
    else b=d;
  }
  const residual=d=>ride(design(p,d),false).seconds-target;
  const margin=1000, slope=(residual(b+margin)-residual(b-margin))/(2*margin);
  assert(slope>0);
  let length=b,best=null;
  const seen=new Set();
  for(let step=0;step<8 && !seen.has(length);step++) {
    seen.add(length);
    const data=csv(design(p,length));
    const stats=ride(read(data),true);
    const error=stats.seconds-target;
    if(!best||abs(error)<abs(best.error)) best={length,error,data,stats};
    if(abs(error)<=.15) break;
    length=round((length-error/slope)/2)*2;
  }
  return best;
}

function validate(p,data,stats) {
  const road=read(data);
  const {x,y,z}=road;
  const lengthM=2*(x.length-1), shape=design(p,lengthM);
  assert.equal(data.replace(/\r/g,'')===csv(shape),true,'Stale geometry for '+p.name);
  const track=lane(road);
  let gain=0,k=0,maxGrade=-1,minGrade=1;
  for(let i=1;i<x.length;i++) {
    // A strictly monotone projection proves the road cannot cross itself.
    assert(p.group==='alpine'?y[i]<y[i-1]:x[i]>x[i-1]);
    assert(abs(Math.hypot(x[i]-x[i-1],y[i]-y[i-1])-2)<.0002);
    assert(abs(z[i]-z[i-1])<.32);
    gain+=max(0,z[i]-z[i-1]);
    const a=max(0,2*i-9),b=min(lengthM,2*i+9),g=(at(z,b)-at(z,a))/(b-a);
    maxGrade=max(maxGrade,g);
    minGrade=min(minGrade,g);
    k=max(k,curvature(track,2*i-1),curvature(track,2*i));
  }
  const rise=stats||ride(road,true);
  assert(abs(gain-p.gain)<.01);
  assert(abs(rise.climbedM-p.gain)<.01);
  assert(abs(rise.seconds-p.hours*3600)<.5,'Time out of tolerance for '+p.name);
  assert(1/k>({coast:145,hills:69,alpine:40})[p.group]);
  return {id:p.id,name:p.name,hours:p.hours,lengthM,gainM:p.gain,...rise,
    minGradePct:fmt(minGrade*100),maxGradePct:fmt(maxGrade*100),minRadiusM:fmt(1/k),
    startM:fmt(z[0]),finishM:fmt(z.at(-1)),minZ:fmt(min(...z)),maxZ:fmt(max(...z)),
    halfWidthM:fmt(max(...x)),halfDepthM:fmt(max(...y)),hairpinsM:shape.hairpinsM};
}

module.exports={ride,read,lane,curvature,at,csv};
if(require.main===module) {
const test=process.argv.includes('--test');
const files=new Map(),report=[];
for(const p of plans) {
  const name=path.join(folder,p.id+'.csv');
  const {data,stats}=test?{data:fs.readFileSync(name,'utf8')}:calibrate(p);
  const result=validate(p,data,stats);
  files.set(name,data);
  report.push(result);
  console.log(JSON.stringify(result));
}
const index=report.map(r=>[r.id,r.name,r.hours,r.lengthM,r.gainM,r.seconds].join(',')).join('\n')+'\n';
files.set(path.join(folder,'index.csv'),index);
files.set(path.join(__dirname,'summary.json'),JSON.stringify(report,null,2)+'\n');
if(!test) fs.mkdirSync(folder,{recursive:true});
for(const [file,content] of files) {
  if(test) assert.equal(fs.readFileSync(file,'utf8').replace(/\r/g,''),content);
  else fs.writeFileSync(file,content);
}
console.log(test?'OK: 9 rides from disk at 60 Hz':'Wrote 9 roads, catalogue and timing report');
}
