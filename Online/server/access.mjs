import { createHash, randomInt } from 'node:crypto';
import { GUEST, Problem, nickname } from './rides.mjs';

const alphabet = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
const randomCode = () => Array.from({length:10}, () => alphabet[randomInt(alphabet.length)]).join('');
const digest = key => createHash('sha256').update(key.toLowerCase()).digest('hex');
const MAX_ACTIVE = 10_000;
const expired = () => new Problem(401, 'Logg inn i DRIV på nytt.');

// Only the public client settings can be exposed to the Windows application.
function clientKey(value) {
  if (/^sb_publishable_[A-Za-z0-9_-]{15,256}$/.test(value)) return true;
  if (!/^[\w-]+\.[\w-]+\.[\w-]+$/.test(value)) return false;
  try { return JSON.parse(Buffer.from(value.split('.')[1],'base64url')).role === 'anon'; }
  catch { return false; }
}

export function originOf(url, name) {
  if (!url) return '';
  const parsed = new URL(url);
  if (url.replace(/\/$/, '') !== parsed.origin || (parsed.protocol !== 'https:' &&
    !(parsed.protocol === 'http:' && ['127.0.0.1','localhost','[::1]'].includes(parsed.hostname)))) {
    throw new Error(name + ' må være en HTTPS-adresse uten sti.');
  }
  return parsed.origin;
}

export function accounts({supabaseUrl, anonKey, webOrigin}) {
  const enabled = !!(supabaseUrl || anonKey);
  const endpoint = originOf(supabaseUrl, 'DRIV_SUPABASE_URL');
  if (enabled && (!endpoint || !anonKey || !webOrigin)) {
    throw new Error('Privat tilgang krever DRIV_SUPABASE_URL, DRIV_SUPABASE_ANON_KEY og DRIV_WEB_ORIGIN.');
  }
  if (enabled && !clientKey(anonKey) && !(endpoint.startsWith('http://127.0.0.1:') && anonKey === 'anon'))
    throw new Error('DRIV_SUPABASE_ANON_KEY må være en offentlig klientnøkkel.');
  const codes = new Map();
  const grants = new Map();
  async function verify(jwt) {
    if (!/^[\w-]+\.[\w-]+\.[\w-]+$/.test(jwt)) throw expired();
    const options = {
      headers:{Authorization:'Bearer ' + jwt, apikey:anonKey, 'Content-Type':'application/json', Accept:'application/json'},
      redirect:'error', signal:AbortSignal.timeout(6000),
    };
    async function call(path, extra) {
      const response = await fetch(endpoint + '/rest/v1/' + path, {...options, ...extra});
      if (!response.ok) {
        await response.body?.cancel();
        if ([401,403].includes(response.status)) throw expired();
        throw new Error('rpc');
      }
      return response.json();
    }
    try {
      if (await call('rpc/driv_access', {method:'POST', body:'{}'}) !== true)
        throw new Problem(403, 'Kontoen har ikke tilgang til DRIV.');
      const profiles = await call('driv_profiles?select=user_id,nickname', {});
      // The two Supabase calls above validate the bearer. As an extra binding
      // check, refuse any profile except the signed-in subject's single row.
      if (!Array.isArray(profiles) || profiles.length !== 1) throw new Problem(403, 'Kontroller profilen på nettsiden.');
      const id = profiles[0]?.user_id;
      let subject;
      try { subject = JSON.parse(Buffer.from(jwt.split('.')[1],'base64url').toString('utf8')).sub; }
      catch { throw expired(); }
      if (typeof id !== 'string' || !/^[\da-f]{8}(?:-[\da-f]{4}){3}-[\da-f]{12}$/i.test(id) || id !== subject)
        throw new Problem(403, 'Kunne ikke bekrefte at profilen tilhører kontoen.');
      return {name:nickname(profiles[0]?.nickname), account:digest(endpoint + '/' + id)};
    } catch (e) {
      if (e instanceof Problem) throw e;
      throw new Problem(503, 'Fikk ikke bekreftet kontoen. Prøv igjen.');
    }
  }
  function get(token, now) {
    if (!enabled || !GUEST.test(token)) return null;
    const grant = grants.get(digest(token));
    return grant && grant.until > now ? grant : null;
  }
  return {
    enabled,
    desktop() {
      if (!enabled) throw new Problem(404, 'Innlogging er ikke tilgjengelig.');
      return {supabase:endpoint, publishable:anonKey, website:webOrigin};
    },
    async session(jwt, device, clock) {
      if (!enabled) throw new Problem(404, 'Innlogging er ikke tilgjengelig.');
      if (typeof device !== 'string' || !GUEST.test(device)) throw expired();
      const {name,account} = await verify(jwt);
      const key = digest(device);
      if (grants.has(key) && grants.get(key).account !== account) throw expired();
      if (!grants.has(key) && grants.size >= MAX_ACTIVE) throw new Problem(503,'Prøv igjen om litt.');
      grants.set(key, {name,account,until:clock()+75*60_000});
      return {nickname:name, account};
    },
    logout(token) {
      if (enabled && GUEST.test(token)) grants.delete(digest(token));
      return {ok:true};
    },
    info(token, now) { return {private:enabled, nickname:get(token, now)?.name ?? null}; },
    rider(token, now, required=true) {
      const grant = get(token, now);
      if (required && enabled && !grant) throw expired();
      // Keep reservations attached to an account across different PCs. In
      // guest mode the random per-installation key remains the only identity.
      return {key:enabled ? (grant?.account ?? '') : token, name:grant?.name ?? null};
    },
    async websiteAccount(token) {
      if (!enabled) throw new Problem(404, 'Kontokobling er ikke aktivert.');
      return (await verify(token)).account;
    },
    pairedAccount(token, now) {
      if (!enabled) throw new Problem(404, 'Kontokobling er ikke aktivert.');
      const grant = get(token, now);
      if (!grant) throw expired();
      return grant.account;
    },
    async pair(token, clock) {
      if (!enabled) throw new Problem(404, 'Kontokobling er ikke aktivert.');
      const verified = await verify(token);
      if (codes.size >= MAX_ACTIVE) throw new Problem(503, 'For mange forespørsler. Prøv igjen.');
      let code;
      do { code = randomCode(); } while (codes.has(code));
      codes.set(code, {...verified, until:clock()+180_000});
      return {code};
    },
    access(token, body, now) {
      if (!enabled) throw new Problem(404, 'Kontokobling er ikke aktivert.');
      if (!GUEST.test(token)) throw expired();
      const code = typeof body?.code === 'string' ? body.code.trim().toUpperCase() : '';
      const ticket = codes.get(code);
      if (!ticket || ticket.until <= now) throw new Problem(401, 'Koden er ugyldig, utløpt eller brukt.');
      const key = digest(token);
      if (!grants.has(key) && grants.size >= MAX_ACTIVE) throw new Problem(503, 'For mange tilkoblinger. Prøv igjen.');
      codes.delete(code);
      grants.set(key, {name:ticket.name, account:ticket.account, until:now + 12*3_600_000});
      return {nickname:ticket.name};
    },
    sweep(now) {
      for (const map of [codes, grants]) for (const [id, item] of map) if (item.until <= now) map.delete(id);
    },
  };
}
