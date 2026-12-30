// Add the climb split to both the standalone HTML and the WebGL bundle.
// Keep the data block untouched. Repeated builds must produce identical HTML.
import assert from 'node:assert/strict';

const styles = `/* DRIV alpine stages */
.alpinePlan,.alpineSplit,.alpineHead,.alpinePace{display:flex;align-items:center;justify-content:space-between;gap:6px}
.alpinePlan,.alpineSplit{color:var(--fog);font-size:12px;line-height:1.45}
.alpinePlan{margin:3px 0 5px}
.alpinePlan b,.alpineSplit b{display:block;color:var(--ink);font-size:15px}
.alpinePlan>div:last-child,.alpineSplit>div:last-child{text-align:right}
.alpinePlan>div:first-child,.alpineSplit>div:first-child,.alpinePace b{color:var(--accent)}
.alpinePlan>div:nth-child(2),.alpineSplit>div:nth-child(2),.alpinePace.up b{color:var(--lime)}
.alpineHint{margin-bottom:3px}
.alpineSources{border-bottom:1px solid var(--line);padding-bottom:8px;margin:0 0 9px;color:var(--fog);font-size:11px}
.alpineSources a{color:inherit}
.alpineSources summary{cursor:pointer}
.alpineStatus{width:100%;min-width:0;line-height:1.17;white-space:nowrap}
.alpinePace{font-size:12px;margin-top:3px;color:#d1e2f0}
.alpinePace.up .long{display:none}
.alpinePace b{font-weight:700}
.alpinePace .hairpins{color:var(--fog)}
@media(max-width:570px),(max-height:540px){.alpinePace .hairpins{display:none}.alpinePace{font-size:11px}.alpineHead{font-size:12px}}
@media(max-width:390px){.alpinePace{font-size:10px}.alpinePlan b{font-size:13px}.alpinePlan{font-size:11px}}
@media(max-width:350px){.alpineHead{font-size:11px}.alpinePace,.alpineHead{gap:3px}}
@media(max-width:315px){.alpinePace .long{display:none}}
/* End DRIV alpine stages */`;

const code = `// DRIV alpine stages
function alpineAltitude(z){
 return fmt(round(z))+t(' moh.',' m ASL')
}
function alpinePlan(course){
 const a=course.alpine;
 if(!a)return '';
 return '<div class="alpinePlan"><div>'+t('Oppvarming','Warm-up')+'<b>'+km(a.warmup)+'</b></div>'+
  '<div>'+t('Klatring','Climb')+'<b>'+km(course.m-a.warmup)+'</b></div>'+
  '<div>'+t('Mål','Finish')+'<b>'+alpineAltitude(a.summit)+'</b></div></div>'+
  '<p class="fine alpineHint">'+t('Beregn ca. 15–20 min oppvarming. Tiden varierer med watt og vekt.',
   'Allow about 15–20 min to warm up. Time depends on power and weight.')+'</p>'+
  '<details class="alpineSources"><summary>Statens vegvesen · © Kartverket</summary>'+
  t('Inneholder data under norsk lisens for offentlige data (NLOD) tilgjengeliggjort av Statens vegvesen.',
  'Contains data made available by the Norwegian Public Roads Administration under the Norwegian Licence for Open Government Data.')+
  ' <a href="https://data.norge.no/nlod/no/1.0" target="_blank" rel="noopener">NLOD 1.0</a> · '+
  t('Bearbeidet terreng og veiprofil','Adapted terrain and road profile')+
  ' <a href="https://www.kartverket.no" target="_blank" rel="noopener">© Kartverket</a> '+
  '(<a href="https://creativecommons.org/licenses/by/4.0/" target="_blank" rel="noopener">CC BY 4.0</a>).</details>'
}
function alpineProfile(course,line,base,span){
 const a=course.alpine;
 if(!a)return '';
 const x=(a.warmup/course.m*400).toFixed(2);
 const y=clamp(52-47*(elevation(course,a.warmup)-base)/span,4,51).toFixed(2);
 const climb=line.split(' ').filter(p=>parseFloat(p)>Number(x)).join(' ');
 return '<polyline points="'+x+','+y+' '+climb+'" fill="none" stroke="#d3fb8a" stroke-width="2" vector-effect="non-scaling-stroke"/>'+
  '<path d="M'+x+' 3V54" stroke="#d3fb8a" stroke-width="1" stroke-dasharray="3 3" vector-effect="non-scaling-stroke"/>'+
  '<circle cx="'+x+'" cy="'+y+'" r="3.2" fill="#d3fb8a" stroke="#112841"/>'
}
function alpineHighlights(course,finish){
 const a=course.alpine,s=station(),next=a.bends.findIndex(at=>at>s);
 const list=[];
 if(s<a.warmup)list.push([a.warmup,t('Klatrestart','Climb start')]);
 if(next>=0)list.push([a.bends[next],t('Sving ','Bend ')+(next+1)]);
 list.push(finish);
 return list
}
function alpineStatus(course,r,grade){
 const a=course.alpine,up=Number.isFinite(r.climbStart);
 const remaining=max(0,(up?course.m:a.warmup)-r.m);
 const distance=remaining>=1000?km(remaining):Math.ceil(remaining)+' m';
 const phase=up?t('Klatring','Climb')+' '+time(r.sec-r.climbStart):t('Oppvarming','Warm-up');
 const target=up?t(' igjen',' left'):t(' til bakken',' to climb');
 const done=a.bends.filter(at=>at<=r.m).length;
 const hairpins=up&&a.bends.length?'<span class="hairpins">'+t('Svinger ','Bends ')+done+'/'+a.bends.length+'</span>':'';
 return '<div class="alpineStatus"><div class="alpineHead"><strong>'+titles(course)+'</strong><span>'+time(r.sec)+' · '+fmt(grade*100,1)+' %'+(W>=860&&H>=575?' · '+alpineAltitude(elevation(course,r.m)):'')+'</span></div>'+
  '<div class="alpinePace'+(up?' up':'')+'"><b>'+phase+'</b><span>'+distance+'<span class="long">'+target+'</span></span>'+
  hairpins+(W>=860&&H>=575?'':'<span>'+alpineAltitude(elevation(course,r.m))+'</span>')+'</div></div>'
}
function alpineSplit(course,r){
 if(!course.alpine)return '';
 const up=Number.isFinite(r.climbStart);
 return '<div class="alpineSplit"><div>'+t('Oppvarming','Warm-up')+'<b>'+time((up?r.climbStart:r.sec)-(r.startSec||0))+'</b></div>'+
  '<div>'+t('Klatretid','Climb time')+'<b>'+(up?time(r.sec-r.climbStart):'—')+'</b></div>'+
  '<div>'+t('Høyde','Altitude')+'<b>'+alpineAltitude(elevation(course,r.m))+'</b></div></div>'
}
// End DRIV alpine stages`;

