// Private loopback review service. No code execution, public hosting, invitations,
// production writes or private signing key. Every operation rechecks the server role.
import { createServer } from 'node:http';
import { createHash, randomBytes, verify, createPublicKey } from 'node:crypto';
import { DatabaseSync } from 'node:sqlite';
import { existsSync, mkdirSync, readFileSync, lstatSync, readdirSync, createReadStream } from 'node:fs';
import { join, resolve } from 'node:path';
import { once } from 'node:events';
import { pathToFileURL } from 'node:url';

const digest = b=>createHash('sha256').update(b).digest('hex');
const id = ()=>randomBytes(32).toString('hex');
const roles = new Set(['editor','admin']);
function need(cond,err='Ugyldig forespørsel',code=400){
    if(!cond)throw Object.assign(new Error(err),{status:code});
}
function text(s,n=160){
    need(typeof s==='string' && s.length>0 && s.length<=n && !/[\u0000-\u0008]/.test(s));
    return s.trim();
}
export function keyFromXml(xml){
    const k=xml.trim().match(/^<RSAKeyValue><Modulus>([\w+/=]+)<\/Modulus><Exponent>([\w+/=]+)<\/Exponent><\/RSAKeyValue>$/);
    need(k,'Bruk kun offentlig nøkkel fra utgiveren.');
    const n=Buffer.from(k[1],'base64'),e=Buffer.from(k[2],'base64');
    const key=createPublicKey({key:{kty:'RSA',n:n.toString('base64url'),e:e.toString('base64url')},format:'jwk'});
    need(key.asymmetricKeyDetails.modulusLength>=2048);return key;
}
async function hashFile(path){
    const sha=createHash('sha256');
    for await(const bytes of createReadStream(path))sha.update(bytes);
    return sha.digest('hex');
}
function regular(path,max=8e6){
    need(existsSync(path),'Mangler en pakke eller signatur.');
    let f=lstatSync(path);
    need(f.isFile() && f.size<=max,'Uventet filtype eller størrelse.');return f;
}
function version(s){
    need(typeof s==='string' && /^\d{1,5}(\.\d{1,5}){3}$/.test(s),'Ugyldig versjon.');
    return s.split('.').map(i=>i.padStart(5,'0')).join('.');
}
function checkPath(p){
    need(typeof p==='string' && p.length<=220 && p.split('/').every(k=>
        /^[A-Za-z0-9_][A-Za-z0-9_. -]*$/.test(k) && !/[ .]$/.test(k) &&
        !/^(con|prn|aux|nul|com\d|lpt\d)(\.|$)/i.test(k)),'Ugyldig filsti.');
}
export async function inspect(root,tag,channel,key){
    need(/^[A-Za-z0-9_-]{1,70}$/.test(tag) && ['stable','beta'].includes(channel));
    const dir=join(root,tag);
    need(existsSync(dir)&&lstatSync(dir).isDirectory(),'Mangler inngående utgave.');
    const isCatalog=existsSync(join(dir,'catalog.json'));
    const src=join(dir,(isCatalog?'catalog':channel)+'.json');
    regular(src);regular(src+'.sig',4096);
    const raw=readFileSync(src), sig=readFileSync(src+'.sig','ascii').trim();
    need(verify('SHA256',raw,key,Buffer.from(sig,'base64')),'Signaturen stemmer ikke.');
    const m=JSON.parse(raw.toString('utf8').replace(/^\uFEFF/,''));
    need(m.schema===1 && m.platform===(isCatalog?'windows-x64':'win-x64'),'Ugyldig plattform.');
    const ver=version(m.version);
    need(version(isCatalog?m.minGame:m.compatibleFrom)<=ver && version(isCatalog?m.maxGame:m.compatibleTo)>=ver,
        'Uforenlig spillversjon.');
    const items=isCatalog?m.packages:m.files;
    need(Array.isArray(items) && items.length>0 && items.length<=10000,'Tom eller for stor pakke.');
    let size=0;const seen=new Set(),assets=new Set(),files=[];
    if(!isCatalog){
        need(m.channel===channel && m.id==='driv.windows' && m.dependencies?.includes('netfx48') && m.bootstrap===1);
        need(lstatSync(join(dir,'objects')).isDirectory());
    }
    for(const f of items){
        checkPath(f.path);
        const lower=f.path.toLowerCase();
        need(!seen.has(lower),'Duplikat i pakkelisten.');seen.add(lower);
        if(isCatalog){
            need(/\.(bin|csv|base|dhd|dmap|drv|pcm|bgra|json|jpg|png)$/i.test(lower),'Ukjent rutefil.');
            need(typeof f.id==='string' && !assets.has(f.id) && !!f.version,'Ugyldig pakke-ID.');assets.add(f.id);
        }
        need(/^[0-9a-f]{64}$/.test(f.sha256)&&Number.isSafeInteger(f.size)&&f.size>=0);
        const blob=join(dir,isCatalog?'':'objects',f.sha256);
        need(regular(blob,8e9).size===f.size && await hashFile(blob)===f.sha256,'Kontrollsum eller størrelse stemmer ikke.');
        size+=f.size;files.push({path:f.path,sha256:f.sha256,size:f.size});
    }
    const routes=[];
    if(isCatalog){
        need(Number.isSafeInteger(m.sequence)&&m.sequence>0 && Array.isArray(m.routes)&&m.routes.length>0);
        const ids=new Set();
        for(const r of m.routes){
            need(/^[a-z0-9-]{1,60}$/.test(r.id)&&!ids.has(r.id)&&r.km>0&&r.ascent>=0);
            need(r.depends?.length>0 && r.depends.every(d=>assets.has(d)),'Mangler en ruteavhengighet.');
            ids.add(r.id);routes.push({id:r.id,title:text(r.title),km:r.km,ascent:r.ascent,
                region:text(r.region),stream:r.step>0,parts:r.depends.length});
        }
    }else{
        need(size===m.size && ['launcher.exe','service/service.exe','catalog.json','catalog.json.sig',
            'worlds/driv-beta/drivoslo/binaries/win64/drivoslo-win64-shipping.exe'].every(name=>seen.has(name)),'Ufullstendig Windows-utgave.');
    }
    return {tag,channel,type:isCatalog?'catalog':'game',version:m.version,sequence:m.sequence||0,size,
        sha256:digest(raw),routes,files,notes:isCatalog?'':String(m.notes||'').slice(0,3000)};
}

