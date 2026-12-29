// Pack the same indexed DRV2 rider used by DrivRiders.h. A shared first
// frame stores rims and frame only once. Reorder by triangle traversal so
// differences between neighbouring vertices compress well (no mesh reduction).
import { readFileSync, writeFileSync } from 'node:fs';
import { gzipSync } from 'node:zlib';
import assert from 'node:assert/strict';

const source = readFileSync(new URL('../../DRIV-Beta/Content/DrivData/rider.drv', import.meta.url));
const [cycles, vertices, corners, rear, front, shirt, split] =
  Array.from({length: 7}, (_, i) => source.readUInt32LE(4 + i * 4));
assert.equal(source.toString('ascii', 0, 4), 'DRV2');
assert.deepEqual([cycles, vertices, corners, rear, front, shirt, split],
  [32, 23563, 122874, 3170, 6340, 22804, 118650], 'Review DRV2 layout for this model');
const uv = 32 + vertices * 3, indices = uv + 8 * (vertices - shirt);
const samples = indices + 4 * corners;
assert.equal(source.length, samples + 18 * cycles * vertices);

const output = new URL('./rider.pack.js', import.meta.url);
const frames = 16, count = 2 * frames;
const offset = (v, t) => samples + 9 * (v + vertices * t * cycles / frames);
function stationary(v) {
  const a = offset(v, 0);
  for (let t = 1; t < count; t++) {
    const b = offset(v, t);
    for (let j = 0; j < 9; j++) if (source[a + j] !== source[b + j]) return false;
  }
  return true;
}
const order = Array.from({length: 5}, () => []);
const touched = new Set();
const index = i => source.readUInt32LE(indices + i * 4);
for (let i = 0; i < corners; i++) {
  const v = index(i);
  if (touched.has(v)) continue;
  touched.add(v);
  const part = v < rear ? 0 : v < front ? 1 : v >= shirt ? 4 : stationary(v) ? 2 : 3;
  order[part].push(v);
}
assert.equal(touched.size, vertices);
const moving = front + order[2].length;
const ids = order.flat(), remap = new Uint16Array(vertices);
ids.forEach((v, i) => remap[v] = i);
const data = Buffer.alloc(32 + 3 * vertices + 4 * (vertices - shirt) + 2 * corners +
    9 * (vertices + (count - 1) * (vertices - moving)));
[frames, vertices, corners, rear, front, shirt, split, moving].forEach((n, i) => data.writeUInt32LE(n, 4*i));
let out = 32;
for (const v of ids) {
  source.copy(data, out, 32 + 3*v, 35 + 3*v);
  out += 3;
}
for (const v of order[4]) {
  for (let j = 0; j < 2; j++) {
    const coord = source.readFloatLE(uv + 8 * (v - shirt) + 4*j);
    data.writeUInt16LE(Math.round(coord * 65535), out);
    out += 2;
  }
}
let last = 0;
for (let i = 0; i < corners; i++) {
  const k = remap[index(i)];
  data.writeUInt16LE((k - last) & 65535, out);
  last = k; out += 2;
}
// Lossless modular deltas. Split 16-bit differences into two byte planes.
for (let t = 0; t < count; t++) {
  const first = t ? moving : 0;
  for (let d = 0; d < 6; d++) {
    const pos = d < 3, byte = pos ? 2*d : d+3;
    let prev = 0;
    for (let i = first; i < vertices; i++) {
      const v = ids[i];
      const read = f => pos ? source.readInt16LE(offset(v, f) + byte) : source.readInt8(offset(v, f) + byte);
      const a = read(t) - (t ? read(t-1) : 0);
      const delta = a - prev;
      data[out] = delta;
      if (pos) data[out + vertices-first] = delta >> 8;
      out++; prev = a;
    }
    if (pos) out += vertices-first;
  }
}
assert.equal(data.length, out);
const encoded = gzipSync(data, {level:9}).toString('base64');
const js = '// Generated from DRIV rider.drv by build-rider.mjs.\nconst DRIV_RIDER_PACK="' + encoded + '";\n';
if (process.argv.includes('--check')) assert.ok(readFileSync(output, 'utf8').trim() === js.trim(), 'Rebuild rider.pack.js');
else writeFileSync(output, js);
console.log('Web rider:', vertices, 'vertices,', corners/3, 'triangles,', frames, 'poses per cycle,', js.length, 'bytes');
