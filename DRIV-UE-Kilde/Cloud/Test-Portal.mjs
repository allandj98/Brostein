// Isolated HTTP/SQLite integration tests. All accounts, signatures and packages
// except the optional read-only copy of the route feed are throwaway fixtures.
import { startPortal } from './Portal.mjs';
import { createHash,generateKeyPairSync,sign,randomBytes,randomInt } from 'node:crypto';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { copyFileSync,readFileSync,mkdirSync,mkdtempSync,writeFileSync } from 'node:fs';
import assert from 'node:assert/strict';

const base=mkdtempSync(join(process.env.DRIV_QA_ROOT||tmpdir(),'portal-'));
const stage=join(base,'stage');
mkdirSync(stage);
const keypath=join(base,'sign.pub');
const digest=v=>createHash('sha256').update(v).digest('hex');
const {publicKey,privateKey}=generateKeyPairSync('rsa',{modulusLength:2048});
const {n,e}=publicKey.export({format:'jwk'});
const b64=k=>Buffer.from(k,'base64url').toString('base64');
writeFileSync(keypath,'<RSAKeyValue><Modulus>'+b64(n)+'</Modulus><Exponent>'+b64(e)+'</Exponent></RSAKeyValue>');
const otp=String(randomInt(100000,1000000));
const secret=randomBytes(22).toString('hex');
const auth={
    async login(email,token){
        if(token!==otp)throw Error();
        return {actor:digest(email),role:email.split('@')[0],token:secret};
    },
    async check(s){
        if(s.token!==secret)throw Error();
        return {role:s.role,active:2,reports:0};
    }
};
function fixture(tag,seq,bad){
    const dir=join(stage,tag);mkdirSync(dir);
    const pkg=Buffer.from('training route '+seq);
    const sha256=digest(pkg);
    const m={schema:1,platform:'windows-x64',sequence:seq,version:'0.4.0.0',minGame:'0.4.0.0',maxGame:'0.4.99.99',
      routes:[{id:'tryvann',title:'Tryvann',km:6.012,ascent:445,region:'Oslo',step:0,depends:['tryvann']}],
      packages:[{path:'Norge/DrivData/tryvann.csv',size:pkg.length,sha256,id:'tryvann',version:sha256.slice(0,16)}]};
    if(bad==='path')m.packages[0].path='../unsafe.exe';
    const data=Buffer.from(JSON.stringify(m));
    writeFileSync(join(dir,sha256),bad==='checksum'?Buffer.alloc(pkg.length):pkg);
    writeFileSync(join(dir,'catalog.json'),data);
    writeFileSync(join(dir,'catalog.json.sig'),sign('sha256',bad==='signature'?pkg:data,privateKey).toString('base64'));
}
for(const [idx,tag] of ['Oslo-01','Oslo-02','path','checksum','signature'].entries())fixture(tag,idx+1,tag);

