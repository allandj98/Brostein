// Isolated room tests. Ephemeral self-signed cert trusted only by these TLS clients.
import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {connect} from 'node:tls';
import {randomBytes} from 'node:crypto';
import {once} from 'node:events';
import {mkdtempSync, readFileSync, rmSync, writeFileSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {createInterface} from 'node:readline';
import {openTogether} from '../together.mjs';
import {courses} from '../protocol.mjs';
import {loadConfig,validate} from './service.mjs';

const cfg = {bind:'10.45.0.5',allow:['10.45.0.6','10.45.0.7'],host:'room.brostein.test',
             port:45670,cert:'chain.pem',key:'key.pem'};
const secret = ()=>randomBytes(24).toString('hex');
const save = (p,x)=>writeFileSync(p, JSON.stringify(x));
const run = (...args)=>spawnSync(process.execPath,[join(import.meta.dirname,'service.mjs'),...args],
                                {encoding:'utf8',timeout:5000,windowsHide:true});
function material(t) {
  const dir=mkdtempSync(join(tmpdir(),'Brostein TLS '));
  t.after(()=>rmSync(dir,{force:true,recursive:true}));
  const script = `
    $ErrorActionPreference='Stop'
    $rsa = [Security.Cryptography.RSA]::Create(2048)
    $req = [Security.Cryptography.X509Certificates.CertificateRequest]::new('CN=Brostein test',$rsa,
      [Security.Cryptography.HashAlgorithmName]::SHA256,[Security.Cryptography.RSASignaturePadding]::Pkcs1)
    $san = [Security.Cryptography.X509Certificates.SubjectAlternativeNameBuilder]::new()
    $san.AddDnsName('room.brostein.test')
    $req.CertificateExtensions.Add($san.Build())
    $now=[DateTimeOffset]::UtcNow
    $crt=$req.CreateSelfSigned($now.AddMinutes(-10),$now.AddMinutes(10))
    [IO.File]::WriteAllText((Join-Path (Get-Location) 'chain.pem'),$crt.ExportCertificatePem())
    [IO.File]::WriteAllText((Join-Path (Get-Location) 'key.pem'),$rsa.ExportPkcs8PrivateKeyPem())
    $crt.Dispose(); $rsa.Dispose()
  `;
  const setup=spawnSync('pwsh',['-NoProfile','-NonInteractive','-Command',script],{cwd:dir,windowsHide:true,timeout:20000});
  assert.equal(setup.status,0,'Need PowerShell 7.4+ for ephemeral test certificate');
  const file=join(dir,'server.json');
  save(file,cfg);
  return {file,dir};
}

test('private server, 2-20 individually listed clients, Windows/Mac ports',()=>{
  const addresses = Array.from({length:21},(_,i)=>'10.46.0.'+(i+1));
  for (const patch of [{bind:'0.0.0.0'},{bind:'127.0.0.1'},{bind:'192.0.2.1'},
      {host:'rooms.example.invalid'},{host:'127.0.0.1'},{host:'https://a.b'},
      {port:80},{port:65536},{allow:[]},{allow:addresses.slice(0,1)},{allow:addresses},{allow:[cfg.bind,cfg.bind]},
      {allow:[...cfg.allow,cfg.bind]},{allow:[...cfg.allow, cfg.allow[0]]},
      {allow:['10.0.0.17','10.0.0.17']},{allow:['10.0.0.6','192.0.2.1']},{extra:'typo'}])
    assert.throws(()=>validate({...cfg,...patch}));
  validate({...cfg,port:443,bind:'100.100.10.6'});
  validate({...cfg,allow:addresses.slice(0,20)});
  validate(cfg);
});

test('offline preflight, no key in client export, no overwrite, mismatched DNS rejected',t=>{
  const {dir,file}=material(t);
  const out=join(dir,'endpoint.json');
  const result=run('check',file,out);
  assert.equal(result.status,0,result.stderr);
  assert.deepEqual(JSON.parse(readFileSync(out,'utf8')),{host:cfg.host,port:cfg.port});
  const checkClient=path=>spawnSync('pwsh',['-NoProfile','-NonInteractive','-File',
    join(import.meta.dirname,'Use-Room.ps1'),'-Endpoint',path],{windowsHide:true,timeout:10000});
  assert.equal(checkClient(out).status,0);
  assert.equal(checkClient(file).status,1);
  assert.equal(run('check',file,out).status,1);
  save(file,{...cfg,host:'other.brostein.test'});
  assert.throws(()=>loadConfig(file),/DNS name/);
  assert.equal(run('check',file).status,1);
  save(file,{...cfg,cert:cfg.key});
  assert.equal(run('check',file).status,1);
});

test('local TLS, deny unlisted address, verify name and trust, ride with five clients', {timeout:30000},async t=>{
  const {file}=material(t);
  const {options}=loadConfig(file);
  const local={...options,host:'127.0.0.1',port:0,countdown:0};
  const ca=local.tlsCredentials.cert;
  const attempt=async (port,extra={})=>{
    const s=connect({host:local.host,port,servername:cfg.host,ca,...extra});
    s.setTimeout(3000,()=>s.destroy(new Error('TLS timeout')));
    s.on('error',()=>s.destroy());
    await once(s,'secureConnect');
    assert.ok(s.authorized);
    const lines=createInterface({input:s});
    return async msg=>{
      const reply=Promise.race([once(lines,'line'),once(lines,'close').then(()=>[null])]);
      s.write(JSON.stringify(msg)+'\n');
      const [line]=await reply;
      assert.ok(line,'server closed before reply');
      return JSON.parse(line);
    };
  };
  const blocked=await openTogether(local);
  try {await assert.rejects(attempt(blocked.port),/reset|disconnected|closed|socket hang up/i);}
  finally {await blocked.close();}
  const service=await openTogether({...local,permitted:new Set([local.host])});
  try {
    const hello=(overrides)=>attempt(service.port,overrides);
    await assert.rejects(hello({servername:'wrong.brostein.test'}),{code:'ERR_TLS_CERT_ALTNAME_INVALID'});
    await assert.rejects(hello({ca:[]}),/self.signed/i);
    const host=secret(), route='tryvann', version=courses[route].version;
    const room=await (await hello({maxVersion:'TLSv1.2'}))({op:'create',route,version,token:host});
    assert.ok(room.code?.length===8);
    const {code}=room;
    const resolved=await (await hello())({op:'resolve',code});
    assert.ok(resolved.version===version && resolved.route===route);
    const win=await hello({maxVersion:'TLSv1.2'}),mac=await hello();
    const join={op:'join',route,version,code};
    assert.equal((await win({...join,name:'W',token:host,country:'NO'})).joined,1);
    assert.equal((await mac({...join,name:'M',token:secret()})).joined,2);
    const a={p:[300,7,1,90,300],ready:true,hold:true,ms:-1,ratio:3.33};
    const b={...a,p:[297,6,1,80,180],ratio:'-'};
    assert.equal((await win(a)).delay,999000);
    assert.equal((await mac(b)).buddy,1);
    const riding=await win(a);
    assert.equal(riding.delay,0);
    assert.equal(riding.buddy,2);
    assert.equal(riding.peers[0][6],180);
    // Three more individual connections join the pair in progress.
    const group=[win,mac];
    for(const name of ['C','D','E']){
      const other=await hello();
      group.push(other);
      assert.equal((await other({...join,name,token:secret()})).joined,group.length);
      await win(a);
      assert.deepEqual((await other({...b,hold:false})).spawn,[297,1]);
    }
    const round=()=>Promise.all(group.map((ask,i)=>ask(i?{...b,p:[300-i,6,1,80,170+10*i]}:a)));
    await round();
    for(const [i,frame] of (await round()).entries()){
      assert.equal(frame.online,5);
      assert.equal(frame.delay,0);
      assert.ok(!frame.spawn);
      assert.deepEqual(frame.peers.map(row=>row[0]).sort(),[1,2,3,4,5].filter(n=>n!==i+1));
    }
    assert.equal((await group[4]({leave:true})).left,true);
    assert.equal((await win(a)).online,4);
    assert.equal((await (await hello())({op:'close',code,token:host})).closed,true);
  } finally {await service.close();}
});
