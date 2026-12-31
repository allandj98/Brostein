const {strict:assert}=require("assert"),fs=require("fs"),vm=require("vm")
const net=a=>JSON.parse(fs.readFileSync(__dirname+"/build/"+a+"/network.json","utf8"))
const proof=__dirname+"/build/qa48"
fs.mkdirSync(proof,{recursive:true})
require("./core.js");require("./plan.js")
const input=net("oslo"),G=DrivGraph(input,"oslo"),P=DrivPlan(G)
function testGraph(graph,area){
 const g=DrivGraph(graph,area),planner=DrivPlan(g)
 for(const [key,e]of Object.entries(g.E)){
   const list=g.steps([key])
   const reverse=planner.reverse(list)
   assert.deepEqual(list,planner.reverse(reverse))
   assert.ok(Math.abs(planner.total(list)-(e.ferry?0:e.l))<.01)
 }
 for(const route of graph.routes){
   const parts=g.steps(route.path)
   const total=planner.measure(parts)
   assert(total.h>=0&&total.sec>0&&Number.isFinite(total.m))
   assert.ok(planner.measure(parts,300).sec<planner.measure(parts,220).sec)
   assert.deepEqual(g.serialize({name:"TEST",id:"custom-test",parts}).path,route.path)
   console.log(route.id,(total.m/1000).toFixed(2),Math.round(total.sec/60)+"m",Math.round(total.h)+"hm")
 }
}
testGraph(input,"oslo");testGraph(net("west"),"west")
const french=["paris","roubaix","azur","ventoux","oisans","galibier"].filter(a=>!process.argv.includes("--partial")||fs.existsSync(__dirname+"/build/"+a+"/network.json"))
for(const area of french){
 const network=net(area)
 const view=DrivGraph(network,area),planner=DrivPlan(view)
 assert.equal(network.area,area)
 testGraph(network,area)
 if(area==="ventoux"){
   for(const route of network.routes.filter(r=>!r.base)){
     const ascent=view.steps(route.path),summit=planner.target(ascent.at(-1))
     const start=planner.target(ascent[route.path.indexOf(route.id.slice(3))],false)
     const trip=planner.add(ascent,summit,start)
     assert.deepEqual(trip.map(s=>s.k),network.routes.find(r=>r.base===route.id).path)
   }
 }
 for(const e of Object.values(view.E)){
   assert.ok(Math.abs(e.p[0][2]-view.N[e.a].p[2])<.25,e.name+' elevation start')
   assert.ok(Math.abs(e.p.at(-1)[2]-view.N[e.b].p[2])<.25,e.name+' elevation end')
   if(e.direction!=="forward")continue
   assert.throws(()=>view.serialize({name:'Feil retning',id:'custom-fr-test',parts:view.steps(['-'+e.k])}))
   const target={road:e.k,t:e.l*.55}
   const first=planner.add([],{node:e.a},target)
   assert.deepEqual(first.map(p=>p.k),[e.k])
   const whole=planner.add(first,target,{node:e.b})
   assert.deepEqual(whole.map(p=>p.k),[e.k])
   assert.ok(Math.abs(planner.total(whole)-e.l)<.01)
 }
}
assert.deepEqual(P.add(G.steps(["o18","o18b"]),{node:"os6"},{node:"os11"}).map(q=>q.k),["o18","o18b","o18b-turn","-o18"])
const west=DrivGraph(net("west"),"west"),W=DrivPlan(west)
assert.deepEqual(W.add(west.steps(["wo"]),{node:"orne"},{node:"gran"}).map(q=>q.k),["wo","wo-turn","-wo"])
assert.deepEqual(W.add(west.steps(["wh"]),{node:"hom"},{node:"marak"}).map(q=>q.k),["wh","wh-turn","-wh"])
assert.throws(()=>W.assemble({name:"For lang",id:"custom-test",parts:W.repeat(west.steps(["wo","wo-turn","-wo"]),1).flatMap(q=>Array(200).fill(q))}))

