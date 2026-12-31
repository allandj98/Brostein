// Opt-in UDP adapter for a single instance of Unreal. The room code and
// ephemeral identity stay here and never enter the game or the trip log.
import dgram from 'node:dgram';
import net from 'node:net';
import tls from 'node:tls';
import { randomBytes } from 'node:crypto';
import { readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import { cli, courses, OFFLINE, readSample, receive, send, STALE_MS, toGame,
  readRates, ratesFrame, validCode, validName, validRoute, validCountry, validHost } from './protocol.mjs';

export async function openBridge({host='127.0.0.1', port=45670, udp=45671, code, name,
  route='tryvann', ca, country='-', kg, friends=[], onStatus=()=>{}}) {
  if (!validCode(code) || !validName(name) || !validRoute(route)) throw Error('Sjekk romkode, navn og rute.');
  if(!validHost(host)||!validCountry(country)||kg!==undefined&&(!Number.isFinite(kg)||kg<20||kg>250)||
    !Array.isArray(friends)||friends.length>100||!friends.every(validName))throw Error('Sjekk vert, land, vekt eller venneliste.');
  const pinned=new Set(friends);
  const tlsCa = host !== '127.0.0.1' && ca ? readFileSync(ca) : undefined;
  let lastFriends='';
  const local = dgram.createSocket('udp4');
  const token = randomBytes(24).toString('hex');
  let sender = null, socket = null, sample = null, joined = false, stopped = false;
  let lastClient = -Infinity, lastSend = -Infinity, lastConnect = -Infinity;
  let lastReply = -Infinity, splitMs = -1;
  let lastFailure = '', lastCount;
  const reply = text => {
    if (sender && !stopped) local.send(text, sender, '127.0.0.1', () => {});
  };
  function disconnect() {
    const old = socket;
    socket = null;
    joined = false;
    lastCount = undefined;
    if (old) old.destroy();
    reply(OFFLINE);
  }
  function transmit() {
    if (!joined || !sample || performance.now() - lastSend < 115) return;
    lastSend = performance.now();
    send(socket, {p:sample,ms:splitMs,ratio:kg===undefined?'-':Number((sample[4]/kg).toFixed(2))});
  }
  function connect(now) {
    if (socket || stopped || now - lastConnect < 1200) return;
    lastConnect = now;
    const hello = () => send(s, {route, version:courses[route].version, code, name, token, country, extended:true});
    const s = host!=='127.0.0.1' ? tls.connect({host, port, servername:net.isIP(host)?undefined:host, ca:tlsCa, minVersion:'TLSv1.2', rejectUnauthorized:true}, hello)
      : net.createConnection({host, port}, hello);
    socket = s;
    lastReply = now;
    s.on('error', error => {
      if (socket === s && lastFailure !== error.code) {
        lastFailure = error.code;
        onStatus('Ingen forbindelse til rommet (' + error.code + ').');
      }
    });
    s.on('close', () => { if (socket === s) disconnect(); });
    s.setTimeout(2500, () => s.destroy());
    receive(s, 8192, data => {
      if (socket !== s) return;
      lastReply = performance.now();
      if (!joined) {
        if (!Number.isSafeInteger(data.joined) || data.joined < 1) {
          if (lastFailure !== 'room') onStatus('Sjekk romkode, rute, versjon og ledige plasser.');
          lastFailure = 'room';
          return disconnect();
        }
        joined = true;
        lastFailure = '';
        transmit();
        return;
      }
      const frame = toGame(data, route,pinned);
      if(pinned.size && Array.isArray(data.members)){
        const found=data.members.filter(x=>validName(x)&&pinned.has(x)).join(', ');
        if(lastFriends!==found)onStatus('Venner i rommet: '+(found||'ingen'));
        lastFriends=found;
      }
      if (frame === OFFLINE) return disconnect();
      if (lastCount !== data.online) {
        lastCount = data.online;
        onStatus('Tilkoblet. Deltakere i rommet: ' + lastCount);
      }
      reply(frame);
      if(route==='calperates'){
        const board=ratesFrame(data.rates);
        if(board===null)return disconnect();
        reply(board);
      }
    });
  }
  local.on('message', (bytes, remote) => {
    if (remote.address !== '127.0.0.1' || stopped || bytes.length > 128 ||
        (sender && remote.port !== sender)) return;
    const text = bytes.toString('utf8');
    const report = route==='calperates' ? readRates(text) : null;
    const p = route==='calperates' ? report?.p : readSample(text,route);
    splitMs=report?.ms ?? -1;
    if (!p) {
      if (sender) {
        sample = null;
        disconnect();
        sender = null;
      } else local.send(OFFLINE, remote.port, remote.address, () => {});
      return;
    }
    sender = remote.port;
    sample = p;
    lastClient = performance.now();
    if (!joined) {
      reply(OFFLINE);
      connect(lastClient);
    } else transmit();
  });
  await new Promise((resolve, reject) => {
    local.once('error', reject);
    local.bind(udp, '127.0.0.1', resolve);
  });
  const sweep = setInterval(() => {
    // A stalled server might still accept writes. Only count fresh replies.
    if (socket && performance.now() - lastReply > 2500) disconnect();
    if (sender && performance.now() - lastClient > STALE_MS) {
      sample = null;
      disconnect();
      sender = null;
    }
  }, 250);
  return {udp:local.address().port, close:() => {
    clearInterval(sweep);
    if (socket && joined) send(socket, {leave:true});
    disconnect();
    stopped = true;
    return new Promise(resolve => local.close(resolve));
  }};
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  try {
    const config = cli(true);
    const bridge = await openBridge({...config, onStatus:console.log});
    console.log('Klar for %s på -DrivGroupPort=%d', config.route, bridge.udp);
    process.once('SIGINT', () => bridge.close());
  } catch (error) { console.error(error.message); process.exitCode = 1; }
}
