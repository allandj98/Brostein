// Offline checks. Keep generator output separate from the developer's working files.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { cpSync, mkdtempSync, readFileSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';

const root = resolve(import.meta.dirname, '..');
const run = (...args) => execFileSync(process.execPath, args, { cwd: root, stdio: 'inherit' });
run('--test', 'Web/web.test.mjs', 'Online/server/server.test.mjs');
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
