// Offline checks. Keep generator output separate from the developer's working files.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { cpSync, mkdtempSync, readFileSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';

assert.equal(process.versions.node.split('.')[0], '26', 'Use Node.js 26 from .nvmrc');
const root = resolve(import.meta.dirname, '..');
const run = (...args) => execFileSync(process.execPath, args, { cwd: root, stdio: 'inherit' });
run('scripts/site-urls.mjs');
run('--test', 'scripts/site-urls.test.mjs');
run('Web/build-routes.mjs', '--check');
run('--test', 'DRIV-Beta/Route/Kopparen/route.test.mjs', 'Web/web.test.mjs', 'Online/server/server.test.mjs');
run('DRIV-Beta/Route/Kopparen/generate.mjs', '--check');

// Each Unreal project is independently buildable. Do not let the handling
// or the bike styles drift between worlds.
for (const file of ['DrivBikePhysics.h', 'DrivRoadBike.h', 'DrivKitPalette.inl']) {
  const src = join('Source', 'DrivOslo', file);
  const original = readFileSync(join(root, 'DRIV-Beta', src));
  for (const world of ['DRIV-Kongsveien', 'Solara']) {
    assert.ok(readFileSync(join(root, world, src)).equals(original), world + ' differs on ' + file);
  }
}
run('Solara/Route/Solara/build.cjs', '--test');
run('Solara/Route/Solara/ftp.cjs', '--test');
const scratch = mkdtempSync(join(tmpdir(), 'driv-island-'));
try {
  const routes = 'Solara/Route/Solerna';
  const copy = join(scratch, routes);
  cpSync(join(root, routes), copy, { recursive: true });
  run(join(copy, 'build.cjs'));
  run(join(copy, 'verify.cjs'));
  for (const file of ['roads.bin', 'menu.json']) {
    const path = join('Solara/Content/DrivData/Solerna', file);
    const generated = readFileSync(join(scratch, path));
    assert.ok(generated.equals(readFileSync(join(root, path))), 'Generated data differs from ' + path);
  }
  run(join(copy, 'atlas.js'));
  run(join(copy, 'atlas-test.js'));
} finally {
  rmSync(scratch, { recursive: true, force: true });
}
console.log('DRIV portable checks passed.');
