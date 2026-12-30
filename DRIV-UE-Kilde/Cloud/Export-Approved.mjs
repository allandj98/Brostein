// Private staging export only. The operator still controls external delivery.
// Reads the admin's committed selection and revalidates a fresh staging copy.
import { inspect,keyFromXml } from './Portal.mjs';
import { DatabaseSync } from 'node:sqlite';
import { readFileSync,copyFileSync,existsSync,mkdirSync,renameSync,mkdtempSync } from 'node:fs';
import { join,resolve,dirname } from 'node:path';
import { pathToFileURL } from 'node:url';
import assert from 'node:assert/strict';

export async function exportApproved(root,stage,pub,channel,type,target){
    assert.ok(['beta','stable'].includes(channel)&&['catalog','game'].includes(type));
    const out=resolve(target),name=channel+'-'+type;
    assert.ok(!existsSync(out),'Velg ny mappe.');
    const key=keyFromXml(readFileSync(pub,'utf8'));
    const db=new DatabaseSync(join(root,'private.sqlite'),{readOnly:true});
    try{
        const selection=db.prepare('SELECT current,data FROM live JOIN versions ON current=id WHERE name=?');
        const selected=selection.get(name);
        assert.ok(selected,'Ingen godkjent utgave.');
        const {tag,sha256}=JSON.parse(selected.data);
        const item=await inspect(stage,tag,channel,key);
        assert.equal(item.sha256,sha256);
        assert.equal(item.type,type);
        const tmp=mkdtempSync(join(dirname(out),'.driv-stage-'));
        const dir=join(tmp,tag);
        const catalog=type==='catalog';
        mkdirSync(dir);if(!catalog)mkdirSync(join(dir,'objects'));
        const manifest=(catalog?'catalog':channel)+'.json';
        const files=new Set([manifest,manifest+'.sig',...item.files.map(f=>catalog?f.sha256:'objects/'+f.sha256)]);
        for(const file of files)copyFileSync(join(stage,tag,file),join(dir,file));
        assert.equal((await inspect(tmp,tag,channel,key)).sha256,sha256);
        assert.equal(selection.get(name)?.current,selected.current,'Godkjenningen er endret.');
        renameSync(dir,out);
        return {channel,type,tag,sha256};
    }finally{db.close();}
}
if(import.meta.url===pathToFileURL(process.argv[1]).href){
    const result=await exportApproved(...process.argv.slice(2));console.log(result);
}
