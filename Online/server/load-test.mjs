// Run explicitly with node Online/server/load-test.mjs. Uses a private in-memory
// database and loopback only. Keep this out of the ordinary fast test suite.
import { makeServer } from './server.mjs';
import { randomBytes } from 'node:crypto';
import { once } from 'node:events';
import assert from 'node:assert/strict';
import { setTimeout as wait } from 'node:timers/promises';
import http from 'node:http';
import { fork, spawnSync } from 'node:child_process';

// Fresh process per measurement so RSS does not carry over between cases.
const cases = {
  reference: [1, 100, 50],
  small: [1, 25, 50],
  double: [2, 25, 50],
  split: [4, 25, 50],
  peak: [4, 32, 50],
  sustained: [4, 32, 300],
};
const separate = process.argv[3] === '--separate';
if (separate) cases.long = [4,32,600];
const scenario = process.argv[2] ?? 'reference';
if (scenario === '--scale') {
  assert.ok(!separate, 'Use --separate with an individual scenario');
  for (const name of Object.keys(cases)) {
    const child = spawnSync(process.execPath, [process.argv[1], name], {stdio:'inherit'});
    if (child.error) throw child.error;
    if (child.status !== 0) process.exitCode = 1;
  }
  process.exit(process.exitCode ?? 0);
}
assert.ok(Object.hasOwn(cases, scenario), 'Expected --scale or a known scenario');
const [rooms, size, waves] = cases[scenario];

const key = () => randomBytes(32).toString('hex');
const adminToken=key();
const riders=[];
let virtual=Date.now();
const start=virtual+Math.max(30_000,rooms*size*250+5000);
let liveAt;
const clock=()=>liveAt ? start+Date.now()-liveAt : virtual;
const child=separate ? fork(new URL('./load-server.mjs',import.meta.url)) : null;
async function exchange(msg) {
  const response=once(child,'message',{signal:AbortSignal.timeout(10000)});
  child.send(msg);
  return (await response)[0];
}
const service=separate ? null : makeServer({database:':memory:',adminToken},clock);
const agent=new http.Agent({keepAlive:true,maxSockets:rooms*size});
let port;
const request=(path,token,payload,method='POST',pool=agent)=>new Promise((ok,fail)=>{
  const data=Buffer.from(JSON.stringify(payload) ?? '');
  const req=http.request({host:'127.0.0.1',port,path:'/v1/events'+path,agent:pool,method,
    headers:{Authorization:'Bearer '+token,'Content-Type':'application/json','Content-Length':data.length}},
  res=>{
    const chunks=[];
    res.on('data',b=>chunks.push(b));
    res.on('end',()=>{
      try {
        const body=JSON.parse(Buffer.concat(chunks));
        assert.equal(res.statusCode,200,body.error);
        ok(body);
      } catch (e) { fail(e); }
    });
    res.on('error',fail);
  });
  req.setTimeout(5000,()=>req.destroy(new Error('Loopback timeout')));
  req.on('error',fail);
  req.end(data);
});
function checkPeers(result, rider, complete) {
  assert.equal(result.event.id, rider.room.id);
  if (complete) {
    assert.equal(result.event.online,size);
    assert.equal(result.peers.length,8);
  }
  const seen=new Set();
  for (const peer of result.peers) {
    const other=rider.room.members.get(peer.name);
    assert.ok(other && other!==rider && !seen.has(peer.name), 'Foreign, duplicate or self peer');
    seen.add(peer.name);
    // Requests in one wave race. Only the last or in-flight position is valid.
    assert.ok(peer.m===other.last || peer.m===other.next, 'Unexpected peer position');
  }
}

async function join(rider, expected, pool=agent) {
  const result=await request('/'+rider.room.id+'/join',rider.token,{name:rider.name},'POST',pool);
  assert.equal(result.event.joined,expected);
  checkPeers(result,rider,false);
}