function http(server){
    const origin='http://127.0.0.1:'+server.address().port;
    return async (path,body={},cookie='',status=200,headers={})=>{
        const res=await fetch(origin+'/'+path,{method:'POST',headers:{
            Origin:origin,'Content-Type':'application/json','X-DRIV':'portal',Cookie:cookie,...headers},body:JSON.stringify(body)});
        const data=await res.json();
        assert.equal(res.status,status,path+' '+(data.error||''));
        return {data,cookie:res.headers.get('set-cookie')?.split(';')[0]};
    };
}
const server=await startPortal({root:join(base,'admin'),stage,publicKey:keypath,auth});
try{
    const post=http(server);
    const credentials=role=>({email:role+'@example.invalid',token:otp});
    await post('state',{},'',401);
    await post('login',credentials('player'),'',403);
    await post('login',credentials('admin'),'',403,{Origin:'https://example.invalid'});
    const {cookie:a}=await post('login',credentials('admin'));
    const {cookie:e}=await post('login',credentials('editor'));
    await post('code',{label:'QA'},e,403);
    const {data:{code}}=await post('code',{label:'Testgruppe 1'},a);
    await post('login',{...credentials('player'),invite:code});
    await post('login',{...credentials('player'),invite:code},'',403);
    await post('revoke',{id:1},a);
    await post('login',credentials('player'),'',403);
    console.log('OK  no anonymous, cross-origin or player access, one-use beta and revocation');
    const item={tag:'Oslo-01',channel:'beta'};
    for(const tag of ['path','checksum','signature'])await post('review',{...item,tag},a,400);
    await post('note',{type:'image',value:'<svg></svg>'},a,400);
    for(const type of ['changes','news','maintenance'])await post('note',{type,value:'Intern test'},e);
    const {data:entry}=await post('review',item,e);
    assert.equal(entry.changed.length,1);
    await post('approve',entry,e,403);
    await post('approve',{...entry,sha256:'changed'},a,409);
    await post('approve',entry,a);
    const {data:next}=await post('review',{...item,tag:'Oslo-02'},e);
    const {data:current}=await post('approve',next,a);
    assert.equal(current.live[0].sequence,2);
    await post('approve',entry,a,400);
    await post('rollback',{...item,type:'catalog',current:current.live[0].current},e,403);
    const {data:restored}=await post('rollback',{...item,type:'catalog',current:current.live[0].current},a);
    assert.equal(restored.live[0].sequence,1);
    assert.ok(restored.events.length>=8);
    const {exportApproved}=await import('./Export-Approved.mjs');
    const out=await exportApproved(join(base,'admin'),stage,keypath,'beta','catalog',join(base,'verified'));
    assert.equal(out.sha256,entry.sha256);
    await assert.rejects(exportApproved(join(base,'admin'),stage,keypath,'stable','catalog',join(base,'denied')));
    await post('logout',{},a);
    await post('approve',entry,a,401);
    console.log('OK  role separation, signature, checksum, path, approval, stale package, rollback and audit');
}finally{server.close();}

if(process.argv[2] && process.argv[3]){
    const feed=process.argv[2],input=join(base,'inbox'),dir=join(input,'Norge-Spania');
    mkdirSync(dir,{recursive:true});
    const catalog=JSON.parse(readFileSync(join(feed,'catalog.json'),'utf8'));
    for(const name of ['catalog.json','catalog.json.sig',...new Set(catalog.packages.map(p=>p.sha256))]){
        assert.match(name,/^(catalog\.json(?:\.sig)?|[0-9a-f]{64})$/);
        copyFileSync(join(feed,name),join(dir,name));
    }
    const portal=await startPortal({root:join(base,'demo'),stage:input,publicKey:process.argv[3],auth});
    try{
        const post=http(portal);
        const {cookie}=await post('login',{email:'admin@example.invalid',token:otp});
        const {data}=await post('review',{tag:'Norge-Spania',channel:'beta'},cookie);
        assert.equal(data.routes.length,catalog.routes.length);
        console.log('OK  signed route feed',data.routes.length,'routes',data.files.length,'packages',data.size,'bytes');
        const image=readFileSync(join(import.meta.dirname,'..','RoutePhotos','tryvann-1.jpg'));
        if(image.length<290000)await post('note',{type:'image',value:'data:image/jpeg;base64,'+image.toString('base64')},cookie);
        if(process.argv[4] && process.argv[5]){
            const {spawn}=await import('node:child_process');
            const {once}=await import('node:events');
            await post('note',{type:'changes',value:'Nye geografiske pakker'},cookie);
            const app=spawn(process.argv[4],[String(portal.address().port),process.argv[5]],{
                env:{...process.env,DRIV_TEST_OTP:otp},windowsHide:true,stdio:'inherit'});
            const [status]=await once(app,'exit');assert.equal(status,0);
            assert.ok(readFileSync(process.argv[5]).length>15000);
            console.log('OK  Windows review portal rendered via authenticated API');
        }
        await post('approve',data,cookie);
    }finally{portal.close();}
}
