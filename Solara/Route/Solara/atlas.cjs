'use strict';
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const {read,ride} = require('./build.cjs');
const rows = require('./summary.json');
const pack=trace=>trace.map(p=>p.map((x,i)=>+(x.toFixed([1,1,2,2,1,1,1,1][i]))));
for (const row of rows) {
  const file=path.resolve(__dirname,'../../Content/DrivData/Solara/'+row.id+'.csv');
  const points=read(fs.readFileSync(file,'utf8'));
  const trace=ride(points,true,1560);
  assert.equal(trace.length,1561);
  assert(Math.abs(trace.at(-1)[4]-row.seconds)<.001);
  row.points=pack(trace);
}
// The closed course uses two timed sectors and variable reference power.
// It cannot be simulated with the steady 220 W rider used for the other tours.
const road=read(fs.readFileSync(path.resolve(__dirname,'../../Content/DrivData/Solara/10.csv'),'utf8'));
const p=require('./ftp.json');
const sim=require('./ftp.cjs').simulate(road,p,400,350,1560);
assert.equal(sim.points.length,1561);
assert(Math.abs(sim.seconds-3600)<1 && Math.abs(sim.times[3]-1200)<.001);
const gates=[0,p.WarmEnd,p.RiseEnd,p.HillStart,p.Summit,p.Coast,p.Finish];
let clock=0;
const stages=sim.times.map((seconds,i)=>{
  const start=clock; clock+=seconds;
  return {name:['Oppvarming','Kort bakke','Flatt','FTP Hill','Utfor','Kysten'][i],
    watts:[200,400,200,350,200,200][i],startM:gates[i],endM:gates[i+1],start,end:clock};
});
// Keep the sector boundaries selectable at their precise times without
// increasing the sample count. The surrounding samples supply lane distance.
for(const [i,stage] of stages.entries()){
  if(!i)continue;
  const s=stage.startM,k=Math.round(s/p.Finish*1560);
  const a=sim.points[k-1],b=sim.points[k+1];
  const mix=j=>a[j]+(b[j]-a[j])*(s-a[7])/(b[7]-a[7]);
  sim.points[k]=[road.x[s/2],road.y[s/2],road.z[s/2],[0,5,0,6,0,0][i],stage.start,mix(5),mix(6),s];
}
for(let i=1;i<sim.points.length;i++)assert(sim.points[i][4]>sim.points[i-1][4]);
const minZ=Math.min(...road.z),maxZ=Math.max(...road.z);
rows.push({id:10,name:'FTP Hill',hours:1,seconds:sim.seconds,lengthM:p.Finish,riddenM:sim.riddenM,
  minZ,maxZ,gainM:maxZ-minZ,maxGradePct:Math.max(...sim.points.map(q=>q[3])),maxKmh:sim.maxKmh,
  startM:road.z[0],finishM:road.z.at(-1),hairpinsM:[],stages,points:pack(sim.points)});
const template=fs.readFileSync(path.join(__dirname,'atlas.html.in'),'utf8');
const html=template.replace('/*ROUTES*/[]', JSON.stringify(rows));
new Function(html.split('<script>')[1].split('</script>')[0]);
fs.writeFileSync(path.join(__dirname,'Solara.html'),html);
console.log('Solara.html ready, '+Buffer.byteLength(html)+' bytes');
