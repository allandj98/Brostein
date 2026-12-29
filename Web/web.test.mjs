import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';
import { createContext, Script } from 'node:vm';

const html = readFileSync(new URL('./DRIV-Nett.html', import.meta.url), 'utf8');
const scripts = [...html.matchAll(/<script\b([^>]*)>([\s\S]*?)<\/script>/gi)];

test('Standalone game has its UI and valid inline JavaScript', () => {
  assert.match(html, /<canvas\b[^>]*\bid="world"/i);
  for (const id of ['panel', 'hud', 'toast']) assert.ok(html.includes(`id="${id}"`), id);
  assert.ok(scripts.length, 'Missing game script');
  for (const [, attrs, source] of scripts) {
    assert.doesNotMatch(attrs, /\bsrc\s*=/i, 'Game must work without external scripts');
    assert.ok(source.trim(), 'Empty script');
    new Script(source, { filename: 'DRIV-Nett.html' }); // Compile without running browser code.
  }
});

test('Oslo and Solerna routes include usable elevation profiles', () => {
  const match = html.match(/\bconst\s+routes\s*=\s*(\[[\s\S]*?\])\s*;/);
  assert.ok(match, 'Missing bundled routes');
  const routes = JSON.parse(match[1]);
  const names = new Set(routes.map(r => r.n));
  assert.equal(names.size, routes.length, 'Duplicate route names');
  for (const name of ['Tryvann', 'Kongsveien', 'Monte Solerna']) assert.ok(names.has(name), name);
  assert.ok(routes.filter(r => r.island).length >= 9, 'Incomplete Solerna catalog');
  for (const { n, m, h, z } of routes) {
    assert.ok(typeof n === 'string' && n.trim(), 'Missing route name');
    assert.ok(Number.isFinite(m) && m > 0, `${n}: distance`);
    assert.ok(Number.isFinite(h) && h >= 0, `${n}: climbing`);
    assert.ok(Array.isArray(z) && z.length >= 2 && z.every(Number.isFinite), `${n}: elevation`);
  }
});

// Run the bundled game against isolated DOM and storage doubles, without a live profile or radio.
function game(width = 1366, height = 768, store = new Map(), embedded = false, locks) {
  const elements = new Map(), messages = [], listeners = {};
  const noop = () => {};
  const canvas = new Proxy({
    createLinearGradient: () => ({ addColorStop: noop }),
    createRadialGradient: () => ({ addColorStop: noop })
  }, { get: (obj, key) => obj[key] ?? noop });
  const element = () => ({
    innerHTML: '', style: {}, getContext: () => canvas, replaceChildren: noop,
    querySelector: () => ({ focus: noop })
  });
  for (const id of ['world','head','view','hud','panel','language','exit','height','pause',
    'controls','status','meters','toast','cursor','btValue']) elements.set(id, element());
  const context = createContext({
    document: {
      createElement: element, getElementById: id => elements.get(id), addEventListener: noop,
      documentElement: {}, body: { classList: { toggle: noop } }
    },
    localStorage: { getItem: k => store.get(k) ?? null, setItem: (k, v) => store.set(k, v) },
    innerWidth: width, innerHeight: height, devicePixelRatio: 1, URLSearchParams,
    location: { search: '', protocol: 'https:', origin: 'https://example.invalid' }, performance: { now: () => 0 }, requestAnimationFrame: noop,
    addEventListener: (name, fn) => { listeners[name] = fn; }, setTimeout: noop, clearTimeout: noop, setInterval: noop, clearInterval: noop,
    navigator: { locks }, crypto: { randomUUID: () => 'test-id' },
    parent: { postMessage: message => messages.push(message) }
  });
  const run = source => new Script(source).runInContext(context);
  run(embedded ? 'window = globalThis' : 'window = parent = globalThis');
  run(scripts[0][2]);
  return { run, store, messages, listeners, html: (id = 'panel') => elements.get(id).innerHTML };
}

