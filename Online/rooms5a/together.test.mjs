// Disposable loopback-only room tests. Use ephemeral credentials; never log them.
import {test} from 'node:test';
import assert from 'node:assert/strict';
import {randomBytes} from 'node:crypto';
import {once} from 'node:events';
import {createConnection} from 'node:net';
import {setTimeout as pause} from 'node:timers/promises';
import {courses,receive,send} from './protocol.mjs';
import {openTogether} from './together.mjs';

const token=()=>randomBytes(24).toString('hex');
const route='tryvann';
const version=courses[route].version;
const sample=(m=200,sign=1,power=300,hold=true)=>({p:[m,power?7:0,sign,power?80:0,power],hold,ms:-1});
const ride=(code,name,key=token())=>({op:'join',route,version,code,name,token:key});

async function harness(t){
  let time=Date.now();
  const server=await openTogether({port:0,countdown:3,now:()=>time});
  t.after(()=>server.close());
  async function client(){
    const socket=createConnection(server.port,'127.0.0.1');
    await once(socket,'connect');
    let response;
    receive(socket,8192,x=>response?.(x));
    socket.on('error',()=>socket.destroy());
    socket.on('close',()=>response?.(null));
    function ask(message){
      return new Promise((resolve,reject)=>{
        if(socket.destroyed){resolve(null);return;}
        const expiry=setTimeout(()=>reject(Error('No reply')),3000);
        response=x=>{clearTimeout(expiry);response=null;resolve(x);};
        send(socket,message);
      });
    }
    return {ask,socket};
  }
  const command=async msg=>(await client()).ask(msg);
  const create=async (key=token())=>command({op:'create',route,version,token:key});
  const hostKey=token();
  const {code}=await create(hostKey);
  const join=async request=>{
    const c=await client();
    const result=await c.ask(request);
    assert.ok(result.joined);
    return {...c,id:result.joined};
  };
  return {advance:ms=>time+=ms,command,create,hostKey,code,join};
}

test('private lookup, map revision, creator-only close, rate limit, isolation',async t=>{
  const {command,create,hostKey,code,advance}=await harness(t);
  const details=await command({op:'resolve',code});
  assert.ok(details.code===code && details.version===version && details.route===route);
  assert.ok(details.expires>0 && !details.token);
  assert.equal((await command({...ride(code,'R'),version:'unknown'})).error,'version');
  assert.equal((await command({...ride(code,'R'),route:'sorkedalen',version:courses.sorkedalen.version})).error,'version');
  assert.equal((await command({op:'close',code,token:token()})).error,'invalid');
  const second=await create();
  assert.ok(code!==second.code);
  for(let i=0;i<5;i++)assert.equal((await command({op:'resolve',code:'BAD'})).error,'invalid');
  assert.equal((await command({op:'resolve',code})).error,'limited');
  const closed=await command({op:'close',code,token:hostKey});
  assert.ok(closed.closed);
  advance(61_000);
  assert.equal((await command({op:'resolve',code})).error,'invalid');
  assert.ok((await command({op:'resolve',code:second.code})).route===route);
});

test('invitation expires after 30 min, fresh rides resume beyond invitation lifetime',async t=>{
  const {command,code,advance,join}=await harness(t);
  const hello=ride(code,'Guest');
  advance(30*60_000-300);
  const guest=await join(hello);
  await guest.ask(sample());
  advance(500);
  assert.equal((await command({op:'resolve',code})).error,'expired');
  assert.equal((await command(ride(code,'Other'))).error,'expired');
  const fresh=await join(hello);
  assert.equal(fresh.id,guest.id);
  const ok=await fresh.ask(sample());
  assert.equal(ok.online,1);
  assert.equal(await guest.ask(sample()),null);
});

