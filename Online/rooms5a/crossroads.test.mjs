// Synthetic points for deterministic geometry tests. Real routes only.
import test from 'node:test';
import assert from 'node:assert/strict';
import {randomBytes} from 'node:crypto';
import {Room} from './server.mjs';
import {Roads} from './roads.mjs';
import {courses,OFFLINE,readSample,toGame} from './protocol.mjs';

const data=process.env.BROSTEIN_ROOM_DATA;
const code=randomBytes(12).toString('hex').toUpperCase();
const join=(room,name,route,now=0,extra={})=>room.join({name,code,route,version:courses[route].version,
    token:randomBytes(24).toString('hex'),extended:true,...extra},now);
const point=(s,dir=1)=>[s,9,dir,89,251];
const here=(route,s,dir=1)=>({route,p:point(s,dir)});

test('All 67 routes have a unique valid station range including 100+ km loops',()=>{
  assert.equal(Object.keys(courses).length,67);
  for(const c of Object.values(courses)){
    assert.ok(c.title && c.version && c.end>0 && !(c.end%2));
    assert.ok(readSample('D2|'+c.id+'|'+c.end+'.000|9|1|89|251',c.id),c.id);
    assert.equal(readSample('D2|'+c.id+'|'+(1+c.end)+'.000|9|1|89|251',c.id),null);
    if(c.loop)assert.equal(readSample('D2|'+c.id+'|5|9|-1|89|251',c.id),null);
  }
});
test('Private quorum waits for active clients, then one shared start and no subsequent re-gate',()=>{
  const r=new Room('tryvann',code,{wait:2,countdown:3,data});
  const a=join(r,'QA1','tryvann');
  assert.equal(join(r,'Other','calpecosta'),null);
  assert.equal(join(r,'Bad','sorkedalen',0,{country:'NO|X'}),null);
  assert.ok(r.sample(a,point(2700),0));
  assert.equal(r.snapshot(a,0).delay,86400000);
  const b=join(r,'QA2','sorkedalen',100,{country:'NO'});
  assert.ok(!r.sample(b,point(25540),100,-1,-1));
  assert.ok(r.sample(b,point(25540),100,-1,2.79));
  assert.equal(r.snapshot(a,100).delay,3000);
  const packet=toGame(r.snapshot(a,125),'tryvann',new Set(['QA2']));
  assert.equal(packet,'G1|2975|2\n2|QA2|2704.000|9.000|1|89|251|NO|2.79|1');
  r.away(b);assert.equal(r.snapshot(a,250).delay,86400000);
  r.sample(a,point(2700),500);r.sample(b,point(25540),500);
  assert.equal(r.snapshot(a,500).delay,3000);
  for(const t of [1500,2500,3500]){
    r.sample(a,point(2700),t);r.sample(b,point(25540),t);
    assert.equal(r.snapshot(b,t).delay??0,3500-t);
  }
  r.away(b);assert.equal(toGame(r.snapshot(a,3600),'tryvann'),'G1|0|1');
  assert.ok(!packet.includes(code));
  assert.equal(toGame({online:2,delay:-1,peers:[]},'tryvann'),OFFLINE);
});
test('Shared summit road translates Oslo climb and descent, excludes opposite branches',()=>{
  const map=new Roads('tryvann',data);
  assert.equal(map.project(here('tryvann',1000),here('oslo-3-kings',5940))[0],1002);
  assert.equal(map.project(here('oslo-spesial',41232),here('sorkedalen',23840))[0],41236);
  assert.deepEqual(map.project(here('tryvann',1000,-1),here('oslo-3-kings',16166)),point(1002,-1));
  assert.deepEqual(map.project(here('oslo-3-kings',16168),here('tryvann',1002,-1)),point(16166));
  assert.equal(map.project(here('tryvann',1000),here('calpecosta',1000)),null);
});
test('Actual neighbouring Calpe road and fork, with isolated room list',()=>{
  const r=new Room('calperates',code,{data});
  const a=join(r,'QA1','calperates'),b=join(r,'QA2','calpevall');
  r.sample(a,point(300),0);r.sample(b,point(304),0);
  const nearby=r.snapshot(a,0);
  assert.equal(nearby.peers.length,1);
  assert.ok(Math.abs(nearby.peers[0][2]-304)<.05);
  assert.deepEqual(nearby.rates,[]);
  r.sample(b,point(26000),100);
  const after=r.snapshot(a,100);
  assert.deepEqual(after.peers,[]);assert.equal(after.online,2);
  assert.deepEqual(after.members,['QA1','QA2']);
});
test('Reverse Sirdal stations preserve sign and block impossible gaps',()=>{
  const m=new Roads('lysebotn-sirdal',data);
  const result=m.project(here('lysebotn-opp',5000),here('sirdal-lysebotn',42132));
  assert.ok(result && Math.abs(result[0]-5004)<.01);
  assert.equal(result[2],-1);
  assert.equal(m.project(here('lysebotn-opp',5000),here('sirdal-lysebotn',25500)),null);
});
test('France and Norway 47 shared-road variants use surveyed centre lines',{skip:!data},()=>{
  for(const [a,b] of [['fr-champs','fr-champs-4'],['fr-bedoin','fr-bedoin-retour'],['fr-telegraphe','fr-telegraphe-valloire'],['city-crit','city-crit-extra'],['troll-classic','troll-grand'],['geir-sky','geir-return']]){
    const m=new Roads(a,data);
    const result=m.project(here(a,300),here(b,304));
    assert.ok(result && Math.abs(result[0]-304)<.2,a+' / '+b);
  }
});
