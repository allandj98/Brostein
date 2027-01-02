// Private, volatile 0.5.1 rooms. No service account, public registration or persistent data.
import net from 'node:net';
import tls from 'node:tls';
import { randomBytes, randomInt } from 'node:crypto';
import { readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import { parseArgs } from 'node:util';
import { courses, validRoute, validHost, receive, send } from './protocol.mjs';
import { Roads } from './roads.mjs';
import { Room, FRESH_POSITION_MS } from './server.mjs';

const alphabet='ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
const invitation=()=>Array.from({length:8},()=>alphabet[randomInt(alphabet.length)]).join('');
const validToken=t=>typeof t==='string' && /^[a-f0-9]{48}$/.test(t);
const validCode=c=>typeof c==='string' && /^[A-HJ-NP-Z2-9]{8}$/.test(c);
const validHandle=h=>typeof h==='string' && /^[a-f0-9]{24}$/.test(h);
const compatible=r=>validRoute(r.route) && r.version===courses[r.route].version;
const minute=60_000;

export async function openTogether({host='127.0.0.1',port=45670,cert,key,tlsCredentials,permitted,data,countdown=5,
    inviteMs=30*minute,now=()=>Date.now()}={}) {
  if(!validHost(host) || !Number.isInteger(port) || port<0 || port>65535 ||
     !Number.isInteger(countdown) || countdown<0 || countdown>60 ||
     !Number.isSafeInteger(inviteMs) || inviteMs<=0)throw Error('Invalid room configuration.');
  const rooms=new Map(),listed=new Map(),roads=new Map(),limits=new Map(),sockets=new Set();
  // A room and each displayed rider opt in separately. A handle is server-local
  // and can only be picked while the current host is connected and visible.
  function discoverable(entry,time){
    const owner=entry?.owner;
    return owner?.visible && owner.connected && entry.room.current(owner) && time<entry.info.expires;
  }
  function browse(time,metrics){
    const rides=[];
    for(const [handle,entry] of listed){
      if(!discoverable(entry,time))continue;
      const {route,version}=entry.info;
      const visible=[entry.owner];
      let online=0;
      for(const member of entry.sockets.values()){
        // An old socket can linger during a reconnect or after an explicit leave.
        if(!member.connected || !entry.room.current(member))continue;
        online++;
        if(member!==entry.owner && member.visible && visible.length<10)visible.push(member);
      }
      const row={route,version,handle,online,names:visible.map(r=>r.name),started:entry.room.started};
      // Only a new, explicit opt-in publishes data outside the room. Never
      // infer consent from name visibility, or project a different route here.
      if(metrics && row.started){
        const stats=[];
        visible.forEach((r,index)=>{
          if(!r.metrics || !r.ready || !r.p || r.route!==route || !r.seen ||
              time-r.last>FRESH_POSITION_MS)return;
          const point={index,m:Math.round(r.p[0]),w:Math.round(r.p[4])};
          if(typeof r.ratio==='number')point.ratio=Math.round(r.ratio*100)/100;
          stats.push(point);
        });
        if(stats.length)row.stats=stats;
      }
      rides.push(row);
    }
    // Keep all room handles within the Mac client's 64 KiB frame, even
    // with 640 long multibyte names. Omit older optional details first.
    if(metrics){
      let size=Buffer.byteLength(JSON.stringify({rides}))+1;
      for(const row of rides){
        if(size<=65536)break;
        if(row.stats){
          size-=Buffer.byteLength(JSON.stringify(row.stats))+9;
          delete row.stats;
        }
      }
    }
    return {rides:rides.reverse()}; // Insertion order, newest room first even within one tick.
  }
  function closeRoom(entry) {
    rooms.delete(entry.info.code);
    if(entry.handle)listed.delete(entry.handle);
    for(const socket of entry.sockets.keys())socket.destroy();
  }
  function expire(time) {
    for(const entry of rooms.values()){
      entry.room.maintain(time);
      if(time-entry.created>=12*60*minute || (time>=entry.info.expires && time-entry.activity>=10*minute))
        closeRoom(entry);
    }
    for(const [ip,record] of limits)if(time>=record.reset)limits.delete(ip);
  }
  const onClient=socket=>{
    socket.on('error',()=>socket.destroy());
    socket.setTimeout(6000,()=>socket.destroy());
    let entry,rider,finished=false,windowStart=0,count=0;
    function end(body){
      finished=true;
      socket.end(JSON.stringify(body)+'\n');
    }
    socket.on('close',()=>{
      if(rider){entry.room.away(rider);entry.sockets.delete(socket);}
    });
    receive(socket,768,r=>{
      if(finished)return;
      const time=now();
      if(!rider){
        const ip=socket.remoteAddress;
        let bucket=limits.get(ip);
        if(!bucket || time>=bucket.reset) {
          if(limits.size>8192)return end({error:'limited'});
          bucket={fail:0,create:0,lookups:0,reset:time+minute};
          limits.set(ip,bucket);
        }
        const reject=(error='invalid')=>{bucket.fail++;end({error});};
        if(r.op==='create'){
          if(bucket.fail>=8 || ++bucket.create>6 || rooms.size>=64)return end({error:'limited'});
          if(!validToken(r.token) || (r.listed!==undefined && typeof r.listed!=='boolean'))return reject();
          if(!compatible(r))return reject('version');
          const {route,version}=r;
          let code;
          do{code=invitation();}while(rooms.has(code));
          // Geography is immutable and shared across rooms in the same area.
          const area=courses[route].area;
          if(!roads.has(area))roads.set(area,new Roads(route,data));
          const info={route,version,code,expires:time+inviteMs};
          const room=new Room(route,code,{wait:2,countdown,roads:roads.get(area),hostKey:r.token,rejoinMs:10*minute});
          const item={info,room,created:time,activity:time,sockets:new Map()};
          if(r.listed===true){
            do{item.handle=randomBytes(12).toString('hex');}while(listed.has(item.handle));
            listed.set(item.handle,item);
          }
          rooms.set(code,item);
          return end(info);
        }
        const discovery=r.op==='browse' || r.op==='pick';
        entry=!discovery && validCode(r.code)?rooms.get(r.code):undefined;
        const known=!!entry && validToken(r.token) && (entry.room.hostKey===r.token || entry.room.known(r.token));
        // A burst of bad guesses must not evict an existing ride behind the same NAT.
        if(!known && (bucket.fail>=8 || ++bucket.lookups>240))return end({error:'limited'});
        if(r.op==='browse')return end(browse(time,r.metrics===true));
        if(r.op==='pick'){
          const selected=validHandle(r.handle)?listed.get(r.handle):undefined;
          return discoverable(selected,time)?end(selected.info):reject();
        }
        if(!entry)return reject();
        if(r.op==='close' && entry.room.hostKey===r.token){
          closeRoom(entry);return end({closed:true});
        }
        if(time>=entry.info.expires && !(known && r.op==='join'))return reject('expired');
        if(r.op==='resolve')return end(entry.info);
        if(r.op!=='join' || !validToken(r.token) ||
           (r.visible!==undefined && typeof r.visible!=='boolean') ||
           (r.metrics!==undefined && typeof r.metrics!=='boolean'))return reject();
        if(!compatible(r) || (r.route!==entry.info.route && r.shared!==true))return reject('version');
        rider=entry.room.join({...r,extended:true},time);
        if(!rider)return reject();
        rider.visible=r.visible===true;
        rider.metrics=rider.visible && r.metrics===true;
        if(rider.key===entry.room.hostKey)entry.owner=rider;
        entry.sockets.set(socket,rider);
        entry.activity=time;
        return send(socket,{joined:rider.id});
      }
      const room=entry.room;
      if(!room.current(rider))return socket.destroy();
      if(r.leave===true){room.leave(rider);return end({left:true});}
      if(time-windowStart>=1000){windowStart=time;count=0;}
      if(++count>16)return socket.destroy();
      entry.activity=time;
      if(r.waiting===true){
        rider.last=time;rider.ready=false;rider.p=null;
        if(!room.started)room.gate=null;
        return send(socket,{...room.roster(time),delay:999000});
      }
      const {ready=true,hold=false}=r;
      if(typeof ready!=='boolean' || typeof hold!=='boolean' ||
          !room.sample(rider,r.p,time,r.ms,r.ratio,ready,hold))return socket.destroy();
      send(socket,room.snapshot(rider,time));
    });
  };
  const secure=host!=='127.0.0.1' || cert!==undefined || key!==undefined || tlsCredentials!==undefined;
  if(permitted && (!secure || !(permitted instanceof Set) || !permitted.size))
    throw Error('Private clients require TLS and an address list.');
  const server=secure?
    tls.createServer({minVersion:'TLSv1.2',cert:tlsCredentials?.cert??readFileSync(cert),
      key:tlsCredentials?.key??readFileSync(key),handshakeTimeout:5000},onClient):
    net.createServer(onClient);
  if(permitted)server.prependListener('connection',s=>{
    if(!permitted.has(s.remoteAddress))s.destroy();
  });
  server.maxConnections=512;
  server.on('connection',s=>{sockets.add(s);s.on('close',()=>sockets.delete(s));});
  await new Promise((resolve,reject)=>{
    server.once('error',reject);
    server.listen({host,port,exclusive:true},resolve);
  });
  const sweep=setInterval(()=>expire(now()),1000);
  return {port:server.address().port,close:async()=>{
    clearInterval(sweep);
    for(const s of sockets)s.destroy();
    await new Promise(resolve=>server.close(resolve));
  }};
}

if(process.argv[1] && import.meta.url===pathToFileURL(process.argv[1]).href){
  try{
    const {values}=parseArgs({options:Object.fromEntries(['host','port','cert','key','data','countdown'].map(k=>[k,{type:'string'}]))});
    for(const k of ['port','countdown'])if(values[k]!==undefined)values[k]=Number(values[k]);
    const service=await openTogether(values);
    console.log('Brostein 0.5.2 · private rooms · port %d',service.port);
    for(const signal of ['SIGINT','SIGTERM'])process.once(signal,()=>service.close());
  }catch{console.error('Room service unavailable. Check host, port, data and TLS files.');process.exitCode=1;}
}