test('all ready, host required, synchronized start, stale, pause, reverse, opt-in and assisted opt-out',async t=>{
  const {hostKey,code,advance,join}=await harness(t);
  const guest=await join(ride(code,'Guest'));
  const guest2=await join(ride(code,'Other'));
  assert.deepEqual((await guest.ask({waiting:true})).waiting,['Guest','Other']);
  assert.equal((await guest.ask(sample())).delay,999000);
  assert.equal((await guest2.ask(sample())).delay,999000);
  await guest2.ask({leave:true});
  const host=await join(ride(code,'Host',hostKey));
  assert.equal((await host.ask({...sample(),ready:false})).delay,999000);
  assert.equal((await host.ask(sample())).delay,3000);
  advance(500);
  assert.equal((await guest.ask(sample())).delay,2500);
  assert.equal((await guest.ask({...sample(),ready:false})).delay,999000);
  for(let i=0;i<=6;i++){
    advance(500);
    const b=await guest.ask(sample(198,1,180));
    const a=await host.ask(sample());
    assert.equal(a.delay,3000-500*i);
    assert.equal(b.delay,a.delay);
  }
  const result=await host.ask(sample());
  assert.equal(result.buddy,guest.id);
  assert.equal(result.online,2);
  assert.equal(result.peers[0][6],180);
  assert.equal((await guest.ask(sample(198,1,0))).buddy,0);
  assert.equal((await host.ask(sample())).buddy,0);
  assert.equal((await guest.ask(sample(198,-1,180))).buddy,0);
  assert.equal((await host.ask(sample())).buddy,0);
  assert.equal((await guest.ask(sample(198,1,180,false))).buddy,0);
  assert.equal((await host.ask(sample())).buddy,0);
  advance(100);
  assert.equal((await guest.ask(sample(198,1,180))).buddy,host.id);
  advance(601);
  const stale=await host.ask(sample());
  assert.equal(stale.buddy,0);assert.equal(stale.peers.length,0);
  advance(1000);
  assert.equal((await host.ask(sample())).online,1);
});

test('late rider behind host, no placement on reconnect after 31 seconds, room closes for everyone',async t=>{
  const {hostKey,code,advance,join,command}=await harness(t);
  const host=await join(ride(code,'Host',hostKey));
  const b=await join(ride(code,'Guest'));
  for(let i=0;i<=6;i++){
    advance(500);await host.ask(sample(1500,-1));await b.ask(sample(1510,-1));
  }
  const hello=ride(code,'Late');
  const late=await join(hello);
  const blocked=await late.ask({...sample(),ready:false});
  assert.equal(blocked.delay,999000);
  assert.ok(!blocked.spawn);
  const release=await late.ask(sample());
  assert.deepEqual(release.spawn,[1503,-1]);
  assert.ok(!(await late.ask(sample())).spawn);
  late.socket.destroy();
  advance(31_000);
  await host.ask(sample(1400,-1));
  const returned=await join(hello);
  assert.equal(returned.id,late.id);
  const again=await returned.ask(sample(1405,-1));
  assert.equal(again.online,2);
  assert.ok(!again.spawn);
  const h=await host.ask(sample(1400,-1));
  assert.equal(h.peers.length,1);
  assert.equal(h.peers[0][2],1405);
  assert.ok((await command({op:'close',code,token:hostKey})).closed);
  await pause(50);
  assert.ok(host.socket.destroyed && returned.socket.destroyed);
});

test('disconnected names stay with their original slot until leave or expiry',async t=>{
  const {hostKey,code,advance,join,command}=await harness(t);
  const host=await join(ride(code,'Host',hostKey));
  const hello=ride(code,'Gj\u00f8st');
  const first=await join(hello);
  first.socket.destroy();
  // Wait for the server to observe the close before trying a new session.
  for(let n=0;n<30;n++){
    if((await host.ask({waiting:true})).waiting.length===1)break;
    await pause(5);
    advance(100);
  }
  assert.deepEqual((await host.ask({waiting:true})).waiting,['Host']);
  const other=ride(code,'GJ\u00d8ST');
  assert.equal((await command(other)).error,'invalid');
  const back=await join(hello);
  assert.equal(back.id,first.id);
  assert.deepEqual((await host.ask({waiting:true})).waiting,['Host',hello.name]);
  assert.ok((await back.ask({leave:true})).left);
  const replacement=await join(other);
  assert.notEqual(replacement.id,first.id);
  replacement.socket.destroy();
  advance(600_001);
  assert.notEqual((await join(hello)).id,replacement.id);
});

