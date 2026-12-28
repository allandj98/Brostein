import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';
import { Script } from 'node:vm';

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
