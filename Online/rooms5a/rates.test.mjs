// Synthetic measurements in disposable, in-memory rooms only.
import test from 'node:test';
import assert from 'node:assert/strict';
import {randomBytes} from 'node:crypto';
import {Room,openServer} from './server.mjs';
import {openBridge} from './bridge.mjs';
import dgram from 'node:dgram';
import {setTimeout as wait} from 'node:timers/promises';
import {readRates,ratesFrame} from './protocol.mjs';
import {rates} from './rates.mjs';

const route='calperates',code=randomBytes(10).toString('hex').toUpperCase();
const identity=name=>({name,route,version:rates.version,code,token:randomBytes(24).toString('hex')});

test('D3 validates source, range and identifiers',()=>{
  const line='D3|calperates|29727.000|6.000|1|72|225|205';
  assert.deepEqual(readRates(line),{p:[29727,6,1,72,225],ms:205});
  for (const bad of ['D2|calperates|29727.000|6.000|1|72|225|205',line+'|1',
    line.replace('calperates','tryvann'),line.replace('205','NaN'),line.replace('29727','74375'),
    line.replace('205','-2')]) assert.equal(readRates(bad),null);
  assert.equal(ratesFrame([]),'RATES|');
  assert.equal(ratesFrame([[1,5,1,'x']]),null);
  assert.equal(ratesFrame([[1,650000,1,'x|y']]),null);
});

test('requires continuous qualifying data across both gates, best only, room-scoped',()=>{
  const room=new Room(route,code);
  const a=room.join(identity('A'),0), b=room.join(identity('B'),0);
  assert.ok(a && b);
  let now=0;
  const point=(m,ms,w=300)=>{now+=200;assert.ok(room.sample(a,[m,10,1,90,w],now,ms));};
  function lap(options={},speed=10){
    point(rates.start-2,0);
    const n=(rates.finish-rates.start)*5/speed;
    for(let i=0;i<=n;i++) {
      if(i===200){
        if(options.jump)i+=150;
        if(options.skipped)now+=2500;
        if(options.lost)room.away(a);
      }
      point(rates.start+i*speed/5, options.manual || i===options.pause ? -1 :
        options.speedup?100*i:200*i,options.zero?0:300);
    }
  }
  point(rates.finish,650000);
  for(const bad of [{manual:true},{pause:210},{lost:true},{skipped:true},{jump:true},{speedup:true},{zero:true}]){
    lap(bad);assert.deepEqual(room.snapshot(a,now).rates,[]);
  }
  lap();
  assert.equal(ratesFrame(room.snapshot(a,now).rates),'RATES|1|650000|1|A');
  lap({},5);assert.equal(room.snapshot(a,now).rates.length,1);
  assert.equal(room.snapshot(a,now).rates[0][1],650000);
  const c=room.join(identity('C'),now);
  assert.ok(room.sample(c,[0,0,1,0,0],now,-1));
  assert.equal(ratesFrame(room.snapshot(c,now).rates),'RATES|1|650000|0|A');
  room.leave(a);
  assert.equal(room.snapshot(c,now).rates.length,1);
  const other=new Room(route,code),d=other.join(identity('D'),now);
  assert.ok(other.sample(d,[0,0,1,0,0],now,-1));
  assert.deepEqual(other.snapshot(d,now).rates,[]);
});

test('loopback D3 bridge, two human slots, no default scores',async t=>{
  const server=await openServer({port:0,code,route});t.after(server.close);
  const frames=[[],[]];
  for(let i=0;i<2;++i){
    const bridge=await openBridge({udp:0,port:server.port,route,code,name:'Test'+i});
    const u=dgram.createSocket('udp4');
    u.on('message',data=>frames[i].push(data.toString()));
    const timer=setInterval(()=>u.send('D3|calperates|29728.000|6.0|1|72.0|225.0|-1',bridge.udp,'127.0.0.1'),190);
    t.after(async()=>{clearInterval(timer);u.close();await bridge.close()});
  }
  for(let i=0;i<30 && frames.some(list=>!list.some(frame=>frame.startsWith('G1|0|2\n')));i++)await wait(100);
  for(const list of frames){
    assert.ok(list.some(frame=>frame.startsWith('G1|0|2\n')));
    assert.ok(list.includes('RATES|'));
    assert.ok(list.every(frame=>!frame.startsWith('RATES|') || frame==='RATES|'));
  }
});
