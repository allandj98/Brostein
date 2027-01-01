import {test} from 'node:test';
import assert from 'node:assert/strict';
import net from 'node:net';
import {once} from 'node:events';
import {setTimeout as wait} from 'node:timers/promises';
import {randomBytes} from 'node:crypto';
import {openTogether} from '../together.mjs';
import {courses} from '../protocol.mjs';
import {allowSet,checkHost,createGate,connectPrivate} from './tunnel.mjs';
const sample={host:'brostein.example.ts.net',allow:['100.90.80.79','fd7a:115c:a1e0::77'],accessChecked:true};
const status={BackendState:'Running',Self:{DNSName:sample.host+'.',TailscaleIPs:['100.91.90.89']}};
test('only the selected host, one guest and an empty Serve configuration',()=>{
  assert.equal(checkHost(sample,status,{}).size,2);
  for(const overrides of [{host:'test.example.ts.net'},{allow:['192.168.1.1']},{allow:[]},{allow:['100.90.80.79','100.90.80.78']},
       {allow:['100.91.90.89']},{allow:['::ffff:100.90.80.79']},{accessChecked:false}])
    assert.throws(()=>checkHost({...sample,...overrides},status,{}));
  assert.throws(()=>checkHost(sample,{...status,BackendState:'Stopped'},{}));
  assert.throws(()=>checkHost(sample,{...status,Self:{...status.Self,Online:false}},{}));
  assert.throws(()=>checkHost(sample,status,{TCP:{443:{}}}));
  assert.throws(()=>checkHost(sample,status,{AllowFunnel:{}}));
});
test('private relay accepts the selected Mac and denies unknown addresses, plaintext and malformed headers', {timeout:8500},async t=>{
  const host=await openTogether({port:0});
  const gate=await createGate(allowSet(sample.allow),host.port);
  t.after(async()=>{gate.close();await host.close()});
  const ipv4='0d0a0d0a000d0a515549540a2111000c645a504f645b5a5907d001bb';
  const ipv6='0d0a0d0a000d0a515549540a21210024fd7a115ca1e000000000000000000077fd7a115ca1e00000000000000000007807d001bb';
  async function ask(header,split=false) {
    const s=net.createConnection(gate.port,'127.0.0.1');
    let reply='';
    const end=new Promise(resolve=>{s.on('close',()=>resolve(reply));s.on('error',()=>s.destroy());s.on('data',buf=>{reply+=buf})});
    await once(s,'connect');
    const request=JSON.stringify({op:'create',route:'tryvann',version:courses.tryvann.version,token:randomBytes(24).toString('hex')})+'\n';
    if(split){s.write(Buffer.from(header.slice(0,16),'hex'));await wait(25);header=header.slice(16)}
    s.write(Buffer.concat([Buffer.from(header,'hex'),Buffer.from(request)]));
    return end;
  }
  for(const bad of ['',ipv4.replace('504f','504e'),ipv4.replace('2111','2011'),ipv4.replace('000c','ffff'),ipv6.replace('0077','0076')])
    assert.equal(await ask(bad),'');
  assert.equal(JSON.parse(await ask(ipv4,true)).route,'tryvann');
  assert.equal(JSON.parse(await ask(ipv6)).route,'tryvann');
});

import {spawn} from 'node:child_process';
import {createInterface} from 'node:readline';
import {PassThrough} from 'node:stream';
import {EventEmitter} from 'node:events';
import {fileURLToPath} from 'node:url';
const helper=fileURLToPath(new URL('./game-host.mjs',import.meta.url));

async function reserve(){
  const guard=net.createServer();
  guard.listen(0,'127.0.0.1');
  await once(guard,'listening');
  const port=guard.address().port;
  return {port,release:()=>new Promise(resolve=>guard.close(resolve))};
}
function childHost(t,port){
  const script="import {runGameHost} from './game-host.mjs'; await runGameHost(undefined,"+port+")";
  const proc=spawn(process.execPath,['--input-type=module','-e',script],{
    cwd:import.meta.dirname,windowsHide:true,
    env:{...process.env,ProgramFiles:'',NODE_OPTIONS:''},stdio:'pipe'});
  let out='',err='';
  proc.stdout.on('data',x=>out+=x);
  proc.stderr.on('data',x=>err+=x);
  const lines=createInterface({input:proc.stdout})[Symbol.asyncIterator]();
  const done=once(proc,'close');
  t.after(()=>{if(proc.exitCode===null && proc.signalCode===null)proc.kill()});
  async function exited(expectedCode=0,expectedText='LOCAL\nMISSING\n'){
    assert.equal((await done)[0],expectedCode);
    assert.equal(out,expectedText);
    assert.equal(err,'');
  }
  return {proc,exited,lines};
}
async function ready(t,port){
  const child=childHost(t,port);
  assert.equal((await child.lines.next()).value,'LOCAL');
  assert.equal((await child.lines.next()).value,'MISSING');
  return child;
}

