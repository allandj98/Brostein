import assert from 'node:assert/strict';
import {at,detectBends,distance,frame,input,lengths,nearest,profileHeight,turnAround} from './geometry.mjs';

// Trim on raw centreline distances. Reserve the few metres at the two quay
// turnarounds for a rideable arc, then station the joined course only once.
function section(line,start,end=Infinity){
  const ds=lengths(line);
  return [at(line,ds,start),...line.filter((_,i)=>ds[i]>start&&ds[i]<end&&i<line.length-1),at(line,ds,end)]
}
function build(id,key,name,nb,en,dem,line,start,sitesFor){
  const points=profileHeight(line),m=(points.length-1)*2;
  const local=frame(dem.lat,dem.lon);
  const station=(pt,lo=0,hi=m)=>nearest(points,pt,Math.floor(lo/2),Math.ceil(hi/2)+1)*2;
  const warmup=station(start,6500,9500);
  const summit=Math.round(points.at(-1)[2]);
  const turns=detectBends(points,128).map(t=>t.s).filter(s=>s<warmup);
  // Count sharp reversals only. On Nibbevegen also include the three
  // wider corners at the turn-off, the lodge and the summit car park.
  const bends=detectBends(points,96)
    .filter(b=>b.s>warmup&&(b.wide>=111||id==='dalsnibba'&&b.s>warmup+16000))
    .map(b=>b.s);
  assert.equal(turns.length,id==='trollstigen'?0:2);
  assert.equal(bends.filter(s=>id==='trollstigen'||s>warmup+16000).length,11);
  function locate(lat,lon,from=warmup){
    const target=local([lat,lon]),s=station(target,from);
    assert.ok(distance(target,points[s/2])<55,'Missed landmark '+lat+' '+lon);
    return s
  }
  const {sites,sides}=sitesFor({warmup,m,locate});
  return {id,key,name,nb,en,dem,points,alpine:{warmup,summit,turns,bends,sites,sides}}
}
export function buildClimbs(){
  const roads=input('roads.json'),t=input('trollstigen.json'),d=input('dalsnibba.json');
  const valley=roads.trollstigen.map(frame(t.lat,t.lon)),fjord=frame(d.lat,d.lon);
  const cliff=roads.dalsnibba.map(fjord);
  const homlong=turnAround(section(roads.homlong.map(fjord),0,2410));
  const grande=turnAround(section(roads.grande.map(fjord),0,1920));
  return [
    build('trollstigen',24,'Trollstigen',
      'Over Sogge bru og inn Isterdalen. Etter oppvarmingen venter elleve hårnålssvinger, Stigfossbrua og mål ved besøkssenteret.',
      'Cross Sogge bridge and warm up through Isterdalen. Climb eleven hairpins past Stigfossen to the visitor centre.',
      t,section(valley,4600),at(valley,lengths(valley),12700),({m,locate})=>({
        sites:{sogge:locate(62.53207,7.736939,0),stigfossen:locate(62.456908,7.673832),visitor:m-55},
        sides:{sogge:1,stigfossen:-1}
      })),
    build('dalsnibba',25,'Dalsnibba',
      'Varm opp fra Geiranger mot Homlong og Grande langs fjorden. Klatretiden starter tilbake i havna. Fortsett forbi Flydalsjuvet og opp Nibbevegen til Geiranger Skywalk.',
      'Ride along both shores towards Homlong and Grande, then start the climb at Geiranger harbour. Pass Flydalsjuvet and follow Nibbevegen to Geiranger Skywalk.',
      d,[...homlong.slice(0,-1),...grande.slice(0,-1),...cliff],cliff[0],({warmup,m,locate})=>{
        const djupvasshytta=locate(62.03122,7.27483);
        return {
          sites:{harbour:warmup-170,church:locate(62.09884,7.20715),flydalsjuvet:locate(62.08993,7.22290),
            djupvasshytta,toll:djupvasshytta+142,skywalk:m-43},
          sides:{harbour:1,church:-1,flydalsjuvet:1,djupvasshytta:-1,toll:1}
        }
      })
  ]
}
