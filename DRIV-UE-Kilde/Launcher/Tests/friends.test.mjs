// Disposable localhost account service. Never read production cloud.json.
import assert from 'node:assert/strict';
import {randomUUID,randomInt} from 'node:crypto';
import {mkdtempSync,writeFileSync,readdirSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {resolve,join} from 'node:path';
import {createServer} from 'node:http';
import {spawn,spawnSync} from 'node:child_process';
import {once} from 'node:events';
const cwd=resolve(import.meta.dirname,'..');
const work=mkdtempSync(join(tmpdir(),'b5'));
const exe=join(work,'FriendsTests.exe');
const source=readdirSync(cwd).filter(f=>f.endsWith('.cs'));
const csc=join(process.env.windir,'Microsoft.NET','Framework64','v4.0.30319','csc.exe');
const build=spawnSync(csc,['/nologo','/codepage:65001','/define:DRIV_CLOUD_TEST','/main:FriendsTests','/out:'+exe,
    ...['Drawing','Windows.Forms','Web.Extensions','Net.Http','Security'].map(k=>'/r:System.'+k+'.dll'),
    ...source,join(cwd,'../Cloud/DrivCloud.cs'),join(cwd,'../Update/Trust.cs'),join(cwd,'Tests/FriendsTests.cs')],{cwd,stdio:'inherit',windowsHide:true});
assert.equal(build.status,0);
const cfg=join(work,'synthetic.json'),profile=join(work,'u');
const ids=[randomUUID(),randomUUID()], token=randomUUID(),renew=randomUUID(),pin=String(randomInt(100000,1000000));
const invitation=Array.from({length:8},()=>String.fromCharCode(65+randomInt(0,8))).join('');
const counters={reports:0,join:0,share:0,clear:0};
let user;
const api=createServer(async(req,res)=>{
    let json='';for await(const data of req)json+=data;
    const body=JSON.parse(json);
    const send=obj=>{res.setHeader('Content-Type','application/json');res.end(JSON.stringify(obj));};
    const session=()=>send({user,access_token:token,refresh_token:renew});
    if(req.url==='/auth/v1/verify'){
        assert.equal(body.token,pin);
        user={id:ids[Number(body.email.startsWith('second'))],email:body.email};return session();
    }
    if(req.url==='/auth/v1/token?grant_type=refresh_token'){assert.equal(body.refresh_token,renew);return session();}
    assert.equal(req.headers.authorization,'Bearer '+token);
    if(req.url==='/rest/v1/rpc/driv_access')return send(true);
    assert.equal(user.id,ids[0]);
    if(req.url==='/rest/v1/rpc/driv4_issue'){
        assert.deepEqual(body,{p_version:'0.5.1.0',p_platform:'windows',p_route:'tryvann',p_trainer:'core2'});
        counters.reports++;return send(true);
    }
    assert.equal(req.url,'/rest/v1/rpc/driv4_social');
    const tag='000000000A';
    if(body.p_action==='join'){assert.equal(body.p_value,tag);counters.join++;return send({code:invitation});}
    if(body.p_action==='presence'){
        if(body.p_value===''){counters.clear++;writeFileSync(join(profile,'clear'),'');}
        else{assert.ok(body.p_value==='tryvann|'+invitation);counters.share++;writeFileSync(join(profile,'shared'),'');}
        return send({});
    }
    assert.equal(body.p_action,'list');
    return send({tag:'000000000B',status:true,routeVisible:true,allowJoin:true,friends:[{name:'Test',tag,join:true}]});
});
api.listen(0,'127.0.0.1');
await once(api,'listening');
try{
    writeFileSync(cfg,JSON.stringify({url:'http://127.0.0.1:'+api.address().port,publishable:'sb_publishable_test',social51:true}));
    const child=spawn(exe,[profile,ids[0]],{stdio:'inherit',windowsHide:true,timeout:45000,
        env:{...process.env,DRIV_CLOUD_CONFIG:cfg,DRIV_TEST_OTP:pin}});
    assert.equal((await once(child,'exit'))[0],0);
    assert.deepEqual(counters,{reports:1,join:1,share:1,clear:1});
}finally{api.close();}
