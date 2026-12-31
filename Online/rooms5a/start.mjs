// Interactive private test. Nothing is started by a normal solo launch.
import { createInterface } from 'node:readline/promises';
import { spawn } from 'node:child_process';
import { once } from 'node:events';
import { isIPv4 } from 'node:net';
import { resolve,dirname,join } from 'node:path';
import { existsSync } from 'node:fs';
import { openServer } from './server.mjs';
import { openBridge } from './bridge.mjs';
import { validName,validCode } from './protocol.mjs';

const rl=createInterface({input:process.stdin,output:process.stdout});
const ask=async s=>(await rl.question(s+'  ')).trim();
const filename=async s=>(await ask(s)).replace(/^"(.+)"$/,'$1');
const local='127.0.0.1';
let server,link;
try {
  let dir=resolve(import.meta.dirname);
  while (!existsSync(join(dir,'DRIV-Unreal.exe')) && dirname(dir)!==dir) dir=dirname(dir);
  const game=join(dir,'DRIV-Unreal.exe');
  if (!existsSync(game)) throw Error('Finner ikke DRIV-Unreal.exe i spillmappen.');
  if (process.argv[2]==='--check') {
    server=await openServer({port:0});
    link=await openBridge({port:server.port,udp:0,code:server.code,name:'Kontroll'});
    console.log('OK. Lokal server og bro kan åpnes. Startfil funnet i '+dir);
  } else {
    console.log('\nDRIV 5A   Private fellesturer\n1   Lag et rom på denne PC-en\n2   Bli med på denne PC-en\n3   Lag et rom på privat lokalnett med TLS\n4   Bli med på privat lokalnett med TLS\n');
    const mode=await ask('Velg 1–4');
    if(!['1','2','3','4'].includes(mode))throw Error('Ukjent valg.');
    const create=mode==='1'||mode==='3', lan=mode==='3'||mode==='4';
    const course=await ask('1   Tryvann     2   Kongsveien     3   Calpe / Coll de Rates');
    if(!['1','2','3'].includes(course))throw Error('Ukjent rute.');
    const route=course==='1'?'tryvann':course==='2'?'kongsveien':'calperates';
    if(course==='3')console.log('Rommet viser beste tid per deltaker til verten lukker rommet. Logg inn og bruk rulle uten pause i bakken.');
    const name=await ask('Visningsnavn');
    if(!validName(name))throw Error('Skriv et navn på 1–18 tegn.');
    const host=lan ? await ask('Privat IPv4-adresse til verten') : local;
    if(!isIPv4(host)||lan&&!/^(10\.|192\.168\.|172\.(1[6-9]|2\d|3[01])\.)/.test(host))throw Error('Sjekk lokal IP-adresse.');
    const ca=lan ? await filename('Filsti til betrodd CA-sertifikat i PEM-format') : undefined;
    if(lan&&!existsSync(ca))throw Error('Fant ikke sertifikatet.');
    if(create){
      const cert=lan ? await filename('Filsti til serversertifikat for IP-adressen') : undefined;
      const key=lan ? await filename('Filsti til lokal privat nøkkel i PEM-format') : undefined;
      server=await openServer({host,route,cert,key});
      console.log('Romkode   '+server.code+'    Del den kun med dem som skal delta.');
    }
    const code=server?.code ?? (await ask('Romkode')).toUpperCase();
    if(!validCode(code))throw Error('Sjekk romkoden.');
    link=await openBridge({route,code,host,ca,name,udp:0,onStatus:console.log});
    const env={...process.env,DRIV_5A_ROUTE:route,DRIV_5A_UDP:String(link.udp)};
    delete env.DRIV_ROOM_CODE;
    console.log('Velg '+(course==='1'?'Tryvann':course==='2'?'Kongsveien':'Calpe / Coll de Rates')+' som egen rute i DRIV. La dette vinduet stå åpent.');
    rl.close();
    const child=spawn(game,[],{cwd:dir,env,stdio:'ignore'});
    const [exit]=await once(child,'exit');
    if(exit!==0)throw Error('Spillet ble avsluttet med kode '+exit);
  }
} catch(error) {
  console.error(error.code==='EADDRINUSE'?'Port 45670 er i bruk. Velg å bli med hvis et rom allerede er åpent.':error.message);
  process.exitCode=1;
} finally {
  rl.close();
  if(link)await link.close();
  if(server)await server.close();
}
