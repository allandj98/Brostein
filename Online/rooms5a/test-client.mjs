// A real Windows bridge pair with synthetic UE UDP samples in a private room.
import assert from 'node:assert/strict';
import {spawn} from 'node:child_process';
import {createInterface} from 'node:readline';
import {once} from 'node:events';
import dgram from 'node:dgram';
import {setTimeout as delay} from 'node:timers/promises';
import {openServer} from './server.mjs';

async function until(check,label){
  const expiry=performance.now()+12000;
  while(!check()){
    if(performance.now()>expiry)throw Error(label);
    await delay(50);
  }
}
const clients=[];
let room=await openServer({port:0,wait:2,countdown:1});
const {code,port}=room;
try{
  for(const [name,id,m] of [['QA1','tryvann',1000],['QA2','sorkedalen',23840]]){
    const proc=spawn(process.argv[2],[id,String(port),name],{windowsHide:true,
      env:{...process.env,DRIV_ROOM_CODE:code},stdio:['pipe','pipe','inherit']});
    const client={proc,frames:[],status:[]};clients.push(client);
    createInterface({input:proc.stdout}).on('line',line=>{
      if(line.startsWith('Port '))client.port=Number(line.split(' ')[1]);
      else client.status.push(line);
    });
    await until(()=>client.port || proc.exitCode!==null,'native bridge did not start');
    assert.ok(client.port);
    const udp=client.udp=dgram.createSocket('udp4');
    udp.on('message',b=>client.frames.push(b.toString()));
    client.timer=setInterval(()=>udp.send('D2|'+id+'|'+m+'.000|8.1|1|90|270',client.port,'127.0.0.1'),200);
  }
  const [a,b]=clients;
  const both=()=>a.frames.some(s=>s.includes('G1|0|2\n')&&s.includes('|QA2|1004.000|8.100|1|90|270|NO|3.00|1')) &&
     b.frames.some(s=>s.includes('G1|0|2\n')&&s.includes('|QA1|23836.000|8.100|1|90|270|NO|3.00|1'));
  await until(both,'No synchronized release or bad telemetry');
  assert.ok(a.status.includes('Status 2 QA2') && b.status.includes('Status 2 QA1'));
  assert.ok(a.frames.some(s=>/^G1\|[1-9]\d*\|2/.test(s)));
  console.log('PASS Windows UDP, shared roads, friends, ratio, country, countdown.');
  await room.close();room=null;
  await until(()=>clients.every(c=>c.frames.includes('G1|-1|0')),'Clients did not disconnect');
  for(const c of clients)c.frames=[];
  room=await openServer({port,code});
  await until(both,'Failed to rejoin room');
  console.log('PASS Windows reconnect on restart.');
}finally{
  for(const c of clients){
    clearInterval(c.timer);c.udp?.close();c.proc.stdin.end('\n');
    if(c.proc.exitCode===null)await once(c.proc,'close');
  }
  if(room)await room.close();
}
