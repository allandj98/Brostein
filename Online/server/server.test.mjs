import { test } from 'node:test';
import assert from 'node:assert/strict';
import http from 'node:http';
import { once } from 'node:events';
import { randomBytes, createHash } from 'node:crypto';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { mkdtempSync, mkdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { configured, makeServer } from './server.mjs';

const admin = randomBytes(32).toString('hex');
const alice = randomBytes(32).toString('hex');
const bob = randomBytes(32).toString('hex');
const eve = randomBytes(32).toString('hex');
const webOrigin = 'https://example.org';
const packet = {m:10,speed:6,dir:1,rpm:81,w:325};
const start = 1_900_000_000_000;
const event = {title:'Mandagstur',route:'tryvann',start,capacity:2};
const open = 'open-tryvann';
const newTime = () => ({now:start - 30_000});
const listen = async server => {
  server.listen(0,'127.0.0.1');
  await once(server,'listening');
  return 'http://127.0.0.1:' + server.address().port;
};
function scratch() {
  const dir = mkdtempSync(join(tmpdir(),'driv-rides-'));
  return {dir, remove:() => {
    assert.equal(dirname(dir),tmpdir());
    rmSync(dir,{recursive:true,force:true});
  }};
}
async function service(t, opts={}, time=newTime()) {
  const server = makeServer({database:':memory:',adminToken:admin,webOrigin,...opts}, () => time.now);
  const origin = await listen(server);
  async function stop() {
    if (server.listening) await new Promise(ok => server.close(ok));
  }
  t.after(stop);
  const request = async (method, path, key, data, status=200, extra={}) => {
    const r = await fetch(origin + path, {method,
      headers:{...(key && {Authorization:'Bearer ' + key}), 'Content-Type':'application/json', ...extra},
      body:data === undefined ? undefined : JSON.stringify(data),
    });
    const value = await r.json();
    assert.equal(r.status, status, method + ' ' + path + ' ' + JSON.stringify(value));
    if (status >= 400) assert.equal(typeof value.error, 'string');
    return value;
  };
  return {
    request,stop,origin,time,
    list:token => request('GET','/v1/events',token),
    create:(data=event,key=admin,status) => request('POST','/v1/events',key,data,status),
    join:(id,key,name,status) => request('POST','/v1/events/'+id+'/join',key,{name},status),
    tick:(id,key,data=packet,status) => request('POST','/v1/events/'+id+'/tick',key,data,status),
    leave:(id,key,status) => request('DELETE','/v1/events/'+id+'/join',key,undefined,status),
    cancel:(id,key=admin,status) => request('DELETE','/v1/events/'+id,key,undefined,status),
  };
}

test('organizer, capacity, duplicate actions, cancellation and slot recovery', async t => {
  const api = await service(t);
  await api.create(event,alice,403);
  for (const data of [{capacity:1},{capacity:101},{route:'evil'},{title:'\n'},{start:api.time.now}])
    await api.create({...event,...data},admin,400);
  const {id} = (await api.create()).event;
  assert.equal((await api.create()).event.id,id);
  await api.create({...event,capacity:3},admin,409);
  await api.join(id,admin,'Admin',401);
  await api.join(id,alice,'Åse');
  const again = await api.join(id,alice,'Åse');
  assert.equal(again.event.joined,1);
  assert.deepEqual(again.peers,[]);
  const responses = await Promise.all([bob,eve].map(key => fetch(api.origin+'/v1/events/'+id+'/join',{
    method:'POST', headers:{Authorization:'Bearer '+key,'Content-Type':'application/json'}, body:JSON.stringify({name:'Otto'}),
  })));
  assert.deepEqual(responses.map(r=>r.status).sort(),[200,409]);
  const winner = responses[0].ok ? bob : eve;
  const loser = winner === bob ? eve : bob;
  const list = await api.list(alice);
  assert.equal(list.events[0].joined,2);
  assert.equal(list.events[0].joinedByMe,true);
  assert.equal((await api.list(loser)).events[0].joinedByMe,false);
  assert.equal(JSON.stringify(list).includes('Åse'),false);
  await api.leave(id,winner);
  await api.leave(id,winner);
  await api.join(id,loser,'Per');
  await api.cancel(id,alice,403);
  await api.cancel(id);
  await api.cancel(id);
  assert.deepEqual((await api.list()).events,[]);
  await api.tick(id,alice,packet,404);
});

test('two riders share clock and positions, reject invalid fields, limit late entry, clear stale peers', async t => {
  const api = await service(t);
  const {id} = (await api.create({...event,capacity:20})).event;
  await api.tick(id,alice,packet,403);
  await api.join(id,alice,'Allan');
  await api.tick(id,alice);
  const waiting = await api.join(id,bob,'Lars');
  assert.equal(waiting.now,start-30_000);
  assert.deepEqual(waiting.peers,[{id:1,name:'Allan',m:0,speed:0,dir:1,w:0,rpm:0}]);
  api.time.now=start;
  for (const data of [{speed:31},{dir:0},{m:21},{m:5591},{rpm:-1},{w:3501},{m:'7'},{bpm:184}])
    await api.tick(id,alice,{...packet,...data},400);
  await api.tick(id,alice,packet);
  const b=await api.tick(id,bob);
  assert.deepEqual(b.peers,[{id:1,name:'Allan',...packet}]);
  assert.equal(b.event.online,2);
  api.time.now+=6001;
  assert.deepEqual((await api.tick(id,bob)).peers,[]);
  api.time.now=start+600_001;
  await api.join(id,eve,'Inga',410);
  assert.equal((await api.join(id,alice,'Allan')).event.joined,2);
  api.time.now=start+6*3_600_000;
  assert.deepEqual((await api.list()).events,[]);
  await api.tick(id,alice,packet,404);
});

test('open rooms are distinct, support loops, return only eight nearest, expire seats', async t => {
  const api = await service(t);
  const id = 'open-kongsveien';
  assert.equal((await api.join(open,bob,'Per')).event.start,0);
  assert.deepEqual((await api.join(id,alice,'Åse')).peers,[]);
  assert.deepEqual((await api.list()).events,[]);
  await api.cancel(id,admin,400);
  const tokens = Array.from({length:10}, () => randomBytes(32).toString('hex'));
  for (const [i,key] of tokens.entries()) await api.join(id,key,'Navn '+i);
  api.time.now+=7000;
  for (const [i,key] of tokens.entries()) await api.tick(id,key,{...packet,m:i===9?8963:20+i});
  const nearby=await api.tick(id,alice,{...packet,m:0});
  assert.equal(nearby.peers.length,8);
  assert.equal(nearby.peers[0].name,'Navn 9');
  assert.equal(nearby.peers[7].name,'Navn 6');
  assert.equal((await api.tick(id,tokens[9],{...packet,m:2})).event.online,11);
  api.time.now+=90_001;
  await api.tick(id,alice,packet,403);
  assert.equal((await api.join(id,bob,'Per')).event.joined,1);
});

test('durable registration survives process restart, raw secrets and ride telemetry do not', async t => {
  const {dir,remove} = scratch();
  const database = join(dir,'events.sqlite');
  const api = await service(t,{database});
  const {id} = (await api.create()).event;
  await api.join(id,alice,'Åse');
  await api.join(open,bob,'OpenName');
  await api.stop();
  const file = readFileSync(database);
  for (const secret of [admin,alice,bob,'OpenName']) assert.equal(file.includes(secret),false);
  const after = await service(t,{database});
  t.after(remove);
  const [saved] = (await after.list(alice)).events;
  assert.equal(saved.joinedByMe,true);
  assert.equal(saved.online,0);
  await after.tick(id,alice);
  await after.tick(open,bob,packet,403);
});

test('input validation, per-rider limit and recovery', async t => {
  const api = await service(t);
  for (const name of ['','\u202eRune','\na','a|b','x'.repeat(19)]) await api.join(open,alice,name,400);
  await api.join(open,alice,'a'.repeat(5000),413);
  await api.join(open,alice,'Test');
  for (let i=0;i<24;i++) await api.tick(open,alice,{...packet,m:0});
  await api.tick(open,alice,packet,429);
  api.time.now+=1000;
  await api.tick(open,alice,packet);
});

test('pack manifest, release CORS, HEAD and ranges. Refuse other files or unsafe layout', async t => {
  const {dir:folder,remove}=scratch();
  assert.throws(()=>makeServer({database:join(folder,'db'),folder}),/DRIV_DB/);
  assert.throws(()=>makeServer({database:':memory:',adminToken:'test'}),/DRIV_ADMIN_TOKEN/);
  const api=await service(t,{folder});
  t.after(remove);
  await api.request('GET','/v1/release',null,undefined,404);
  mkdirSync(join(folder,'download'));
  mkdirSync(join(folder,'packs','chunks'),{recursive:true});
  const chunk = '/packs/chunks/'+'b'.repeat(64)+'.bin';
  const release = '/download/DRIV-Windows.zip';
  writeFileSync(join(folder,release),'1234567890');
  writeFileSync(join(folder,chunk),'ABCDEF');
  writeFileSync(join(folder,'packs','tryvann.json'),'{}');
  writeFileSync(join(folder,'download','private.key'),'sensitive');
  const get=(path,request={})=>fetch(api.origin+path,request);
  for(const path of ['/v1/release','/v1/events']) {
    const response = await get(path,{headers:{Origin:webOrigin}});
    assert.equal(response.headers.get('access-control-allow-origin'),webOrigin);
    if(path==='/v1/release') assert.deepEqual(await response.json(),{url:release,bytes:10});
  }
  for (const path of ['/download/private.key','/packs/','/packs/chunks/%2e%2e%2fprivate.key','/packs/evil.json'])
    assert.equal((await get(path)).status,404);
  assert.equal((await get('/v1/events',{headers:{Origin:'https://other.example.org'}})).status,403);
  const head=await get(release,{method:'HEAD'});
  assert.equal(head.headers.get('content-length'),'10');
  assert.equal(await head.text(),'');
  assert.equal((await get('/packs/tryvann.json')).headers.get('cache-control'),'no-store');
  assert.match((await get(chunk)).headers.get('cache-control'),/immutable/);
  for (const [range,expected,contentRange] of [['bytes=0-2','ABC','bytes 0-2/6'],['bytes=-2','EF','bytes 4-5/6'],['bytes=3-','DEF','bytes 3-5/6']]) {
    const partial=await get(chunk,{headers:{Range:range}});
    assert.equal(partial.status,206);
    assert.equal(partial.headers.get('content-range'),contentRange);
    assert.equal(await partial.text(),expected);
  }
  assert.equal((await get(chunk,{headers:{Range:'bytes=8-12'}})).status,416);
});

const profileName='Testprofil1234567890';
const subjectA='526ab077-101a-4baa-adcc-8bf3882b3cad';
const subjectB='ff68441a-5922-4964-9333-98a6d3d6c719';
const jwtFor=sub=>'test.'+Buffer.from(JSON.stringify({sub})).toString('base64url')+'.jwt';
async function accountsMock(t) {
  const mock=http.createServer((req,res)=>{
    req.resume();
    const jwt=req.headers.authorization;
    assert.equal(req.headers.apikey,'anon');
    res.setHeader('Content-Type','application/json');
    if(req.url==='/rest/v1/rpc/driv_access' && req.method==='POST') return res.end(JSON.stringify(jwt!=='Bearer bad.test.jwt'));
    assert.equal(req.url,'/rest/v1/driv_profiles?select=user_id,nickname');
    assert.equal(req.method,'GET');
    const user_id=jwt==='Bearer '+jwtFor(subjectB) ? subjectB : subjectA;
    res.end(JSON.stringify(jwt==='Bearer many.test.jwt' ? [{nickname:'A'},{nickname:'B'}] : [{nickname:profileName,user_id}]));
  });
  const supabaseUrl=await listen(mock);
  t.after(()=>mock.close());
  return {supabaseUrl,anonKey:'anon'};
}
test('protected download and native sign-in, release metadata, revocation, account binding', async t=>{
  const opts=await accountsMock(t);
  const {dir:folder,remove}=scratch();
  t.after(remove);
  assert.throws(()=>makeServer({database:':memory:',host:'0.0.0.0'}),/privat/);
  assert.throws(()=>makeServer({database:':memory:',host:'127.0.0.1',trustProxy:true}),/privat/);
  assert.throws(()=>makeServer({...opts,database:':memory:',anonKey:'sb_secret_invalid',webOrigin}),/klientnøkkel/);
  const api=await service(t,{folder,...opts});
  const installer='/download/DRIV-Setup.exe';
  const browser={Origin:webOrigin};
  const jwt=jwtFor(subjectA);
  const metadata=join(folder,'download','version.json');
  const fixture=Buffer.from('private file');
  const release={bytes:fixture.length,version:'0.1.0.5',sha256:createHash('sha256').update(fixture).digest('hex')};
  mkdirSync(join(folder,'download'));
  mkdirSync(join(folder,'packs'));
  writeFileSync(join(folder,installer),fixture);
  writeFileSync(join(folder,'download','DRIV-Windows.zip'),'old');
  writeFileSync(join(folder,'packs','catalog.json'),'{}');
  await api.request('GET','/v1/release',null,undefined,404,browser);
  writeFileSync(metadata,JSON.stringify({...release,sha256:'0'.repeat(64)}));
  await api.request('GET','/v1/release',null,undefined,404,browser);
  writeFileSync(metadata,JSON.stringify(release));
  assert.deepEqual(await api.request('GET','/v1/release',null,undefined,200,browser),
    {bytes:fixture.length,url:installer,private:true,version:release.version});
  await api.request('GET','/download/DRIV-Windows.zip',null,undefined,404);
  await api.request('GET','/download/version.json',null,undefined,404);
  const cors=await fetch(api.origin+installer,{method:'OPTIONS',headers:browser});
  assert.match(cors.headers.get('access-control-allow-headers'),/Authorization/);
  await api.request('GET',installer,null,undefined,401,browser);
  await api.request('GET',installer,'bad.test.jwt',undefined,403,browser);
  const file=await fetch(api.origin+installer,{headers:{...browser,Authorization:'Bearer '+jwt}});
  assert.equal(file.headers.get('access-control-allow-origin'),webOrigin);
  assert.equal(file.headers.get('content-type'),'application/octet-stream');
  assert.deepEqual(Buffer.from(await file.arrayBuffer()),fixture);
  await api.request('GET','/packs/catalog.json',alice,undefined,401);
  await api.request('POST','/v1/session',jwt,{device:'bad'},401);
  await api.request('POST','/v1/session','bad.test.jwt',{device:alice},403);
  const profile=await api.request('POST','/v1/session',jwt,{device:alice});
  assert.match(profile.account,/^[a-f0-9]{64}$/);
  assert.equal(profile.nickname,profileName);
  assert.deepEqual(await api.request('POST','/v1/session',jwt,{device:bob}),profile);
  await api.request('POST','/v1/session',jwtFor(subjectB),{device:bob},401);
  await api.request('GET','/packs/catalog.json',alice);
  await api.request('DELETE','/v1/session',alice);
  await api.request('GET','/packs/catalog.json',alice,undefined,401);
  api.time.now+=75*60_000;
  await api.request('GET','/packs/catalog.json',bob,undefined,401);
});

test('private access fails closed, checks RLS, single-use code, expiry and verified names', async t=>{
  assert.throws(()=>makeServer({database:':memory:',anonKey:'abc'}),/DRIV_SUPABASE/);
  const api=await service(t,await accountsMock(t));
  const pair=(jwt=jwtFor(subjectA),status)=>api.request('POST','/v1/pair',jwt,undefined,status,{Origin:webOrigin});
  const redeem=(code,key=alice,status)=>api.request('POST','/v1/access',key,{code},status);
  const preflight=await fetch(api.origin+'/v1/pair',{method:'OPTIONS',headers:{Origin:webOrigin}});
  assert.equal(preflight.status,204);
  assert.match(preflight.headers.get('access-control-allow-headers'),/Authorization/);
  await pair('bad.test.jwt',403);
  await pair('many.test.jwt',403);
  await pair(jwtFor('00000000-0000-0000-0000-000000000001'),403);
  assert.equal((await api.list(alice)).private,true);
  assert.equal((await api.list(alice)).nickname,null);
  await api.join(open,alice,'Fake',401);
  const code=(await pair()).code;
  assert.match(code,/^[A-Z0-9]{10}$/);
  assert.deepEqual(await redeem(code),{nickname:profileName});
  await redeem(code,bob,401);
  await api.join(open,alice,'Fake');
  assert.equal((await api.list(alice)).nickname,profileName);
  assert.equal((await api.list()).nickname,null);
  const {id}=(await api.create()).event;
  await api.join(id,alice,'Fake');
  await redeem((await pair()).code,eve);
  assert.equal((await api.list(eve)).events[0].joinedByMe,true);
  assert.equal((await api.join(id,eve,'New PC')).event.joined,1);
  await redeem((await pair(jwtFor(subjectB))).code,bob);
  assert.equal((await api.list(bob)).events[0].joinedByMe,false);
  assert.equal((await api.join(open,bob,'Fake2')).peers[0].name,profileName);
  const old=(await pair()).code;
  api.time.now+=180_000;
  await redeem(old,eve,401);
  api.time.now+=12*3_600_000;
  await api.tick(open,alice,packet,401);
});

test('account totals persist, remain isolated across identical nicknames and ignore repeated or lower snapshots',async t=>{
  const {dir,remove}=scratch();
  const config={...await accountsMock(t),database:join(dir,'sync.sqlite')};
  const guest=await service(t);
  await guest.request('GET','/v1/totals',jwtFor(subjectA),undefined,404);
  const api=await service(t,config);
  const read=(id,status)=>api.request('GET','/v1/totals',jwtFor(id),undefined,status,{Origin:webOrigin});
  const send=(key,totals,status)=>api.request('POST','/v1/totals',key,totals,status);
  const connect=async (id,key)=>{
    const {code}=await api.request('POST','/v1/pair',jwtFor(id));
    return api.request('POST','/v1/access',key,{code});
  };
  const none={rides:null,metres:null,seconds:null};
  const first={rides:14,metres:564123,seconds:72_445};
  const next={rides:15,metres:584123,seconds:75_776};
  assert.deepEqual(await read(subjectA),none);
  const cors=await fetch(api.origin+'/v1/totals',{method:'OPTIONS',headers:{Origin:webOrigin}});
  assert.equal(cors.status,204);
  assert.match(cors.headers.get('access-control-allow-headers'),/Authorization/);
  await send(alice,first,401);
  await connect(subjectA,alice);
  await connect(subjectB,bob);
  await api.request('GET','/v1/totals',alice,undefined,401);
  await api.request('POST','/v1/totals',alice,first,403,{Origin:webOrigin});
  for(const invalid of [{rides:1.5},{seconds:-1},{metres:2**54},{hr:177}]) await send(alice,{...first,...invalid},400);
  assert.deepEqual(await send(alice,first),first);
  assert.deepEqual(await send(alice,first),first);
  assert.deepEqual(await read(subjectB),none);
  assert.deepEqual(await send(alice,next),next);
  assert.deepEqual(await send(alice,{...first,rides:16}),next);
  assert.deepEqual(await send(alice,{rides:0,metres:0,seconds:0}),next);
  assert.deepEqual(await send(bob,first),first);
  assert.deepEqual(await read(subjectA),next);
  assert.deepEqual(await read(subjectB),first);
  await api.stop();
  const bytes=readFileSync(config.database);
  for(const key of [subjectA,subjectB,profileName,jwtFor(subjectA),alice]) assert.equal(bytes.includes(key),false);
  const again=await service(t,config);
  t.after(remove);
  assert.deepEqual(await again.request('GET','/v1/totals',jwtFor(subjectA)),next);
  await again.request('POST','/v1/totals',alice,first,401);
});
