// Build into an empty output directory, leaving the offline edition unchanged.
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {join,resolve} from 'node:path';
import {axarquia} from './axarquia.mjs';
import {Script} from 'node:vm';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';
const root=import.meta.dirname;
const out=resolve(process.argv[2]||join(root,'dist'));
assert.notEqual(out,root);
const get=name=>readFileSync(join(root,name),'utf8').replace(/\r\n/g,'\n');
let html=get('DRIV-Nett.html');
const data=html.match(/^const routes=(.*);\nconst cityGraph=(.*);\nconst musicSrc="data:audio\/wav;base64,(.*)";\nconst photos=(.*);$/m);
assert.ok(data);
const meta=[], sha=x=>createHash('sha256').update(x).digest('hex');
const assets={};
function file(name,content){
 const dest=join(out,name);mkdirSync(join(dest,'..'),{recursive:true});
 writeFileSync(dest,content);
 meta.push([name,Buffer.byteLength(content),sha(content)]);
 return './'+name;
}
function put(name,ext,content){return file('assets/'+name+'-'+sha(content).slice(0,12)+'.'+ext,content)}
const music=put('Oslo','wav',Buffer.from(data[3],'base64'));
const photos={};
for(const [name,bytes] of Object.entries(JSON.parse(data[4]))){
 assert.match(name,/^[a-z0-9-]+$/);
 photos[name]=put(name,'jpg',Buffer.from(bytes,'base64'));
}
const packed=get('3d/rider.pack.js');
const rides=JSON.parse(data[1]);
for(const rideIndex of [0,1,2]){
 const ride=axarquia(rideIndex);
 assert.ok(!rides.some(r=>r.key===ride.key||r.id===ride.id));
 rides.push(ride);
}
data[1]=JSON.stringify(rides);
const map=put('routes','js','const routes='+data[1]+';\nconst cityGraph='+data[2]+';\n'+packed);
const terrain=readFileSync(join(root,'../DRIV-Beta/Content/DrivData/oslo-horizon.bin'));
assert.equal(terrain.toString('ascii',0,4),'OSL1');
const dem=terrain.subarray(16,16+696*546*2).toString('base64');
const code=['axarquia','course','road','places','nature','rider','traffic','summit','engine'].map(n=>get('3d/'+n+'.js')).join('\n').replace('__ELEVATION__',dem);
const css=[
 '#driv3d{position:absolute;inset:0;width:100%;height:100%;pointer-events:none}',
 '.drivQuality{display:flex;gap:4px;background:#051225;padding:4px;border:1px solid #344762;border-radius:13px;margin:10px 0}',
 '.drivQuality button{font:600 13px system-ui;padding:9px 4px;background:transparent;border-radius:10px;flex:1;color:#b1c8d9}',
 '.drivQuality button[aria-pressed=true]{background:#22435c;color:#d5fb8a}',
 '.drivQuality button:enabled:hover{background:#25445e}',
 '#boot{position:fixed;inset:0;z-index:7;display:grid;place-content:center;text-align:center;background:#07172b;color:#d6fb8b;font-weight:700}',
 '#boot b{font-size:36px;letter-spacing:-.06em;font-style:italic;color:#fff;margin-bottom:10px}'
].join('\n');
function sub(a,b){
 assert.ok(html.includes(a),'Expected template marker '+a.slice(0,70));
 html=html.replace(a,()=>b);
}
sub(data[0],'const musicSrc='+JSON.stringify(music)+';\nconst photos='+JSON.stringify(photos)+';');
sub('src="data:image/jpeg;base64,\'+photos','src="\'+photos');
sub('function routePhoto(r,i){','function routePhoto(r,i){if(r.spain)return axPreview(r,i);');
sub("t('Norge','Norway')","(r.spain?t('Spania','Spain'):t('Norge','Norway'))");
html=html.replaceAll("r.alpine?t('Kart og høydeprofil'","(r.spain||r.alpine)?t('Kart og høydeprofil'");
sub('</style>',css+'\n'+get('3d/ride.css')+'\n</style>');
sub('<canvas id="world"', '<canvas id="driv3d" aria-hidden="true" hidden></canvas><canvas id="world"');
sub("<script>\n'use strict';",'<div id="boot" role="status"><b>DRIV</b><span>Henter ruter …</span></div>\n<script src="'+map+'"></script>\n<script>\n\'use strict\';');
sub('liveSetup(r)+audioButtons()', 'drivGraphics.controls()+liveSetup(r)+audioButtons()');
sub("setupText(r)+'</p>'+audioButtons()","setupText(r)+'</p>'+drivGraphics.controls()+audioButtons()");
sub("function handle(a){","function handle(a){\n if(a.startsWith('graphics:')){drivGraphics.choose(a.slice(9));return}");
sub("KeyN:'drone',","KeyN:'drone',KeyC:'camera',");
sub("N · '+t('drone','drone')", "C · '+t('kamera','camera')+'　N · '+t('drone','drone')");
sub("if(a==='map')options.map=",`if(a==='camera'&&drivGraphics.active()){
   r.cameraMode=r.drone?0:((r.cameraMode||0)+1)%3;r.drone=false;
   toast([t('Følgekamera','Chase camera'),t('Fra sykkelen','Rider view'),t('Vidvinkel','Wide view')][r.cameraMode]);
 }
 if(a==='map')options.map=`);
