// Operator entry point. Checking the files never opens a socket.
import {isIPv4} from 'node:net';
import {readFileSync, writeFileSync} from 'node:fs';
import {resolve, dirname} from 'node:path';
import {pathToFileURL} from 'node:url';
import {X509Certificate} from 'node:crypto';
import {createSecureContext} from 'node:tls';
import {openTogether} from '../together.mjs';
import {courses, validHost} from '../protocol.mjs';

function check(ok, reason) {
  if (!ok) throw new Error(reason);
}

function privateAddress(ip) {
  if (!isIPv4(ip)) return false;
  const [a,b] = ip.split('.').map(Number);
  return a === 10 || (a === 172 && b >= 16 && b <= 31) || (a === 192 && b === 168) ||
         (a === 100 && b >= 64 && b <= 127);
}

export function validate(cfg) {
  check(cfg && typeof cfg === 'object' && Object.keys(cfg).sort().join() === 'allow,bind,cert,host,key,port',
        'Expected allow, bind, cert, host, key and port');
  const {bind, allow, host, port, cert, key} = cfg;
  check(privateAddress(bind), 'Use a private IPv4 address for this server');
  check(Array.isArray(allow) && allow.length >= 2 && allow.length <= 20 && allow.every(privateAddress) &&
        new Set([bind,...allow]).size === allow.length+1, 'Specify 2-20 distinct private client addresses');
  check(typeof host === 'string' && validHost(host) && !isIPv4(host) && !host.endsWith('.localhost') &&
        !host.endsWith('.invalid') && host !== 'localhost', 'Use the private DNS name on the certificate');
  check(Number.isInteger(port) && (port === 443 || (port >= 1024 && port <= 65535)),
        'Use TCP port 443 or 1024-65535');
  check([key,cert].every(x=>typeof x === 'string' && x.trim()) && key !== cert,
        'Use separate key and certificate files');
}

export function loadConfig(filename) {
  const cfg = JSON.parse(readFileSync(filename,'utf8'));
  validate(cfg);
  const base = dirname(resolve(filename));
  const cert = readFileSync(resolve(base,cfg.cert));
  const key = readFileSync(resolve(base,cfg.key));
  const leaf = new X509Certificate(cert);
  check(leaf.checkHost(cfg.host,{subject:'never'}), 'DNS name missing from certificate');
  check(leaf.validFromDate.getTime() <= Date.now() && Date.now() < leaf.validToDate.getTime(),
        'Certificate is not currently valid');
  createSecureContext({cert,key,minVersion:'TLSv1.2'});
  // Keep the validated bytes. A file replacement must not change what gets served.
  return {endpoint:{host:cfg.host, port:cfg.port}, options:{
    host:cfg.bind, port:cfg.port, tlsCredentials:{cert,key}, permitted:new Set(cfg.allow)
  }};
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  const [action, filename, exportFile, ...rest] = process.argv.slice(2);
  if (!['check','start'].includes(action) || !filename || rest.length || (action==='start' && exportFile)) {
    console.error('node private/service.mjs check server.json [endpoint.json] | start server.json');
    process.exitCode = 2;
  } else {
    try {
      const {endpoint,options} = loadConfig(filename);
      if (action === 'check') {
        if (exportFile) writeFileSync(exportFile,JSON.stringify(endpoint)+'\n',{flag:'wx',mode:0o600});
        console.log('Offline check passed. No listener. Routes:',Object.keys(courses).length);
      } else {
        const service = await openTogether(options);
        console.log('Private room service ready on TCP port',service.port);
        let stopping=false;
        for (const signal of ['SIGINT','SIGTERM']) process.once(signal,()=>{
          if (!stopping) { stopping=true; void service.close(); }
        });
      }
    } catch (e) {
      // Never print input JSON, private paths or key material.
      const safe = ['Use ', 'Specify ', 'DNS name ', 'Certificate is ', 'Expected allow'];
      console.error(safe.some(s=>e.message.startsWith(s)) ? e.message :
        'Check server settings, matching PEM certificate and key, file permissions, output name and port.');
      process.exitCode=1;
    }
  }
}
