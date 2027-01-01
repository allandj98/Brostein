import assert from 'node:assert/strict';
import { test } from 'node:test';
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, dirname, resolve } from 'node:path';
import { plan } from './site-urls.mjs';

const root = resolve(import.meta.dirname, '..');
const settings = JSON.parse(readFileSync(join(root, 'settings/site.json'), 'utf8'));
const service = 'DRIV-UE-Kilde/Service/Standalone.cs';
const cloud = 'DRIV-UE-Kilde/Cloud/DrivCloud.cs';
const mock = 'DRIV-UE-Kilde/Service/FakeClaimHandler.cs';
const hub = 'DRIV-UE-Kilde/Hub/HubInput.inl';
const guide = 'Downloads/Streaming.md';

test('two site moves and rollback preserve profile storage and the original files', t => {
  const dir = mkdtempSync(join(tmpdir(), 'brostein-site-'));
  t.after(() => rmSync(dir, { recursive: true, force: true }));
  const read = path => readFileSync(join(dir, path), 'utf8');
  const files = [service, cloud, mock, hub, 'README.md', guide];
  for (const path of files) {
    mkdirSync(dirname(join(dir, path)), { recursive: true });
    writeFileSync(join(dir, path), readFileSync(join(root, path)));
  }
  const apply = config => {
    for (const {path, after} of plan(dir, config)) writeFileSync(join(dir, path), after);
    assert.deepEqual(plan(dir, config), []);
  };
  for (const website of ['https://pilot.example.org', 'https://brostein.cc']) {
    const {paths, downloads} = settings;
    apply({website, paths, downloads});
    assert.ok(read(service).includes('ClaimUrl="' + website + paths.claim + '"'));
    assert.ok(read(mock).includes('AbsoluteUri!="' + website + paths.claim + '"'));
    assert.ok(read(hub).includes('TEXT("' + website + paths.account + '")'));
    assert.ok(read('README.md').includes('](' + website + paths.play + ')'));
    assert.ok(read(service).includes('Purpose=Encoding.UTF8.GetBytes(ProfileScope)'));
    assert.equal(read(cloud), readFileSync(join(root, cloud), 'utf8'));
  }
  const next = structuredClone(settings);
  next.claimOrigin = 'https://login.example.org';
  next.paths.claim = '/api/test';
  next.downloads.mac.tag = 'mac-test-4';
  apply(next);
  assert.ok(read(service).includes('"https://login.example.org/api/test"'));
  assert.ok(read(guide).includes('/mac-test-4/Brostein-Mac-f4ab80b-notarized.dmg'));
  assert.ok(read(guide).includes('/' + next.downloads.windows.tag + '/SHA256SUMS.txt'));
  apply(settings);
  for (const path of files) assert.equal(read(path), readFileSync(join(root, path), 'utf8'));
});

test('reject non-HTTPS, user info, injected paths, bad metadata and typos', () => {
  for (const value of ['http://unsafe.test', 'https://user@x.test', 'https://x.test:443',
                       'https://x.test/', 'https://a.test?x', 'https://x.test#x', 'https://127.0.0.1']) {
    for (const key of ['website', 'claimOrigin'])
      assert.throws(() => plan(root, {...settings, [key]: value}));
  }
  for (const claim of ['//x.test', '/../', '/claim?next=x', '/api/"']) {
    assert.throws(() => plan(root, {...settings, paths: {...settings.paths, claim}}));
  }
  assert.throws(() => plan(root, {...settings, claimsOrigin: 'https://example.org'}));
  const changed = structuredClone(settings);
  changed.downloads.windows.files['SHA256SUMS.txt'].sha256 = 'invalid';
  assert.throws(() => plan(root, changed));
});

import { checkLegacyLogin } from './check-legacy-login.mjs';

test('installed Windows clients need direct responses on the original host', async () => {
  const page = () => new Response('konto', { headers: { 'Content-Type': 'text/html' } });
  const probe = (account, claim) => checkLegacyLogin(async (url, options) => {
    assert.equal(options.redirect, 'manual');
    if (url === 'https://driv-allan.lovable.app/konto') return account;
    assert.equal(url, 'https://driv-allan.lovable.app/api/driv/claim');
    assert.equal(options.method, 'POST');
    assert.equal(options.body, '{}');
    return claim;
  });
  await probe(page(), Response.json({error:'invalid_code'}, {status:400}));
  await assert.rejects(probe(Response.redirect('https://example.org'), null), /account page/);
  for (const status of [301, 302, 307, 308, 400, 403, 404, 200])
    await assert.rejects(probe(page(), new Response('html', {status})), /claim response/);
  await assert.rejects(probe(page(), Response.json({error:'other'}, {status:400})), /claim response/);
});

test('prefixed settings leave generated URLs unchanged and typos still fail', () => {
  const extra = { brostein_route_preview_seconds: 30, brostein_enable_3d: true };
  assert.deepEqual(plan(root, { ...settings, ...extra }), plan(root, settings));
  for (const key of ['webiste', 'brostein_', 'brostein-Foo', 'brostein_x_', 'brostein_x__y']) {
    assert.throws(() => plan(root, { ...settings, [key]: 1 }), /Unknown key/);
  }
});
