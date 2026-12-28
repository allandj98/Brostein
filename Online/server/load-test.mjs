// Run explicitly with node Online/server/load-test.mjs. Uses a private in-memory
// database and loopback only. Keep this out of the ordinary fast test suite.
import { makeServer } from './server.mjs';
import { randomBytes } from 'node:crypto';
import { once } from 'node:events';
import assert from 'node:assert/strict';
import { setTimeout as wait } from 'node:timers/promises';
import http from 'node:http';

const key = () => randomBytes(32).toString('hex');
const adminToken=key();
const riders=Array.from({length:100},key);
let virtual=Date.now();
const start=virtual+30_000;
let liveAt;
const clock=()=>liveAt ? start+Date.now()-liveAt : virtual;
const service=makeServer({database:':memory:',adminToken},clock);
const agent=new http.Agent({keepAlive:true,maxSockets:100});
service.listen(0,'127.0.0.1');
await once(service,'listening');
const request=(path,token,payload)=>new Promise((ok,fail)=>{
  const data=Buffer.from(JSON.stringify(payload));
  const req=http.request({host:'127.0.0.1',port:service.address().port,path:'/v1/events'+path,agent,method:'POST',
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
  req.on('error',fail);
  req.end(data);
});
try {
  const {event}=await request('',adminToken,{title:'Lokal prøve',route:'tryvann',start,capacity:100});
  for (const [n,token] of riders.entries()) {
    virtual+=250; // simulate the sign-up window, preserve the actual per-IP limits
    const signup=await request('/'+event.id+'/join',token,{name:'Rytter '+n});
    assert.equal(signup.event.joined,n+1);
  }
  const latencies=[];
  let longestWave=0;
  liveAt=Date.now();
  for(let wave=0;wave<50;wave++){
    const t=Date.now();
    await Promise.all(riders.map(async (token,n)=>{
      const before=performance.now();
      const speed=6+n/50;
      const result=await request('/'+event.id+'/tick',token,{m:(clock()-start)*speed/1000,speed,dir:1,rpm:85,w:250});
      latencies.push(performance.now()-before);
      if (wave>0) {
        assert.equal(result.event.online,100);
        assert.equal(result.peers.length,8);
        assert.ok(result.peers.every(r=>r.name!=='Rytter '+n));
      }
    }));
    longestWave=Math.max(longestWave,Date.now()-t);
    await wait(Math.max(0,liveAt+(wave+1)*200-Date.now()));
  }
  latencies.sort((a,b)=>a-b);
  console.log(JSON.stringify({transport:'HTTP loopback',riders:riders.length,ticks:latencies.length,
    elapsedMs:Date.now()-liveAt,p95Ms:Math.round(latencies[Math.floor(latencies.length*.95)]),longestWaveMs:longestWave}));
} finally {
  agent.destroy();
  service.close();
}
