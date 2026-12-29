// Same scope as the architecture audit, including the module entry point.
import { readdirSync, readFileSync } from 'node:fs';
import { join } from 'node:path';

const worlds = ['DRIV-Beta', 'DRIV-Kongsveien', 'Solara'];
const modules = worlds.map(world => {
  const dir = join(world, 'Source', 'DrivOslo');
  const files = readdirSync(dir, { withFileTypes: true })
    .filter(file => file.isFile() && /\.(cpp|h|inl)$/i.test(file.name))
    .map(file => [file.name, readFileSync(join(dir, file.name))]);
  if (!files.length) throw new Error('Ingen kildefiler i ' + dir);
  console.log(world, files.length);
  return new Map(files);
});

const names = new Set(modules.flatMap(files => [...files.keys()]));
let common = 0, identical = 0;
console.log('\nFil\t' + worlds.join('\t'));
for (const name of [...names].sort()) {
  const contents = modules.map(files => files.get(name));
  // Assign the same letter to byte-identical copies within this row.
  const groups = [];
  const labels = contents.map(bytes => {
    if (!bytes) return '-';
    let index = groups.findIndex(other => other.equals(bytes));
    if (index < 0) index = groups.push(bytes) - 1;
    return 'ABC'[index];
  });
  if (!labels.includes('-')) {
    common++;
    if (groups.length === 1) identical++;
  }
  console.log([name, ...labels].join('\t'));
}
console.log('\nFelles:', common, 'Identiske:', identical, 'Ulike:', common - identical,
  'Mangler i minst én verden:', names.size - common);
