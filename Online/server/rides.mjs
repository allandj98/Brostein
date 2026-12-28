// Single process owns both the registration transaction and live rider state.
// SQLite never receives power, location, cadence, IP addresses or bearer keys.
import { DatabaseSync } from 'node:sqlite';
import { createHash, randomUUID, timingSafeEqual } from 'node:crypto';

const DAY = 86_400_000;
const LATE_JOIN = 10 * 60_000;
const DURATION = 6 * 3_600_000;
const LIVE = 6_000;
const OPEN_IDLE = 90_000;
const LENGTH = new Map([['tryvann', 5590], ['kongsveien', 8964]]);
export const GUEST = /^[0-9a-f]{64}$/i;
export class Problem extends Error {
  constructor(status, message) { super(message); this.status = status; }
}
function check(ok, message, status = 400) {
  if (!ok) throw new Problem(status, message);
}
function text(value, max, label) {
  check(typeof value === 'string' && !/[|\p{C}\p{Zl}\p{Zp}]/u.test(value),
    label + ' inneholder ugyldige tegn.');
  const clean = value.trim().replace(/ +/g, ' ').normalize('NFC');
  check(clean.length >= 1 && [...clean].length <= max && /[\p{L}\p{N}]/u.test(clean),
    label + ' må ha 1–' + max + ' tegn og inneholde en bokstav eller et tall.');
  return clean;
}
export function nickname(value) {
  const name = text(value, 20, 'Kallenavnet');
  check([...name].length >= 2, 'Kallenavnet er for kort.');
  return name;
}
function fields(body, keys) {
  check(body && typeof body === 'object' && !Array.isArray(body) &&
    Object.keys(body).length === keys.length && keys.every(k => Object.hasOwn(body, k)),
    'Feltene i forespørselen stemmer ikke.');
  return body;
}
function digest(str) { return createHash('sha256').update(str).digest(); }
function riderKey(id, token) { return digest(id + '/' + token.toLowerCase()).toString('hex'); }
const zero = { m: 0, speed: 0, dir: 1, rpm: 0, w: 0 };
function snapshot(body, event, now, previous) {
  const {m, speed, dir, rpm, w} = fields(body, ['m', 'speed', 'dir', 'rpm', 'w']);
  const max = LENGTH.get(event.route);
  check([m, speed, dir, rpm, w].every(Number.isFinite) &&
    m >= 0 && m <= max && speed >= 0 && speed <= 30 &&
    (dir === 1 || dir === -1) && rpm >= 0 && rpm <= 260 && w >= 0 && w <= 3500,
    'Sjekk posisjon, fart og målinger.');
  if (now < event.start) return zero;
  // Allow normal jitter, restart at the line and wrapping on the Oslo loop.
  // This is a social ride. Ranking or awarding prizes needs server-side physics.
  const validFrom = (origin, at) => {
    const delta = m - origin;
    const distance = event.route === 'kongsveien' && delta < -max/2 ? max + delta : Math.abs(delta);
    return distance <= 12 + 40 * Math.max(0, now - at) / 1000;
  };
  check(validFrom(0, event.start) && (!previous || m < 1 || validFrom(previous.m, previous.ts)),
    'Posisjonen endret seg for raskt.');
  return {m, speed, dir, rpm, w};
}