const start={node:"os-m"},refs=input.presets.inner,i0=refs.indexOf("c-m"),rotation=refs.slice(i0).concat(refs.slice(0,i0))
let parts=[],pos=start
for(const key of rotation){
 const q={node:G.E[key].b}
 parts=P.add(parts,pos,q);pos=q
}
assert.deepEqual(parts.map(q=>q.k),rotation)
assert.equal(P.total(P.repeat(parts,3)).toFixed(2),(3*P.total(parts)).toFixed(2))
const first={road:"c-st",t:53},last={road:"c-st",t:182}
const p=P.add([],first,last)
assert.equal(P.total(p),129)
const route=P.assemble({parts:p,id:"custom-test",name:"Egen"})
assert.equal(route.from_m,53);assert.equal(route.to_m,182)
assert.ok(Math.abs(P.total(P.reverse(p))-129)<1e-6)
const partial=P.merge([{k:'c-st',a:53,b:G.len("c-st")},...G.steps(refs.slice(1)),{k:"c-st",a:0,b:53}])
assert.ok(Math.abs(P.total(P.repeat(partial,3))-3*P.total(parts))<.1)
assert.throws(()=>P.assemble({id:"custom-test",name:"",parts}))
assert.throws(()=>P.assemble({id:"custom-test",name:"bad",parts:G.steps(["o14","o9"])}))
// Offline integration smoke-test. Exercise actual handlers in the generated single file.
const html=fs.readFileSync(__dirname+"/build/Brostein-Ruteverksted.html","utf8")
const body=html.split("<script>")[1].split("</script>")[0]
const noop=()=>{}
const marks=[],downloads=[]
const ctx=new Proxy({arc:(x,y,r)=>{if(r===8)marks.push([x,y])},createLinearGradient:()=>({addColorStop:noop})},{get(t,p){return t[p]||noop}})
class El{
 constructor(id){this.id=id;this.classList={toggle:noop};this.value="";this.children=[];this.clientWidth=id==="map"?920:314;this.clientHeight=id==="map"?652:76;this.style={};this.disabled=false}
 appendChild(a){this.append(a)}
 append(...rows){this.children.push(...rows)}
 replaceChildren(...rows){this.children=rows}
 addEventListener(...a){}
 getContext(){return ctx}
 click(){if(!this.disabled)this.onclick?.()}
 showModal(){}
 close(){this.onclose?.()}
 setPointerCapture(){}
 remove(){}
}
const els={}
for(const m of html.matchAll(/id="([^"]+)"/g))els[m[1]]=new El(m[1])
const store={}
const sandbox={console,window:{devicePixelRatio:1},requestAnimationFrame:fn=>fn(),document:{getElementById:id=>els[id],querySelector:()=>null,querySelectorAll:()=>[],createElement:n=>new El(n),body:new El("body"),addEventListener:noop},Option:class Option{constructor(n,v){this.value=v;this.textContent=n}},localStorage:{getItem:k=>store[k],setItem:(k,v)=>{store[k]=v}},setTimeout:noop,clearTimeout:noop,structuredClone,URL:{createObjectURL:b=>downloads.push(b)},Blob,ResizeObserver:class{observe(){}}}
try{vm.runInNewContext(body,sandbox,{filename:"Brostein-Ruteverksted.html"})}catch(error){throw Error(String(error.stack).slice(-1200))}
for(const k of ["c-m","c-k","c-no","c-st","c-finale","c-kj","c-ak","c-torv","c-ns"]){
 els.pick.value=k;els.pick.onchange();els.via.click()
}
assert.equal(els.km.textContent,"1,73")
assert.equal(els.laps.disabled,false)
// Place a real sprint by clicking the start/finish marker, then inspect the file from the editor.
function clickXY(x,y){
 els.map.onpointerdown({button:0,offsetX:x,offsetY:y})
 els.map.onpointerup({offsetX:x,offsetY:y})
}
els.sprint.click();clickXY(...marks.at(-1))
assert(els.passes.children.length>0)
els.passes.value=els.passes.children.at(-1).value
els.sprintname.value="Spurt i Nedre Slottsgate";els.runin.value="150"
els.addmark.click()
els.name.value="Myntgata · én runde";els.name.oninput();els.finish.click()
assert.equal(els.save.disabled,false);els.save.click()
const saved0=JSON.parse(store["driv-road-editor-47"])[0].route
const expected=JSON.parse(fs.readFileSync(__dirname+"/example.json","utf8"))
assert.deepEqual(saved0.path,expected.path)
assert.deepEqual(saved0.segments.map(s=>[s.name,s.start,s.end,s.kind]),expected.segments.map(s=>[s.name,s.start,s.end,s.kind]))
els.finish.click()
els.laps.value="2";els.laps.onchange()
assert.equal(els.km.textContent,"3,47")
els.reverse.click();assert.equal(els.km.textContent,"3,47");els.undo.click()
els.name.value="Oslo";els.name.oninput();els.finish.click()
assert.equal(els.save.disabled,false);els.save.click()
const entries=JSON.parse(store['driv-road-editor-47']);assert.equal(entries.length,2);assert.equal(entries[0].route.path.length,18)
els.west.click()
assert.ok(els.pick.children.length>5)
els.map.onpointerdown({button:0,offsetX:1,offsetY:1})
els.map.onpointerup({offsetX:1,offsetY:1})
assert.equal(els.save.disabled,true)
assert(els.hint.textContent.includes("mangler"))
els.undo.click()
function via(k){els.pick.value=k;els.pick.onchange();els.via.click()}
via("wl");via("we")
els.name.value="Etapper";els.name.oninput();els.finish.click()
assert(els.surf.textContent.includes("Ferge"))
assert.equal(els.save.disabled,false)
els.save.click()
const modal=sandbox.document.body.children.at(-1)
assert.equal(modal.id,"dialog")
assert.equal(modal.children.length,7)
modal.children[2].click();modal.children[4].click()
assert.equal(downloads.length,4)
els.open.click();els.history.children[1].click()
assert.equal(els.name.value,"Oslo")
assert.equal(els.km.textContent,"3,47")
assert.equal(els.laps.value,2)
els.new.click()
via("c-m");via("c-m");els.finish.click()
els.name.value="Skarp vending";els.name.oninput()
assert.equal(els.save.disabled,true)
assert.equal(els.turns.hidden,false)
els.ack.checked=true;els.ack.onchange()
assert.equal(els.save.disabled,false)
els.undo.click();els.undo.click()
assert.equal(els.turns.hidden,true)
async function smoke(){
const files=await Promise.all(downloads.map(d=>d.text()))
 const routes=files.map(a=>JSON.parse(a))
 assert.deepEqual(routes[2].path,["wl"]);assert.deepEqual(routes[3].path,["we"])
 assert.deepEqual(routes[0].path,expected.path)
 for(const [i,r] of routes.entries()){
   fs.writeFileSync(proof+"/ui-proof-"+i+".json",JSON.stringify(r,null,2))
 }
 // Exercise the compiled HTML, not just an independent graph implementation.
 const reset=()=>{els.new.click();els.yes.click()}
 const select=id=>{els.france.value=id;els.france.onchange();assert.equal(els.france.value,id)}
 const upload=async o=>{await els.upload.onchange({target:{files:[{size:1000,text:async()=>JSON.stringify(o)}]}})}
 const save=async name=>{
   if(name){els.name.value=name;els.name.oninput()}
   if(!els.finish.textContent.includes("Endre"))els.finish.click()
   if(!els.turns.hidden){els.ack.checked=true;els.ack.onchange()}
   assert.equal(els.save.disabled,false,els.status.textContent)
   const before=downloads.length
   els.save.click()
   assert.equal(downloads.length,before+1)
   return JSON.parse(await downloads.at(-1).text())
 }
 reset()
 for(const area of french){
   select(area)
   const network=net(area),view=DrivGraph(network,area)
   assert.equal(els.preset.children.length,network.routes.length+1)
   for(const r of network.routes){
     els.preset.value=r.id;els.preset.onchange()
     assert.ok(els.name.value.includes("kopi"))
     const copy=await save()
     assert.deepEqual(copy.path,r.path)
     assert.equal(copy.area,area)
     assert.ok(copy.id.startsWith("custom-fr-"))
     assert.ok(Number(els.score.textContent)>0)
     assert.ok(!els.surf.textContent.includes("undefined"))
     els.open.click();els.history.children[0].click()
     assert.equal(els.name.value,copy.name)
     assert.equal(els.france.value,area)
   }
   els.new.click()
   const seg=Object.values(view.E).find(e=>e.direction!=="forward"&&e.l>190&&e.a!==e.b)
   assert.ok(seg,area)
   via(seg.k);const metres=els.km.textContent
   els.reverse.click()
   assert.equal(els.km.textContent,metres)
   els.undo.click()
   const drawn=await save("Ny tur · "+area)
   fs.writeFileSync(proof+"/drawn-"+area+".json",JSON.stringify(drawn,null,2))
   assert.deepEqual(drawn.path,[seg.k])
   els.new.click();await upload(drawn)
   assert.equal(els.name.value,drawn.name)
   assert.equal(els.km.textContent,metres)
   els.new.click()
 }
 if(french.includes('paris')){
   select("paris")
   const paris=DrivGraph(net("paris"),"paris"),plan=DrivPlan(paris)
   const file=JSON.parse(fs.readFileSync(__dirname+"/custom-fr-test.json","utf8"))
   // Simulate a map pointer at the requested chainage while framing a road.
   function clickRoad(k,d){
     const e=paris.edge(k)
     els.pick.value=e.k;els.pick.onchange()
     const xs=e.p.map(p=>p[0]),ys=e.p.map(p=>p[1])
     const minX=Math.min(...xs),minY=Math.min(...ys),maxX=Math.max(...xs),maxY=Math.max(...ys)
     const z=Math.min((920-135)/Math.max(90,maxX-minX),(652-195)/Math.max(90,maxY-minY),4.5)
     const [x,y]=plan.point(e,paris.sign(k)?e.l-d:d)
     clickXY(460+(x-(maxX+minX)/2)*z,326+(y-(maxY+minY)/2)*z)
   }
   clickRoad("-eglise",24);via("roy");via("finale");clickRoad("sprint",515)
   els.sprint.click();clickRoad("sprint",505)
   els.passes.value=els.passes.children.at(-1).value
   els.sprintname.value=file.segments[0].name;els.runin.value="200";els.addmark.click()
   const trace=await save(file.name)
   assert.deepEqual(trace.path,file.path);assert.equal(trace.from_m,file.from_m);assert.equal(trace.to_m,file.to_m)
   for(const k of ["start","end","name"])assert.equal(trace.segments[0][k],file.segments[0][k])
   fs.writeFileSync(proof+"/drawn-madeleine.json",JSON.stringify(trace,null,2))
   els.new.click()
   await upload(file);const reopened=await save()
   assert.deepEqual(reopened.segments,file.segments)
   assert.deepEqual(reopened.path,file.path)
   els.new.click()
   // Select one passage only, preserving it on a two-lap JSON round trip.
   for(const k of ['avenue','etoile','avenue','jardins','concorde','quai','mitterrand','louvre','rivoli','royale'])via(k)
   els.loop.click()
   assert.equal(els.laps.disabled,false)
   els.laps.value="2";els.laps.onchange()
   els.sprint.click();clickRoad('avenue',460)
   assert.equal(els.passes.children.length,2)
   els.passes.value=els.passes.children[1].value
   els.whichlap.value="2";els.sprintname.value="Dernière boucle";els.runin.value="100";els.addmark.click()
   const laps=await save("Paris · dernier passage")
   const sprint=laps.segments.filter(m=>m.kind==='sprint')
   assert.equal(sprint.length,1);assert.ok(sprint[0].start>laps.segments.filter(m=>m.kind==="lap")[0].end)
   fs.writeFileSync(proof+"/last-sprint.json",JSON.stringify(laps,null,2))
   els.new.click();await upload(laps);assert.equal(els.laps.value,2)
   assert.deepEqual((await save()).segments,laps.segments)
   els.new.click();via('etoile');els.reverse.click()
   assert.ok(els.hint.textContent.includes('én retning'))
   els.undo.click()
 }
 console.log("Editor graph, simulated canvas UI, actions, reimport and export passed",french.join(" "))
}
smoke().catch(error=>{console.error(error);process.exitCode=1})




