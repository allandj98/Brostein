// Keep the Windows builds self-contained. Only a reviewed source change can
// change where a login code goes. Never load this file from the player's PC.
import { readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = fileURLToPath(new URL('../', import.meta.url));
const windows = 'DRIV-UE-Kilde/';
const service = windows + 'Service/Standalone.cs';
const cloud = windows + 'Cloud/DrivCloud.cs';

function origin(value) {
  if (typeof value !== 'string' || !/^https:\/\/[a-z0-9.-]{3,253}$/.test(value))
    throw Error('Expected a lowercase HTTPS origin without a path, port or credentials');
  const url = new URL(value);
  const labels = url.hostname.split('.');
  if (url.origin !== value || labels.length < 2 || !/^[a-z]{2,63}$/.test(labels.at(-1)) ||
      !labels.every(s => /^[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?$/.test(s)))
    throw Error('Expected a DNS hostname');
  return value;
}

export function plan(dir, settings) {
  if (Object.keys(settings).some(k => !['website', 'claimOrigin', 'paths', 'downloads'].includes(k) &&
      !/^brostein_[a-z][a-z0-9]*(?:_[a-z0-9]+)*$/.test(k)))
    throw Error('Unknown key in settings/site.json');
  const site = origin(settings.website);
  const paths = settings.paths;
  const keys = ['account', 'play', 'controls', 'claim'];
  if (!paths || Object.keys(paths).length !== keys.length ||
      !keys.every(k => typeof paths[k] === 'string' && /^(\/[a-z0-9_-]+)+$/.test(paths[k])))
    throw Error('Expected account, play, controls and claim paths starting with a single slash');
  const claim = origin(settings.claimOrigin === undefined ? site : settings.claimOrigin) + paths.claim;
  const downloads = settings.downloads;
  const files = {
    mac: ['DRIV-Launcher-Mac.zip', 'DRIV-Xcode.zip', 'SHA256SUMS.txt'],
    windows: ['DRIV-Launcher-Windows.exe', 'SHA256SUMS.txt'],
  };
  for (const [platform, names] of Object.entries(files)) {
    const release = downloads?.[platform];
    if (!release || !/^[a-z0-9][a-z0-9._-]*$/.test(release.tag) || typeof release.tag !== 'string')
      throw Error('Invalid release tag for ' + platform);
    for (const name of names) {
      const item = release.files?.[name];
      if (!Number.isSafeInteger(item?.bytes) || item.bytes < 1 || !/^[0-9a-f]{64}$/.test(item.sha256))
        throw Error('Invalid size or SHA-256 for ' + name);
    }
  }
  const repo = 'https://github.com/allandj98/Brostein/releases/';
  const download = (platform, name) => repo + 'download/' + downloads[platform].tag + '/' + name;
  const changes = [];
  function render(path, entries) {
    const before = readFileSync(join(dir, path), 'utf8');
    let after = before;
    for (const [pattern, value] of entries) {
      const matches = [...after.matchAll(pattern)];
      if (matches.length !== 1) throw Error(path + ': expected exactly one ' + pattern);
      after = after.replace(pattern, (_, prefix) => prefix + value);
    }
    if (after !== before) changes.push({path, after});
  }
  render('README.md', [
    [/(\[Åpne nettstedet\]\()[^)]+/gu, site + '/'],
    [/(\[spille i nettleseren\]\()[^)]+/gu, site + paths.play],
    [/(\[Beta \d+\]\(https:\/\/github\.com\/allandj98\/Brostein\/releases\/tag\/)[^)]+/gu, downloads.mac.tag],
  ]);
  render('Downloads/Streaming.md', [
    [/(\[DRIV-Xcode\.zip\]\()[^)]+/g, download('mac', 'DRIV-Xcode.zip')],
    [/(\[DRIV-Launcher-Mac\.zip\]\()[^)]+/g, download('mac', 'DRIV-Launcher-Mac.zip')],
    [/(\[DRIV-Launcher-Windows\.exe\]\()[^)]+/g, download('windows', 'DRIV-Launcher-Windows.exe')],
    [/(\[Kontrollsummer for Mac\]\()[^)]+/g, download('mac', 'SHA256SUMS.txt')],
    [/(\[Kontrollsummer for Windows\]\()[^)]+/g, download('windows', 'SHA256SUMS.txt')],
  ]);
  render(windows + 'Hub/HubInput.inl', [[/(FPlatformProcess::LaunchURL\(TEXT\(")[^"]+(?=")/g, site + paths.account]]);
  render(service, [[/(const string ClaimUrl=")[^"]+/g, claim]]);
  render(windows + 'Service/FakeClaimHandler.cs', [[/(request.RequestUri.AbsoluteUri!=")[^"]+/g, claim]]);

  // This historical string is local storage metadata, never a network target.
  const scope = 'DRIV/Windows/v1/https://driv-allan.lovable.app/api/driv/claim';
  for (const path of [service, cloud]) {
    if (!readFileSync(join(dir, path), 'utf8').includes('ProfileScope="' + scope + '"'))
      throw Error(path + ': keep the original Windows profile scope');
  }
  return changes;
}

if (import.meta.main) {
  const args = process.argv.slice(2);
  if (args.length > 1 || (args.length && args[0] !== '--write'))
    throw Error('Usage: node scripts/site-urls.mjs [--write]');
  const settings = JSON.parse(readFileSync(join(root, 'settings/site.json'), 'utf8'));
  const changes = plan(root, settings);
  for (const {path, after} of changes) {
    if (args.length) writeFileSync(join(root, path), after);
    console.log(args.length ? 'Updated' : 'Out of date', path);
  }
  if (changes.length && !args.length) throw Error('Run node scripts/site-urls.mjs --write');
  console.log('Site URLs checked');
}