test('late start waits for a fresh host position through outages, never repositions a started rider',async t=>{
  const {hostKey,code,advance,join}=await harness(t);
  const owner=ride(code,'Host',hostKey), hello=ride(code,'Late');
  const host=await join(owner), active=await join(ride(code,'Active'));
  for(let i=0;i<=6;i++){
    advance(500);await host.ask(sample(1500));await active.ask(sample(1501));
  }
  advance(601);
  const late=await join(hello);
  const checkWaiting=async c=>{
    const frame=await c.ask(sample(0));
    assert.equal(frame.delay,999000);
    assert.equal(frame.buddy,0);
    assert.ok(!frame.spawn);
  };
  await checkWaiting(late);
  const running=await active.ask(sample(1530));
  assert.equal(running.delay,0);
  assert.equal(running.buddy,0);
  assert.deepEqual(running.peers,[]);
  host.socket.destroy();
  late.socket.destroy();
  advance(30_000);
  const resumed=await join(hello);
  assert.equal(resumed.id,late.id);
  await checkWaiting(resumed);
  const back=await join(owner);
  await back.ask({waiting:true});
  await checkWaiting(resumed);
  await back.ask({...sample(1700),ready:false});
  await checkWaiting(resumed);
  await back.ask(sample(1750));
  const frame=await resumed.ask(sample(0));
  assert.equal(frame.delay,0);
  assert.deepEqual(frame.spawn,[1747,1]);
  await back.ask({waiting:true});
  const riding=await resumed.ask(sample(1751));
  assert.equal(riding.delay,0);
  assert.ok(!riding.spawn);
  await back.ask(sample(1800));
  assert.ok(!(await resumed.ask(sample(1754))).spawn);
  // A different course has its own start and cannot use the host's station.
  const other=await join({...ride(code,'Different'),shared:true,route:'sorkedalen',version:courses.sorkedalen.version});
  const separate=await other.ask(sample(0));
  assert.equal(separate.delay,0);
  assert.ok(!separate.spawn);
});

test('all 67 routes support creation and control with the matching station revision',async t=>{
  const {command,advance}=await harness(t);
  const rows=Object.values(courses);
  assert.equal(rows.length,67);
  for(const c of rows){
    advance(61_000);
    const key=token();
    const info=await command({op:'create',route:c.id,version:c.version,token:key});
    assert.ok(info.route===c.id && info.version===c.version,c.id);
    assert.ok((await command({op:'close',code:info.code,token:key})).closed);
  }
});

async function discoverableRoom(t){
  const h=await harness(t);
  const key=token();
  const info=await h.command({op:'create',route,version,token:key,listed:true});
  const owner={...ride(info.code,'Vert',key),visible:true};
  const browse=()=>h.command({op:'browse'});
  const pick=handle=>h.command({op:'pick',handle});
  return {...h,key,info,owner,browse,pick};
}

// Disconnection occurs on a separate socket, so wait for the server to observe it.
async function observe(browse,expected){
  for(let i=0;i<40;i++){
    const {rides}=await browse();
    if(expected(rides))return rides;
    await pause(5);
  }
  assert.fail('Discovery did not reflect the updated connections');
}

