import http from 'node:http';
import { mkdirSync } from 'node:fs';
import { homedir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { isIP } from 'node:net';
import { createHash } from 'node:crypto';
import { rides, GUEST, Problem } from './rides.mjs';
import { accounts, originOf } from './access.mjs';
import { download, publicRoot, setup } from './downloads.mjs';

function limiters() {
  const buckets = new Map();
  return {
    allow(id, rate, burst, now) {
      const entry = buckets.get(id);
      const value = entry ? Math.min(burst, entry.value + Math.max(0, now - entry.at) * rate / 1000) : burst;
      if (value < 1 || (!entry && buckets.size >= 50_000)) throw new Problem(429, 'For mange forespørsler. Vent litt.');
      buckets.set(id, {value:value-1, at:now});
    },
    sweep(now) {
      for (const [id, entry] of buckets) if (entry.at + 120_000 <= now) buckets.delete(id);
    },
  };
}

async function body(req, optional=false) {
  if (Number(req.headers['content-length']) > 4096) throw new Problem(413, 'Forespørselen er for stor.');
  const chunks = [];
  let size = 0;
  for await (const bytes of req.iterator({destroyOnReturn:false})) {
    size += bytes.length;
    if (size > 4096) throw new Problem(413, 'Forespørselen er for stor.');
    chunks.push(bytes);
  }
  if (optional && !size) return {};
  if (!/^application\/json(?:\s*;|$)/i.test(req.headers['content-type'] || ''))
    throw new Problem(415, 'Bruk JSON.');
  try { return JSON.parse(new TextDecoder('utf-8', {fatal:true}).decode(Buffer.concat(chunks))); }
  catch { throw new Problem(400, 'Fikk ikke lest JSON.'); }
}

export function configured(env) {
  const home = env.LOCALAPPDATA ? join(env.LOCALAPPDATA, 'DRIV', 'Online') : join(homedir(), '.local', 'share', 'driv');
  return {
    host:env.DRIV_HOST || '127.0.0.1',
    port:Number(env.DRIV_PORT || '8787'),
    trustProxy:env.DRIV_TRUST_PROXY === '1',
    database:env.DRIV_DB || join(home, 'events.sqlite'),
    folder:env.DRIV_PUBLIC, adminToken:env.DRIV_ADMIN_TOKEN,
    webOrigin:env.DRIV_WEB_ORIGIN, supabaseUrl:env.DRIV_SUPABASE_URL, anonKey:env.DRIV_SUPABASE_ANON_KEY,
  };
}

export function makeServer(opts, clock=Date.now) {
  const {adminToken, database, folder, trustProxy} = opts;
  if (adminToken && !/^[!-~]{32,256}$/.test(adminToken)) throw new Error('DRIV_ADMIN_TOKEN må ha 32–256 ASCII-tegn uten mellomrom.');
  if (trustProxy && !['127.0.0.1','::1'].includes(opts.host)) throw new Error('Bruk lokal lytteadresse bak mellomtjener.');
  const origin = originOf(opts.webOrigin, 'DRIV_WEB_ORIGIN');
  const auth = accounts(opts);
  if ((trustProxy || (opts.host && !['127.0.0.1','::1','localhost'].includes(opts.host))) &&
      (!auth.enabled || !origin.startsWith('https://') || !opts.supabaseUrl.startsWith('https://')))
    throw new Error('En ekstern DRIV-server krever privat tilgang og HTTPS.');
  const rate = limiters();
  if (database !== ':memory:') mkdirSync(dirname(resolve(database)), {recursive:true, mode:0o700});
  const root = publicRoot(folder, database);
  const api = rides(database, adminToken);
  function sweep() {
    const now = clock();
    rate.sweep(now);
    auth.sweep(now);
    api.sweep(now);
  }
  sweep();
  const cleanup = setInterval(sweep, 30_000).unref();
  const server = http.createServer({
    requestTimeout:12_000, headersTimeout:8_000, keepAliveTimeout:10_000, connectionsCheckingInterval:5_000,
  }, async (req,res) => {
    res.setHeader('Cache-Control', 'no-store');
    res.setHeader('X-Content-Type-Options', 'nosniff');
    function json(status, value) {
      const data = Buffer.from(JSON.stringify(value));
      res.writeHead(status, {'Content-Type':'application/json; charset=utf-8', 'Content-Length':data.length});
      res.end(req.method === 'HEAD' ? undefined : data);
    }
    try {
      const path = req.url.split('?', 1)[0];
      const method = req.method;
      const read = method === 'GET' || method === 'HEAD';
      const webTotals = path === '/v1/totals';
      const webRead = path === '/v1/events' || path === '/v1/release' || webTotals || path === setup;
      const webPair = path === '/v1/pair';
      const browserOrigin = req.headers.origin;
      if (browserOrigin) {
        if (!origin || browserOrigin !== origin ||
          !(webRead && (read || method === 'OPTIONS') || webPair && (method === 'POST' || method === 'OPTIONS')))
          throw new Problem(403, 'Nettsiden har ikke tilgang.');
        res.setHeader('Vary', 'Origin');
        res.setHeader('Access-Control-Allow-Origin', origin);
        if (method === 'OPTIONS') {
          res.setHeader('Access-Control-Allow-Methods', webRead ? 'GET, HEAD' : 'POST');
          res.setHeader('Access-Control-Allow-Headers', webPair || webTotals || path === setup ? 'Authorization, Content-Type' : 'Content-Type');
          res.writeHead(204);
          return res.end();
        }
      }
      const peer = req.socket.remoteAddress;
      const forwarded = req.headers['x-real-ip'];
      const ip = trustProxy && typeof forwarded === 'string' && isIP(forwarded) ? forwarded : peer;
      const token = /^Bearer ([!-~]{1,8192})$/i.exec(req.headers.authorization || '')?.[1] || '';
      const at = clock();
      if (read && path === '/healthz') return json(200,{ok:true});
      if (read && path === '/v1/desktop') {
        rate.allow('desktop:' + ip, 2, 20, at);
        return json(200,auth.desktop());
      }
      if (path === '/v1/session' && (method === 'POST' || method === 'DELETE')) {
        rate.allow('session:' + ip, 2, 20, at);
        if (method === 'DELETE') return json(200,auth.logout(token));
        const payload = await body(req);
        return json(200,await auth.session(token,payload?.device,clock));
      }
      if (read && (path === '/v1/release' || path.startsWith('/packs/') || path.startsWith('/download/'))) {
        rate.allow('files:' + ip, 100, 300, at);
        if (auth.enabled && path === setup) {
          rate.allow('setup:' + ip, 1, 10, at);
          await auth.websiteAccount(token);
        }
        if (auth.enabled && path.startsWith('/packs/')) auth.pairedAccount(token, at);
        return await download(req, res, root, path, json, auth.enabled);
      }
      if (read && path === '/v1/events') {
        rate.allow('list:' + ip, 30, 100, at);
        return json(200, {...api.list(auth.rider(token, at, false).key, at), ...auth.info(token, at)});
      }
      if (webTotals && read) {
        rate.allow('totals-read:' + ip, 2, 20, at);
        return json(200, api.totals(await auth.websiteAccount(token)));
      }
      if (webTotals && method === 'POST') {
        rate.allow('totals-write:' + ip, 2, 20, at);
        const payload = await body(req);
        return json(200, api.sync(auth.pairedAccount(token, clock()), payload));
      }
      if (method === 'POST' && (webPair || path === '/v1/access')) {
        rate.allow('pair:' + ip, 0.5, 12, at);
        const payload = await body(req, webPair);
        return json(200, webPair ? await auth.pair(token, clock) : auth.access(token, payload, clock()));
      }
      const match = /^\/v1\/events\/(open-tryvann|open-kongsveien|[0-9a-f-]{36})(?:\/(join|tick))?$/.exec(path);
      const id = match?.[1];
      const action = match?.[2];
      if (action === 'tick') {
        rate.allow('stream:' + ip, 700, 1200, at);
        if (GUEST.test(token)) {
          const key = createHash('sha256').update(token.toLowerCase()).digest('hex');
          rate.allow('rider:' + key, 10, 24, at);
        }
      } else rate.allow('edit:' + ip, 5, 25, at);
      if (method === 'POST' && path === '/v1/events')
        return json(200, api.create(token, await body(req), clock()));
      if (method === 'DELETE' && id && !action)
        return json(200, api.cancel(id, token, at));
      if (action && method === 'POST') {
        const payload = await body(req);
        const now = clock();
        const rider = auth.rider(token, now);
        return json(200, api[action](id, rider.key, payload, now, rider.name));
      }
      if (action === 'join' && method === 'DELETE') {
        return json(200, api.leave(id, auth.rider(token, at).key, at));
      }
      throw new Problem(404, 'Ukjent forespørsel.');
    } catch (e) {
      if (!req.complete) req.resume();
      if (res.headersSent || res.destroyed) return res.destroy();
      if (e instanceof Problem) {
        if (e.status === 429) res.setHeader('Retry-After','2');
        return json(e.status, {error:e.message});
      }
      console.error('DRIV: serverfeil', e.code || e.name);
      json(500, {error:'Serveren kunne ikke utføre handlingen.'});
    }
  });
  server.once('close', () => { clearInterval(cleanup); api.close(); });
  return server;
}

if (process.argv[1] && pathToFileURL(process.argv[1]).href === import.meta.url) {
  const opts = configured(process.env);
  const service = makeServer(opts);
  service.listen(opts.port, opts.host, () => {
    console.log('DRIV lytter på', opts.host, service.address().port, opts.supabaseUrl ? '(privat)' : '(gjest)');
    if (!opts.adminToken) console.log('Uten DRIV_ADMIN_TOKEN kan ingen opprette eller avlyse turer.');
  });
  for (const signal of ['SIGTERM','SIGINT']) process.once(signal, () => service.close());
}
