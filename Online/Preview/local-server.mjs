// Local test edition only. This process owns both sockets and every simulated
// account. Never read production endpoint settings, credentials or rider files.
import { createServer } from 'node:http';
import { randomBytes } from 'node:crypto';
import { isAbsolute, resolve } from 'node:path';
import { realpathSync, statSync } from 'node:fs';
import { createInterface } from 'node:readline';
import { once } from 'node:events';
import { makeServer } from '../server/server.mjs';

const host = '127.0.0.1', authPort = 42749, gamePort = 42748;
const authOrigin = 'http://' + host + ':' + authPort;
const email = 'test@driv.invalid', code = '123456', anonKey = 'anon';
const id = '00000000-0000-4000-8000-000000000001';
const subject = Buffer.from(JSON.stringify({sub:id})).toString('base64url');
const refresh = 'driv-local-simulation-only-v1';
let access = '', requested = false;

function authRequest(req, res) {
  res.setHeader('Cache-Control','no-store');
  res.setHeader('Content-Security-Policy',"default-src 'none'; frame-ancestors 'none'");
  res.setHeader('X-Content-Type-Options','nosniff');
  const reply = (status, data = {}) => {
    res.writeHead(status, {'Content-Type':'application/json; charset=utf-8'});
    res.end(JSON.stringify(data));
  };
  const deny = () => reply(401);
  const grant = () => {
    access = 'demo.' + subject + '.' + randomBytes(20).toString('base64url');
    reply(200,{access_token:access,refresh_token:refresh,expires_in:3600});
  };
  const valid = access && req.headers.authorization === 'Bearer ' + access;
  if (req.headers.host !== host + ':' + authPort || req.headers.origin) return deny();
  if (req.method === 'GET' && req.url === '/konto') {
    res.writeHead(200, {'Content-Type':'text/plain; charset=utf-8'});
    return res.end('DRIV · Lokal test\n\nBruk testkontoen ' + email + ' i appen.\n' +
      'Trykk på «Vis testkode» og skriv inn ' + code + '.\nIngen e-post sendes. Bruk bare testkontoen.');
  }
  if (req.headers.apikey !== anonKey) return deny();
  if (req.method === 'GET' && req.url === '/rest/v1/driv_profiles?select=user_id,nickname')
    return valid ? reply(200,[{user_id:id,nickname:'Allan'}]) : deny();
  if (req.method !== 'POST') return reply(404);
  let bytes = 0;
  const chunks = [];
  req.on('data', chunk => {
    bytes += chunk.length;
    if (bytes <= 4096) chunks.push(chunk);
  });
  req.on('end', () => {
    if (bytes > 4096) return reply(413);
    let data;
    try { data = JSON.parse(Buffer.concat(chunks).toString('utf8') || '{}'); }
    catch { return reply(400); }
    const known = typeof data?.email === 'string' && data.email.toLowerCase() === email;
    switch (req.url) {
      case '/auth/v1/otp':
        if (!known || data.create_user !== false) return deny();
        requested = true;
        return reply(200);
      case '/auth/v1/verify':
        if (!requested || !known || data.token !== code || data.type !== 'email') return deny();
        requested = false;
        return grant();
      case '/auth/v1/token?grant_type=refresh_token':
        return data?.refresh_token === refresh ? grant() : deny();
      case '/auth/v1/logout?scope=local':
        if (!valid) return deny();
        access = '';
        return reply(200);
      case '/rest/v1/rpc/driv_access':
        return valid ? reply(200,true) : deny();
      default: return reply(404);
    }
  });
}

const servers = [];
async function bind(server, port) {
  servers.push(server);
  server.listen({host,port,exclusive:true});
  await once(server, 'listening');
}
let stopping = false;
function stop() {
  if (stopping) return;
  stopping = true;
  for (const server of servers) {
    server.close();
    server.closeAllConnections();
  }
  process.stdin.destroy();
}
try {
  const folder = process.argv[2];
  const expected = 'C:\\workspace\\DrivOnline\\Public'.toLowerCase();
  if (process.argv.length !== 3 || !folder || !isAbsolute(folder) ||
      resolve(folder).toLowerCase() !== expected || realpathSync(folder).toLowerCase() !== expected ||
      !['tryvann','kongsveien'].every(name => statSync(resolve(folder,'packs',name+'.json')).isFile()))
    throw new Error('LOCAL_PACKS_REQUIRED');
  // Keep the account lookup made by access.mjs on loopback, even on machines
  // where Node's optional environment proxy support was enabled.
  process.env.NO_PROXY = process.env.no_proxy = '127.0.0.1,localhost';
  await bind(createServer({requestTimeout:8000,headersTimeout:5000}, authRequest),authPort);
  await bind(makeServer({host,folder,database:':memory:',trustProxy:false,
    webOrigin:authOrigin,supabaseUrl:authOrigin,anonKey}),gamePort);
  const lines = createInterface({input:process.stdin,terminal:false,crlfDelay:Infinity});
  lines.on('line', line => { if (line.trim() === 'STOP') stop(); });
  lines.on('close',stop);
  process.stdin.on('error',stop);
  process.once('SIGINT',stop);
  process.once('SIGTERM',stop);
  console.log('READY');
} catch (error) {
  console.error('DRIV preview failed:', error.code || error.name);
  process.exitCode = 1;
  stop();
}