sub("+(routes[idx].solo?'':button('bots'", "+(drivGraphics.active()?button('camera',t('Kamera','Camera'),r.cameraMode&&!r.drone?'picked':''):'')+(routes[idx].solo?'':button('bots'");
sub("$('status').innerHTML=course.alpine?alpineStatus(course,r,g):'<div><strong>'",`if(W>=860&&H>=575){
   const left=max(0,leg.m-station());
   $('status').innerHTML=course.alpine?alpineStatus(course,r,g):'<div class="routeTop"><strong>'+label+'</strong><span>'+time(r.sec)+'</span></div>';
   $('meters').innerHTML='<div class="watts"><b>'+fmt(r.w)+'</b><div><strong>WATT</strong><span>'+fmt(r.w/player.kg,2)+' W/kg</span></div><div class="climb"><strong>'+fmt(g*100,1)+' %</strong><span>'+t('Stigning','Gradient')+'</span></div></div>'+
    '<div class="summary">'+metric(fmt(r.v*3.6,1),'km/h')+metric(fmt(rideMetres(r)/1000,2),'km')+metric(fmt(r.h),'m')+metric(fmt(r.j/(4184*.24)),'kcal')+'</div>'+
    '<div class="leg"><span id="setup">'+setupText(r)+'</span><span>'+t('Igjen','To go')+' '+(left<1000?Math.ceil(left)+' m':km(left))+'</span></div>';
 }else{
 $('status').innerHTML=course.alpine?alpineStatus(course,r,g):'<div><strong>'`);
sub(" const from=r.returning?0:r.from||0;"," }\n const from=r.returning?0:r.from||0;");
sub("c=canvas.getContext('2d',{alpha:false})","c=canvas.getContext('2d',{alpha:true})");
sub("function scene(clock){","function scene(clock){\n if(drivGraphics.draw(clock))return;");
// The offline canvas client caps frame deltas at 250 ms. WebGL and shader
// compilation can take longer than that without pausing the ride.
const tick=html.slice(html.indexOf("function frame(now){"),html.indexOf(" if(state==='play'||now-prevDraw>140)"));
assert.match(tick,/let dt=clamp[^\n]+\.25\)/);
sub(tick,code+`
function syncRideClock(now){
 if(state!=='play'||now<=last)return;
 let dt=(now-last)*.001;last=now;
 if(document.hidden||dt>5){
   pause();
   if(!document.hidden)toast(t('Turen ble satt på pause etter et avbrudd.','Ride paused after an interruption.'));
   return;
 }
 while(dt>0&&state==='play'){const step=min(.033,dt);advance(step);dt-=step}
 if(state==='play'&&now-prevHud>160){updateHud();prevHud=now}
}
// Timer and animation frames share one timestamp, so a late frame cannot
// count a measurement twice. Resume sets a fresh baseline after each pause.
setInterval(()=>{
 if(state==='play'&&performance.now()-last>=100)syncRideClock(performance.now());
},100);
function frame(now){
 syncRideClock(performance.now());
`);
sub("if(embedded){\n $('panel')", "$('boot').remove();\nif(embedded){\n $('panel')");
assert.match(html,/'driv.web.v1.'\+owner/);
assert.doesNotMatch(html,/__ELEVATION__/);
for(const [,src]of html.matchAll(/<script>([\s\S]*?)<\/script>/g))new Script(src);
for(const fn of ['three.core.min.js','three.module.min.js','LICENSE']){
 const vendor=readFileSync(join(root,'3d/vendor',fn));
 if(fn.endsWith('.js'))assert.equal(sha(vendor),fn.includes('.core.')?'61ba0df005b05991361d040d8ff670e1aadfd0ce7aeebd1fdb0725957a8957de':'e2b5ee6bccd38fd6d8a2428546b83c5f2426d84b152ef82be8055556e3b40eb6');
 file('vendor/'+fn,vendor);
}
file('DRIV-Nett.html',html);
for(const [name,size]of meta)assert.ok(size<10_000_000,name);
const manifest=meta.map(([name,size,digest])=>digest+'  '+name+'\n').join('');
file('checksums.txt',manifest);
console.log('DRIV 3D:',meta.length,'files;',meta.reduce((s,[n,size])=>s+size,0),'bytes.',sha(manifest));
const version=sha(html).slice(0,12);
console.log('GAME_VERSION = "'+version+'"  /driv/DRIV-Nett.html?v='+version);
// A second path can be the installed copy's manifest (from the website).
// This also catches missing or outdated vendor assets and route bundles.
if(process.argv[3]){
 const installed=readFileSync(resolve(process.argv[3]),'utf8').replace(/\r\n/g,'\n').trimEnd().split('\n');
 const expected=manifest.trimEnd().split('\n');
 const stale=expected.filter(row=>!installed.includes(row)).map(row=>row.slice(66));
 assert.equal(stale.length,0,'Website differs from this build: '+stale.join(', '));
 assert.equal(installed.length,expected.length,'Website lists extra files');
 console.log('Website manifest matches all '+installed.length+' file checksums.');
}