export function alpineHud(html){
 const end=html.indexOf('// END GENERATED NORWAY');
 assert.ok(end>0,'Expected DRIV Norway data');
 const head=html.slice(0,end).replace(/(?:\/\* DRIV alpine stages \*\/[\s\S]*?\/\* End DRIV alpine stages \*\/\s*)?<\/style>/,()=>styles+'\n</style>');
 let source=html.slice(end);
 function replace(needle,replacement){
  if(source.includes(replacement))return;
  assert.ok(source.includes(needle),'Missing alpine HUD anchor '+needle);
  source=source.replace(needle,()=>replacement);
 }
 // Replace earlier generated functions when the module changes.
 const functions=/\/\/ DRIV alpine stages[\s\S]*?\/\/ End DRIV alpine stages\s*/;
 source=source.replace(functions,'');
 replace('function routeProfile(r){',code+'\nfunction routeProfile(r){');
 replace("'+marks+'</svg>'","'+marks+alpineProfile(r,line,base,span)+'</svg>'");
 replace('function surfaceName(course){',"function surfaceName(course){\n if(course?.alpine)return t('Asfalt','Asphalt');");
 replace("'</div>':routeProfile(r)+","'</div>':routeProfile(r)+alpinePlan(r)+");
 replace("html+='<p>'+setupText(r)","html+=alpineSplit(routes[idx],r)+'<p>'+setupText(r)");
 replace("if(r.returning)record.courseSec=floor(r.courseSec);",
  "if(r.returning)record.courseSec=floor(r.courseSec);\n   if(record.completed&&Number.isFinite(r.climbStart))record.climbSec=floor(r.sec-r.climbStart);");
 replace("time(r.courseSec):'')+'</span>",
  "time(r.courseSec):'')+(Number.isFinite(r.climbSec)?'<br>'+t('Klatretid','Climb time')+' '+time(r.climbSec):'')+'</span>");
 replace("$('status').innerHTML='<div><strong>'","$('status').innerHTML=course.alpine?alpineStatus(course,r,g):'<div><strong>'");
 // Interpolate the instant within the simulation step. Pause, Bluetooth and
 // manual power all share the ride clock. Leave total time and PB unchanged.
 // Other ride hooks can sit between the generated line and liveStep.
 const climbStart='if(c.alpine&&d<c.alpine.warmup&&next>=c.alpine.warmup)r.climbStart=r.sec-dt*(next-c.alpine.warmup)/(next-d);';
 if(!source.includes(climbStart))replace('liveStep(r,dt,step);',climbStart+'\n liveStep(r,dt,step);');
 replace('if(trip.returning)return [finish];','if(trip.returning)return [finish];\n if(r.alpine)return alpineHighlights(r,finish);');
 return head+source;
}
