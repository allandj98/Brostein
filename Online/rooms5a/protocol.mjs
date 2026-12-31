// Protocol shared by the private server, the native UDP bridge and loopback tests.
// Version changes whenever a route's station coordinates change. A room is one
// course revision, independent of the older web server's timed segments.
import { parseArgs } from 'node:util';
import { rates, validMs } from './rates.mjs';
import { isIPv4 } from 'node:net';

import table from './courses.mjs';
export const courses = Object.freeze(Object.fromEntries(table.map(c=>[c.id,Object.freeze(c)])));
export const validCountry = code=>typeof code==='string' && /^(?:[A-Z]{2}|-)$/.test(code);
export const validRatio = value=>value==='-' || Number.isFinite(value) && value>=0 && value<=175;
export const validHost = host=>isIPv4(host) || typeof host==='string' && host.length<=253 &&
  host.includes('.') && /[a-z]/i.test(host) && host.split('.').every(x=>/^[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?$/i.test(x));
export const MAX_RIDERS = 100, MAX_VISIBLE = 8;
export const STALE_MS = 1500, REJOIN_MS = 30000;
export const OFFLINE = 'G1|-1|0';
export const validName = name => typeof name === 'string' && name.length <= 18 &&
  /^[\p{L}\p{N}][\p{L}\p{N} ._-]*$/u.test(name) && name === name.trim();
export const validCode = code => typeof code === 'string' && /^[A-Z0-9]{8,32}$/.test(code);
export const validRoute = route => typeof route === 'string' && Object.hasOwn(courses, route);
export function validPoint(p, route) {
  return validRoute(route) && Array.isArray(p) && p.length === 5 && p.every(Number.isFinite) &&
    p[0] >= 0 && p[0] <= courses[route].end && p[1] >= 0 && p[1] <= 40 &&
    (p[2] === 1 || (p[2] === -1 && !courses[route].loop)) &&
    p[3] >= 0 && p[3] <= 260 && p[4] >= 0 && p[4] <= 3500;
}
export function readSample(text, route) {
  const [tag, id, ...fields] = text.split('|');
  if (tag !== 'D2' || id !== route || fields.length !== 5 ||
      fields.some(f => !/^-?\d{1,6}(?:\.\d{1,6})?$/.test(f))) return null;
  const p = fields.map(Number);
  if (p[3] === -1) p[3] = 0; // Cadence sensor unavailable.
  return validPoint(p, route) ? p : null;
}

// D3 exists only on this course. -1 explicitly disqualifies simulated,
 // guest, paused, assisted or interrupted rides from the room standings.
export function readRates(text) {
  const [tag, route, ...data] = text.split('|');
  const value=data.pop();
  if (tag!=='D3' || route!=='calperates' || !/^(?:-1|[0-9]{1,9})$/.test(value) || +value>604800000) return null;
  const p=readSample(['D2',route,...data].join('|'),route);
  return p ? {p,ms:+value} : null;
}
export function ratesFrame(rows) {
  if (!Array.isArray(rows) || rows.length>4) return null;
  const output=[];
  for (const row of rows) {
    if (!Array.isArray(row) || row.length!==4) return null;
    const [id,ms,self,name]=row;
    if(!Number.isSafeInteger(id) || id<1 || !validMs(ms) || (self!==0 && self!==1) || !validName(name)) return null;
    output.push(row.join('|'));
  }
  return 'RATES|'+output.join('\n');
}

// G1 is parsed in DrivGroupRide.cpp. Only visible occupants enter the frame.
export function toGame({online, peers, delay=0}, route, friends=new Set()) {
  if(!Number.isSafeInteger(delay)||delay<0||delay>86400000)return OFFLINE;
  if (!Number.isInteger(online) || online < 1 || online > MAX_RIDERS ||
      !Array.isArray(peers) || peers.length > Math.min(online - 1, MAX_VISIBLE)) return OFFLINE;
  let text = 'G1|' + delay + '|' + online;
  const seen = new Set();
  for (const entry of peers) {
    if (!Array.isArray(entry)) return OFFLINE;
    if(entry.length!==7 && entry.length!==9)return OFFLINE;
    const [id, name] = entry;
    const p=entry.slice(2,7);
    const [, , , , , , , country='-', ratio='-']=entry;
    if(!validCountry(country)||!validRatio(ratio))return OFFLINE;
    if (!Number.isSafeInteger(id) || id < 1 || seen.has(id) ||
        !validName(name) || !validPoint(p, route)) return OFFLINE;
    seen.add(id);
    text += '\n' + [id, name, p[0].toFixed(3), p[1].toFixed(3), p[2],
      Math.round(p[3]), Math.round(p[4])].join('|');
    if(country!=='-'||ratio!=='-'||friends.has(name))
      text+='|'+country+'|'+ratio+'|'+Number(friends.has(name));
  }
  return Buffer.byteLength(text) < 2048 ? text : OFFLINE;
}

// Bounded newline-delimited JSON. Discard malformed streams as a whole.
export function receive(socket, limit, onFrame) {
  let buffer = '';
  socket.setEncoding('utf8');
  socket.setNoDelay(true);
  socket.on('data', chunk => {
    buffer += chunk;
    try {
      for (;;) {
        const i = buffer.indexOf('\n');
        if (i > limit || (i < 0 && buffer.length > limit)) return socket.destroy();
        if (i < 0) break;
        const data = JSON.parse(buffer.slice(0, i));
        buffer = buffer.slice(i + 1);
        if (!data || typeof data !== 'object' || Array.isArray(data)) return socket.destroy();
        onFrame(data);
        if (socket.destroyed) break;
      }
    } catch { socket.destroy(); }
  });
}
export function send(socket, message) {
  if (!socket.destroyed && socket.writable && socket.writableLength < 4096)
    socket.write(JSON.stringify(message) + '\n');
}
export function cli(bridge) {
  const keys = ['host','route','port',...(bridge ? ['udp','name','ca','country','kg','friends'] : ['cert','key','wait','countdown','data'])];
  const {values} = parseArgs({options:Object.fromEntries(keys.map(k => [k,{type:'string'}]))});
  values.host ??= '127.0.0.1';
  if (!validHost(values.host))throw Error('Velg et gyldig vertsnavn eller en IPv4-adresse.');
  if (values.host !== '127.0.0.1' && !bridge && (!values.cert || !values.key))
    throw Error('Eksterne rom krever TLS. Oppgi --cert og --key.');
  if(!bridge){
    values.wait=Number(values.wait??1);
    values.countdown=Number(values.countdown??(values.wait>1?5:0));
  }else{
    if(values.kg!==undefined)values.kg=Number(values.kg);
    if(values.friends)values.friends=values.friends.split(',').map(x=>x.trim());
  }
  values.port ??= '45670';
  if (bridge) values.udp ??= '45671';
  for (const k of bridge ? ['port','udp'] : ['port']) {
    if (!/^\d{4,5}$/.test(values[k]) || +values[k] < 1024 || +values[k] > 65535)
      throw Error('Ugyldig port.');
    values[k] = +values[k];
  }
  values.route ??= 'tryvann';
  if (!validRoute(values.route)) throw Error('Ukjent rute. Bruk en rute-ID fra courses.mjs.');
  if (bridge && !validName(values.name)) throw Error('Bruk --name og et kallenavn på 1–18 tegn.');
  values.code = process.env.DRIV_ROOM_CODE;
  if ((bridge || values.code !== undefined) && !validCode(values.code))
    throw Error('Sett DRIV_ROOM_CODE til romkoden, 8–32 store bokstaver og tall.');
  return values;
}
