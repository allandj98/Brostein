// Run on Windows using Node 24. No real Supabase address, account or credentials.
import { spawnSync, spawn } from 'node:child_process';
import { createServer } from 'node:http';
import { randomBytes, randomInt, randomUUID } from 'node:crypto';
import { join } from 'node:path';
import { existsSync, mkdtempSync, unlinkSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { once } from 'node:events';
import assert from 'node:assert/strict';
const dir=mkdtempSync(join(process.env.DRIV_QA_ROOT || tmpdir(),'dc-'));
const exe=join(dir,'VerifyCloud.exe');
const build=spawnSync(join(process.env.windir,'Microsoft.NET','Framework64','v4.0.30319','csc.exe'),[
  '/nologo','/codepage:65001','/define:DRIV_CLOUD_TEST','/warnaserror+','/out:'+exe,
  ...['Drawing','Windows.Forms','Web.Extensions','Net.Http','Security'].map(name=>'/r:System.'+name+'.dll'),
  'VerifyCloud.cs','DrivCloud.cs'
],{cwd:import.meta.dirname,stdio:'inherit'});
assert.equal(build.status,0);
const ids=[randomUUID(),randomUUID()];
const otp=String(randomInt(100000,1000000));
const auth=new Map(), log=new Map(), data=new Map(ids.map(uid=>[uid,new Map()]));
function issue(user){
    const session={user,access_token:randomBytes(32).toString('hex'),refresh_token:randomBytes(32).toString('hex')};
    auth.set(session.access_token,user);log.set(session.refresh_token,user);return session;
}
const server=createServer(async(req,res)=>{
    let body='';for await(const chunk of req) body+=chunk;
    const send=(obj,status=200)=>{res.writeHead(status,{'Content-Type':'application/json'});res.end(JSON.stringify(obj));};
    if(existsSync(join(dir,'offline')))return send({},503);
    const p=JSON.parse(body),api=req.url.split('/').pop();
    const user=auth.get(req.headers.authorization?.split(' ')[1]);
    if(api==='otp')return send({});
    if(api==='verify' && p.token===otp && p.type==='email'){
        const id=ids[p.email==='rider-a@example.invalid'?0:1];return send(issue({id,email:p.email}));
    }
    if(api==='token?grant_type=refresh_token' && log.has(p.refresh_token)){
        const u=log.get(p.refresh_token);log.delete(p.refresh_token);return send(issue(u));
    }
    if(!user||'owner' in p)return send({},403);
    const own=data.get(user.id);
    if(api.startsWith('logout'))return send({});
    if(api==='driv_access')return send(true);
    if(api==='driv4_list')return send([...own.keys()].sort().filter(k=>k>p.p_after).slice(0,250).map(key=>({key,digest:own.get(key).p_digest})));
    if(api==='driv4_get'){
        const item=own.get(p.p_key);
        return item?.p_digest===p.p_digest?send(item.p_data):send(null);
    }
    if(api==='driv4_put'){
        const item=own.get(p.p_key);
        if((item?.p_digest??null)!==p.p_before)return send(false);
        own.set(p.p_key,p);
        if(existsSync(join(dir,'lost-response'))){unlinkSync(join(dir,'lost-response'));return send({},503);}
        return send(true);
    }
    send({},403);
});
server.listen(0,'127.0.0.1');await once(server,'listening');
try{
    const cfg=join(dir,'cloud.json');
    writeFileSync(cfg,JSON.stringify({url:'http://127.0.0.1:'+server.address().port,publishable:'sb_publishable_'+randomUUID()}));
    const proc=spawn(exe,[dir,...ids],{stdio:'inherit',env:{...process.env,DRIV_CLOUD_CONFIG:cfg,DRIV_TEST_OTP:otp}});
    const [exit]=await once(proc,'exit');assert.equal(exit,0);
    assert.equal([...data.get(ids[0]).keys()].filter(x=>x.endsWith('.tour')).length,2);
    assert.equal(data.get(ids[1]).size,1);
    console.log('OK  loopback contract. Production SQL and email delivery not exercised.');
}finally{server.close();}
