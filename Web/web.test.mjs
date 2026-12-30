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

test('The web catalog only lists Norway and uses every two-metre station', () => {
  const match = html.match(/\bconst\s+routes\s*=\s*(\[[\s\S]*?\])\s*;/);
  assert.ok(match, 'Missing bundled routes');
  const routes = JSON.parse(match[1]);
  const names = new Set(routes.map(r => r.n));
  assert.equal(names.size, routes.length, 'Duplicate route names');
  assert.deepEqual(routes.map(r=>r.id), [
    'tryvann', 'kongsveien', 'sorkedalen', 'maridalen', 'ring3', 'oslo-3-kings', 'oslo-spesial',
    'dawn-patrol', 'lysebotn-sirdal', 'sirdal-lysebotn', 'lysebotn-opp', 'ghettodromen', 'kopparen', 'oslo-free', 'enebakk',
    'trollstigen', 'dalsnibba'
  ]);
  assert.equal(new Set(routes.map(r=>r.key)).size, routes.length);
  assert.ok(routes.every(r=>!r.island && (r.key < 2 || r.key > 10)));
  assert.equal(routes.length, 17);
  for (const r of routes) {
    assert.equal(r.m, (r.z.length-1)*2);
    assert.equal(r.h, Math.round(r.z.slice(1).reduce((sum,z,i)=>sum+Math.max(0,z-r.z[i]),0)));
    assert.equal(r.guide.length,2);
    assert.ok(r.guide.every(g=>g.length>25));
    assert.equal(new Set(r.shots).size,2);
    if (r.back) {
      assert.equal(r.back.m,(r.back.z.length-1)*2);
      assert.equal(r.back.z[0],r.z.at(-1));
    }
  }
  assert.deepEqual(routes.filter(r=>r.back).map(r=>[r.m,r.h,r.back.m]), [[36074,940,21206],[56096,1407,1304]]);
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
    'controls','liveTools','summit','status','meters','toast','cursor','btValue']) elements.set(id, element());
  const context = createContext({
    document: {
      createElement: element, getElementById: id => elements.get(id), addEventListener: (name,fn)=>{ listeners[name]=fn; },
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
  const press=code=>listeners.keydown({code,preventDefault:noop,target:{matches:()=>false}});
  const click=({x,y})=>listeners.click({clientX:x,clientY:y,target:{closest:()=>null}});
  return { run, store, messages, listeners, press, click, html: (id = 'panel') => elements.get(id).innerHTML };
}

test('Audio is device-local, starts on input and obeys master mute in menu, ride and pause', () => {
  const {run, html, press, store}=game();
  assert.match(html(),/M · Lyd på/);
  assert.match(html(),/F8 · Musikk på/);
  assert.ok(run('!sound.track && !sound.ctx'));
  run(`window.Audio=class {
    constructor(src){this.src=src;this.paused=true}
    pause(){this.paused=true}
    async play(){this.paused=false}
  };`);
  press('KeyM');
  assert.ok(JSON.parse(store.get('driv.web.audio.v1')).muted);
  run("handle('start');advance(.03)");
  assert.ok(run('!sound.track'));
  press('KeyM');
  assert.ok(run('sound.track.loop && sound.track.volume===.09 && !sound.track.paused'));
  assert.ok(run('sound.track.src.startsWith("data:audio/wav;base64,UklGR")'));
  press('F8');
  assert.ok(run('sound.track.paused'));
  assert.equal(JSON.parse(store.get('driv.web.audio.v1')).music,false);
  run("handle('pause')");
  assert.match(html(),/F8 · Musikk av/);
  press('F8');
  assert.equal(run('sound.track.paused'),false);
  press('KeyM');
  assert.ok(run('sound.muted && (!sound.track || sound.track.paused)'));
});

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
  run('routes[0]={...routes[0],n:"Flat", m:10000, h:0, z:[0,0]}; player.kg=90; player.watts=251');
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

test('FIT export stays in the current profile and uses active seconds only', async () => {
  const store = new Map(), tab = rideTab(store);
  const { run } = tab;
  run("handle('resume');player.watts=123;for(let j=0;j<45;j++)advance(1/30);handle('pause')");
  await run("handle('finish')");
  assert.match(tab.html(), /Last ned FIT/);
  assert.equal(run('lastFit.samples.length'), 12);
  assert.equal(run('lastFit.samples[9].w'), 251);
  assert.equal(run('lastFit.samples[11].w'), 123);
  assert.equal(run('lastFit.maxW'), 251);
  assert.equal(run('lastFit.samples.at(-1).m'), run('lastFit.metres'));
  assert.doesNotMatch(store.get(profileKey), /traceFit|samples|started/);
  const message = tab.messages.find(m => m.type === 'driv:ride');
  assert.deepEqual(Object.keys(message).sort(), ['id','metres','seconds','type']);
  const file = Buffer.from(run('encodeActivity(lastFit)'));
  assert.equal(file.toString('ascii',8,12), '.FIT');
  assert.equal(file.readUInt32LE(4), file.length - 16);
  assert.ok(file.includes('DRIV Manual'));
  assert.ok(!file.includes(profile));
  assert.equal(run('fitCrc(encodeActivity(lastFit))'), 0);
  assert.equal(run('fitCrc(encodeActivity(lastFit).subarray(0,14))'), 0);
  await run('persist()');
  assert.ok(run('fitEntry()'));
  run("init('','nb')");
  assert.equal(run('lastFit'), null);
  run("init('" + profile + "','en');handle('log')");
  assert.doesNotMatch(tab.html(), /Download FIT/);
});

test('FIT includes resumed pauses in elapsed time and excludes the final save screen', async () => {
  const {run} = rideTab(new Map());
  run(`let now=4000; performance.now=()=>now;
    handle('resume'); for(let i=0;i<60;i++)advance(1/30); handle('pause');
    now+=9250; handle('resume'); for(let i=0;i<30;i++)advance(1/30);
    handle('pause'); now+=60000`);
  await run("handle('finish')");
  const file = Buffer.from(run('encodeActivity(lastFit)'));
  assert.equal(run('fitCrc(encodeActivity(lastFit))'), 0);
  const {events, start, times, totals} = decodeFit(file);
  assert.deepEqual(events.map(([t,type])=>[t-start,type]), [[0,0],[10,1],[14,0],[16,1],[25,0],[26,4]]);
  assert.deepEqual(times.map(t=>t-start), [1,2,3,4,5,6,7,8,9,10,15,16,26]);
  assert.deepEqual(totals, [[26250,13000],[26250,13000]]);
});

function decodeFit(file) {
  // Decode standard little-endian FIT definitions, independent of field order.
  const defs = new Map(), events = [], times = [], watts = [], totals = [];
  for (let i = file[0]; i < file.length - 2;) {
    const header = file[i++], local = header & 15;
    if (header & 64) {
      const id = file.readUInt16LE(i+2), count = file[i+4];
      i += 5;
      const fields = [];
      for (let j=0; j<count; j++, i+=3) fields.push([file[i],file[i+1]]);
      defs.set(local, {id,fields});
      continue;
    }
    const {id,fields} = defs.get(local), values = {};
    for (const [key,size] of fields) {
      if (size<=4) values[key] = file.readUIntLE(i,size);
      i += size;
    }
    if (id===21) events.push([values[253],values[1]]);
    if (id===20) { times.push(values[253]); watts.push(values[7]); }
    if (id===19 || id===18) totals.push([values[7],values[8]]);
  }
  const start = events[0][0];
  return {events, start, times, watts, totals};
}

test('Strava FIT compresses pauses and averages active work without changing the standard file', async () => {
  const tab = rideTab(new Map()), {run} = tab;
  run(`performance.now=()=>5000; handle('resume');
    player.watts=100; for(let i=0;i<15;i++) advance(1/30);
    player.watts=300; for(let i=0;i<15;i++) advance(1/30);
    handle('pause')`);
  await run("handle('finish')");
  assert.match(tab.html(), /Last ned FIT for Strava/);
  const standard = Buffer.from(run('encodeActivity(lastFit)'));
  const file = Buffer.from(run('encodeActivity(stravaTrace(lastFit))'));
  assert.equal(run('fitCrc(encodeActivity(stravaTrace(lastFit)))'), 0);
  const {events,start,times,watts,totals} = decodeFit(file);
  assert.deepEqual(events, [[start,0],[start+11,4]]);
  assert.deepEqual(times.map(t=>t-start), Array.from({length:12},(_,i)=>i));
  assert.deepEqual(watts, [0,...Array(10).fill(251),200]);
  assert.deepEqual(totals, [[11000,11000],[11000,11000]]);
  assert.deepEqual(Buffer.from(run('encodeActivity(lastFit)')), standard);
  assert.deepEqual(decodeFit(standard).totals, [[16000,11000],[16000,11000]]);
});

test('Strava FIT rounds the last timestamp and preserves the final distance', () => {
  const {run} = game();
  for (const [duration,count,last] of [[30.49,30,296],[30.5,31,302],[30.51,31,304]]) {
    const trace = run(`stravaTrace({seconds:${duration},startAltitude:3,
      track:[{time:30,j:6000,m:190,v:8,altitude:4},
             {time:${duration},j:6000+400*(${duration}-30),m:195,v:9,altitude:5}]})`);
    assert.equal(trace.samples.length, count+1);
    assert.equal(trace.samples.at(-1).m,195);
    assert.equal(trace.samples.at(-1).w,last);
    assert.equal(trace.endSecond,count);
  }
});

test('Guests collect no FIT trace and discarding a ride produces no download', async () => {
  const guest = game();
  guest.run("handle('start');for(let j=0;j<120;j++)advance(1/30);handle('pause')");
  assert.equal(guest.run('trip.traceFit'), null);
  await guest.run("handle('finish')");
  assert.doesNotMatch(guest.html(), /data-a="fit/);
  const tab = rideTab(new Map());
  await tab.run("handle('drop')");
  assert.equal(tab.run('lastFit'), null);
});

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
  assert.equal(tab.run('lastFit'), null);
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
    routes.splice(routes.findIndex(r=>r.id==='sorkedalen'),1);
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
    init('${profile}', 'nb'); idx=routes.findIndex(r=>r.id==='dalsnibba');
    player.watts=251; handle('start');
    for(let i=0;i<300;i++)advance(1/30); handle('pause')`);
  await run("handle('finish')");
  const [record] = JSON.parse(store.get(profileKey)).history;
  assert.equal(record.routeId, 'dalsnibba');
  assert.equal(record.i, 25);
  run(`init('', 'nb'); routes.splice(routes.findIndex(r=>r.id==='dalsnibba'),1);
    init('${profile}', 'nb'); handle('log')`);
  assert.match(html(), /<b>Dalsnibba<\/b>/);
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

test('Each Norwegian ride previews two local gameplay images and a guide in both languages', () => {
  const { run, html } = game(390,844);
  for(const language of ['nb','en']){
    for(const i of Array.from(run('routeOrder()'))){
      run('handle("route:'+i+'")');
      assert.equal(run('idx'),i);
      assert.equal((html().match(/<img src="data:image\/jpeg;base64,\/9j\//g)||[]).length,2);
      if(i>=15)assert.match(html(),language==='nb'?/Kart og høydeprofil/:/Map and elevation profile/);
      else if(i===14)assert.match(html(),language==='nb'?/Bilder fra nettutgaven/:/Web screenshots/);
      else assert.match(html(),language==='nb'?/Bilder fra Windows/:/Windows screenshots/);
      assert.doesNotMatch(html(),/Monte Solerna|Solara|Perlerunden/);
      for(const photo of [0,1]){
        run('handle("photo:'+photo+'")');
        assert.equal(run('picture'),photo);
        assert.equal((html().match(/<img src=/g)||[]).length,1);
      }
      run("handle('photo:back');scene(0)");
      assert.equal(run('picture'),-1);
    }
    run("handle('next'); handle('lang')");
    assert.equal(run('idx'),0);
  }
});

test('Both Oslo finishes offer a separate ride back without extending course time', async () => {
  const { run, html, store } = game();
  const user='12345678-1111-2222-3333-000000000001';
  run(`init('${user}', 'nb')`);
  for(const i of [5,6]){
    run(`handle('ride');handle('route:${i}');player.watts=251;handle('start');
      trip.m=routes[idx].m-.05;trip.sec=4517;trip.j=trip.sec*251;trip.v=8;advance(.03)`);
    assert.equal(run('state'),'done');
    assert.match(html(),/Sykle tilbake/);
    run('handle("return"); for(let k=0;k<250;k++)advance(.03); scene(0);updateHud()');
    assert.ok(run('trip.returning && station()>0 && activeLeg()===routes[idx].back'));
    assert.equal(run('summitStations().length'),0);
    assert.match(html('status'),/Retur/);
    run("handle('pause');handle('resume'); trip.m=routes[idx].m+routes[idx].back.m-.01;trip.v=9;advance(.05)");
    assert.equal(run('state'),'done');
    assert.doesNotMatch(html(),/Sykle tilbake/);
    await run("handle('finish')");
    const record=JSON.parse(store.get('driv.web.v1.'+user)).history[0];
    assert.equal(record.i,i+9);
    assert.equal(record.courseSec,4517);
    assert.ok(record.sec>record.courseSec);
    assert.equal(record.m,[57280,57400][i-5]);
    assert.match(html(),/Rutetid/);
  }
});

test('A summit can be ignored or cancelled without interrupting the original descent',()=>{
  const {run,press,html}=game(390,844);
  run("handle('route:5');handle('start');trip.m=10950-251");
  assert.ok(run('summitStations().includes(10950) && !summitAvailable()'));
  run('trip.m++;updateHud();scene(0)');
  assert.ok(run('summitAvailable()'));
  press('KeyP');
  assert.ok(html('summit').includes('portal:kopparen') && !html('summit').includes('portal:tryvann'));
  run("handle('portal:kopparen');handle('portal:cancel');trip.m=10949.99;trip.v=8;advance(.03)");
  assert.ok(run("state==='play' && idx===5 && station()>10950 && summitAvailable()"));
  run('trip.m=10950+151;updateHud()');
  assert.ok(!run('summitAvailable()'));
  run("handle('portal');handle('portal:kopparen')");
  assert.equal(run('idx'),5);
});

test('Portal colours follow the queued climb and reset on cancellation and arrival',()=>{
  const {run,press}=game();
  const keys=['default','tryvann','kopparen','lysebotn-opp','grefsenkollen','trollstigen','dalsnibba'];
  const hues=keys.map(key=>run("portalHue('"+key+"')"));
  for(const hue of hues)assert.match(hue,/^#[a-f0-9]{6}$/i);
  assert.equal(new Set(hues.map(h=>h.toLowerCase())).size,keys.length);
  run("player.watts=251;handle('start');trip.m=6000;trip.v=7;trip.sec=1500;updateHud()");
  const colourKey=()=>run('portalKeyForRide()');
  assert.equal(colourKey(),'default');
  press('KeyP');press('Digit1');
  assert.equal(colourKey(),'lysebotn-opp');
  press('Escape');
  assert.equal(colourKey(),'default');
  press('KeyP');
  run("handle('portal:kopparen');advance(.03);scene(0)");
  assert.equal(colourKey(),'kopparen');
  assert.ok(run("state==='play' && idx===0 && station()>6000"));
  run('trip.m=6011.99;advance(.03)');
  assert.ok(run("state==='play' && routes[idx].id==='kopparen' && trip.sec>1500 && trip.w===251"));
  assert.equal(colourKey(),'default');
});

test('Queued and finish-line hops keep one workout and exclude skipped kilometres from the log', async () => {
  const {run,press}=game();
  const user='12345678-1111-2222-3333-000000000003';
  run(`init('${user}','nb');handle('bike:1');player.watts=251;handle('start');
    trip.m=6000;trip.v=7;trip.h=392;trip.sec=1500;trip.j=251*trip.sec;updateHud()`);
  press('KeyP');
  run("handle('portal:kopparen');advance(.03)");
  assert.ok(run("idx===0 && state==='play' && station()>6000"));
  run('trip.m=6011.99;advance(.03);scene(0)');
  assert.ok(run("state==='play' && routes[idx].id==='kopparen' && station()===4672"));
  assert.ok(run('trip.bikeType===1 && trip.w===251 && trip.sec>1500 && Math.abs(trip.j-251*trip.sec)<.01'));
  assert.ok(run('rideMetres(trip)===6012 && Math.abs(trip.h-392)<.1'));
  run('trip.m=9727.99;trip.v=7;advance(.03)');
  assert.ok(run("state==='done' && summitAvailable()"));
  run("handle('portal');handle('portal:grefsenkollen')");
  assert.ok(run("state==='play' && routes[idx].id==='oslo-3-kings' && station()===31608"));
  assert.equal(run('rideMetres(trip)'),6012+9728-4672);
  await run("trip.m=36073.99;trip.v=7;advance(.03);handle('finish')");
  assert.equal(run('lastFit.samples.at(-1).m'), 6012+(9728-4672)+(36074-31608));
  assert.equal(run('lastFit.metres'), run('lastFit.samples.at(-1).m'));
  run("init('','nb');init('"+user+"','en')");
  assert.equal(run('player.history.length'),1);
  const record=run('player.history[0]');
  assert.equal(record.legs.length,3);
  assert.equal(record.m,6012+(9728-4672)+(36074-31608));
  assert.equal(record.w,251);
  assert.deepEqual(Array.from(run('player.completed')),[0]);
});

test('An intermediate portal only credits a subsequent full route, and scheduled climbs stay locked',()=>{
  const {run}=game();
  run("configureLive('event',3);handle('start');trip.m=6000;updateHud()");
  assert.ok(run('trip.event===3 && !summitAvailable() && summitStations().length===0'));
  run("handle('pause');handle('drop');handle('route:5');handle('start');trip.m=10960;trip.sec=2300;updateHud()");
  run("handle('portal:lysebotn-opp')");
  assert.equal(run('idx'),5,'A stale selection must not switch routes with the picker closed');
  run("handle('portal');handle('portal:lysebotn-opp')");
  assert.ok(run("routes[idx].id==='lysebotn-opp' && station()===0 && rideMetres(trip)===10960"));
  run("trip.m=7499.99;trip.v=6;trip.sec+=1800;advance(.03);handle('finish')");
  assert.deepEqual(Array.from(run('player.completed')),[18]);
});

test('Each roadside portal picks its own climb by touch, a second tap cancels and a different tap switches',()=>{
  const {run,press,click,html}=game(390,844);
  run("init('','en');handle('start');trip.m=5998;trip.v=6;trip.sec=1720;bt={w:251,at:0};scene(0)");
  const gates=run('lightGates'),destinations=run('portalDestinations(6012)');
  assert.equal(gates.length,3);
  assert.equal(new Set(gates.map(g=>g.id)).size,3);
  assert.ok(gates.every(g=>g.radius>0 && g.x>0 && g.x<390 && g.y>0 && g.y<844));
  assert.ok(destinations.every(q=>q.title && gates.some(g=>g.id===q.id)));
  assert.ok(run('lightGates.every(g=>hitPortal({clientX:g.x,clientY:g.y,target:{closest:()=>null}})===g.id)'));
  assert.equal(run('hitPortal({clientX:0,clientY:0,target:{closest:()=>null}})'),false);
  for(const g of gates){
    click(g);
    assert.equal(run('portalKeyForRide()'),g.id);
    assert.ok(run("!trip.portalOpen && state==='play' && idx===0"));
  }
  click(gates.at(-1));
  assert.equal(run('portalKeyForRide()'),'default');
  press('KeyP');
  assert.match(html('summit'),/Choose your next climb/);
  assert.match(html('summit'),/Gravel/);
  const cards=[...html('summit').matchAll(/data-a="portal:([^"]+)"/g)].map(m=>m[1]);
  assert.deepEqual(Array.from(destinations,q=>q.id),cards.slice(0,3));
  press('Escape');
  assert.ok(run("state==='play' && !trip.portalOpen && !trip.queued"));
  click(gates.find(g=>g.id==='lysebotn-opp'));
  run("handle('pause');handle('resume');const powerSource=bt;trip.m=6011.99;advance(.03);advance(.03)");
  assert.ok(run("routes[idx].id==='lysebotn-opp' && bt===powerSource && trip.w===251"));
  assert.ok(run('rideMetres(trip)>6012 && rideMetres(trip)<6013'));
});

test('Disabling portals in the menu or pause removes the prompt, hit targets and any pending transfer',()=>{
  const {run,press,click}=game();
  run("handle('portals');handle('start');trip.m=5998;trip.v=7;updateHud();scene(0)");
  const checkOff=()=>{
    press('KeyP');
    assert.ok(run("!summitStations().length && !summitAvailable() && $('summit').hidden && !trip.portalOpen"));
    assert.equal(run('portalKeyForRide()'),'default');
  };
  checkOff();
  run("handle('pause');handle('portals');handle('resume');scene(0)");
  const gate=run('const oldGate=lightGates[0];oldGate');
  click(gate);
  assert.equal(run('portalKeyForRide()'),gate.id);
  run("handle('pause');handle('portals');handle('resume');scene(0)");
  assert.equal(run('hitPortal({clientX:oldGate.x,clientY:oldGate.y,target:{closest:()=>null}})'),false);
  click(gate);
  checkOff();
  run('trip.m=6011.99;advance(.03)');
  assert.ok(run("state==='done' && idx===0 && !summitAvailable()"));
});

test('The full picker reaches a distant alpine climb without adding its warmup to the ride',()=>{
  const {run,press,html}=game();
  run("handle('start');trip.m=6011.99;trip.v=7;trip.sec=1800;advance(.03)");
  press('KeyP');
  assert.match(html('summit'),/data-a="portal:trollstigen"/);
  assert.match(html('summit'),/data-a="portal:dalsnibba"/);
  run("handle('portal:trollstigen')");
  assert.ok(run("state==='play' && routes[idx].id==='trollstigen' && station()===routes[idx].alpine.warmup"));
  assert.ok(run('rideMetres(trip)===6012 && trip.climbStart===trip.sec'));
  assert.ok(run('alpineSplit(routes[idx],trip).includes("Oppvarming<b>"+time(0)+"</b>")'));
  run('advance(.03);updateHud()');
  assert.match(html('status'),/Klatring/);
});

test('PB clock, ghost splits and completion follow only whole legs of the saved ride',()=>{
  const {run}=game();
  run("handle('route:12');handle('start');trip.m=9727.99;trip.v=7;trip.sec=2020;advance(.03);handle('portal');handle('portal:tryvann')");
  run('for(let k=0;k<410;k++)advance(.03)');
  assert.equal(run('trip.trace.length'),3);
  run("trip.sec=trip.startSec+1700;trip.m=6011.99;trip.v=9;advance(.03);handle('finish')");
  assert.ok(run("player.history.length===1 && player.history[0].legs.every(l=>l.completed)"));
  run("handle('ride');handle('route:0');handle('start');advance(.03)");
  assert.ok(run("Math.abs(trip.pb.lapSec-1700.03)<.001 && Number.isFinite(trip.ghost)"));
});

test('The original nine island diary slots are never reused by new Norwegian routes', async () => {
  const { run, store, html } = game();
  const user='12345678-1111-2222-3333-000000000001';
  const key='driv.web.v1.'+user;
  const history=Array.from({length:9},(_,i)=>({i:i+2,m:321,h:21,w:210,sec:60,date:12}));
  store.set(key,JSON.stringify({kg:90, watts:251, history}));
  run(`init('${user}','nb');handle('bike:2');handle('log')`);
  assert.match(html(),/Monte Solerna/);
  assert.match(html(),/Vestkysten/);
  assert.doesNotMatch(html(),/Oslo 3 kings|Kopparen/);
  assert.deepEqual(JSON.parse(store.get(key)).history,history);
  await run("handle('ride');handle('route:5');handle('start');trip.m=36073.99;trip.sec=45;trip.v=8;advance(.025);handle('finish')");
  assert.equal(run('player.history[0].i'),14);
  assert.match(html(),/Oslo 3 kings/);
  assert.deepEqual(JSON.parse(store.get(key)).history.slice(1),history);
});

test('Ghettodromen repeats and Kopparen changes surface at 4672 metres', () => {
  const { run, html } = game(1200,800);
  run("handle('gravel');handle('route:11');handle('start');trip.m=249.99;trip.v=8;advance(.025);scene(0);updateHud()");
  assert.match(html('status'),/Runde 2/);
  assert.match(html('status'),/Trebane/);
  assert.equal(run('state'),'play');
  run("handle('pause');handle('drop');handle('route:12');handle('start');trip.m=4672;trip.v=8;advance(.025);scene(0);updateHud()");
  assert.equal(run('trip.gravel'),false);
  assert.equal(run('routes[idx].gravelAt'),4672);
  assert.match(html('status'),/Asfalt og grus/);
});

test('Dawn Patrol keeps its own history ID across the Dildonissen line', () => {
  const { run, html } = game();
  run("handle('route:7');handle('start');trip.m=routes[idx].m-.01;trip.sec=4300;trip.j=251*trip.sec;trip.v=8;advance(.03);scene(0);updateHud()");
  assert.match(html('status'),/Runde 2/);
  assert.equal(run('routes[idx].id'),'dawn-patrol');
  assert.ok(run('station()>0 && station()<1 && routes[idx].z[0]===routes[idx].z.at(-1)'));
  run("handle('pause');handle('finish')");
  assert.equal(run('player.history[0].i'),21);
});

test('Maridalen restarts the profile at the museum and keeps total activity distance', () => {
  const { run, html } = game();
  run("handle('route:3');handle('start');trip.m=17701.99;trip.sec=2427;trip.j=251*trip.sec;trip.h=261;trip.v=9;advance(.03);scene(0);updateHud()");
  assert.match(html('status'),/Runde 2/);
  assert.doesNotMatch(html('status'),/Trebane/);
  assert.equal(run('state'),'play');
  assert.ok(run('station()>0 && station()<1 && trip.h>=261 && trip.h<262'));
  run("handle('pause');handle('finish')");
  assert.equal(run('player.history[0].i'),12);
  assert.equal(run('player.history[0].m'),17702);
});

test('Distance, ascent and completion reorder the menu and navigation without changing the selected route', () => {
  const { run, html } = game(320, 720);
  run("handle('route:5')");
  const original = run('routeOrder().join()');
  function checkReset(field) {
    run("handle('sort:" + field + "')");
    assert.equal(run('idx'), 5);
    assert.equal(run('routeOrder().join()'), original);
    assert.equal(run('sortBy'), '');
    assert.doesNotMatch(html(), /data-a="sort:[^"]+" aria-pressed="true"/);
  }
  for (const field of ['m', 'h']) {
    for (const direction of [1, -1]) {
      run("handle('sort:" + field + "')");
      assert.equal(run('idx'), 5);
      assert.equal(run('sortDirection'), direction);
      const ids = [...html().matchAll(/<option value="(\d+)"/g)].map(m => Number(m[1]));
      const expected = Array.from(run('routes.map((_,i)=>i).sort((a,b)=>sortDirection*(routes[a][sortBy]-routes[b][sortBy]))'));
      expected.splice(expected.indexOf(13),1);
      assert.deepEqual(ids, expected);
      assert.match(html(), /<option value="5" selected>/);
      run("handle('route:" + ids.at(-1) + "');handle('next')");
      assert.equal(run('idx'), ids[0]);
      run("handle('prev')");
      assert.equal(run('idx'), ids.at(-1));
      run("handle('route:5')");
    }
    checkReset(field);
  }
  run("handle('sort:done');handle('lang')");
  assert.match(html(), /Completed, descending/);
  run("handle('start');handle('sort:h');trip.m=routes[idx].m;trip.sec=4500;handle('pause');handle('finish');handle('ride')");
  assert.equal(run('routeOrder()[0]'), 5);
  assert.match(html(), /selected>\u2713 Oslo 3 kings/);
  run("handle('sort:done')");
  assert.equal(run('routeOrder().at(-1)'), 5);
  checkReset('done');
});

test('Completion is profile-specific and supports old logs, one lap and precise finish lines', async () => {
  const { run, store } = game();
  const user = '12345678-1111-2222-3333-000000000002';
  const key = 'driv.web.v1.' + user;
  const history = [1,5].map(i=>({i,m:60000,h:100,w:210,sec:7000,date:123}));
  store.set(key,JSON.stringify({kg:90,watts:251,history}));
  run("init('" + user + "','nb');handle('sort:done')");
  assert.deepEqual(Array.from(run('player.completed')), [1]);
  for (const [id, delta] of [[0, -.01], [11, 0], [7, 0], [5, 0]]) {
    await run("handle('ride');handle('route:" + id + "');handle('start');trip.sec=400;trip.m=routes[idx].m+(" + delta + ");handle('pause');handle('finish')");
  }
  run("init('','nb')");
  assert.equal(run('player.completed.length'), 0);
  assert.equal(run('sortBy'), '');
  run("init('" + user + "','nb');handle('sort:done')");
  assert.deepEqual(Array.from(run('routeOrder().slice(0,4)')), [1,5,7,11]);
  assert.equal(run('player.completed.includes(0)'), false);
  run("player.history=[];persist();init('','nb');init('" + user + "','en')");
  assert.deepEqual(Array.from(run('player.completed')), [1,14,21,19]);
});

test('Only the Ring 3 sections have separated traffic, keeping the rider on the right both ways', () => {
  const { run } = game(390,844);
  for (const [idx,m,returning,dir] of [[4,7220,false,1],[5,24388,false,1],[5,47760,true,-1],[6,33012,false,-1]]) {
    run("handle('route:" + idx + "');handle('start');trip.m=" + m + ";trip.returning=" + returning + ";trip.sec=900;scene(0)");
    const ring = run('ringPosition(routes[idx],trip)');
    assert.equal(ring.s,7220);
    assert.equal(ring.dir,dir);
    const cars = run('ringFleet(ringPosition(routes[idx],trip),trip)');
    for (const opposite of [true,false]) {
      const car = cars.find(c=>c.opposite===opposite && c.gap>20 && c.gap<140);
      assert.ok(car);
      assert.ok(opposite ? car.lane < -5.14 : car.lane < 0 && car.lane > -4.17);
      const later = run('ringFleet(ringPosition(routes[idx],trip),{m:trip.m+8,sec:trip.sec+1}).find(c=>c.i===' + car.i + '&&c.opposite===' + opposite + ')');
      assert.ok(opposite ? later.gap < car.gap : later.gap > car.gap);
    }
    run("handle('pause');handle('drop')");
  }
  for (const [idx,m] of [[4,5000],[4,11570],[5,22186],[5,31040],[6,26360],[6,35214],[2,7220]]) {
    assert.equal(run('ringPosition(routes['+idx+'],{m:'+m+'})'),null);
  }
});

test('Sporadic gestures and washer spray accompany actual passes and clear as the ride continues', () => {
  const { run } = game();
  run("handle('route:4');handle('start')");
  for (const i of [0,8,1,5]) {
    run('trip.m=7220;trip.sec=(trip.m+4.95-ringGap('+i+',0))/19.2;trip.v=9;advance(.03);scene(0)');
    if (i===0 || i===8) {
      assert.equal(run('ringCar('+i+').type'), i===0?'red':'lime');
      assert.ok(run('ringCar('+i+').rude'));
    }
    if (i!==5) assert.ok(!run('trip.splash'));
  }
  assert.equal(run('trip.splash.i'), 5);
  run('for(let i=0;i<110;i++)advance(.03);scene(0)');
  assert.ok(!run('trip.splash'));
  run('trip.m=6650;scene(0)');
  assert.ok(run('ringFleet(ringPosition(routes[idx],trip),trip).every(car=>!car.opposite)'));
});

test('Oslo Free Ride is marked coming soon and inaccessible through all launch paths',()=>{
  const {run,html}=game();
  assert.equal(run('routes[13].comingSoon'),true);
  assert.equal((html().match(/Oslo Free Ride · Kommer snart/g)||[]).length,2);
  run("handle('route:13');configureLive('event',5)");
  assert.equal(run('idx'),0);
  assert.equal(run('options.event'),0);
  run("handle('prev')");
  assert.equal(run('idx'),16);
  run("handle('next');handle('lang')");
  assert.equal(run('idx'),0);
  assert.equal((html().match(/Oslo Free Ride · Coming soon/g)||[]).length,2);
  run("idx=13;handle('start')");
  assert.equal(run('trip'),null);
  run("idx=13;state='pause';trip={};handle('resume')");
  assert.equal(run('state'),'menu');
  assert.equal(run('trip'),null);
  assert.equal(run('idx'),0);
});

test('Mountain rides have a real roll-in and a separate, pause-safe climb time', async () => {
  for(const [index,key,id] of [[15,24,'trollstigen'],[16,25,'dalsnibba']]){
    const {run,html,store}=game(1366,768),user='12345678-1111-2222-3333-000000000045';
    run("init('"+user+"','nb');handle('gravel');handle('route:"+index+"')");
    const route=run('routes[idx]'),a=route.alpine;
    assert.equal(route.id,id);
    assert.equal(route.key,key);
    assert.equal(route.z.length,a.xy.length);
    assert.ok(a.warmup>6000&&a.warmup<12000);
    assert.ok(a.bends.length>=11&&a.bends.every((s,i)=>s>(a.bends[i-1]??a.warmup)&&s<route.m));
    assert.ok(Object.values(a.sites).every(s=>s>=0&&s<=route.m));
    assert.ok(Math.abs(route.z.at(-1)-a.summit)<1);
    for(let j=1;j<a.xy.length;j++){
      const p=a.xy[j-1],q=a.xy[j],delta=Math.hypot(p[0]-q[0],p[1]-q[1]);
      assert.ok(delta>=1.85&&delta<=2.1,id+' line gap at '+j*2);
      assert.ok(Math.abs(route.z[j]-route.z[j-1])<.39,id+' slope spike at '+j*2);
    }
    assert.match(html(),/Oppvarming/);
    assert.match(html(),/15–20 min/);
    run("player.watts=220;player.kg=90;handle('start');advance(.03);updateHud()");
    assert.equal(run('trip.gravel'),false);
    assert.match(html('status'),/Oppvarming/);
    run('for(let j=0;j<44000&&!Number.isFinite(trip.climbStart);j++)advance(1/30);updateHud()');
    const split=run('trip.climbStart');
    assert.ok(split>=900&&split<=1200,id+' warmup '+split);
    assert.ok(run('trip.sec-trip.climbStart<.034'));
    assert.match(html('status'),/Klatring/);
    run("handle('pause');scene(1000000);handle('resume');advance(.03)");
    assert.equal(run('trip.climbStart'),split);
    run("for(let n=0;n<330000&&state==='play';n++)advance(1/30)");
    assert.equal(run('state'),'done');
    assert.equal(run('trip.m'),route.m);
    assert.ok(Math.abs(run('trip.h')-route.h)<1);
    const elapsed=run('trip.sec');
    assert.match(html(),/Klatretid/);
    await run("handle('finish')");
    run("handle('lang')");
    const saved=JSON.parse(store.get('driv.web.v1.'+user)).history[0];
    assert.equal(saved.i,key);
    assert.equal(saved.climbSec,Math.floor(elapsed-split));
    assert.ok(saved.climbSec>2700);
    assert.ok(saved.sec>saved.climbSec+895);
    assert.match(html(),/Climb time/);
  }
});

test('Unreleased Free Ride graph retains every shared node and reversible road', () => {
  const { run, html } = game();
  run('routes[13].comingSoon=false');
  run("configureLive('event',5)");
  assert.match(html(),/Valle Hovin/);
  assert.match(html(),/103,5/);
  assert.equal(run('cityGraph.nodes.length'),28);
  assert.equal(run('cityGraph.edges.length'),32);
  assert.equal(run('routes[idx].network'),103488);
  for (let i=0;i<6;i++) {
    run("configureLive('start',"+i+");handle('start');scene(0)");
    assert.equal(run('trip.nav.from'),i);
    assert.ok(run('trip.nav.leg.loop'));
    assert.match(html('liveTools'),/turn:0/);
    run("handle('pause');handle('drop')");
  }
  run("handle('start')");
  for (let i=0;i<32;i++) {
    for(const side of ['a','b']){
      run('trip.nav=chooseRoad('+i+',cityGraph.edges['+i+'].'+side+');trip.nav.d=trip.nav.leg.m*.77');
      const before=Array.from(run('geoPoint(activeLeg(),station())'));
      const slope=run('slope(activeLeg(),station())');
      run("handle('uturn')");
      assert.ok(Math.abs(run('slope(activeLeg(),station())')+slope)<1e-8);
      assert.deepEqual(Array.from(run('geoPoint(activeLeg(),station())')),before);
      const to=run('trip.nav.to');
      const next=run('trip.nav.next.at(-1).i');
      run("handle('turn:'+(trip.nav.next.length-1));trip.nav.d=activeLeg().m-.02;trip.v=8;advance(.03);updateHud()");
      assert.equal(run('trip.nav.from'),to);
      assert.equal(run('trip.nav.leg.i'),next);
      assert.ok(run('station()>0 && station()<1'));
      assert.equal(run('state'),'play');
    }
  }
  run("trip.nav=chooseRoad(3,2,792);scene(0)");
  assert.equal(run('freeView(trip.nav).street.at'),2332);
  run("trip.nav=chooseRoad(7,12,4348);scene(0)");
  assert.equal(run('ringPosition(routes[idx],trip).s'),7220);
  run("trip.nav=chooseRoad(6,5,4800);scene(0)");
  assert.equal(run('freeView(trip.nav).coast'),1);
  run("trip.m=89000;handle('pause');handle('finish')");
  assert.equal(run('player.history[0].i'),22);
  assert.equal(run('player.history[0].completed'),false);
});

test('Live map follows heading and rider dots, slipstream switches off with the pack', () => {
  const { run, html }=game(390,844);
  run("configureLive('event',1);configureLive('bots',2);handle('start');advance(.03);scene(0);updateHud()");
  assert.ok(run('trip.draft>0 && trip.draft<.3'));
  assert.equal(run('nearby().length'),7);
  assert.match(html('liveTools'),/Simulert felt/);
  assert.match(html('liveTools'),/25 km/);
  run("let markers=[];const savedOval=oval;oval=(fill,x,y,...args)=>{if(fill==='#ffa663')markers.push([x,y]);savedOval(fill,x,y,...args)};liveMap()");
  assert.equal(run('markers.length'),7);
  assert.ok(run('markers.at(-1)[1]<markers[0][1]'));
  run("handle('map');markers=[];liveMap()")
  assert.equal(run('options.map'),2);
  assert.equal(run('markers.length'),7);
  run("handle('map');markers=[];liveMap()");
  assert.equal(run('markers.length'),0);
  run("handle('map');handle('bots');advance(.03);liveMap()");
  assert.equal(run('trip.draft'),0);
  assert.equal(run('markers.length'),0);
  run("handle('drone');handle('record');handle('points');trip.m=18208;updateHud();scene(0)");
  assert.match(html('liveTools'),/Fri fart/);
  run("trip.m=23108;updateHud()");
  assert.match(html('liveTools'),/Samling/);
  run("trip.m=activeLeg().m-.02;trip.v=7;advance(.03)");
  assert.equal(run('state'),'done');
  assert.match(html(),/kaffe/);
});

test('Rider ghost replays saved five-second splits and remains private to the profile', async () => {
  const {run}=game();
  const id='12345678-1111-2222-3333-000000000001';
  await run("init('"+id+"','en');handle('route:11');handle('start');player.watts=400;for(let j=0;j<1200;j++)advance(.03);handle('pause');handle('finish')");
  assert.ok(run('player.history[0].completed && player.history[0].trace.length>=3'));
  run("init('','en');init('"+id+"','en');handle('route:11');handle('start');player.watts=110;for(let i=0;i<60;i++)advance(.03);scene(0)");
  assert.ok(run('trip.ghost>0 && nearby().some(b=>b.ghost)'));
  run("init('','en');handle('route:11');handle('start')");
  assert.equal(run('trip.pb'),undefined);
});

test('Each scheduled ride has a playable course across seasons and weather', () => {
  const {run}=game();
  for(const [i,id]of ['dawn-patrol','maridalen','tryvann','sorkedalen'].entries()){
    run("configureLive('event',"+(i+1)+");configureLive('weather',"+(i%4)+");configureLive('season',"+((i+1)%4)+");handle('start');advance(.032);scene(0);updateHud()");
    assert.equal(run('routes[idx].id'),id);
    assert.equal(run('trip.event'),i+1);
    run("handle('pause');handle('drop')");
  }
});

test('The Oslo scenery follows the common survey on city, summit, coast and return roads',()=>{
  const {run}=game();
  assert.ok(run('Object.values(cityGraph.art).every(group=>group.every(([s,d,k],i)=>Number.isFinite(s)&&Number.isFinite(d)&&k>0&&(!i||group[i-1][0]<=s)))'));
  for(const id of ['tryvann','kongsveien','maridalen','sorkedalen','oslo-spesial','oslo-3-kings','ring3','dawn-patrol']){
    assert.ok(run("cityGraph.art['"+id+"'].some(row=>row[2]===1||row[2]===2)"),id);
    assert.ok(run("cityGraph.art['"+id+"'].some(row=>row[2]>=4&&row[2]<=7)"),id);
  }
  assert.ok(run("Math.hypot(...cityGraph.maps.kongsveien[0].map((q,i)=>q-cityGraph.maps['oslo-spesial'][0][i]))<3"));
  for(const [index,distance,kind]of [[1,40,'quay'],[0,4600,'crest'],[2,5800,'farm'],[3,2700,'lake'],[7,23000,'shore']]){
    run("handle('route:"+index+"');handle('start');trip.m="+distance+";scene(0)");
    assert.equal(run("osloZone(routes[idx],osloView(routes[idx],station()))."+kind),true,kind);
    run("handle('pause');handle('drop')");
  }
});

test('Enebakk Rundt is strictly solo, with race gantries, no cars and an independent finish',()=>{
  const {run,html,press}=game();
  run("configureLive('event',1);handle('route:14')");
  assert.match(html(),/Bilfri/);
  assert.doesNotMatch(html(),/Simulerte ryttere|G · felt|27–29 km\/h/);
  run("player.history.unshift({i:23,date:0,sec:9200,w:220,m:83484,completed:true,lapSec:9200,trace:[0,43,88]});configureLive('bots',2);configureLive('event',1)");
  run("handle('start');let captions=[];c.fillText=label=>captions.push(label);scene(0)");
  assert.equal(run('routes[idx].id'),'enebakk');
  assert.equal(run('trip.pack.length'),0);
  assert.equal(run('trip.gravel'),false);
  assert.equal(run('captions.includes("START")'),true);
  assert.equal(run('routes[idx].m'),83484);
  assert.equal(run('routes[idx].h'),833);
  assert.ok(run('routes[idx].towns.length')>=19);
  assert.equal(run("routes[idx].towns.at(-1)[1]"),'SKULLERUD');
  assert.equal(run('raceGates(routes[idx])[1][0]'),run('routes[idx].m-10000'));
  for(const metresLeft of [10014,8000,1200,14]){
    run('trip.m=routes[idx].m-'+metresLeft+';scene(0);updateHud()');
    assert.equal(run('ringPosition(routes[idx],trip)'),null);
  }
  assert.ok(run('captions.includes("10 KM IGJEN")&&captions.includes("MÅL")'));
  press('KeyG');
  run("liveAction('bots');liveStep(trip,.1,.1);updateHud()");
  assert.doesNotMatch(html('liveTools'),/bots|Felt|Dragsug/);
  assert.equal(run('trip.pack.length'),0);
  assert.equal(run('trip.bots+trip.draft+nearby().length'),0);
  assert.equal(run('trip.pb.lapSec'),9200);
  assert.ok(run('!trip.trace && !trip.pb.trace && !Number.isFinite(trip.ghost)'));
  run('trip.m=routes[idx].m-.01;trip.v=9;trip.sec=8750;advance(.03)');
  assert.equal(run('state'),'done');
  run("handle('finish')");
  assert.equal(run('player.history[0].i'),23);
  assert.equal(run('player.history[0].completed'),true);
  assert.ok(run('!player.history[0].trace && player.history[0].lapSec>0'));
});

test('Enebakk roadside data and projected landmarks match the race survey',()=>{
  const {run}=game();
  const rows=readFileSync(new URL('../DRIV-Beta/Content/DrivData/enebakk-roadside.csv',import.meta.url),'utf8')
    .trim().split(/\r?\n/).map(line=>line.split(','));
  run("handle('route:14');handle('start');let captions=[];c.fillText=label=>captions.push(label)");
  const markers=JSON.parse(run('JSON.stringify(routes[idx].roadside)'));
  assert.equal(markers.length,rows.length);
  const stops=readFileSync(new URL('../DRIV-Beta/Content/DrivData/enebakk-stops.csv',import.meta.url),'utf8').trim().split(/\r?\n/).map(Number);
  assert.equal(markers.filter(m=>m.kind==='bus').length,263);
  assert.equal(stops.length,37);
  assert.deepEqual(markers.filter(m=>m.signOnly).map(m=>m.at),stops.sort((a,b)=>a-b));
  for(const [kind,station,offset,yaw,...name] of rows)
    assert.ok(markers.some(m=>m.kind===kind&&m.at===+station&&m.side===+offset&&m.heading===+yaw&&m.label===name.join(',')));
  for(const [kind,label,distance] of [['bus','Welding Olsens vei',17],['metro','Haugerud',86],['sport','Marikollen idrettspark',68],['municipality','Oslo',21],['place','Fjerdingby',24]]){
    const mark=markers.find(m=>m.label===label&&m.kind===kind);
    assert.ok(mark);
    run('captions.length=0;trip.m='+(mark.at-distance)+';scene(0)');
    assert.ok(run('captions.includes('+JSON.stringify(kind==='place'?label.toUpperCase():label)+')'),label);
  }
});

test('Metro sets run in both directions, stop at platforms and follow ride time',()=>{
  const {run}=game();
  run(`handle('route:14');handle('start');
    const haugerud=routes[idx].roadside.find(m=>m.kind==='metro'&&m.label==='Haugerud');
    const motion=(t,dir)=>metroMotion(haugerud,108-haugerud.at*.01+t-(dir>0?18:0),dir)`);
  for(const dir of [-1,1]){
    const train=t=>run('motion('+t+','+dir+')');
    assert.ok(train(-12).offset*dir<train(-8).offset*dir);
    assert.ok(train(-8).offset*dir<0&&train(8).offset*dir>0);
    assert.equal(Math.abs(train(-4).offset),0);
    assert.equal(train(-4).doors,0);
    assert.equal(train(0).doors,1);
    assert.equal(train(4).doors,0);
    assert.equal(Math.abs(train(4).offset),0);
    assert.ok(Math.abs(train(17.99).offset)>52+28);
    assert.ok(Math.abs(train(18.01).offset)>52+28);
  }
  assert.equal(run("metroMotion({at:0,label:'Tvetenveien'},1,-1).doors"),0);
  assert.equal(run("metroMotion({at:0,label:'Tvetenveien'},1,-1).offset"),-10);
  run(`trip.m=haugerud.at-74;
    let liveries=[];
    const originalPoly=poly;
    poly=(fill,...xy)=>{if(fill==='#eff1e9')liveries.push(xy);originalPoly(fill,...xy)};
    const sets=t=>{liveries=[];trip.sec=t;scene(0);return JSON.stringify(liveries)}`);
  const arrival=run('sets(30)');
  assert.ok(JSON.parse(arrival).length>=3);
  assert.notEqual(run('sets(31)'),arrival);
  assert.equal(run('sets(30)'),arrival);
  assert.ok(run('trip.pack.length===0&&routes[idx].solo'));
});

test('Roadside shop plates share the mapped store and stations replace duplicate facades',()=>{
  const {run}=game();
  run(`handle('route:14');handle('start');
    const shopsAt=s=>projectProps({l:routes[idx],s,data:cityGraph.art.enebakk},0).filter(p=>p.row[2]===31)`);
  for(const [at,label]of [[6472,'KIWI Hellerudveien'],[15840,'REMA 1000 Løkenhagen'],[56838,'KIWI Ytre Enebakk']]){
    const matches=run('shopsAt('+(at-42)+').filter(p=>p.row[3].includes('+JSON.stringify(label.split(' ')[0])+'))');
    assert.equal(matches.length,1,label);
    assert.equal(matches[0].sign.label,label);
    assert.equal(matches[0].sign.d,42);
  }
  assert.equal(run("shopsAt(6950).some(p=>p.row[3]==='SV:Haugerud')"),false);
});

test('Projected residences retain frontage, height and depth on both sides',()=>{
  const {run}=game();
  const homes=run('Object.values(cityGraph.art).flat().filter(p=>p[2]>=4&&p[2]<=7)');
  assert.ok(homes.length>100);
  assert.ok(homes.every(([,x,,w,h,d])=>x&&[w,h,d].every(n=>Number.isFinite(n)&&n>0)));
  assert.ok(homes.some(([,x,,w,,d])=>x>0&&w>d));
  assert.ok(homes.some(([,x,,w,,d])=>x<0&&d>w));
  run(`handle('route:14');handle('start');
    let polygons=[];
    c.moveTo=(x,y)=>polygons.push([x,y]);c.lineTo=c.moveTo;
    const frontage=(side,k)=>{
      polygons=[];
      facade(d=>({x:600,y:300+160/d,z:800/d}),43,side*12,12,6,99,k===6,false,8,k);
      return polygons
    }`);
  for(const side of [-1,1]){
    const signatures=new Set();
    for(const kind of [4,5,6,7]){
      const points=run('frontage('+side+','+kind+')');
      assert.ok(points.length>0&&points.flat().every(Number.isFinite));
      signatures.add(JSON.stringify(points));
    }
    assert.equal(signatures.size,4);
  }
});

test('Enebakk includes distant homes and mapped buildings along km 35–62',()=>{
  const {run}=game();
  const rows=run('cityGraph.art.enebakk.filter(([s,x,k])=>s>=35000&&s<62000&&k>=4&&k<=7)');
  assert.ok(rows.length>=1200);
  assert.ok(rows.some(([,x])=>Math.abs(x)>150));
  run("handle('route:14');handle('start')");
  for(let m=35000;m<62000;m+=3000){
    const section=rows.filter(([s])=>s>=m&&s<m+3000);
    assert.ok(section.length,'No housing between '+m+' and '+(m+3000));
    const nearest=section.sort((a,b)=>Math.abs(a[1])-Math.abs(b[1]))[0];
    run('trip.m='+(nearest[0]-60)+';scene(0)');
  }
});

test('Every municipal border displays a shield and its surveyed municipality name',()=>{
  const {run}=game();
  run(`handle('route:14');handle('start');let names=[],crests=[];
    const shieldRenderer=municipalityShield;
    municipalityShield=(label,...args)=>{crests.push(label);shieldRenderer(label,...args)};
    c.fillText=label=>names.push(label)`);
  const borders=run("routes[idx].roadside.filter(m=>m.kind==='municipality')");
  assert.equal(borders.length,7);
  for(const {at,label} of borders){
    run('names=[];crests=[];trip.m='+(at-19)+';scene(0)');
    assert.ok(run('names').includes(label),label);
    assert.ok(run('crests').includes(label),label);
  }
});

test('Rider contacts follow both directions of Kongsveien and the race half-width profile',()=>{
  const {run}=game();
  for(const dir of [-1,1]){
    const x=run('crossSection(routes[7],0,{at:1900,dir:'+dir+'},0,false).lane');
    assert.equal(x,dir*1.52);
    // Include a companion at either side and the projected wheel yaw.
    assert.ok(Math.abs(x)-.64-.22>.52 && Math.abs(x)+.64+.22<2.52);
  }
  assert.ok(run('routes[14].widths.every((w,i)=>{const q=crossSection(routes[14],i*2,null,0,false);return q.half===w && q.lane+.64+.22<w-.32})'));
  assert.ok(run('routes[14].widths.length===routes[14].z.length'));
});

test('Named Oslo buildings use surveyed labels, independent building types and both directions',()=>{
  const {run}=game();
  const labels=new Set(readFileSync(new URL('../DRIV-Beta/Content/DrivData/oslo-places.csv',import.meta.url),'utf8')
    .trim().split(/\r?\n/).map(r=>r.split(',').slice(8).join(',').replace(/[<>]/g,'').trim()));
  const seen=new Set();
  for(const {id,m} of run('routes.filter(r=>!r.free&&cityGraph.art[r.id])')){
    const buildings=run("cityGraph.art['"+id+"'].filter(p=>p[2]===31)");
    for(const [at,x,,name,w,d,h,alt]of buildings){
      assert.ok(labels.has(name));
      assert.ok(at>=0&&at<=m&&[x,w,d,h,alt].every(Number.isFinite));
      seen.add(name);
    }
    if(!buildings.length)continue;
    run("handle('route:'+routes.findIndex(r=>r.id==='"+id+"'));handle('start');trip.m="+Math.max(0,buildings[0][0]-49)+";scene(0);handle('pause');handle('drop')");
  }
  assert.ok(seen.size>5);
  for(const [label,kind]of [['KIWI','market'],['REMA 1000','market'],['Circle K','fuel'],['Shell','fuel'],
    ['SK:Eksempel skole','school'],['ST:Butikk','store'],['SV:Idrettshall','service']]){
    const place=run('shopType('+JSON.stringify(label)+')');
    assert.equal(place.kind,kind);
    assert.equal(place.name,label.replace(/^[A-Z]{2}:/,''));
  }
  assert.ok(run("Object.values(cityGraph.art).flat().some(p=>p[2]===31&&p[1]<0)"));
  assert.ok(run("Object.values(cityGraph.art).flat().some(p=>p[2]===31&&p[1]>0)"));
});
