'use strict';
const $=id=>document.getElementById(id);
let state, preview, timer;
const date=t=>new Date(t).toLocaleString('nb-NO');
const mb=n=>(n/1e6).toFixed(1).replace('.',',')+' MB';
function status(s){
  clearTimeout(timer);$('status').textContent=s;$('status').hidden=!s;
  timer=setTimeout(()=>{$('status').hidden=true;},6000);
}
function run(button,fn){
  button.onclick=async()=>{
    button.disabled=true;
    try{await fn();}catch(e){status(e.message);}
    finally{button.disabled=false;}
  };
}
async function api(path,data={}){
  const reply=await fetch('/'+path,{method:'POST',headers:{'Content-Type':'application/json','X-DRIV':'portal'},body:JSON.stringify(data)});
  const payload=await reply.json();
  if(!reply.ok){
    if(reply.status===401){$('portal').hidden=true;$('signin').hidden=false;}
    throw new Error(payload.error);
  }
  return payload;
}
function row(parent,title,meta,action,fn){
  const box=document.createElement('div');box.className='row';
  for(const [tag,text] of [['b',title],['span',meta]]){
    const el=document.createElement(tag);el.textContent=text;box.append(el);
  }
  if(action){
    const b=document.createElement('button');b.textContent=action;
    run(b,fn);box.append(b);
  }
  $(parent).append(box);
}
function reset(){preview=null;$('preview').hidden=true;$('hint').hidden=false;}
function show(data){
  state=data;
  const admin=data.role==='admin';
  $('portal').hidden=false;$('signin').hidden=true;
  $('role').textContent=admin?'Administrator':'Redaktør';
  document.querySelectorAll('.admin').forEach(el=>{el.hidden=!admin;});
  $('active').textContent=data.active??'–';$('reports').textContent=data.reports??'–';
  $('count').textContent=data.live.length;
  const old=$('tag').value;
  $('tag').replaceChildren(...data.folders.map(tag=>new Option(tag,tag)));
  if(data.folders.includes(old))$('tag').value=old;
  for(const id of ['channels','codes','log'])$(id).replaceChildren();
  if(!data.live.length)row('channels','Ingen godkjente utgaver','');
  for(const item of data.live){
    const [channel,type]=item.name.split('-');
    row('channels',(channel==='beta'?'Beta':'Stabil')+' · '+(type==='game'?'Windows':'Ruter')+' · '+item.tag,
      item.version+'   /   '+mb(item.size),item.previous&&admin?'Rull tilbake':'',async()=>{
        if(confirm('Bruke forrige godkjente utgave i '+channel+'?')){
          show(await api('rollback',{channel,type,current:item.current}));reset();status('Tidligere utgave er valgt privat.');
        }
      });
  }
  for(const item of data.codes){
    row('codes',item.label,item.revoked?'Trukket tilbake':item.used?'I bruk':item.expires<Date.now()?'Utløpt':'Utløper '+date(item.expires),
      !item.revoked?'Trekk tilbake':'',async()=>{
        if(confirm('Trekke tilbake denne betatilgangen?'))show(await api('revoke',{id:item.id}));
      });
  }
  for(const e of data.events)row('log',e.event,date(e.at)+' · '+e.actor);
  $('copy').value=data.notes[$('kind').value]||'';
  if(data.notes.image)$('picture').src=data.notes.image;
}
run($('send'),async()=>{await api('request',{email:$('email').value});status('Bruk koden fra e-posten.');});
run($('login'),async()=>{
  const data=await api('login',{email:$('email').value,token:$('token').value,invite:$('invite').value});
  $('token').value='';$('invite').value='';
  if(data.beta)status('Betakoden er aktivert.');else show(data);
});
run($('logout'),async()=>{await api('logout');location.reload();});
document.querySelectorAll('nav button').forEach(button=>{
  button.onclick=()=>{
    document.querySelectorAll('nav button').forEach(b=>b.classList.toggle('active',b===button));
    $('title').textContent=button.textContent;
    document.querySelectorAll('.page').forEach(p=>{p.hidden=p.id!==button.dataset.target;});
    $('issued').textContent='';
  };
});
$('channel').onchange=reset;$('tag').onchange=reset;
run($('review'),async()=>{
  reset();$('hint').textContent='Kontrollerer signatur og pakkeinnhold …';
  const tag=$('tag').value,channel=$('channel').value;
  let entry;
  try{entry=await api('review',{tag,channel});}
  finally{$('hint').textContent='Velg en mappe med signert manifest. Godkjenning lagres privat.';}
  if(tag!==$('tag').value||channel!==$('channel').value)return;
  preview=entry;
  $('preview').hidden=false;$('hint').hidden=true;
  $('version').textContent=(entry.type==='game'?'Windows':'Rutepakke')+' '+entry.version+' · '+(channel==='beta'?'Beta':'Stabil');
  $('diff').textContent=[entry.routes.length?entry.routes.length+' ruter':'',entry.changed.length+' nye eller endrede filer',
    entry.removed.length+' fjernet',mb(entry.size)].filter(Boolean).join('   ·   ');
  $('change').textContent=entry.notes;
  $('routes').replaceChildren();
  for(const route of [...entry.routes].sort((a,b)=>Number(b.stream)-Number(a.stream))){
    row('routes',route.title,(route.stream?'Strømming   ·   ':'')+route.km.toFixed(1).replace('.',',')+' km   /   '+route.ascent+' hm');
  }
  $('details').textContent=[entry.sha256,...entry.changed.map(x=>'+ '+x),...entry.removed.map(x=>'− '+x)].join('\n');
});
run($('approve'),async()=>{
  if(preview && confirm('Godkjenne '+preview.tag+' for '+preview.channel+'? Valget lagres privat og publiseres ikke automatisk.')){
    const {type,tag,channel,sha256}=preview;
    show(await api('approve',{type,tag,channel,sha256}));reset();status('Godkjenningen er loggført.');
  }
});
$('kind').onchange=()=>{$('copy').value=state.notes[$('kind').value]||'';};
run($('save'),async()=>{show(await api('note',{type:$('kind').value,value:$('copy').value}));status('Meldingen er lagret.');});
run($('upload'),async()=>{
  const file=$('photo').files[0];if(!file && $('imageData').value){
    show(await api('note',{type:'image',value:$('imageData').value}));$('imageData').value='';status('Bildet er lagret.');return;
  }if(file?.type!=='image/jpeg'||file.size>290000)throw Error('Velg en JPEG under 290 kB.');
  const value=await new Promise((ok,fail)=>{const reader=new FileReader();reader.onload=()=>ok(reader.result);reader.onerror=fail;reader.readAsDataURL(file);});
  show(await api('note',{type:'image',value}));status('Bildet er lagret.');
});
run($('generate'),async()=>{
  const {code}=await api('code',{label:$('label').value});$('issued').textContent='Vises én gang · '+code;
  show(await api('state'));
});
api('state').then(show).catch(()=>{});
