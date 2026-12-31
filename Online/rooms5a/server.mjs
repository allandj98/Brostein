// One private room per process. Nothing is persisted; no profiles or synthetic riders.
import { Roads } from './roads.mjs';
import net from 'node:net';
import { RatesBoard } from './rates.mjs';
import tls from 'node:tls';
import { randomBytes } from 'node:crypto';
import { readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import { cli, courses, MAX_RIDERS, MAX_VISIBLE, receive, REJOIN_MS, send, STALE_MS,
  validCode, validName, validPoint, validRoute, validCountry, validRatio } from './protocol.mjs';

export class Room {
  #members = new Map();
  #next = 1;
  #code;
  #rates;
  constructor(route, code, {wait=1,countdown=0,data}={}) {
    if(!Number.isInteger(wait)||wait<1||wait>MAX_RIDERS||!Number.isInteger(countdown)||countdown<0||countdown>3600)throw Error("Ugyldige startvalg.");
    if (!validRoute(route) || !validCode(code)) throw Error('Ugyldig rute eller romkode.');
    this.route = route;
    this.roads=new Roads(route,data);
    this.wait=wait;this.countdown=countdown;this.gate=null;this.started=false;
    if(courses[route].area==='calpe')this.#rates=new RatesBoard();
    this.#code = code;
  }
  maintain(now) {
    for (const [key, rider] of this.#members) {
      if (now - rider.last > STALE_MS) rider.p = null;
      if (now - rider.last > REJOIN_MS) this.#members.delete(key);
    }
  }
  join({route, version, code, name, token, country='-', extended=false}, now) {
    if (code !== this.#code || !validRoute(route) || !validCountry(country) || typeof extended!=="boolean" ||
        courses[route].area!==courses[this.route].area ||
        version !== courses[route].version || !validName(name) ||
        typeof token !== 'string' || !/^[a-f0-9]{48}$/.test(token)) return null;
    this.maintain(now);
    const old = this.#members.get(token);
    if (old && (old.name !== name || old.route !== route)) return null;
    if (!old && this.#members.size >= MAX_RIDERS) return null;
    const rider = {id:old ? old.id : this.#next++, name, route, country, extended, key:token, last:now, p:null};
    this.#members.set(token, rider);
    return rider;
  }
  away(rider) {
    this.#rates?.reset(rider);
    rider.p = null; // Keep only the reconnect slot for a short outage.
  }
  leave(rider) {
    if (this.#members.get(rider.key) === rider) this.#members.delete(rider.key);
  }
  sample(rider, p, now, ms=-1, ratio='-') {
    if (!rider || this.#members.get(rider.key) !== rider ||
        now - rider.last > REJOIN_MS || !validPoint(p, rider.route) || !validRatio(ratio)) return false;
    if(rider.route==='calperates')this.#rates.sample(rider,p,ms,now);
    rider.ratio=ratio;
    rider.last = now;
    rider.p = p;
    return true;
  }
  snapshot(rider, now) {
    if (!rider?.p || now - rider.last > STALE_MS || this.#members.get(rider.key) !== rider) return null;
    const {end,loop}=courses[rider.route];
    const nearby=[],members=[rider.name];
    for(const other of this.#members.values()){
      if(other===rider||!other.p||now-other.last>STALE_MS)continue;
      members.push(other.name);
      const point=this.roads.project(rider,other);
      if(!point)continue;
      const delta=Math.abs(rider.p[0]-point[0]);
      const distance=loop?Math.min(delta,end-delta):delta;
      if(distance>220 && rider.route!==other.route)continue;
      nearby.push({distance,other,point});
    }
    if(!this.started){
      if(members.length<this.wait)this.gate=null;
      else if(this.gate===null)this.gate=now+1000*this.countdown;
      if(this.gate!==null && now>=this.gate)this.started=true;
    }
    const delay=this.started?0:this.gate===null?86400000:Math.max(1,Math.ceil(this.gate-now));
    nearby.sort((a,b)=>a.distance-b.distance || a.other.id-b.other.id);
    return {...(rider.route==='calperates'?{rates:this.#rates.best(rider)}:{}),
      ...(rider.extended?{members}:{}),...(delay?{delay}:{}),online:members.length,
      peers:nearby.slice(0,MAX_VISIBLE).map(({other:r,point})=>
        [r.id,r.name,...point,...(rider.extended?[r.country,r.ratio]:[])])};
  }
}

export async function openServer({route='tryvann', port=45670, host='127.0.0.1',
  code=randomBytes(10).toString('hex').toUpperCase(), cert, key, wait, countdown, data}) {
  const room = new Room(route, code, {wait,countdown,data});
  const secure = host !== '127.0.0.1';
  const sockets = new Set();
  const onClient = socket => {
    socket.on('error', () => socket.destroy());
    socket.setTimeout(5000, () => socket.destroy());
    let rider, next = 0;
    socket.on('close', () => { if (rider) room.away(rider); });
    receive(socket, 512, request => {
      const now = performance.now();
      if (!rider) {
        rider = room.join(request, now);
        if (!rider) return socket.end('{"error":"rejected"}\n');
        return send(socket, {joined:rider.id});
      }
      if (request.leave) {
        room.leave(rider);
        return socket.end();
      }
      if (now < next) return; // Never queue work when a bridge sends too often.
      next = now + 100;
      if (!room.sample(rider, request.p, now, request.ms, request.ratio)) return socket.destroy();
      send(socket, room.snapshot(rider, now));
    });
  };
  const server = secure
    ? tls.createServer({minVersion:'TLSv1.2', cert:readFileSync(cert), key:readFileSync(key), handshakeTimeout:5000}, onClient)
    : net.createServer(onClient);
  server.maxConnections = MAX_RIDERS + 10;
  server.on('connection', s => { sockets.add(s); s.on('close', () => sockets.delete(s)); });
  await new Promise((resolve, reject) => {
    server.once('error', reject);
    server.listen({host, port, exclusive:true}, resolve);
  });
  const sweep = setInterval(() => room.maintain(performance.now()), 1000);
  return {port:server.address().port, code, close:() => {
    clearInterval(sweep);
    for (const socket of sockets) socket.destroy();
    return new Promise(resolve => server.close(resolve));
  }};
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  try {
    const config = cli(false);
    const server = await openServer(config);
    console.log('Privat Brostein-rom på %s:%d (%s)', config.host, server.port, config.route);
    if (!config.code) console.log('Romkode: %s', server.code);
    process.once('SIGINT', () => server.close());
  } catch (error) { console.error(error.message); process.exitCode = 1; }
}