try {
  if (separate) port=await exchange({adminToken,now:virtual});
  else {
    service.listen(0,'127.0.0.1');
    await once(service,'listening');
    port=service.address().port;
  }
  for (let i=0;i<rooms;i++) {
    const {event}=await request('',adminToken,{title:'Lokal prøve '+i,route:'tryvann',start,capacity:size});
    const room={id:event.id,members:new Map()};
    for (let n=0;n<size;n++) {
      virtual+=250;
      if (separate) await exchange({now:virtual});
      const rider={room,token:key(),name:'R'+i+'-'+n,n,origin:start,last:0,next:0,speed:6+riders.length/50};
      room.members.set(rider.name,rider);
      riders.push(rider);
      await join(rider,n+1);
    }
  }
  const latencies=[];
  const rssStart=process.memoryUsage.rss();
  let peak=rssStart, longestWave=0, reconnects=0, restarts=0, errors=0, firstError;
  let previousErrors=0, offset=0;
  liveAt=Date.now();
  if (separate) await exchange({measure:true,now:start,liveAt});
  for(let wave=0;wave<waves;wave++){
    const t=Date.now();
    // Reconnect on a fresh socket. A separate rider leaves and starts from zero.
    if (scenario!=='reference' && wave%15===10) {
      for (const rider of riders.filter(r=>r.n===0)) {
        await join(rider,size,false);
        reconnects++;
      }
      for (const rider of riders.filter(r=>r.n===1)) {
        const path='/'+rider.room.id+'/join';
        assert.equal((await request(path,rider.token,undefined,'DELETE')).ok,true);
        rider.last=rider.next=0;
        await join(rider,size,false);
        rider.origin=clock();
        restarts++;
      }
    }
    for (const rider of riders) rider.next=(clock()-rider.origin)*rider.speed/1000;
    await Promise.all(riders.map(async rider=>{
      const before=performance.now();
      try {
        const result=await request('/'+rider.room.id+'/tick',rider.token,
          {m:rider.next,speed:rider.speed,dir:1,rpm:85,w:250});
        const elapsed=performance.now()-before;
        checkPeers(result,rider,wave>0);
        latencies.push(elapsed);
      } catch (error) {
        errors++;
        firstError ??= error;
      }
    }));
    for (const rider of riders) rider.last=rider.next;
    peak=Math.max(peak,process.memoryUsage.rss());
    longestWave=Math.max(longestWave,Date.now()-t);
    if (separate && ((wave+1)%150===0 || wave+1===waves)) {
      const times=latencies.slice(offset).sort((a,b)=>a-b);
      const failed=errors-previousErrors;
      console.log(JSON.stringify({scenario,phase:'ride',throughWave:wave+1,
        ticks:times.length+failed,errors:failed,errorRate:failed/(times.length+failed),
        p95Ms:times.length ? +times[Math.ceil(times.length*.95)-1].toFixed(2) : null,
        server:await exchange({measure:true})}));
      offset=latencies.length;
      previousErrors=errors;
    }
    await wait(Math.max(0,liveAt+(wave+1)*200-Date.now()));
  }
  latencies.sort((a,b)=>a-b);
  const mib=bytes=>Math.round(bytes/1024/1024*10)/10;
  const ticks=riders.length*waves;
  const rssEnd=process.memoryUsage.rss();
  console.log(JSON.stringify({transport:'HTTP loopback',memoryScope:separate?'client':'combined',node:process.version,scenario,rooms,
    riders:riders.length,ticks,reconnects,restarts,errors,errorRate:errors/ticks,
    elapsedMs:Date.now()-liveAt,p95Ms:latencies.length ? Math.round(latencies[Math.floor(latencies.length*.95)]) : null,
    longestWaveMs:longestWave,rssMiB:{start:mib(rssStart),peak:mib(Math.max(peak,rssEnd)),end:mib(rssEnd)}}));
  if (firstError) throw firstError;
  if (separate && scenario==='long') {
    agent.destroy();
    await wait(30000);
    console.log(JSON.stringify({scenario,phase:'idle',seconds:30,server:await exchange({measure:true})}));
  }
} finally {
  agent.destroy();
  service?.close();
  if (child?.connected) child.disconnect();
}