test('a second window cannot stop another host and an explicit stop releases the room',{timeout:12000},async t=>{
  const holder=await reserve();await holder.release();
  const {port}=holder;
  const first=await ready(t,port);
  const conflict=childHost(t,port);
  await conflict.exited(2,'BUSY\n');
  const client=net.createConnection(port,'127.0.0.1');
  t.after(()=>client.destroy());
  await once(client,'connect');
  const read=createInterface({input:client})[Symbol.asyncIterator]();
  client.write(JSON.stringify({op:'create',route:'tryvann',version:courses.tryvann.version,token:randomBytes(24).toString('hex')})+'\n');
  assert.equal(JSON.parse((await read.next()).value).route,'tryvann');
  first.proc.stdin.write('st');
  await wait(35);
  first.proc.stdin.write('op\r\n');
  await first.exited();
  const second=await ready(t,port);
  const connected=net.createConnection(port,'127.0.0.1');
  await once(connected,'connect');
  const closed=once(connected,'close');
  second.proc.stdin.end();
  await second.exited();
  await closed;
});

test('an abruptly closed control pipe leaves no listener',{timeout:9000},async t=>{
  const holder=await reserve();await holder.release();
  const parent=await ready(t,holder.port);
  parent.proc.stdin.destroy();
  await parent.exited();
  const next=await ready(t,holder.port);
  next.proc.stdin.end();
  await next.exited();
});

test('helper entry point fails closed with surplus arguments',{timeout:6000},async()=>{
  const p=spawn(process.execPath,[helper,'extra','arguments'],{windowsHide:true,stdio:'pipe'});
  let out='',err='';
  p.stdout.on('data',b=>out+=b);
  p.stderr.on('data',b=>err+=b);
  assert.equal((await once(p,'close'))[0],1);
  assert.equal(out,'ERROR\n');
  assert.equal(err,'');
});

test('foreground private relay needs confirmed DNS, TLS, PROXY and matching relay before PRIVATE',{timeout:6500},async t=>{
  const host=await openTogether({port:0});
  t.after(()=>host.close());
  for(const stop of ['lost','abort']){
    const c=new AbortController();t.after(()=>c.abort());
    const events=[];
    let target;
    const fake=new EventEmitter();
    Object.assign(fake,{pid:123,exitCode:null,signalCode:null,kill(){this.killed=true},stdout:new PassThrough(),stderr:new PassThrough()});
    const api={
      query:async (_,args)=>args.length===1 ? status : {},
      spawn:(path,args,opts)=>{
        assert.equal(path,'test');
        assert.deepEqual(args.slice(0,3),['serve','--proxy-protocol=2','--tls-terminated-tcp=443']);
        assert.deepEqual(opts.stdio,['ignore','pipe','pipe']);
        target=args.at(-1);
        return fake;
      }
    };
    await connectPrivate({port:host.port,config:sample,cli:'test',signal:c.signal,report:x=>events.push(x)},api);
    fake.stdout.write('Available within your tailnet:\r\n|-- tcp://other.example.ts.net:443 (TLS terminated, PROXY protocol v2)\r\n|--> '+target+'\r\n');
    assert.deepEqual(events,['LINKING']);
    fake.stdout.write('|-- tcp://'+sample.host+':443 (TLS terminated, PROXY proto');
    fake.stdout.write('col v2)\r\n|--> '+target+'\r\n');
    assert.deepEqual(events,['LINKING','PRIVATE']);
    if(stop==='lost'){
      fake.exitCode=1;
      fake.emit('exit',1);
      assert.deepEqual(events,['LINKING','PRIVATE','OFFLINE']);
      assert.ok(!fake.killed);
    }else{
      c.abort();
      assert.ok(fake.killed);
      assert.deepEqual(events,['LINKING','PRIVATE']);
    }
    const probe=net.createConnection(Number(new URL(target).port),'127.0.0.1');
    assert.equal((await once(probe,'error'))[0].code,'ECONNREFUSED');
  }
});

test('cancellation while checking the device never opens a relay',async()=>{
  const c=new AbortController();
  let started=false;
  const api={
    query:async (_,args)=>{c.abort();return args.length===1 ? status : {}},
    spawn:()=>{started=true}
  };
  await assert.rejects(connectPrivate({port:1,config:sample,cli:'test',signal:c.signal,report:()=>{}},api),{name:'AbortError'});
  assert.equal(started,false);
});

test('a selected peer must still own all saved addresses after restart or reconnect',()=>{
  const pinned={...sample,peerId:'device-test'};
  const selected={ID:pinned.peerId,TailscaleIPs:['100.90.80.79','fd7a:115c:a1e0:0:0:0:0:77']};
  const env={...status,Peer:{first:selected}};
  assert.equal(checkHost(pinned,env,{}).size,2);
  assert.throws(()=>checkHost(pinned,status,{}));
  assert.throws(()=>checkHost({...pinned,peerId:''},env,{}));
  assert.throws(()=>checkHost({...pinned,peerId:'changed'},env,{}));
  assert.throws(()=>checkHost(pinned,{...env,Peer:{
    first:{...selected,TailscaleIPs:[sample.allow[0]]},second:{ID:'another',TailscaleIPs:[sample.allow[1]]}
  }},{}));
});