function supabase(config){
    const {url,publishable}=JSON.parse(readFileSync(config,'utf8'));
    need(/^https:\/\/[a-z0-9.-]+\/?$/i.test(url) && publishable.startsWith('sb_publishable_'));
    async function post(path,body,token){
        const headers={apikey:publishable,'Content-Type':'application/json'};
        if(token)headers.Authorization='Bearer '+token;
        const res=await fetch(new URL(path,url),{method:'POST',body:JSON.stringify(body),headers,
            redirect:'error',signal:AbortSignal.timeout(9000)});
        need(res.ok,'Kontroller tilgang og engangskode.',403);return res.json();
    }
    return {
        async request(email){await post('/auth/v1/otp',{email,create_user:false});},
        async login(email,token){
            const s=await post('/auth/v1/verify',{email,token,type:'email'});
            need(s.user?.id && s.access_token,'Ikke innlogget.',403);
            need(await post('/rest/v1/rpc/driv_access',{},s.access_token)===true,'Mangler DRIV-tilgang.',403);
            return {actor:digest(s.user.id),token:s.access_token};
        },
        async check(session){return post('/rest/v1/rpc/driv4_console',{},session.token);}
    };
}

export async function startPortal({root,stage,publicKey,auth,port=0}){
    const key=keyFromXml(readFileSync(publicKey,'utf8'));
    mkdirSync(root,{recursive:true});mkdirSync(stage,{recursive:true});
    const db=new DatabaseSync(join(root,'private.sqlite'));
    db.exec('PRAGMA journal_mode=WAL; PRAGMA synchronous=FULL;'+
      'CREATE TABLE IF NOT EXISTS versions (id INTEGER PRIMARY KEY, data TEXT NOT NULL);'+
      'CREATE TABLE IF NOT EXISTS live (name TEXT PRIMARY KEY, current INTEGER NOT NULL, previous INTEGER);'+
      'CREATE TABLE IF NOT EXISTS notes (type TEXT PRIMARY KEY, value TEXT NOT NULL);'+
      'CREATE TABLE IF NOT EXISTS codes (hash TEXT PRIMARY KEY, label TEXT NOT NULL, expires INTEGER NOT NULL, actor TEXT, revoked INTEGER NOT NULL DEFAULT 0);'+
      'CREATE TABLE IF NOT EXISTS events (id INTEGER PRIMARY KEY, at INTEGER NOT NULL, actor TEXT NOT NULL, event TEXT NOT NULL);');
    const all=(sql,...v)=>db.prepare(sql).all(...v), one=(sql,...v)=>db.prepare(sql).get(...v);
    const run=(sql,...v)=>db.prepare(sql).run(...v);
    const sessions=new Map(), cooldown=new Map();
    const head=(name)=>one('SELECT * FROM live WHERE name=?',name);
    function entry(v){return JSON.parse(one('SELECT data FROM versions WHERE id=?',v).data);}
    function commit(s,event,fn){
        db.exec('BEGIN IMMEDIATE');
        try{
            fn();run('INSERT INTO events(at,actor,event) VALUES(?,?,?)',Date.now(),s.actor.slice(0,10),event);
            db.exec('COMMIT');
        }catch(e){db.exec('ROLLBACK');throw e;}
    }
    function describe(s,r){
        const live=all('SELECT * FROM live').map(h=>{
            const {version,tag,size,sha256,sequence}=entry(h.current);
            return {...h,version,tag,size,sha256,sequence};
        });
        return {live,role:r.role,active:r.active,reports:r.reports,
            folders:readdirSync(stage,{withFileTypes:true}).filter(x=>x.isDirectory()&&/^[A-Za-z0-9_-]{1,70}$/.test(x.name)).map(x=>x.name).sort(),
            codes:r.role==='admin'?all('SELECT rowid AS id,label,expires,revoked,actor IS NOT NULL AS used FROM codes ORDER BY rowid DESC LIMIT 80'):[],
            notes:Object.fromEntries(all('SELECT * FROM notes').map(x=>[x.type,x.value])),
            events:all('SELECT at,actor,event FROM events ORDER BY id DESC LIMIT 40')};
    }
    async function api(p,s,b){
        const r=await auth.check(s);
        need(roles.has(r.role),'Krever redaktør eller administrator.',403);
        const admin=()=>need(r.role==='admin','Krever administrator.',403);
        if(p==='state')return describe(s,r);
        if(p==='review'){
            const item=await inspect(stage,b.tag,b.channel,key);
            const h=head(item.channel+'-'+item.type);
            const known=new Map((h?entry(h.current).files:[]).map(f=>[f.path,f.sha256]));
            let changed=item.files.filter(f=>known.get(f.path)!==f.sha256);
            for(const f of item.files)known.delete(f.path);
            return {...item,changed:changed.map(f=>f.path),removed:[...known.keys()]};
        }
        if(p==='approve'||p==='rollback'){
            admin();
            const name=b.channel+'-'+b.type;
            need(['stable','beta'].includes(b.channel)&&['game','catalog'].includes(b.type));
            const h=head(name);
            let tag=b.tag, expected=b.sha256;
            if(p==='rollback'){
                need(h?.previous && h.current===b.current,'Ingen tidligere godkjent versjon.');
                const prev=entry(h.previous);tag=prev.tag;expected=prev.sha256;
            }
            const item=await inspect(stage,tag,b.channel,key);
            need(item.sha256===expected && item.type===b.type,'Pakken er endret. Kontroller på nytt.',409);
            need((head(name)?.current??null)===(h?.current??null),'En annen administrator endret kanalen. Oppdater siden.',409);
            if(p==='approve'&&h){
                const current=entry(h.current);
                need(item.type==='catalog'?item.sequence>current.sequence:version(item.version)>version(current.version),'Utgaven er utdatert.');
            }
            commit(s,(p==='approve'?'Godkjent ':'Tilbakestilt ')+name+' · '+item.tag,()=>{
                let current=h?.previous;
                if(p==='approve')current=run('INSERT INTO versions(data) VALUES(?)',JSON.stringify(item)).lastInsertRowid;
                run('INSERT OR REPLACE INTO live(name,current,previous) VALUES(?,?,?)',name,current,h?.current??null);
            });
        }else if(p==='note'){
            need(['maintenance','news','changes','image'].includes(b.type));
            const value=b.type==='image'?text(b.value,400000):text(b.value,3000);
            if(b.type==='image'){
                need(/^data:image\/jpeg;base64,[A-Za-z0-9+/=]+$/.test(value),'Velg en liten JPEG.');
                const data=Buffer.from(value.split(',')[1],'base64');
                need(data.readUInt16BE(0)===0xffd8&&data.readUInt16BE(data.length-2)===0xffd9,'Ugyldig JPEG.');
            }
            commit(s,'Innhold oppdatert · '+({news:'Nyheter',changes:'Endringslogg',maintenance:'Vedlikehold',image:'Bilde'})[b.type],()=>run('INSERT OR REPLACE INTO notes(type,value) VALUES(?,?)',b.type,value));
        }else if(p==='code'){
            admin();const code=randomBytes(18).toString('base64url');
            commit(s,'Betakode opprettet',()=>run('INSERT INTO codes(hash,label,expires) VALUES(?,?,?)',
                digest(code),text(b.label,60),Date.now()+7*86400000));
            return {code};
        }else if(p==='revoke'){
            admin();
            commit(s,'Betatilgang trukket tilbake',()=>need(run('UPDATE codes SET revoked=1 WHERE rowid=? AND revoked=0',b.id).changes===1));
        }else need(false);
        return describe(s,r);
    }
    const server=createServer(async(req,res)=>{
        res.setHeader('Cache-Control','no-store');
        res.setHeader('Content-Security-Policy',"default-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'; img-src 'self' data:; object-src 'none'");
        res.setHeader('X-Content-Type-Options','nosniff');
        res.setHeader('Referrer-Policy','no-referrer');
        const send=(data,code=200)=>{res.writeHead(code,{'Content-Type':'application/json; charset=utf-8'});res.end(JSON.stringify(data));};
        try{
            const host='127.0.0.1:'+server.address().port;
            need(req.headers.host===host,'Feil vert.',403);
            const assets=new Map([['/',['Portal.html','text/html']],['/ui.js',['Portal.js','text/javascript']],['/ui.css',['Portal.css','text/css']]]);
            if(req.method==='GET'&&assets.has(req.url)){
                const [file,mime]=assets.get(req.url);
                res.writeHead(200,{'Content-Type':mime+'; charset=utf-8'});res.end(readFileSync(join(import.meta.dirname,file)));return;
            }
            need(req.method==='POST' && req.headers.origin==='http://'+host &&
                req.headers['content-type']==='application/json'&&req.headers['x-driv']==='portal','Uautorisert forespørsel.',403);
            let input='',length=0;req.setEncoding('utf8');
            for await(const bytes of req){length+=bytes.length;need(length<450000);input+=bytes;}
            const p=req.url.slice(1), b=JSON.parse(input);
            const now=Date.now();
            for(const [k,v] of sessions)if(v.end<now)sessions.delete(k);
            const cookie=req.headers.cookie?.match(/(?:^|; *)driv4_session=([a-f0-9]{64})(?:;|$)/)?.[1];
            const set=(v,age)=>res.setHeader('Set-Cookie','driv4_session='+v+'; HttpOnly; SameSite=Strict; Path=/; Max-Age='+age);
            if(p==='login'||p==='request'){
                const email=text(b.email,254).toLowerCase();
                need(/^[^@\s]+@[^@\s]+\.[^@\s]+$/.test(email));
                if(p==='request'){
                    need((cooldown.get(email)||0)<now,'Vent før du ber om ny kode.',429);cooldown.set(email,now+60000);
                    await auth.request(email);return send({});
                }
                need(/^[0-9]{6,10}$/.test(b.token));
                const s=await auth.login(email,b.token);
                if(b.invite){
                    commit(s,'Betakode innløst',()=>need(run('UPDATE codes SET actor=? WHERE hash=? AND actor IS NULL AND revoked=0 AND expires>?',
                        s.actor,digest(text(b.invite,60)),now).changes===1,'Ugyldig betakode.',403));
                    return send({beta:true});
                }
                const state=await api('state',s,{});
                const sid=id();sessions.set(sid,{...s,end:now+1800000});set(sid,1800);
                return send(state);
            }
            if(p==='logout'){sessions.delete(cookie);set('',0);return send({});}
            const s=sessions.get(cookie);need(s,'Logg inn for å fortsette.',401);
            return send(await api(p,s,b));
        }catch(e){send({error:e.status?e.message:'Kontroller filer og tilkobling.'},e.status||400);}
    });
    server.listen(port,'127.0.0.1');await once(server,'listening');
    server.on('close',()=>db.close());
    return server;
}

if(import.meta.url===pathToFileURL(process.argv[1]).href){
    let [root,stage,publicKey,config]=process.argv.slice(2);
    need(root&&stage&&publicKey&&config,'Angi privat datamappe, inngående mappe, offentlig nøkkel og cloud.json.');
    root=resolve(root);stage=resolve(stage);
    need(!root.startsWith(stage)&&!stage.startsWith(root),'Hold mellomlager og portaldata adskilt.');
    const server=await startPortal({root,stage,publicKey,auth:supabase(config),port:17746});
    console.log('DRIV  http://127.0.0.1:'+server.address().port);
}
