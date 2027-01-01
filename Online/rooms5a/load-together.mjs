// Loopback load generator + service in one process. No external host, account or activity export.
import {once} from 'node:events';
import {createConnection} from 'node:net';
import {randomBytes} from 'node:crypto';
import {setTimeout as wait} from 'node:timers/promises';
import {courses,receive,send} from './protocol.mjs';
import {openTogether} from './together.mjs';

const runSeconds=Number(process.argv[2]??60);
if(!Number.isInteger(runSeconds) || runSeconds<5 || runSeconds>7200)throw Error('Choose 5–7200 seconds.');
const count=20,route='tryvann',version=courses[route].version;
const clients=[],rtt=[],tickDelay=[];
let lost=0,expected=0,full=0,peak=0,finishing=false;
const server=await openTogether({port:0,countdown:2});
const key=()=>randomBytes(24).toString('hex');
const host=key();
async function connect(){
  const sock=createConnection(server.port,'127.0.0.1');
  await once(sock,'connect');
  let respond;
  receive(sock,8192,frame=>respond?.(frame));
  sock.on('error',()=>sock.destroy());
  sock.on('close',()=>respond?.(null));
  return {sock,ask:body=>new Promise((resolve,reject)=>{
    if(sock.destroyed)return resolve(null);
    const timer=setTimeout(()=>reject(Error('Room response timed out')),3000);
    respond=value=>{clearTimeout(timer);respond=null;resolve(value);};
    send(sock,body);
  })};
}
const ms=n=>Math.round(n*1000)/1000;
const quantile=(array,fraction)=>ms(array[Math.max(0,Math.ceil(array.length*fraction)-1)]);
try{
  const creator=await connect();
  const {code}=await creator.ask({op:'create',route,version,token:host});
  for(let i=0;i<count;i++){
    const c=await connect();
    const welcome=await c.ask({op:'join',code,route,version,name:'Test'+i,token:i===0?host:key()});
    if(!welcome.joined)throw Error('Synthetic client rejected');
    c.sock.on('close',()=>{if(!finishing)lost++;});
    clients.push(c);
  }
  const startCPU=process.cpuUsage(),start=performance.now();
  // Synchronous bursts are intentional. Every 200 ms all riders send one packet.
  for(let tick=0;tick<runSeconds*5;tick++){
    const target=start+tick*200;
    if(target>performance.now())await wait(target-performance.now());
    tickDelay.push(Math.max(0,performance.now()-target));
    expected+=count;
    await Promise.all(clients.map(async(c,i)=>{
      const total=(i*3+tick*1.4)%12024,up=total<6012;
      const p=[up?total:12024-total,7,up?1:-1,82,180+i*5];
      const before=performance.now();
      const snapshot=await c.ask({p,ms:-1,ready:true,hold:false});
      if(!snapshot)return;
      rtt.push(performance.now()-before);
      if(snapshot.online===count && snapshot.peers.length===8)full++;
    }));
    peak=Math.max(peak,process.memoryUsage.rss());
  }
  await wait(Math.max(0,start+runSeconds*1000-performance.now()));
  const elapsed=performance.now()-start;
  const cpu=process.cpuUsage(startCPU),coreMs=(cpu.user+cpu.system)/1000;
  rtt.sort((a,b)=>a-b);tickDelay.sort((a,b)=>a-b);
  const result={node:process.version,platform:process.platform,network:'127.0.0.1 tcp',
    resourceScope:'service plus generator',clients:count,hz:5,seconds:ms(elapsed/1000),
    sent:expected,received:rtt.length,fullRosters:full,disconnects:lost,
    rttMs:{p50:quantile(rtt,.5),p95:quantile(rtt,.95),p99:quantile(rtt,.99),max:ms(rtt.at(-1))},
    dispatchJitterMsP95:quantile(tickDelay,.95),
    cpuSeconds:ms(coreMs/1000),oneCorePercent:ms(100*coreMs/elapsed),peakSampledRssMiB:ms(peak/1048576)};
  console.log(JSON.stringify(result,null,2));
  if(lost || expected!==rtt.length || full<expected-count)process.exitCode=1;
}finally{
  finishing=true;
  for(const c of clients)c.sock.destroy();
  await server.close();
}
