// Local north/east in metres, the same frame as the hillshade and mesh.
// All distances along the riding line use horizontal arc length, as in the
// rest of the game. Sampling on lane centres precedes the 2 m stationing.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
export const input=fn=>JSON.parse(readFileSync(new URL(fn,import.meta.url),'utf8'));
const {hypot,ceil,round,min,max,PI,cos,sin,atan2}=Math;
export const distance=(p,q)=>hypot(q[0]-p[0],q[1]-p[1]);
export const lerp=(a,b,u)=>a.map((x,i)=>x+(b[i]-x)*u);
export function frame(lat0,lon0){
  const east=111320*cos(lat0*PI/180);
  return ([lat,lon,z])=>[(lat-lat0)*111320,(lon-lon0)*east,z];
}
export function lengths(line){
  let d=0;return line.map((p,i)=>i?d+=distance(p,line[i-1]):0);
}
export function nearest(line,p,from=0,to=line.length){
  let best=Infinity,idx=-1;
  for(let i=max(0,from);i<min(line.length,to);i++){
    const gap=distance(line[i],p);
    if(gap<best){best=gap;idx=i}
  }
  assert.ok(idx>=0);
  return idx
}
export function at(line,distances,s){
  if(s<=0)return line[0];
  if(s>=distances.at(-1))return line.at(-1);
  let a=0,b=line.length-1;
  while(b>a+1){const c=(a+b)>>1;if(distances[c]>s)b=c;else a=c}
  return lerp(line[a],line[b],(s-distances[a])/(distances[b]-distances[a]));
}
export function resample(line,step=2){
  const ds=lengths(line),len=ds.at(-1),n=round(len/step);
  return Array.from({length:n+1},(_,i)=>at(line,ds,i*len/n));
}
export function average(values,radius){
  let sum=0,count=0;
  return values.map((_,i)=>{
    if(i===0){for(let k=0;k<=radius;k++){sum+=values[k];count++}}
    else {
      if(i+radius<values.length){sum+=values[i+radius];count++}
      if(i>radius){sum-=values[i-radius-1];count--}
    }
    return sum/count
  })
}
// Moving averages with linearly extended endpoints maintain the slope at the
// start and finish. Keep detail in tight hairpins by smoothing at 1 m first.
export function smooth(values,r){
  if(!r)return values;
  const extended=values.slice(1,r+1).reverse().map(n=>2*values[0]-n)
    .concat(values,values.slice(-1-r,-1).reverse().map(n=>2*values.at(-1)-n));
  return average(extended,r).slice(r,-r)
}
export function rideLine(poly){
  const points=resample(poly,1);
  for(let axis=0;axis<2;axis++){
    const values=points.map(p=>p[axis]);
    const a=smooth(smooth(values,4),3);
    for(let i=0;i<points.length;i++)points[i][axis]=a[i];
  }
  return resample(points)
}
// Group local heading reversals by station, so one 180° bend cannot generate
// two numbers. Use a separate short baseline for the centre of a wide bend.
export function detectBends(points,angle=111){
  const direction=(a,b)=>atan2(b[1]-a[1],b[0]-a[0]);
  const turn=(i,j)=>{
    const a=direction(points[i-j],points[i]),b=direction(points[i],points[i+j]);
    return Math.abs(atan2(sin(b-a),cos(b-a)))*180/PI;
  };
  const bends=[];
  for(let i=33;i<points.length-33;i++){
    const wide=turn(i,32);
    if(wide<angle)continue;
    const tight=turn(i,13),score=.6*wide+.4*tight,last=bends.at(-1);
    if(last&&i-last.i<39&&score<=last.score)continue;
    if(last&&i-last.i<39)bends.pop();
    bends.push({i,s:i*2,wide:round(wide),tight:round(tight),score});
  }
  return bends
}
export function report(line){
  const ds=lengths(line);
  const f=n=>Math.round(n*10)/10;
  const bands=[];
  for(let i=0;i<=ds.at(-1);i+=500)bands.push(f(at(line,ds,i)[2]));
  return {length:round(ds.at(-1)),start:line[0].map(f),finish:line.at(-1).map(f),bands}
}
export function testRide(points,watts,kg=90){
  const dt=.1,mass=kg+9.6;
  let v=0,m=0,t=0;
  while(m<(points.length-1)*2&&t<15000){
    const i=round(m/2),a=max(0,i-3),b=min(i+3,points.length-1);
    const g=(points[b][2]-points[a][2])/((b-a)*2);
    const drag=9.80665*(kg+8)*(g+.004)/Math.hypot(1,g)+.5*1.21*.34*v*v;
    const free=v-dt*drag/mass;
    const drive=v<1.25?.5*(free+Math.sqrt(free*free+4*dt*watts*.972/mass)):v;
    const next=max(0,min(36,v+dt*max(-5.2,min(3.5,(watts*.972/drive-drag)/mass))));
    m+=.5*(v+next)*dt;v=next;t+=dt
  }
  return round(t)
}
// A compact turnaround at the end of an out-and-back. The two branches
// widen within the last 70 m instead of making the rider flip 180° in place.
export function turnAround(line,radius=10){
  const ds=lengths(line),end=ds.at(-1),start=end-radius-64;
  const base=at(line,ds,start),nose=at(line,ds,end);
  const a=atan2(nose[1]-base[1],nose[0]-base[0]),c=cos(a),d=sin(a);
  function point(forward,side,z){
    return [base[0]+c*forward-d*side,base[1]+d*forward+c*side,z]
  }
  const branch=sign=>Array.from({length:33},(_,i)=>{
    const t=i/32;
    return point(t*64,sign*radius*t*t*(3-2*t),base[2]+t*(nose[2]-base[2]))
  });
  const arc=Array.from({length:23},(_,i)=>{
    const theta=(i+1)*PI/24;
    return point(64+radius*sin(theta),radius*cos(theta),nose[2])
  });
  const lead=line.filter((_,i)=>ds[i]<start);
  return [...lead,...branch(1),...arc,...branch(-1).reverse(),...lead.slice().reverse()]
}
export function profileHeight(line,limit=.162){
  const points=rideLine(line);
  let heights=points.map(p=>p[2]);
  assert.ok(heights.every(Number.isFinite));
  // Suppress isolated DTM/bridge outliers before filtering gradients.
  heights=heights.map((h,i,arr)=>{
    const values=arr.slice(max(0,i-6),i+7).sort((a,b)=>a-b);
    const median=values[values.length>>1];
    return Math.abs(median-h)>1.5?median:h
  });
  for(let j=0;j<5;j++){
    for(let i=1;i<heights.length;i++){
      const next=heights[i],last=heights[i-1];
      const residual=(next-last)-max(-2*limit,min(2*limit,next-last));
      heights[i]-=residual*.5;heights[i-1]+=residual*.5;
    }
    heights=smooth(heights,j<2?7:5)
  }
  for(let i=0;i<points.length;i++)points[i][2]=Math.round(heights[i]*1e4)/1e4;
  return points;
}