export function rides(file, adminToken) {
  const admin = adminToken ? digest(adminToken) : null;
  const db = new DatabaseSync(file);
  db.exec(`
    PRAGMA foreign_keys=ON;
    PRAGMA busy_timeout=3000;
    PRAGMA secure_delete=ON;
    CREATE TABLE IF NOT EXISTS events (
      id TEXT PRIMARY KEY, title TEXT NOT NULL, route TEXT NOT NULL, start INTEGER NOT NULL,
      capacity INTEGER NOT NULL, UNIQUE(start,route,title)
    ) STRICT;
    CREATE TABLE IF NOT EXISTS registrations (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      event TEXT NOT NULL REFERENCES events(id) ON DELETE CASCADE,
      guest TEXT NOT NULL, name TEXT NOT NULL, UNIQUE(event,guest)
    ) STRICT;
    CREATE TABLE IF NOT EXISTS totals (
      account TEXT PRIMARY KEY, rides INTEGER NOT NULL, metres INTEGER NOT NULL, seconds INTEGER NOT NULL
    ) STRICT;`);
  const query = sql => db.prepare(sql);
  const summary = 'SELECT id,title,route,start,capacity,(SELECT count(*) FROM registrations WHERE event=e.id) AS joined FROM events e ';
  const all = query(summary + 'WHERE start > ? ORDER BY start,id');
  const one = query(summary + 'WHERE id=? AND start > ?');
  const create = query('INSERT INTO events(id,title,route,start,capacity) VALUES (?,?,?,?,?)');
  const same = query('SELECT id,capacity FROM events WHERE start=? AND route=? AND title=?');
  const cancel = query('DELETE FROM events WHERE id=?');
  const expire = query('DELETE FROM events WHERE start<=?');
  const find = query('SELECT id,name FROM registrations WHERE event=? AND guest=?');
  const join = query('INSERT INTO registrations(event,guest,name) VALUES (?,?,?)');
  const rename = query('UPDATE registrations SET name=? WHERE id=?');
  const leave = query('DELETE FROM registrations WHERE event=? AND guest=?');
  const totals = query('SELECT rides,metres,seconds FROM totals WHERE account=?');
  const sync = query(`INSERT INTO totals(account,rides,metres,seconds) VALUES (?,?,?,?)
    ON CONFLICT(account) DO UPDATE SET
      rides=excluded.rides, metres=excluded.metres, seconds=excluded.seconds
    WHERE excluded.rides >= totals.rides AND excluded.metres >= totals.metres AND excluded.seconds >= totals.seconds
      AND (excluded.rides > totals.rides OR excluded.metres > totals.metres OR excluded.seconds > totals.seconds)`);
  const live = new Map();
  // Open routes have no sign-up list or persisted identities. Keep a place
  // across a brief outage, then free it automatically even on client crashes.
  const open = new Map([...LENGTH.keys()].map(route => ['open-' + route, {route, slots:new Map()}]));
  let nextSeat = 1;
  function requireAdmin(token) {
    check(admin && timingSafeEqual(admin, digest(token)), 'Bare arrangøren kan gjøre dette.', 403);
  }
  function requireGuest(token) {
    check(GUEST.test(token) && (!admin || !timingSafeEqual(admin, digest(token))),
      'DRIV trenger en gyldig rytternøkkel.', 401);
  }
  function prune(id, now) {
    const slots = open.get(id)?.slots;
    if (slots) for (const [key,r] of slots) if (r.last + OPEN_IDLE <= now) slots.delete(key);
    const riders = live.get(id);
    if (riders) {
      for (const [key, r] of riders) if (r.ts + LIVE <= now) riders.delete(key);
      if (!riders.size) live.delete(id);
    }
    return riders?.size ?? 0;
  }
  function view(event, now, token) {
    const joinedByMe = GUEST.test(token) && !!find.get(event.id, riderKey(event.id, token));
    return { ...event, online: prune(event.id, now), joinedByMe };
  }
  function eventAt(id, now) {
    const free = open.get(id);
    if (free) {
      prune(id, now);
      return {id, title:'Fri sykling', route:free.route, start:0, capacity:100, joined:free.slots.size};
    }
    const event = one.get(id, now - DURATION);
    check(event, 'Fellesturen er avlyst, avsluttet eller finnes ikke.', 404);
    return event;
  }
  function update(id, token, body, now, signingUp, verifiedName) {
    requireGuest(token);
    const event = eventAt(id, now);
    const key = riderKey(id, token);
    const slots = open.get(id)?.slots;
    let rider = slots ? slots.get(key)?.rider : find.get(id, key);
    // No await between counting and inserting. Run only one process per DB.
    if (signingUp || (rider && verifiedName && verifiedName !== rider.name)) {
      if (signingUp) fields(body, ['name']);
      const name = verifiedName || text(body.name, 18, 'Navnet');
      if (!rider) {
        check(slots || now <= event.start + LATE_JOIN, 'Påmeldingen stengte ti minutter etter start.', 410);
        check(event.joined < event.capacity, slots ? 'Ruten er full.' : 'Fellesturen er full.', 409);
        rider = {id: slots ? nextSeat++ : Number(join.run(id, key, name).lastInsertRowid), name};
        event.joined++;
      } else if (rider.name !== name) {
        if (!slots) rename.run(name, rider.id);
        rider.name = name;
      }
    }
    check(rider, slots ? 'Koble til ruten igjen.' : 'Meld deg på fellesturen først.', 403);
    prune(id, now);
    const room = live.get(id) || new Map();
    const previous = room.get(rider.id);
    const state = signingUp ? (previous ?? zero) : snapshot(body, event, now, previous);
    const current = {...state, ...rider, ts: now};
    if (slots) slots.set(key, {rider, last:now});
    room.set(rider.id, current);
    live.set(id, room);
    const separation = r => {
      const gap = Math.abs(r.m - current.m);
      return event.route === 'kongsveien' ? Math.min(gap, LENGTH.get(event.route) - gap) : gap;
    };
    const peers = [...room.values()].filter(r => r.id !== rider.id)
      .sort((a,b) => separation(a) - separation(b) || a.id - b.id)
      .slice(0,8).map(({ts, ...r}) => r);
    return {now, event: {...event, online: room.size, joinedByMe: true}, peers};
  }
  return {
    totals(account) {
      return totals.get(account) ?? {rides:null, metres:null, seconds:null};
    },
    sync(account, body) {
      const {rides, metres, seconds} = fields(body, ['rides','metres','seconds']);
      check([rides,metres,seconds].every(n => Number.isSafeInteger(n) && n >= 0), 'Ugyldige tall fra treningsdagboka.');
      // One absolute snapshot per verified account. Retries, old clients and a
      // fresh installation cannot double the counters or roll them backwards.
      sync.run(account, rides, metres, seconds);
      return totals.get(account);
    },
    list(token, now) {
      return {now, events: all.all(now - DURATION).map(e => view(e, now, token))};
    },
    create(token, body, now) {
      requireAdmin(token);
      const {title: raw, route, start, capacity} = fields(body, ['title','route','start','capacity']);
      const title = text(raw, 60, 'Tittelen');
      check(LENGTH.has(route), 'Velg Tryvann eller Kongsveien.');
      check(Number.isSafeInteger(start) && start > now && start <= now + 365*DAY,
        'Velg et starttidspunkt i løpet av det neste året.');
      check(Number.isInteger(capacity) && capacity >= 2 && capacity <= 100, 'Velg mellom 2 og 100 plasser.');
      const existing = same.get(start, route, title);
      check(!existing || existing.capacity === capacity, 'En tur med samme navn, rute og starttid finnes allerede.', 409);
      const id = existing?.id || randomUUID();
      if (!existing) create.run(id,title,route,start,capacity);
      return {now, event: view(eventAt(id, now), now, '')};
    },
    cancel(id, token, now) {
      requireAdmin(token);
      check(!open.has(id), 'Fri sykling kan ikke avlyses.');
      cancel.run(id);
      live.delete(id);
      return {now, ok: true};
    },
    join: (id, token, body, now, verifiedName) => update(id, token, body, now, true, verifiedName),
    tick: (id, token, body, now, verifiedName) => update(id, token, body, now, false, verifiedName),
    leave(id, token, now) {
      requireGuest(token);
      const key = riderKey(id, token);
      const slots = open.get(id)?.slots;
      const rider = slots ? slots.get(key)?.rider : find.get(id, key);
      if (rider) {
        if (slots) slots.delete(key);
        else leave.run(id, key);
        live.get(id)?.delete(rider.id);
      }
      return {now, ok: true};
    },
    sweep(now) {
      expire.run(now - DURATION);
      for (const id of open.keys()) prune(id, now);
      for (const id of live.keys()) if (!open.has(id) && (!one.get(id, now - DURATION) || !prune(id, now))) live.delete(id);
    },
    close() { live.clear(); db.close(); },
  };
}
