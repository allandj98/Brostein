import fs from 'node:fs';
import { createHash } from 'node:crypto';
import { open, readFile, realpath } from 'node:fs/promises';
import { join, relative, resolve, isAbsolute, sep, dirname, basename } from 'node:path';
import { pipeline } from 'node:stream/promises';
import { Problem } from './rides.mjs';

export const setup = '/download/DRIV-Setup.exe';
let verifiedSetup;
// Never serve arbitrary user-supplied file names, hidden files, public keys
// outside of the manifests, signing keys, SQLite databases or editor projects.
const manifest = /^\/packs\/(tryvann|kongsveien|solara|catalog|r-[a-z0-9][a-z0-9-]{0,23})\.json$/;
const chunk = /^\/packs\/chunks\/[a-f0-9]{64}\.bin$/;
const missing = () => new Problem(404, 'Finner ingen publisert fil.');

function within(root, file) {
  const path = relative(root, file);
  return path !== '..' && !path.startsWith('..' + sep) && !isAbsolute(path);
}
export function publicRoot(folder, database) {
  if (!folder) return null;
  const root = fs.realpathSync(folder);
  if (!fs.statSync(root).isDirectory()) throw new Error('DRIV_PUBLIC må være en mappe.');
  if (database !== ':memory:') {
    const actual = fs.existsSync(database) ? fs.realpathSync(database)
      : join(fs.realpathSync(dirname(resolve(database))), basename(database));
    if (within(root, actual) || within(root, resolve(database))) throw new Error('DRIV_DB må ligge utenfor DRIV_PUBLIC.');
  }
  return root;
}

function bounds(value, size) {
  const range = /^bytes=(\d*)-(\d*)$/i.exec(value);
  if (!range || (!range[1] && !range[2])) return null;
  const start = range[1] ? Number(range[1]) : Math.max(0, size - Number(range[2]));
  const end = (range[1] && range[2]) ? Math.min(size - 1, Number(range[2])) : size - 1;
  return start <= end && start < size ? {start, end} : null;
}

export async function download(req, res, root, path, json, restricted=false) {
  const release = restricted ? setup : '/download/DRIV-Windows.zip';
  const info = path === '/v1/release';
  if (info) path = release;
  if (!root || !(path === release || manifest.test(path) || chunk.test(path))) throw missing();
  let handle;
  try {
    const file = join(root, path);
    const canonical = await fs.promises.realpath(file);
    if (!within(root, canonical) || relative(file, canonical)) throw missing();
    handle = await open(canonical, 'r');
    const stat = await handle.stat();
    const bytes = stat.size;
    if (!stat.isFile() || !bytes) throw missing();
    if (path === setup) {
      const metadata = join(root, 'download', 'version.json');
      if (relative(metadata, await realpath(metadata))) throw missing();
      let version;
      try { version=JSON.parse(await readFile(metadata,'utf8')); } catch { throw missing(); }
      if (version?.bytes !== bytes || typeof version.version !== 'string' ||
          !/^\d{1,5}(?:\.\d{1,5}){3}$/.test(version.version) || !/^[a-f0-9]{64}$/.test(version.sha256)) throw missing();
      const fingerprint=JSON.stringify([canonical,stat.ino,stat.ctimeMs,stat.mtimeMs,bytes,version.sha256]);
      if (fingerprint!==verifiedSetup) {
        const hash=createHash('sha256');
        for await (const data of handle.createReadStream({start:0,autoClose:false})) hash.update(data);
        if (hash.digest('hex')!==version.sha256) throw missing();
        verifiedSetup=fingerprint;
      }
      if (info) return json(200,{url:release,bytes,private:true,version:version.version});
    }
    if (info) return json(200, {url:release, bytes});
    res.setHeader('Accept-Ranges', 'bytes');
    const partial = req.headers.range && !req.headers['if-range'];
    const range = partial ? bounds(req.headers.range, bytes) : {start:0,end:bytes-1};
    if (!range) {
      res.setHeader('Content-Range', 'bytes */' + bytes);
      throw new Problem(416, 'Ugyldig del av filen.');
    }
    const {start, end} = range;
    if (partial) res.setHeader('Content-Range', 'bytes ' + start + '-' + end + '/' + bytes);
    if (path === release) res.setHeader('Content-Disposition', 'attachment; filename="' + basename(release) + '"');
    if (chunk.test(path) && !restricted) res.setHeader('Cache-Control', 'public, max-age=31536000, immutable');
    res.writeHead(partial ? 206 : 200, {
      'Content-Type': manifest.test(path) ? 'application/json' : path === release && !restricted ? 'application/zip' : 'application/octet-stream',
      'Content-Length': end - start + 1,
    });
    if (req.method === 'HEAD') return res.end();
    await pipeline(handle.createReadStream({start, end, autoClose:false}), res);
  } catch (e) {
    if (['ENOENT','ENOTDIR','ELOOP','EACCES','EPERM'].includes(e.code)) throw missing();
    throw e;
  } finally {
    if (handle) await handle.close();
  }
}
