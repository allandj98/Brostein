import net from 'node:net';
import {execFile,spawn} from 'node:child_process';
import {once} from 'node:events';
import {promisify} from 'node:util';

import {validHost} from '../protocol.mjs';

// Tailscale also needs a grant for the invited device, restricted to TCP 443.
// A second check restricts Serve to that Mac, including with dual-stack DNS.
const invoke=promisify(execFile);
const prefix=Buffer.from('0d0a0d0a000d0a515549540a21','hex');
function normalized(value) {
  const family=net.isIP(value);
  if (!family || value.includes('%')) throw Error('Ugyldig Tailscale-adresse.');
  const addr=new net.SocketAddress({family:family===4?'ipv4':'ipv6',address:value}).address;
  const [a,b]=addr.split('.').map(Number);
  if (family===4 ? (a!==100 || b<64 || b>127) : !addr.startsWith('fd7a:115c:a1e0:'))
    throw Error('Forventet en Tailscale-adresse.');
  return addr;
}
export function allowSet(addresses) {
  if (!Array.isArray(addresses) || addresses.length<1 || addresses.length>2 ||
      new Set(addresses.map(a=>net.isIP(a))).size!==addresses.length) throw Error('Bruk kun én gjestemaskin.');
  return new Set(addresses.map(normalized));
}
export function checkHost(config,status,serve){
  if (!config || config.accessChecked!==true || !validHost(config.host) ||
      !/^brostein(?:-[a-z0-9]+)?\.[a-z0-9-]+\.ts\.net$/.test(config.host) ||
      status?.BackendState!=='Running' || status?.Self?.Online===false || status?.Self?.DNSName?.replace(/\.$/,'')!==config.host)
    throw Error('Kontroller Tailscale-innlogging, privat vertsnavn og tilgangsregler.');
  if(!serve || Array.isArray(serve) || typeof serve!=='object' || Object.keys(serve).length!==0)
    throw Error('En annen Tailscale-tjeneste kan være aktiv. Ingen innstillinger endres.');
  const allowed=allowSet(config.allow);
  const mine=status.Self.TailscaleIPs || [];
  if(!mine.length || mine.some(ip=>allowed.has(normalized(ip)))) throw Error('Kontroller gjestens adresser.');
  // Preferences created by the game pin the stable peer identity as well as
  // the addresses, so an address reassigned to another peer is not trusted.
  if(Object.hasOwn(config,'peerId')){
    if(typeof config.peerId!=='string' || !config.peerId.trim() ||
       !Object.values(status.Peer??{}).some(p=>{
         if(p?.ID!==config.peerId || !Array.isArray(p.TailscaleIPs))return false;
         const current=new Set(p.TailscaleIPs.map(normalized));
         return [...allowed].every(ip=>current.has(ip));
       }))throw Error('Kontroller gjestemaskinen.');
  }
  return allowed;
}
export async function createGate(allowed,targetPort){
  const sockets=new Set();
  const gate=net.createServer(s=>{
    sockets.add(s);
    let upstream,header=Buffer.alloc(0);
    function close(){s.destroy();upstream?.destroy();sockets.delete(s);}
    s.on('error',close);s.on('close',close);s.setTimeout(4000,close);
    function read(chunk){
      header=Buffer.concat([header,chunk]);
      if(header.length<16) return;
      const type=header[13],len=header.readUInt16BE(14);
      if(!header.subarray(0,13).equals(prefix) || len>1024 ||
        !(type===0x11 && len>=12 || type===0x21 && len>=36)) return close();
      if(header.length<16+len)return;
      const source=type===0x11 ? Array.from(header.subarray(16,20)).join('.') :
        Array.from({length:8},(_,i)=>header.readUInt16BE(16+2*i).toString(16)).join(':');
      let accepted=false;
      try{accepted=allowed.has(normalized(source))}catch{}
      if(!accepted)return close();
      s.pause();s.off('data',read);s.setTimeout(0);
      const first=header.subarray(16+len);
      upstream=net.createConnection({host:'127.0.0.1',port:targetPort});
      upstream.on('error',close);upstream.on('close',close);
      upstream.once('connect',()=>{
        if(first.length)upstream.write(first);
        s.pipe(upstream).pipe(s);
      });
    }
    s.on('data',read);
  });
  gate.maxConnections=32;
  gate.listen({port:0,host:'127.0.0.1',exclusive:true});
  await once(gate,'listening');
  return {port:gate.address().port,close:()=>{
    for(const s of sockets)s.destroy();
    gate.close();
  }};
}
// A foreground Serve process holds a temporary configuration while it runs.
// Do not enable other services, persist routes, change grants, or reset Serve.
export function confirmed(message,host,port) {
  const lines=message.split(/\r?\n/).map(s=>s.trim());
  return lines.includes('Available within your tailnet:') &&
    lines.includes('|-- tcp://'+host+':443 (TLS terminated, PROXY protocol v2)') &&
    lines.includes('|--> tcp://127.0.0.1:'+port);
}

const cliOptions={windowsHide:true,timeout:6000,maxBuffer:1024*1024,encoding:'utf8'};
async function query(cli,args,signal) {
  const result=await invoke(cli,[...args,'--json'],{...cliOptions,signal});
  return JSON.parse(result.stdout);
}

export async function connectPrivate({port,config,cli,signal,report},cliApi={query,spawn}) {
  const status=await cliApi.query(cli,['status'],signal);
  const serve=await cliApi.query(cli,['serve','status'],signal);
  const allowed=checkHost(config,status,serve);
  signal.throwIfAborted();
  const gate=await createGate(allowed,port);
  let child,timeout,closed=false,ready=false,message='';
  function close(){
    if(closed)return;
    closed=true;
    signal.removeEventListener('abort',close);
    clearTimeout(timeout);
    gate.close();
    if(child?.pid && child.exitCode===null && child.signalCode===null) child.kill();
  }
  function lost(){
    if(closed)return;
    close();
    report('OFFLINE');
  }
  // A suspended PC can wake with a disconnected client while Serve is still open.
  // Recheck the device identity and connection after wake and during the ride.
  async function verify(){
    if(closed)return;
    try{
      const current=await cliApi.query(cli,['status'],signal);
      checkHost(config,current,serve);
      if(status.Self.ID!==current.Self.ID)throw Error();
      if(!closed)timeout=setTimeout(verify,30000);
    }catch{lost()}
  }
  if(signal.aborted){close();return}
  signal.addEventListener('abort',close,{once:true});
  report('LINKING');
  try{
    child=cliApi.spawn(cli,['serve','--proxy-protocol=2','--tls-terminated-tcp=443','tcp://127.0.0.1:'+gate.port],
      {stdio:['ignore','pipe','pipe'],windowsHide:true});
    child.once('error',lost);
    child.once('exit',lost);
    // CLI output can contain an auth URL. Never display it or write it to disk.
    const capture=part=>{
      if(ready || closed)return;
      message+=part;
      if(message.length>16384){lost();return}
      if(confirmed(message,config.host,gate.port)){
        ready=true;
        clearTimeout(timeout);
        timeout=setTimeout(verify,30000);
        report('PRIVATE');
      }
    };
    for(const stream of [child.stdout,child.stderr]){
      stream.setEncoding('utf8');
      stream.on('data',capture);
      stream.on('error',lost);
    }
    timeout=setTimeout(lost,20000);
  }catch{lost()}
}