test('Three bikes, two surfaces and a ride log work in both languages and stay fixed in a ride', () => {
  const { run, store, html } = game(390, 844);
  assert.equal(html().match(/data-a="bike:/g).length, 3);
  assert.match(html(), /Landeveissykkel, 8 kg/);
  assert.match(html(), /Grussykkel, 8,7 kg/);
  assert.match(html(), /Temposykkel, 8 kg/);
  assert.doesNotMatch(html(), /DRIV One|shop|chest/i);
  run("handle('bike:1'); handle('gravel'); player.watts=251; scene(0); handle('start')");
  assert.match(html('status'), /Grussykkel · Grus/);
  run("handle('bike:0'); handle('asphalt'); for(let i=0;i<300;i++)advance(1/30); scene(0); handle('pause')");
  assert.match(html(), /Grussykkel · Grus/);
  run("handle('finish'); handle('lang')");
  assert.match(html(), /Gravel bike · Gravel/);
  assert.match(html(), /251 W/);
  assert.equal(store.size, 0, 'Guest rides must not persist');
});

test('Legacy selections never equip new bikes, and saved kit, progress and profile isolation survive reloads', () => {
  const { run, store, html } = game();
  const user = '12345678-1111-2222-3333-000000000001';
  const key = 'driv.web.v1.' + user;
  const record = { i: 1, sec: 360, m: 1240, w: 100, h: 13, date: 42 };
  store.set(key, JSON.stringify({ kg: 90, watts: 251, bike: 2, owned: [0,2], credit: 71, history: [record] }));
  run(`init('${user}', 'nb')`);
  assert.equal(run('player.bikeType'), 0);
  run("handle('bike:2'); handle('gravel'); handle('bike:3'); init('', 'en')");
  assert.equal(run('player.bikeType'), 0);
  assert.equal(run('player.gravel'), false);
  const p = JSON.parse(store.get(key));
  assert.deepEqual(p.history, [record]);
  assert.deepEqual(p.owned, [0,2]);
  assert.equal(p.credit, 71);
  assert.equal(p.bike, 2);
  run(`init('${user}', 'en')`);
  assert.equal(run('player.bikeType'), 2);
  assert.equal(run('player.gravel'), true);
  assert.match(html(), /Time trial bike/);
  assert.equal(run('player.kg'), 90);
  assert.equal(run('player.watts'), 251);
  run("handle('log')");
  assert.match(html(), /Kongsveien/);
  assert.doesNotMatch(html(), /Time trial bike/, 'Do not invent bike data for old rides');
});

test('At 251 W the TT wins on a paved flat and the gravel bike wins on gravel', () => {
  const { run } = game();
  run('routes[0]={n:"Flat", m:10000, h:0, z:[0,0]}; player.kg=90; player.watts=251');
  for (const surface of ['asphalt','gravel']) {
    const speeds = [];
    for (const id of [0,1,2]) {
      run(`handle('bike:${id}'); handle('${surface}'); handle('start'); scene(0);
        for(let j=0;j<6000;j++)advance(1/30)`);
      speeds.push(run('trip.v'));
      const { kg, cda, asphalt, gravel } = run('bikes[trip.bikeType]');
      const v = speeds[id], crr = surface === 'gravel' ? gravel : asphalt;
      const wheelWatts = v * (9.80665*(90+kg)*crr + .5*1.21*cda*v*v);
      assert.ok(Math.abs(wheelWatts - 251*.972) < .01, 'Power balance at steady speed');
      run("handle('pause');handle('drop')");
    }
    const [road, gravel, tt] = speeds;
    if (surface === 'asphalt') assert.ok(tt > road && road > gravel);
    else assert.ok(gravel > road && road > tt);
  }
});

const profile = '12345678-1111-2222-3333-000000000005';
const profileKey = 'driv.web.v1.' + profile;
function rideTab(store, locks) {
  const tab = game(390, 844, store, true, locks);
  tab.run(`init('${profile}', 'nb'); player.watts=251; handle('start');
    for(let i=0;i<300;i++)advance(1/30); handle('pause')`);
  return tab;
}

test('Stale tabs preserve the other ride when changing settings, starting and finishing', async () => {
  const store = new Map(), a = rideTab(store), b = rideTab(store);
  await a.run("handle('finish')");
  await b.run("handle('finish')");
  assert.equal(JSON.parse(store.get(profileKey)).history.length, 2);
  a.listeners.storage({ key: profileKey });
  assert.equal(a.html().match(/class="rideEntry"/g).length, 2);
  await a.run("handle('ride'); handle('bike:1'); handle('gravel'); handle('start')");
  const p = JSON.parse(store.get(profileKey));
  assert.equal(p.history.length, 2);
  assert.equal(p.bikeType, 1);
  assert.equal(p.gravel, true);
});

test('Failed save keeps a completed ride until retry and only then notifies the parent once', async () => {
  const store = new Map(), tab = rideTab(store);
  const original = store.get(profileKey);
  store.set = () => { throw Error('quota'); };
  await tab.run("state='done'; handle('finish')");
  assert.equal(tab.run('state'), 'done');
  assert.equal(tab.run('player.history.length'), 0);
  assert.equal(store.get(profileKey), original);
  assert.match(tab.html(), /Prøv igjen/);
  assert.equal(tab.messages.filter(m => m.type === 'driv:ride').length, 0);
  tab.run("handle('lang')");
  assert.match(tab.html(), /Try again/);
  delete store.set;
  await tab.run("handle('finish')");
  assert.equal(tab.run('trip'), null);
  assert.equal(JSON.parse(store.get(profileKey)).history.length, 1);
  assert.equal(tab.messages.filter(m => m.type === 'driv:ride').length, 1);
});

test('Profile locks cover settings and simultaneous finishes, including a double click', async () => {
  let queue = Promise.resolve();
  const keys = [];
  const locks = { request(key, write) {
    keys.push(key);
    queue = queue.then(write);
    return queue;
  }};
  const store = new Map(), a = rideTab(store, locks), b = rideTab(store, locks);
  await Promise.all([a.run("handle('finish')"), a.run("handle('finish')"), b.run("handle('finish')")]);
  assert.deepEqual(keys, Array(4).fill(profileKey));
  assert.equal(JSON.parse(store.get(profileKey)).history.length, 2);
  assert.equal(a.messages.filter(m => m.type === 'driv:ride').length, 1);
  const reload = game(1366, 768, store);
  reload.run(`init('${profile}','nb')`);
  assert.equal(reload.run('player.history.length'), 2);
});

test('Queued saves never cross a profile switch', async () => {
  const store = new Map();
  const tab = rideTab(store, { request: (_, write) => Promise.resolve().then(write) });
  const pending = tab.run("handle('finish')");
  tab.run("init('12345678-1111-2222-3333-000000000006','nb')");
  await pending;
  assert.equal(store.size, 0);
  assert.equal(tab.run('player.history.length'), 0);
  assert.equal(tab.messages.filter(m => m.type === 'driv:ride').length, 0);
});

test('Unreadable storage is preserved and the paused ride can be discarded explicitly', async () => {
  const store = new Map([[profileKey, 'invalid']]);
  const tab = rideTab(store);
  await tab.run("handle('finish')");
  assert.equal(tab.run('state'), 'pause');
  assert.match(tab.html(), /Turen er ikke lagret/);
  tab.run("handle('drop')");
  assert.equal(tab.run('trip'), null);
  assert.equal(store.get(profileKey), 'invalid');
  assert.equal(tab.messages.filter(m => m.type === 'driv:ride').length, 0);
});

test('Every selectable route has a unique, registered diary ID', () => {
  const { run } = game();
  const ids = run('routes.map(r=>r.id)');
  const registered = run('diaryRoutes.map(r=>r.id)');
  // These values are part of the v1 storage contract, even after retirement.
  assert.deepEqual(Array.from(registered).slice(0, 11), [
    'tryvann', 'kongsveien', 'solerna-14', 'solerna-13', 'solerna-15', 'solerna-12',
    'solerna-16', 'solerna-17', 'solerna-18', 'solerna-19', 'solerna-20'
  ]);
  assert.equal(new Set(ids).size, ids.length);
  assert.equal(new Set(registered).size, registered.length);
  for (const id of ids) {
    assert.match(id, /^[a-z0-9-]+$/);
    assert.ok(registered.includes(id), id);
  }
});

test('The 0.2.2 and 0.2.3 diary order survives reordering, insertion and retirement', () => {
  const names = ['Tryvann', 'Kongsveien', 'Perlerunden', 'Monte Solerna', 'Panorama',
    'Øya rundt', 'Nordveggen', 'Olivenveien', 'Stjernepasset', 'Hav til hav', 'Vestkysten'];
  const history = names.map((_, i) => ({ i, sec: 300, m: 800 + i, w: 251, h: 15, date: 42 }));
  const { run, store, html } = game();
  const original = JSON.stringify({ kg: 75, watts: 251, history });
  store.set(profileKey, original);
  run(`routes.reverse();
    routes.splice(routes.findIndex(r=>r.n==='Perlerunden'),1);
    routes.unshift({...routes[0],id:'new-road',n:'New road'});
    init('${profile}','nb'); handle('log')`);
  const titles = () => [...html().matchAll(/class="rideEntry"><div><b>([^<]+)<\/b>/g)].map(m => m[1]);
  assert.deepEqual(titles(), names);
  assert.equal(store.get(profileKey), original, 'Opening the diary must not migrate data');
  run("handle('lang')");
  assert.equal(titles()[2], 'Pearl Loop');
  run("handle('ride'); handle('gravel')");
  assert.deepEqual(JSON.parse(store.get(profileKey)).history, history);
});

test('A new ride keeps its identity and legacy slot when the menu changes', async () => {
  const { run, store, html } = game(390, 844);
  run(`routes.reverse();
    init('${profile}', 'nb'); idx=routes.findIndex(r=>r.n==='Monte Solerna');
    player.watts=251; handle('start');
    for(let i=0;i<300;i++)advance(1/30); handle('pause')`);
  await run("handle('finish')");
  const [record] = JSON.parse(store.get(profileKey)).history;
  assert.equal(record.routeId, 'solerna-13');
  assert.equal(record.i, 3);
  run(`init('', 'nb'); routes.splice(routes.findIndex(r=>r.id==='solerna-13'),1);
    init('${profile}', 'nb'); handle('log')`);
  assert.match(html(), /<b>Monte Solerna<\/b>/);
});

test('Unknown route IDs never borrow another title or inject saved text into the diary', () => {
  const { run, store, html } = game();
  const record = { i: 0, routeId: '<img src=x>', sec: 120, m: 600, w: 251, h: 12, date: 42 };
  store.set(profileKey, JSON.stringify({ kg: 75, watts: 251, history: [record] }));
  run(`init('${profile}','nb'); handle('log')`);
  assert.match(html(), /Ukjent rute/);
  assert.match(html(), /251 W/);
  assert.doesNotMatch(html(), /Tryvann|<img/);
  run("handle('ride'); handle('bike:1')");
  assert.deepEqual(JSON.parse(store.get(profileKey)).history, [record]);
});
