// Two real .NET loopback bridges plus synthetic UE packets. Keep codes off the console.
import assert from 'node:assert/strict';
import {spawn} from 'node:child_process';
import {createInterface} from 'node:readline';
import {once} from 'node:events';
import dgram from 'node:dgram';
import {createServer,createConnection} from 'node:net';
import {setTimeout as delay} from 'node:timers/promises';
import {openTogether} from './together.mjs';

async function until(check,label){
  const expiry=performance.now()+8000;
  while(!check()){
    if(performance.now()>expiry)throw Error(label);
    await delay(50);
  }
}
const clients=[];
const room=await openTogether({port:0,countdown:1});
const links=new Set();
let blocked=false;
// This proxy only carries the second .NET bridge. No system network settings change.
const proxy=createServer(inbound=>{
  if(blocked)return inbound.destroy();
  const outbound=createConnection(room.port,'127.0.0.1');
  for(const s of [inbound,outbound]){
    links.add(s);
    s.on('error',()=>s.destroy());
    s.on('close',()=>{links.delete(s);inbound.destroy();outbound.destroy();});
  }
  inbound.pipe(outbound).pipe(inbound);
});
proxy.listen(0,'127.0.0.1');
await once(proxy,'listening');
try{
  for(const [name,m,power] of [['QA1',1000,300],['QA2',1005,180]]){
    const proc=spawn(process.argv[2],[name==='QA1'?'tryvann':'kongsveien',String(name==='QA1'?room.port:proxy.address().port),name,'together'],{windowsHide:true,
      env:{...process.env,DRIV_ROOM_CODE:clients[0]?.code??'',DRIV_ROOM_HOLD:'1',
        BROSTEIN_TEST_LIST:'1',BROSTEIN_TEST_METRICS:name==='QA1'?'1':'0'},stdio:['pipe','pipe','inherit']});
    const client={proc,frames:[],ready:0,m};clients.push(client);
    createInterface({input:proc.stdout}).on('line',line=>{
      if(line.startsWith('Port '))client.port=Number(line.split(' ')[1]);
      else if(line.startsWith('Code '))client.code=line.slice(5);
      else if(line==='Closed True')client.closed=true;
      else if(line==='Directory OK')client.directory=true;
    });
    await until(()=>client.port || proc.exitCode!==null,'native bridge did not start');
    assert.ok(client.port);
    const udp=client.udp=dgram.createSocket('udp4');
    udp.on('message',b=>client.frames.push(b.toString()));
    client.timer=setInterval(()=>udp.send('D2|tryvann|'+client.m+'.000|8.1|1|90|'+power+'|'+client.ready,client.port,'127.0.0.1'),200);
  }
  const [a,b]=clients;
  await until(()=>clients.every(c=>c.frames.some(s=>s.startsWith('G2|999000|2|0|'))),'wait for equipment');
  a.ready=b.ready=1;
  await until(()=>a.frames.some(s=>s.startsWith('G2|0|2|2|')&&s.includes('|QA2|1005.000|8.100|1|90|180|NO|2.00|1')) &&
     b.frames.some(s=>s.startsWith('G2|0|2|1|')&&s.includes('|QA1|1000.000|8.100|1|90|300|NO|3.33|1')),'shared release and hold');
  a.proc.stdin.write('browse\n');
  await until(()=>a.directory,'directory opt-in and join');
  console.log('PASS Windows browse, separate opt-in for position/power/ratio, join from list.');
  b.proc.stdin.write('off\n');
  await until(()=>clients.every(c=>c.frames.at(-1).startsWith('G2|0|2|0|')),'disable hold');
  const initial=a.frames.at(-1).split('\n')[1].split('|')[0];
  const down=performance.now();
  blocked=true;
  for(const link of links)link.destroy();
  await until(()=>a.frames.at(-1).startsWith('G2|0|1|0|') && b.frames.at(-1)==='G1|-1|0','loss and removal of stale peer');
  const outage=process.argv.includes('--outage-30')?30000:2600;
  const progression=setInterval(()=>{a.m++;b.m++;},200);
  await delay(Math.max(0,outage-(performance.now()-down)));
  clearInterval(progression);
  assert.ok(a.m>1000 && b.m>1005);
  assert.ok(a.frames.at(-1).startsWith('G2|0|1|0|'));
  assert.equal(b.frames.at(-1),'G1|-1|0');
  const up=performance.now();
  blocked=false;
  await until(()=>clients.every(c=>c.frames.at(-1).startsWith('G2|0|2|0|-1.000|')),'automatic rejoin without late placement');
  const peer=a.frames.at(-1).split('\n');
  assert.equal(peer.length,2);
  assert.equal(peer[1].split('|')[0],initial);
  assert.equal(+peer[1].split('|')[2],b.m);
  console.log('PASS guest-only outage ms',Math.round(up-down),'automatic recovery ms',Math.round(performance.now()-up),'same peer id, one current position, no spawn or countdown.');
  a.proc.stdin.write('close\n');
  await until(()=>a.closed && clients.every(c=>c.frames.at(-1)==='G1|-1|0'),'host close');
  console.log('PASS Windows one code, auto-route, waiting, countdown, 300/180 W, hold, opt-out, close.');
}finally{
  for(const c of clients){
    clearInterval(c.timer);c.udp?.close();c.proc.stdin.end('quit\n');
    if(c.proc.exitCode===null)await once(c.proc,'close');
  }
  for(const link of links)link.destroy();
  proxy.close();
  await room.close();
}
