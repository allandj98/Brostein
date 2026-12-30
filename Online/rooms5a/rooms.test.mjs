import test from 'node:test';
import assert from 'node:assert/strict';
import dgram from 'node:dgram';
import { setTimeout as wait } from 'node:timers/promises';
import { randomBytes } from 'node:crypto';
import { Room, openServer } from './server.mjs';
import { openBridge } from './bridge.mjs';
import { courses, OFFLINE, readSample, STALE_MS, REJOIN_MS, toGame } from './protocol.mjs';

// Fabricated readings exist only here, in private disposable test rooms.
const code = randomBytes(12).toString('hex').toUpperCase();
function identity(name, route='tryvann') {
  return {name, route, version:courses[route].version, token:randomBytes(24).toString('hex'), code};
}
test('D2 velger riktig trasé helt til tårnet og avviser ødelagte data', () => {
  for (const route of ['tryvann','kongsveien']) {
    const end = route === 'tryvann' ? 6012 : 8964;
    const sample = 'D2|' + route + '|' + end + '.000|8.300|1|-1.0|245.0';
    assert.deepEqual(readSample(sample, route), [end,8.3,1,0,245]);
    for (const bad of [sample.replace('D2','D1'), sample.replace(String(end), String(end + 1)),
      sample.replace('245.0','NaN'), sample.replace('8.300',''), sample.replace('|1|','|2|'),
      sample.replace('245.0','3501'), sample + '|extra']) assert.equal(readSample(bad, route), null);
  }
  assert.equal(readSample('D2|tryvann|6000|4|-1|71|121','kongsveien'), null);
  assert.equal(readSample('D2|kongsveien|6000|4|-1|71|121','kongsveien'), null);
  assert.deepEqual(readSample('D2|tryvann|6000|4|-1|71|121','tryvann'),[6000,4,-1,71,121]);
  assert.equal(toGame({online:2,peers:[[1,'x|y',0,1,1,0,0]]},'tryvann'), OFFLINE);
  assert.equal(toGame({online:0,peers:[]},'tryvann'), OFFLINE);
});

test('romkode, kartversjon, dataisolasjon, bortfall og gjenopptakelse', () => {
  const room = new Room('tryvann', code);
  const hello = identity('Åse');
  for (const patch of [{code:'INVALID'},{route:'kongsveien'},{name:'Lea\n|x'},{version:'old'}])
    assert.equal(room.join({...hello,...patch}, 0), null);
  const a = room.join(hello, 0);
  const b = room.join(identity('Tiril'), 0);
  assert.equal(room.snapshot(a, 0), null);
  assert.equal(room.sample(a,[5590,8,1,90,310],0),true);
  assert.deepEqual(room.snapshot(a,0), {online:1,peers:[]}); // No data from B yet.
  assert.equal(room.sample(b,[5910,6,-1,71,198],0),true);
  assert.equal(room.snapshot(a,0).online,2);
  room.sample(a,[6012,0,1,0,0],1000);
  assert.equal(room.snapshot(a,STALE_MS + 1).online,1);
  room.away(a);
  assert.equal(room.snapshot(a,STALE_MS + 1),null);
  const resume = room.join(hello, STALE_MS + 10);
  assert.equal(resume.id, a.id);
  assert.equal(room.sample(a,[55,8,1,80,300],2000),false);
  room.maintain(REJOIN_MS + 3000);
  assert.notEqual(room.join(hello,REJOIN_MS + 3100).id,a.id);
});

test('nærmeste åtte, rundeskille og tak på 100', () => {
  const room = new Room('kongsveien', code);
  const riders = Array.from({length:100}, (_,i) => room.join(identity('Test' + i, 'kongsveien'),0));
  assert.equal(room.join(identity('Ekstra','kongsveien'),0), null);
  for (let i=0;i<100;i++) room.sample(riders[i],[i===99?8963:i*5,8,1,88,250],0);
  const result = room.snapshot(riders[0], 0);
  assert.equal(result.online,100);
  assert.deepEqual(result.peers.map(p=>p[1]),['Test99','Test1','Test2','Test3','Test4','Test5','Test6','Test7']);
  assert.ok(toGame(result,'kongsveien').length < 2048);
  room.leave(riders[1]);
  assert.ok(room.join(identity('Ledig','kongsveien'),0));
  assert.equal(room.snapshot(riders[0],0).online,99);
});

async function until(check, message, limit=4500) {
  const stop = performance.now()+limit;
  while (!check()) {
    if (performance.now() > stop) assert.fail(message);
    await wait(35);
  }
}

async function client(port, name, metres, route='tryvann') {
  const bridge = await openBridge({port, udp:0, code, name, route});
  const udp = dgram.createSocket('udp4');
  await new Promise((resolve, reject) => {
    udp.once('error', reject);
    udp.bind(0,'127.0.0.1',resolve);
  });
  const client = {frame:'', n:0, metres, route, active:true};
  udp.on('message', frame => {
    client.frame=frame.toString();
    if (client.frame.startsWith('G1|0|')) client.n++;
  });
  function tick() {
    if (client.active)
      udp.send(['D2',client.route,client.metres,'8.000',1,'75.0','251.0'].join('|'),bridge.udp,'127.0.0.1');
  }
  const timer=setInterval(tick,200);
  tick();
  client.close = async () => {
    clearInterval(timer);
    udp.close();
    await bridge.close();
  };
  return client;
}
test('to uavhengige UDP-broer, tomt rom, feil trasé, brudd og retilkobling', async t => {
  let server = await openServer({port:0, code});
  const port=server.port;
  t.after(async () => { if (server) await server.close(); });
  const a = await client(port,'RytterA',5710);
  t.after(a.close);
  await until(()=>a.frame==='G1|0|1','server skal ikke fylle rommet');
  const b = await client(port,'RytterB',5717);
  t.after(b.close);
  await until(()=>a.frame.includes('|RytterB|5717.000|') && b.frame.includes('|RytterA|5710.000|'),'naboer');
  assert.equal(a.frame.split('\n')[0],'G1|0|2');
  b.route = 'kongsveien';
  await until(()=>b.frame===OFFLINE && a.frame==='G1|0|1','feil rute skal fjernes');
  b.route = 'tryvann';
  await until(()=>a.frame.includes('|RytterB|'),'tilbake');
  b.active = false;
  await until(()=>a.frame==='G1|0|1','gammelt løypepunkt ble liggende');
  b.active = true;
  await until(()=>a.frame.includes('|RytterB|'),'gjenopptak');
  await server.close();
  server = null;
  await until(()=>a.frame===OFFLINE && b.frame===OFFLINE,'spilleren må miste feltet ved nettbrudd');
  server = await openServer({port, code});
  await until(()=>a.frame.includes('|RytterB|') && b.frame.includes('|RytterA|'),'server kom opp igjen');
});

test('100 lokale testklienter gjennom UDP og TCP ved 5 Hz', async t => {
  const server = await openServer({port:0, code});
  const clients=[];
  t.after(async () => {
    await Promise.all(clients.map(c=>c.close()));
    await server.close();
  });
  for (let i=0;i<100;i++) clients.push(await client(server.port,'Prøve'+i,5000+i*2));
  await until(()=>clients.every(c=>c.frame.startsWith('G1|0|100\n') && c.n >= 5),
    'ikke alle klienter så hele rommet',10000);
  for (const c of clients) {
    assert.equal(c.frame.split('\n').length,9);
    assert.ok(Buffer.byteLength(c.frame)<2048);
  }
});
