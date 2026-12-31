// Station projection for one room. Match the same physical carriageway, not
// equal kilometres, map pixels or the straight-line distance across a switchback.
import { existsSync, readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { courses } from './protocol.mjs';

const offsets = new Map([['tryvann',0],['sorkedalen',22836],['oslo-3-kings',4938],['oslo-spesial',40232]]);
const tours = new Set(['oslo-3-kings','oslo-spesial']);
const clamp=(v,a,b)=>Math.max(a,Math.min(v,b));

function loadLine(dir, route) {
  // Only built-in route IDs reach this function. Never derive filenames from
  // network input. A missing/mismatched course disables only its projection.
  const {area,end}=courses[route];
  const path=resolve(dir,(area==='lysebotn'?'lysebotn':route)+'.csv');
  if(!existsSync(path))return null;
  const rows=readFileSync(path,'utf8').trim().split(/\r?\n/);
  const length=area==='lysebotn'?47136:route==='sorkedalen'||route==='tryvann'?end-422:end;
  if(rows.length!==1+length/2)return null;
  if(route==='sirdal-lysebotn')rows.reverse();
  const n=Math.min(end/2+1,rows.length);
  const xyz=new Float64Array(n*3);
  for(let i=0;i<n;i++){
    const v=rows[i].split(',').map(Number);
    if(v.length!==3 || !v.every(Number.isFinite))return null;
    if(route==='tryvann')v[2]+=139.5;
    xyz.set(v,i*3);
  }
  return xyz;
}

function point(line,s) {
  const t=clamp(s/2,0,line.length/3-1);
  const i=Math.min(Math.floor(t),line.length/3-2);
  const k=3*i, f=t-i;
  return [0,1,2].map(j=>line[k+j]+f*(line[k+j+3]-line[k+j]));
}
function distance(a,b){return Math.hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2]);}

export class Roads {
  #lines=new Map();
  constructor(route, folder) {
    const installed=resolve(import.meta.dirname,'../../Service/DRIV-Beta/Content/DrivData');
    const dir=folder || (existsSync(installed)?installed:resolve(import.meta.dirname,'../../DRIV-Beta/Content/DrivData'));
    for(const item of Object.values(courses)){
      if(item.area!==courses[route].area)continue;
      this.#lines.set(item.id,loadLine(dir,item.id));
    }
  }
  // Result is expressed in the observer's station system. A turn or a fork
  // immediately removes a divergent rider from both rendering and drafting.
  project(observer, remote) {
    const from=remote.route,to=observer.route;
    const [s,v,dir,rpm,w]=remote.p;
    const current=observer.p[0];
    const make=(m,d)=>[m,v,d,rpm,w];
    if(from===to)return remote.p;
    if(courses[from].area!==courses[to].area)return null;
    if(offsets.has(from)&&offsets.has(to)){
      // Both Oslo tours repeat the summit road in the opposite direction
      // with a separate car-park exit. Never place a downhill bike uphill.
      const a=offsets.get(from),b=offsets.get(to);
      const donor=s-a;
      const receiver=current-b;
      if(donor>=0 && donor<=6012 && receiver>=-200 && receiver<=6212){
        if(tours.has(to)&&dir!==1)return null;
        return make(b+donor,dir);
      }
      if(tours.has(from) && donor>=6012 && donor<=12230 && dir===1){
        if(tours.has(to) && Math.abs(receiver-donor)<200)return make(b+donor,1);
        if(!tours.has(to) && donor>=6640 && Math.abs(receiver-(12230-donor))<200)
          return make(b+12230-donor,-1);
      }
      if(tours.has(to) && !tours.has(from) && dir===-1 && donor>=0 && donor<=5590 &&
          Math.abs(receiver-(12230-donor))<200)return make(b+12230-donor,1);
    }
    // The return lanes of combined Oslo tours can be distinct polylines.
    // Their station values must never be read from the outbound file.
    if((tours.has(from)&&dir<0) || (tours.has(to)&&observer.p[2]<0))return null;
    const donor=this.#lines.get(from), local=this.#lines.get(to);
    if(!donor || !local || s>2*(donor.length/3-1) || current>2*(local.length/3-1))return null;
    const p=point(donor,s);
    if(distance(p,point(local,current))>240)return null;
    const before=point(donor,s-7),after=point(donor,s+7);
    let best=null,cost=Infinity;
    const max=local.length/3-1;
    const first=Math.max(0,Math.floor(current/2)-100),last=Math.min(max,Math.ceil(current/2)+100);
    for(let i=first;i<last;i++){
      const k=3*i;
      const dx=local[k+3]-local[k],dy=local[k+4]-local[k+1],dz=local[k+5]-local[k+2];
      const x=p[0]-local[k],y=p[1]-local[k+1],z=p[2]-local[k+2];
      if(Math.abs(x)>5 || Math.abs(y)>5 || Math.abs(z)>2.5)continue;
      const len2=dx*dx+dy*dy;
      if(len2<.01)continue;
      const t=clamp((x*dx+y*dy)/len2,0,1);
      const miss=Math.hypot(x-t*dx,y-t*dy,z-t*dz);
      if(miss>1.25)continue;
      const m=2*(i+t);
      const sign=dx*(after[0]-before[0])+dy*(after[1]-before[1])>=0?1:-1;
      const d=dir*sign;
      if(d<0 && (courses[to].loop || tours.has(to)))continue;
      const score=miss+Math.abs(m-current)*.0002;
      if(score>=cost)continue;
      // Reject crossed streets, overpasses, parallel lanes and divergent forks.
      if(distance(before,point(local,m-sign*7))>1.8 || distance(after,point(local,m+sign*7))>1.8)continue;
      best=make(m,d);cost=score;
    }
    return best;
  }
}