test('listing requires both room and host opt-in; browse returns only consented names and safe metadata',async t=>{
  const {command,code,hostKey,join,info,owner,browse,pick}=await discoverableRoom(t);
  // Legacy create without listed remains hidden, even with a new client.
  await join({...ride(code,'Legacy',hostKey),visible:true});
  const otherKey=token();
  const other=await command({op:'create',route,version,token:otherKey,listed:false});
  await join({...ride(other.code,'Private',otherKey),visible:true});
  const guest=await join({...ride(info.code,'Visible'),visible:true});
  await guest.ask({waiting:true});
  assert.deepEqual(await browse(),{rides:[]});
  const first=await join({...owner,visible:false});
  assert.deepEqual(await browse(),{rides:[]});
  const host=await join(owner);
  first.socket.destroy();
  await host.ask({waiting:true});
  await join(ride(info.code,'Unlisted'));
  await join({...ride(info.code,'Hidden'),visible:false});
  const {rides}=await browse();
  assert.equal(rides.length,1);
  const [{handle}]=rides;
  assert.match(handle,/^[0-9a-f]{24}$/);
  assert.deepEqual(rides,[{route,version,handle,online:4,started:false,names:['Vert','Visible']}]);
  const invitation=await pick(handle);
  assert.deepEqual(invitation,info);
  const late=await join({...ride(invitation.code,'Late'),visible:true});
  await late.ask(sample());
  assert.deepEqual((await browse()).rides,[{route,version,handle,online:5,started:false,names:['Vert','Visible','Late']}]);
  await late.ask({leave:true});
  assert.deepEqual(await browse(),{rides});
  guest.socket.destroy();
  await observe(browse,rows=>rows[0]?.online===3 && rows[0].names.length===1);
  assert.deepEqual((await browse()).rides[0].names,['Vert']);
});

test('disconnect, reconnect, changed consent and closing between browsing and picking',async t=>{
  const {join,owner,info,key,browse,pick,command}=await discoverableRoom(t);
  const initial=await join(owner);
  await join({...ride(info.code,'Guest'),visible:true});
  const [{handle}]=(await browse()).rides;
  initial.socket.destroy();
  await observe(browse,rows=>rows.length===0);
  assert.deepEqual(await pick(handle),{error:'invalid'});
  // Rejoining with an older client does not inherit earlier naming consent.
  const privateHost=await join(ride(info.code,owner.name,key));
  assert.deepEqual(await browse(),{rides:[]});
  assert.deepEqual(await pick(handle),{error:'invalid'});
  const back=await join(owner);
  privateHost.socket.destroy();
  assert.equal(back.id,initial.id);
  assert.deepEqual((await browse()).rides,[{route,version,handle,online:2,started:false,names:['Vert','Guest']}]);
  const selection=await pick(handle);
  assert.deepEqual(selection,info);
  assert.deepEqual(await command({op:'close',token:key,code:info.code}),{closed:true});
  assert.deepEqual(await browse(),{rides:[]});
  assert.deepEqual(await pick(handle),{error:'invalid'});
  assert.deepEqual(await command(ride(selection.code,'AfterClose')),{error:'invalid'});
});

test('an expired invitation cannot be browsed or picked while the ride continues',async t=>{
  const {join,owner,browse,pick,advance,command}=await discoverableRoom(t);
  const host=await join(owner);
  const [{handle}]=(await browse()).rides;
  for(let i=0;i<6;i++){
    advance(300_000);
    await host.ask({waiting:true});
  }
  assert.deepEqual(await browse(),{rides:[]});
  assert.deepEqual(await pick(handle),{error:'invalid'});
  assert.deepEqual(await command(ride(owner.code,'Expired')),{error:'expired'});
  assert.equal((await host.ask(sample())).online,1);
});

test('newest rides first, names bounded to ten even when more riders are waiting',async t=>{
  const {join,owner,browse,pick,command,info}=await discoverableRoom(t);
  await join(owner);
  const key=token();
  const next=await command({op:'create',route,version,token:key,listed:true});
  await join({...ride(next.code,'New',key),visible:true});
  for(let i=0;i<11;i++)await join({...ride(next.code,'Guest'+i),visible:true});
  const {rides}=await browse();
  assert.equal(rides.length,2);
  assert.equal(rides[0].online,12);
  assert.deepEqual(rides[0].names,['New',...Array.from({length:9},(_,i)=>'Guest'+i)]);
  assert.notEqual(rides[0].handle,rides[1].handle);
  assert.deepEqual(await pick(rides[0].handle),next);
  assert.deepEqual(await pick(rides[1].handle),info);
});

test('invalid opt-ins and handles reveal nothing; the normal lookup budget also applies to browse and pick',async t=>{
  const {join,owner,browse,pick,command,advance,key,info}=await discoverableRoom(t);
  assert.deepEqual(await command({op:'create',route,version,token:token(),listed:'true'}),{error:'invalid'});
  assert.deepEqual(await command({...owner,visible:1}),{error:'invalid'});
  await join(owner);
  const [{handle}]=(await browse()).rides;
  for(const wrong of [undefined,null,[],info.code,'A'.repeat(24),handle.slice(0,23)+(handle.endsWith('0')?'1':'0')])
    assert.deepEqual(await pick(wrong),{error:'invalid'});
  assert.deepEqual(await command({op:'browse',code:info.code,token:key}),{error:'limited'});
  assert.deepEqual(await command({op:'pick',handle,code:info.code,token:key}),{error:'limited'});
  advance(61_000);
  assert.deepEqual(await pick(handle),info);
});

test('listing distinguishes equipment check, countdown and ride in progress',async t=>{
  const {join,owner,browse,advance}=await discoverableRoom(t);
  const host=await join(owner);
  const guest=await join({...ride(owner.code,'Guest'),visible:true});
  assert.equal((await browse()).rides[0].started,false);
  await host.ask(sample());await guest.ask(sample());
  assert.equal((await browse()).rides[0].started,false);
  for(let step=0;step<6;step++){
    advance(500);await host.ask(sample());await guest.ask(sample());
  }
  assert.deepEqual((await host.ask(sample())).delay,0);
  assert.equal((await browse()).rides[0].started,true);
});

test('five riders: the directory shares only opted-in, current measurements and clears them on reconnect',async t=>{
  const {join,owner,browse,advance,command}=await discoverableRoom(t);
  const inspect=async()=> (await command({op:'browse',metrics:true})).rides[0];
  assert.deepEqual(await command({...owner,metrics:1}),{error:'invalid'});
  const listed={...owner,metrics:true};
  const clients=[
    await join(listed),
    await join({...ride(owner.code,'NameOnly'),visible:true}),
    await join({...ride(owner.code,'Hidden'),visible:false,metrics:true}),
    await join({...ride(owner.code,'Shared'),visible:true,metrics:true}),
    await join({...ride(owner.code,'NoRatio'),visible:true,metrics:true})
  ];
  const update=async()=>{
    for(const [i,c] of clients.entries()){
      const out=await c.ask({...sample(1000+i*3,1,251+i),ratio:i===4?'-':2.788+i});
      assert.ok(out);
    }
  };
  await update();
  assert.equal((await inspect()).stats,undefined);
  for(let i=0;i<7;i++){advance(500);await update();}
  assert.equal((await browse()).rides[0].stats,undefined); // 0.5.1 client
  const row=await inspect();
  assert.equal(row.online,5);
  assert.deepEqual(row.names,['Vert','NameOnly','Shared','NoRatio']);
  assert.deepEqual(row.stats,[{index:0,m:1000,w:251,ratio:2.79},{index:2,m:1009,w:254,ratio:5.79},{index:3,m:1012,w:255}]);
  await clients[3].ask({...sample(),ready:false});
  await clients[4].ask({waiting:true});
  assert.deepEqual((await inspect()).stats,[row.stats[0]]);
  advance(601);
  assert.equal((await inspect()).stats,undefined);
  const old=clients[0];
  clients[0]=await join(owner);
  assert.equal(clients[0].id,old.id);
  await update();
  const after=await inspect();
  assert.equal(after.online,5);
  assert.deepEqual(after.stats,row.stats.slice(1));
  assert.deepEqual(after.names,row.names);
});
