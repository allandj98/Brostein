(()=>{
"use strict"
const $=id=>document.getElementById(id),map=$("map"),ctx=map.getContext("2d")
const km=m=>(m/1000).toLocaleString("nb-NO",{minimumFractionDigits:2,maximumFractionDigits:2})
const surface={asphalt:"Asfalt",gravel:"Grus",cobble:"Brostein",ferry:"Ferge",concrete:"Betong"}
const names={oslo:"Oslo",west:"Vestlandet",paris:"Paris og Montmartre",roubaix:"Roubaix og Arenberg",azur:"Nice, Monaco og Menton",ventoux:"Mont Ventoux",oisans:"Alpe d’Huez og Oisans",galibier:"Télégraphe og Galibier"}
const french=a=>a!=="oslo"&&a!=="west"&&Object.hasOwn(Atlas,a)
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x))
const num=(id,min,max,fallback)=>clamp(Number($(id).value)||fallback,min,max)
const text=(el,t)=>$(el).textContent=t
const saveKey="driv-road-editor-47",graphs={},cache={}
let area,G,P,parts=[],start=null,finish=false,mode="",hover=null,undo=[],marks=[],result,invalid="",turnCount=0,saving=false
let W=1,H=1,zoom=1,cx=0,cy=0,drag=null,toastTimer=0,renderPending=false,dirty=false,laps=1
function msg(s){clearTimeout(toastTimer);text("toast",s);$("toast").hidden=false;toastTimer=setTimeout(()=>$("toast").hidden=true,4100)}
function hint(s,warn=false){$("hint").classList.toggle("warn",!!warn);text("hint",s)}
function defaultHint(){
 if(invalid)return hint(invalid,true)
 if(mode==="sprint")return hint("Klikk på den oransje linjen der spurten skal slutte.")
 if(finish)return hint("Målet er satt. Du kan lagre nå eller endre ruten.")
 if(!start)return hint("Klikk på en vei eller et kryss for å velge start.")
 return hint(parts.length?"Velg neste punkt, lukk runden eller sett mål ved siste punkt.":"Velg neste vei eller kryss.")
}
function resize(){
 const scale=Math.min(window.devicePixelRatio||1,2)
 W=map.clientWidth;H=map.clientHeight
 map.width=Math.round(W*scale);map.height=Math.round(H*scale);ctx.setTransform(scale,0,0,scale,0,0)
 if(G){draw();graph()}
}
const screen=p=>[(p[0]-cx)*zoom+W/2,(p[1]-cy)*zoom+H/2]
const world=(x,y)=>[(x-W/2)/zoom+cx,(y-H/2)/zoom+cy]
function frame(paths){
 let x=Infinity,y=Infinity,X=-Infinity,Y=-Infinity
 for(const arr of paths)for(const [a,b]of arr){x=Math.min(x,a);X=Math.max(X,a);y=Math.min(y,b);Y=Math.max(Y,b)}
 if(!Number.isFinite(x))return
 cx=(x+X)/2;cy=(y+Y)/2
 zoom=clamp(Math.min((W-135)/Math.max(X-x,90),(H-195)/Math.max(Y-y,90)),.001,4.5)
 draw()
}
function fit(){
 if(parts.length)frame(result.legs.map(q=>q.p))
 else if(start)center(P.pos(start))
 else frame(Object.values(G.E).map(e=>e.p))
}
function center(p,factor=area==="oslo"||area==="paris"?.84:.23){cx=p[0];cy=p[1];zoom=factor;draw()}
function scaleAt(factor,x=W/2,y=H/2){
 const [X,Y]=world(x,y)
 zoom=clamp(zoom*factor,.001,9)
 cx=X-(x-W/2)/zoom;cy=Y-(y-H/2)/zoom;draw()
}
function draw(){
 if(renderPending)return
 renderPending=true
 requestAnimationFrame(()=>{renderPending=false;paint()})
}
function stroke(points,color,width,dash=[],fill=false){
 if(!points?.length)return
 const c=ctx
 c.beginPath()
 for(let i=0;i<points.length;i++){
   const p=points[i],x=(p[0]-cx)*zoom+W/2,y=(p[1]-cy)*zoom+H/2
   if(!i)c.moveTo(x,y);else c.lineTo(x,y)
 }
 if(fill){c.closePath();c.fillStyle=color;c.fill()}
 else{c.strokeStyle=color;c.lineWidth=width;c.setLineDash(dash);c.stroke();c.setLineDash([])}
}
function disk(pos,r,bg,border="#fff",width=1.5){
 const [x,y]=screen(pos)
 ctx.beginPath();ctx.arc(x,y,r,0,Math.PI*2);ctx.fillStyle=bg;ctx.fill()
 if(width){ctx.lineWidth=width;ctx.strokeStyle=border;ctx.stroke()}
}
function caption(pos,label,offsetX,offsetY,ink="#162e41",size=12){
 const [x,y]=screen(pos);ctx.font="600 "+size+"px Segoe UI, sans-serif";ctx.textAlign="left";ctx.textBaseline="middle"
 ctx.lineWidth=3.5;ctx.strokeStyle="#fffff5";ctx.strokeText(label,x+offsetX,y+offsetY)
 ctx.fillStyle=ink;ctx.fillText(label,x+offsetX,y+offsetY)
}
function pointerArrow(pts,distance){
 let travelled=0
 for(let i=1;i<pts.length;i++){
   const [x,y]=screen(pts[i]),[a,b]=screen(pts[i-1]),d=Math.hypot(x-a,y-b)
   travelled+=d
   if(travelled<distance||d<.001)continue
   travelled=0
   if(x<5||y<5||x>W-5||y>H-5)continue
   ctx.save();ctx.translate(x,y);ctx.rotate(Math.atan2(y-b,x-a))
   ctx.beginPath();ctx.moveTo(-4,-4);ctx.lineTo(2,0);ctx.lineTo(-4,4)
   ctx.lineWidth=2.2;ctx.strokeStyle="white";ctx.stroke();ctx.restore()
 }
}
function paint(){
 if(!G||!result)return
 const c=ctx
 c.lineJoin="round";c.lineCap="round";c.fillStyle="#eef0e8";c.fillRect(0,0,W,H)
 const [x0,y0]=world(-20,-20),[x1,y1]=world(W+20,H+20)
 const m=Background[area]||{}
 const on=box=>!box||!(box[0]>x1||box[1]>y1||box[2]<x0||box[3]<y0)
 for(const p of m.park||[])if(on(p[0]))stroke(p[1],"#d1e2c7",0,[],true)
 for(const p of m.water||[])if(on(p[0]))stroke(p[1],"#a2d3df",0,[],true)
 for(const p of m.river||[])if(on(p[0]))stroke(p[1],"#94c9d8",clamp(zoom*8,1.8,12))
 if(zoom>=.09)for(const p of m.street||[])if(on(p[0]))stroke(p[1],"#c0c9c7",zoom>.7?1.65:1,[4,4])
 const roads=Object.values(G.E).filter(e=>on(e.box))
 const w=clamp(2.1+2.4*zoom,2.2,7)
 for(const e of roads)if(!e.ferry)stroke(e.p,"#fbfcfa",w+3)
 for(const e of roads){
   if(e.ferry){stroke([e.p[0],e.p.at(-1)],"#397cc4",2.5,[5,7]);continue}
   stroke(e.p,e.missing?"#a4a6a3":e.surface==="concrete"?"#007f8c":e.surface==="gravel"?"#916733":e.surface==="cobble"?"#665579":"#344e5f",w,e.missing?[4,6]:[])
   if(!e.missing&&e.direction==="forward"&&zoom>.08)pointerArrow(e.p,58)
 }
 if($("pick").value&&G.E[$("pick").value])stroke(G.E[$("pick").value].p,"#0fb09a",w+3)
 for(const {p,piece}of result.legs){
   if(G.edge(piece.k).ferry)continue
   stroke(p,"#fffbee",w+5);stroke(p,"#db5427",w+2)
   pointerArrow(p,93)
 }
 const boxes=[]
 if(french(area))for(const place of G.places){
   const [x,y]=screen(place.p)
   if(x<5||x>W-15||y<12||y>H-8)continue
   if(zoom<.05&&["town","sign","cafe","km","metro","hairpin"].includes(place.kind))continue
   const k=place.name.length*7.4+14
   if(boxes.some(b=>x<b[2]&&x+k>b[0]&&Math.abs(y-b[1])<20))continue
   disk(place.p,4,"#b25d24","#fff",1.5)
   caption(place.p,place.name,8,-8,"#8c4119",13)
   boxes.push([x,y,x+k])
 }
 for(const n of Object.values(G.N)){
   const [x,y]=screen(n.p)
   if(x<-5||y<0||x>W+5||y>H)continue
   if(zoom>.08||!french(area)||G.adj[n.id].length!==2)disk(n.p,zoom>.3?4.6:3.1,"white","#344e5f",1.8)
   const k=n.n.length*6.55+14
   if(boxes.some(b=>x<b[2]&&x+k>b[0]&&Math.abs(y-b[1])<19))continue
   if(zoom<.06&&area==="oslo"&&n.id.includes("-"))continue
   if(zoom<.015&&area==="west"&&n.id.includes("-"))continue
   if(french(area)&&zoom<.025&&G.adj[n.id].length===2)continue
   caption(n.p,n.n,7,-8)
   boxes.push([x,y,x+k])
 }
 if(start){
   const a=P.pos(start)
   disk(a,8,"#128a75","white",2.3);caption(a,"START",-18,19,"#075f4c",11)
   if(parts.length){
     const b=P.pos(P.target(parts.at(-1))),loop=P.same(start,P.target(parts.at(-1)))
     if(loop)disk(b,4,"#ffb629","#fff",1)
     else disk(b,8,finish?"#ffba28":"#e86e29","white",2.3)
     if(!loop||finish)caption(b,finish?"MÅL":"NÅ",-12,-20,"#843d18",11)
   }
 }
 for(const m of marks){
   const p=positionAt(m.end)
   if(!p)continue
   disk(p,7,"#7148c4");caption(p,m.name,10,13,"#573399")
 }
 if(hover){
   if(hover.road)stroke(G.E[hover.road].p,"#14a696a0",w+2)
   disk(P.pos(hover),7,"#101820","#ffcc62",2.4)
 }
 const unit=[10,25,50,100,200,500,1000,2000,5000,10000,20000,50000].find(d=>d*zoom>=62)||50000
 const px=unit*zoom
 c.fillStyle="#354956";c.fillRect(W-39-px,21,px,2);c.fillRect(W-39-px,16,2,6);c.fillRect(W-41,16,2,6)
 caption(world(W-39-px,33),unit>=1000?unit/1000+" km":unit+" m",0,0,"#354956",11)
}
const boxOf=arr=>arr.reduce(([a,b,c,d],[x,y])=>[Math.min(a,x),Math.min(b,y),Math.max(c,x),Math.max(d,y)],[Infinity,Infinity,-Infinity,-Infinity])
function nearest(points,u,v,limit){
 let best=limit,t=0,q=-1
 for(let i=1;i<points.length;i++){
   const a=points[i-1],b=points[i],dx=b[0]-a[0],dy=b[1]-a[1],d=dx*dx+dy*dy
   if(!d)continue
   const f=clamp(((u-a[0])*dx+(v-a[1])*dy)/d,0,1)
   const dist=(u-a[0]-f*dx)**2+(v-a[1]-f*dy)**2
   if(dist<best){best=dist;t=f;q=i}
 }
 return q<0?null:{best,t,q}
}
function snap(x,y){
 const [u,v]=world(x,y)
 let selected=null,limit=(12/zoom)**2
 for(const a of Object.values(G.N)){
   const d=(u-a.p[0])**2+(v-a.p[1])**2
   if(d<limit){selected={node:a.id};limit=d}
 }
 if(selected)return selected
 limit=(14/zoom)**2
 for(const e of Object.values(G.E)){
   if(e.ferry||e.missing)continue
   const margin=14/zoom
   if(e.box[0]>u+margin||e.box[1]>v+margin||e.box[2]<u-margin||e.box[3]<v-margin)continue
   const hit=nearest(e.p,u,v,limit)
   if(hit){
     const {best,t,q}=hit;limit=best
     const loc=e.s[q-1]+t*(e.s[q]-e.s[q-1])
     selected=loc<=.1?{node:e.a}:loc>=e.l-.1?{node:e.b}:{road:e.k,t:loc}
   }
 }
 return selected
}
function positionAt(d){
 for(const {piece,start:lo,end:hi}of result.legs){
   if(d>=lo-.1&&d<=hi+.1&&hi>lo){
     const e=G.edge(piece.k),x=piece.a+d-lo
     return P.point(e,G.sign(piece.k)?e.l-x:x)
   }
 }
}
function mark(x,y){
 const [u,v]=world(x,y),hits=[]
 for(const {piece,p,start:lo,end:hi} of result.legs){
   if(hi<=lo)continue
   const hit=nearest(p,u,v,(14/zoom)**2)
   if(!hit)continue
   let d=lo
   for(let i=1;i<=hit.q;i++)d+=Math.hypot(p[i][0]-p[i-1][0],p[i][1]-p[i-1][1])*(i===hit.q?hit.t:1)
   if(d>10)hits.push({d,n:G.edge(piece.k).name,error:hit.best})
 }
 if(!hits.length){hint("Velg et punkt på ruten, minst 10 meter etter start.",true);return}
 const best=Math.min(...hits.map(h=>h.error))
 const passes=hits.filter(h=>h.error<=best+20).sort((a,b)=>a.d-b.d)
 $("passes").replaceChildren(...passes.filter((h,i)=>!i||h.d-passes[i-1].d>.1).map(h=>new Option(km(h.d)+" km · "+h.n,h.d)))
 $("whichlap").replaceChildren(new Option("Hver runde","0"),...Array.from({length:laps},(_,i)=>new Option("Kun runde "+(i+1),String(i+1))))
 $("whichlap").hidden=laps<2;$("whichlap").value="0"
 $("sprintname").value="Mellomspurt "+(marks.length+1)
 $("sprintbox").showModal()
}
function graph(){
 if(!result)return
 const cv=$("profile"),g=cv.getContext("2d"),w=cv.clientWidth,h=cv.clientHeight
 cv.width=w*2;cv.height=h*2;g.scale(2,2)
 const pts=result.profile
 let zmin=Infinity,zmax=-Infinity
 for(const p of pts){zmin=Math.min(zmin,p[1]);zmax=Math.max(zmax,p[1])}
 g.strokeStyle="#334251";g.lineWidth=1
 for(let i=0;i<3;i++){g.beginPath();g.moveTo(0,17+i*25);g.lineTo(w,17+i*25);g.stroke()}
 if(!pts.length||!result.m)return
 const total=result.m*laps
 const gradient=g.createLinearGradient(0,0,0,h)
 gradient.addColorStop(0,"#45cfb385");gradient.addColorStop(1,"#45cfb309")
 g.beginPath();g.moveTo(0,h-5)
 for(let l=0;l<laps;l++)for(const [d,z]of pts)g.lineTo((d+l*result.m)/total*w,h-9-(z-zmin)/Math.max(3,zmax-zmin)*(h-30))
 g.strokeStyle="#5ad5b9";g.lineWidth=1.6;g.stroke();g.lineTo(w,h-5);g.closePath();g.fillStyle=gradient;g.fill()
 g.fillStyle="#b9c8d5";g.font="11px Segoe UI";g.fillText(Math.round(zmax)+" moh.",2,12)
 for(let i=0;i<laps;i++)for(const s of marks)if(!s.lap||s.lap===i+1){g.fillStyle="#ffca53";g.fillRect((s.end+i*result.m)/total*w,17,1,h-22)}
}
function empty(){return {parts:[],start:null,finish:false,laps:1,marks:[]}}
function snapshot(){return structuredClone({parts,start,finish,laps,marks})}
function stash(){undo.push(snapshot());if(undo.length>90)undo.shift();$("ack").checked=false;dirty=true}
function restore(state){({parts,start,finish,laps,marks}=structuredClone(state));mode="";hover=null;invalid="";update()}
function reset(){undo=[];restore(empty());$("name").value="";$("ack").checked=false;dirty=false;update()}
function titleOf(anchor){return anchor.node?G.N[anchor.node].n:G.E[anchor.road].name}
function add(anchor){
 if(!anchor){invalid="Her mangler det en bygget vei. Velg en mørk strek eller et kryss.";update();return}
 if(finish){hint("Trykk «Endre mål» først for å forlenge ruten.",true);return}
 try{
   if(!start){stash();start=anchor}
   else{
     const here=parts.length?P.target(parts.at(-1)):start
     if(P.same(here,anchor)){hint("Dette er allerede endepunktet.");return}
     const next=P.add(parts,here,anchor)
     stash();parts=next;laps=1
   }
   invalid=""
 }catch(error){invalid=error.message}
 update()
}
function addRoad(){
 const e=G.E[$("pick").value]
 if(!e||finish)return
 try{
   const here=parts.length?P.target(parts.at(-1)):start
   const options=[]
   for(const dir of [e.k,"-"+e.k]){
     if(e.direction==="forward"&&G.sign(dir))continue
     const first={node:G.sign(dir)?e.b:e.a}
     try{
       let path
       if(here?.road===e.k){
         path=P.merge([...parts,{k:dir,a:G.sign(dir)?e.l-here.t:here.t,b:e.l}])
       }else path=[...(here?P.add(parts,here,first):[]),...G.steps([dir])]
       path=P.roundTrip(path)
       const A=P.target(path[0],false)
       G.serialize({name:"Kontroll",id:"custom-check",parts:path})
       options.push({path,start:A,cost:P.total(path)})
     }catch(_){}
   }
   if(!options.length)throw Error("Det mangler forbindelse til denne veien.")
   const best=options.sort((a,b)=>a.cost-b.cost)[0]
   stash();start=best.start;parts=best.path;laps=1;invalid="";$("pick").value="";update();fit()
 }catch(error){invalid=error.message;update()}
}
function turns(){
 let n=0
 const all=result.legs.slice()
 if(laps>1)all.push(all[0])
 for(let i=1;i<all.length;i++){
   const a=all[i-1],b=all[i]
   if(!a||!b||G.edge(a.piece.k).ferry||G.edge(b.piece.k).ferry)continue
   const p=a.p.at(-Math.min(4,a.p.length)),q=a.p.at(-1),r=b.p[Math.min(3,b.p.length-1)]
   const dx=q[0]-p[0],dy=q[1]-p[1],ex=r[0]-q[0],ey=r[1]-q[1]
   if(a.piece.k===G.flip(b.piece.k)||(dx*ex+dy*ey)<-.88*Math.hypot(dx,dy)*Math.hypot(ex,ey))n++
 }
 return n
}
function valid(){
 if(invalid)return invalid
 if(result.m*laps>=250000)return "Kort ned til under 250 km."
 if(marks.some(m=>m.lap>laps))return "En spurt krever flere runder. Angre endringen eller øk antallet."
 if(turnCount&&!$("ack").checked)return (turnCount===1?"Én svært skarp vending.":turnCount+" svært skarpe vendinger.")+" Kontroller at det er plass til å snu."
 if(!finish)return ""
 if(!$("name").value.trim())return "Gi ruten et navn."
 if(result.m<70)return "Ruten må være minst 70 meter."
 return ""
}
function gate(){
 const err=valid()
 text("status",err||(!finish&&parts.length?"Sett mål for å lagre ruten.":""))
 $("save").disabled=!!err||!finish||!parts.length||saving
}
function update(){
 result=P.measure(parts,num("watts",40,1000,220),num("weight",35,200,90))
 const loop=parts.length>0&&P.same(start,P.target(parts.at(-1)))
 if(!loop)laps=1
 $("laps").disabled=!loop;$("laps").value=laps
 $("loop").disabled=finish||loop||!parts.length
 $("undo").disabled=!undo.length&&!invalid
 $("reverse").disabled=!parts.length
 $("sprint").disabled=!parts.length
 $("finish").disabled=!parts.length
 $("via").disabled=finish||!$("pick").value
 $("finish").classList.toggle("active",finish)
 $("sprint").classList.toggle("active",mode==="sprint")
 text("finish",finish?"Endre mål":"Sett mål her")
 text("sprint",mode==="sprint"?"Avbryt spurt":"Sett spurt")
 text("loop",loop?"Runde lukket":"Lukk runde")
 text("km",km(result.m*laps));text("up",Math.round(result.h*laps));text("score",result.m?Math.ceil(result.sec*laps/60):"–")
 const list=Object.entries(result.road).map(([k,d])=>surface[k]+" "+km(d*laps)+" km")
 if(parts.some(p=>G.edge(p.k).ferry))list.push("Fergestrekning utelatt")
 text("surf",list.length?list.join(" · "):"Velg første vei for å se underlaget")
 const rows=$("stops");rows.replaceChildren()
 function row(a,label,d){
   const li=document.createElement("li"),item=document.createElement("button"),right=document.createElement("em")
   item.textContent=label;right.textContent=km(d)+" km"
   item.onclick=()=>center(P.pos(a));li.append(item,right);rows.append(li)
 }
 if(start)row(start,titleOf(start),0)
 let distance=0
 for(const q of parts){
   const e=G.edge(q.k)
   if(!e.ferry)distance+=q.b-q.a
   row(P.target(q),e.name+(G.sign(q.k)?" ↩":""),distance)
 }
 text("points",parts.length?"Veier · "+parts.length+(laps>1?" per runde":""):"Rutepunkter")
 rows.scrollTop=rows.scrollHeight
 $("marks").replaceChildren()
 for(const s of marks){const p=document.createElement("p");p.textContent=s.name+" · "+km(s.end+(s.lap?s.lap-1:0)*result.m)+" km"+(s.lap?" · runde "+s.lap:laps>1?" · hver runde":"");$("marks").append(p)}
 turnCount=turns();$("turns").hidden=!turnCount
 gate();graph();draw();defaultHint()
}

function areaSetup(id){
 area=id
 if(!graphs[id])graphs[id]=DrivGraph(Atlas[id],id)
 G=graphs[id];P=DrivPlan(G)
 for(const e of Object.values(G.E))e.box=boxOf(e.p)
 G.places=[]
 if(french(id))for(const e of Object.values(G.E))for(const [d,kind,name] of e.pois||[]){
   if(!name||!Number.isFinite(d)||d<0||d>e.l+.2)continue
   G.places.push({p:P.point(e,clamp(d,0,e.l)),name,kind})
 }
 $("oslo").classList.toggle("selected",area==="oslo");$("west").classList.toggle("selected",area==="west")
 $("france").value=french(id)?id:"";$("france").classList.toggle("selected",french(id))
 $("ferrykey").hidden=area!=="west"
 $("stonekey").hidden=!Object.values(G.E).some(e=>e.surface==="cobble")
 $("trackkey").hidden=!Object.values(G.E).some(e=>e.surface==="concrete")
 text("trackkey",id==="roubaix"?"Betongbane":"Betong")
 text("credits","© OpenStreetMap-bidragsytere"+(french(id)?" · Copernicus DEM":" · Kartverket · NVDB"))
 const n=Object.values(G.N).sort((a,b)=>a.n.localeCompare(b.n,"nb"))
 const places=n.map(p=>[p.n,p.id])
 G.places.forEach((place,i)=>places.push([place.name+" · landemerke","poi:"+i]))
 places.sort((a,b)=>a[0].localeCompare(b[0],"nb",{numeric:true}))
 $("places").replaceChildren(new Option("Finn et sted",""),new Option("Hele kartet","all"),...places.map(([title,key])=>new Option(title,key)))
 const edges=Object.values(G.E).sort((a,b)=>a.name.localeCompare(b.name,"nb"))
 $("pick").replaceChildren(new Option("Velg en vei",""),...edges.map(e=>new Option(e.name+" → "+G.N[e.b].n+(e.missing?" · mangler":e.direction==="forward"?" · én vei":"")+" · "+km(e.l)+" km",e.k)))
 $("pick").value=""
 const choices=(Atlas[id].routes||[]).filter(r=>r.id.startsWith("fr-"))
 $("preset").hidden=!choices.length
 $("preset").replaceChildren(new Option("Kopier en tur",""),...choices.map(r=>new Option(r.name,r.id)))
 $("preset").value=""
 reset()
 if(area==="oslo")frame(Atlas.oslo.presets.outer.map(k=>G.edge(k).p))
 else fit()
}
function question(title,fn){
 if(!dirty)return fn()
 text("question",title)
 $("yes").onclick=()=>{$("confirm").close();fn()}
 $("confirm").showModal()
}
$("places").onchange=()=>{
 const v=$("places").value
 if(v==="all")frame(Object.values(G.E).map(e=>e.p))
 else if(v.startsWith("poi:"))center(G.places[Number(v.slice(4))].p,.6)
 else if(v)center(G.N[v].p)
 $("places").value=""
}
$("pick").onchange=()=>{
 const e=G.E[$("pick").value]
 if(e)frame([e.p]);$("via").disabled=finish||!e||e.missing;draw()
}
$("via").onclick=addRoad
for(const id of ["oslo","west"])$(id).onclick=()=>{if(area!==id)question("Bytte område?",()=>areaSetup(id))}
$("france").replaceChildren(new Option("Frankrike",""),...Object.keys(Atlas).filter(french).map(id=>new Option(names[id],id)))
$("france").onchange=()=>{
 const next=$("france").value
 $("france").value=french(area)?area:""
 if(next!==area&&french(next))question("Bytte til "+names[next]+"?",()=>areaSetup(next))
}
$("preset").onchange=()=>{
 const ride=Atlas[area].routes.find(r=>r.id===$("preset").value)
 $("preset").value=""
 if(!ride)return
 question("Kopiere "+ride.name+"?",()=>{
   const refs=G.steps(ride.path)
   refs[0].a=ride.from_m??0;refs.at(-1).b=ride.to_m??refs.at(-1).b
   G.serialize({name:ride.name,parts:refs,id:"custom-copy"})
   reset();$("name").value=(ride.name+" · kopi").slice(0,58)
   start=P.target(refs[0],false);parts=refs;dirty=true;update();fit()
   msg("Veiene er kopiert. Velg mål eller tegn videre og legg inn egne spurter.")
 })
}
$("new").onclick=()=>question("Starte på nytt?",reset)
$("how").onclick=()=>$("tips").showModal()
$("plus").onclick=()=>scaleAt(1.5)
$("minus").onclick=()=>scaleAt(1/1.5)
$("fit").onclick=fit
for(const button of document.querySelectorAll("[data-close]"))button.onclick=()=>button.closest("dialog").close()
map.onpointerdown=e=>{
 if(e.button!==0)return
 map.setPointerCapture(e.pointerId)
 drag={x:e.offsetX,y:e.offsetY,cx,cy,moved:false}
}
map.onpointermove=e=>{
 if(drag){
   const dx=e.offsetX-drag.x,dy=e.offsetY-drag.y
   if(Math.hypot(dx,dy)>4)drag.moved=true
   if(drag.moved){cx=drag.cx-dx/zoom;cy=drag.cy-dy/zoom;hover=null;map.style.cursor="grabbing";draw()}
   return
 }
 if(mode!=="sprint"&&!finish){
   hover=snap(e.offsetX,e.offsetY)
   if(hover)hint(titleOf(hover)+(hover.road?" · "+surface[G.E[hover.road].surface]:" · kryss"))
   else defaultHint()
   map.style.cursor=hover?"pointer":"crosshair"
   draw()
 }
}
map.onpointerleave=()=>{hover=null;draw();defaultHint()}
map.onpointercancel=()=>{drag=null}
map.onpointerup=e=>{
 const d=drag;drag=null;map.style.cursor="crosshair"
 if(!d||d.moved)return
 if(mode==="sprint")mark(e.offsetX,e.offsetY)
 else add(snap(e.offsetX,e.offsetY))
}
map.addEventListener("wheel",e=>{e.preventDefault();scaleAt(Math.exp(-clamp(e.deltaY,-180,180)*.002),e.offsetX,e.offsetY)},{passive:false})
$("loop").onclick=()=>add(start)
$("undo").onclick=()=>{
 if(invalid){invalid="";update();return}
 if(undo.length){dirty=true;$("ack").checked=false;restore(undo.pop())}
}
$("reverse").onclick=()=>{
 if(!parts.length)return
 if(parts.some(q=>!G.sign(q.k)&&G.edge(q.k).direction==="forward")){invalid="En vei kan bare kjøres i én retning.";update();return}
 const d=P.total(parts)
 stash();parts=P.reverse(parts);start=P.target(parts[0],false)
 marks=marks.map(m=>({...m,start:Math.max(0,d-m.end),end:Math.min(d,d-m.start),...(m.lap?{lap:laps+1-m.lap}:{})})).reverse()
 invalid="";update()
}
$("finish").onclick=()=>{stash();finish=!finish;mode="";invalid="";update()}
$("sprint").onclick=()=>{mode=mode==="sprint"?"":"sprint";hover=null;update()}
$("addmark").onclick=()=>{
 const end=+$("passes").value,len=Math.min(end,num("runin",10,2000,200))
 if(!Number.isFinite(end)||end<10)return
 const lap=Number($("whichlap").value)
 stash();marks.push({kind:"sprint",id:"sprint-"+(marks.length+1),name:$("sprintname").value.trim()||"Spurt",start:end-len,end,...(lap?{lap}:{})})
 $("sprintbox").close();mode="";update()
}
$("sprintbox").onclose=()=>{mode="";update()}
$("laps").onchange=()=>{
 const n=Math.round(num("laps",1,20,1))
 try{P.repeat(parts,n);stash();laps=n;invalid=""}catch(e){invalid=e.message}
 update()
}
$("weight").onchange=$("watts").onchange=()=>update()
$("name").oninput=()=>{dirty=true;gate()}
$("ack").onchange=gate
document.addEventListener("keydown",e=>{
 if(document.querySelector("dialog[open]")||["INPUT","SELECT"].includes(e.target.tagName))return
 if(e.key==="Escape"){mode="";invalid="";update()}
 if(e.key==="z"&&(e.ctrlKey||e.metaKey)){e.preventDefault();$("undo").click()}
 if(e.key==="+")scaleAt(1.5)
 if(e.key==="-")scaleAt(1/1.5)
})
function stored(){
 try{const a=JSON.parse(localStorage.getItem(saveKey)||"[]");return Array.isArray(a)?a:[]}catch(_){return []}
}
function output(r){
 const payload=JSON.stringify(r,null,2)
 const url=URL.createObjectURL(new Blob([payload],{type:"application/json"}))
 const a=document.createElement("a");a.href=url;a.download=r.id+".json"
 document.body.appendChild(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(url),12000)
}
function partsByFerry(o){
 if(!parts.some(p=>G.edge(p.k).ferry))return [o]
 if(laps>1)throw Error("Velg én runde når ruten går over fergeforbindelsen.")
 const groups=[[]]
 for(const q of parts){
   if(G.edge(q.k).ferry)groups.push([])
   else groups.at(-1).push(q)
 }
 if(groups.some(p=>P.total(p)<70))throw Error("Velg minst 70 meter sykling på begge sider av fergeovergangen.")
 let offset=0
 return groups.map((items,i)=>{
   const d=P.total(items)
   const selected=[]
   for(const m of marks){
     if(m.start<offset+d&&m.end>offset+d)throw Error("En spurt kan ikke krysse en fergeovergang.")
     if(m.start>=offset&&m.end<=offset+d+.01)selected.push({...m,start:m.start-offset,end:m.end-offset})
   }
   offset+=d
   return P.assemble({id:o.id+"-"+(i+1),name:o.name+" · "+(i+1),parts:items,segments:selected})
 })
}
$("save").onclick=()=>{
 if(valid()||!finish||saving)return
 saving=true;gate()
 try{
   const id=(french(area)?"custom-fr-":"custom-")+Date.now().toString(36)
   const o=P.assemble({name:$("name").value,id,parts,laps,segments:marks})
   const groups=partsByFerry(o)
   let kept=false
   try{localStorage.setItem(saveKey,JSON.stringify([{route:o,state:snapshot()},...stored()].slice(0,50)));kept=true}catch(_){}
   if(groups.length===1){
     output(o);msg(kept?"Ruten er lagret under Mine ruter. JSON-filen lastes ned.":"Ruten er eksportert som JSON. Nettleseren tillater ikke lokal lagring.")
   }else{
     const d=document.createElement("dialog"),title=document.createElement("h2"),info=document.createElement("p")
     title.textContent="Fergetur mellom etappene"
     info.textContent="Last ned hver sykkeletappe for seg. Fergeovergangen tegnes på kartet, men tas ikke med i sykkeltid eller distanse."
     d.append(title,info)
     groups.forEach(g=>{const b=document.createElement("button");b.textContent="Hent "+g.name;b.onclick=()=>output(g);d.append(b,document.createElement("br"))})
     const close=document.createElement("button");close.textContent="Lukk";close.className="primary";close.onclick=()=>d.close();d.append(close)
     document.body.append(d);d.onclose=()=>d.remove();d.showModal()
   }
   dirty=false
 }catch(e){hint(e.message,true)}
 finally{saving=false;gate()}
}
function loadRoute(o,state){
 if(!o||typeof o.name!=="string"||!Array.isArray(o.path)||!o.path.length||o.path.length>8000)throw Error("Ugyldig rutefil.")
 const matches=a=>o.path.every(k=>typeof k==="string"&&Object.hasOwn(Atlas[a].edges,k.replace(/^-/,"")))
 const candidates=o.area?[o.area]:Object.keys(Atlas).filter(matches)
 const id=candidates.length===1&&Object.hasOwn(Atlas,candidates[0])?candidates[0]:null
 if(!id||o.path.some(k=>typeof k!=="string"||!Object.hasOwn(Atlas[id].edges,k.replace(/^-/,""))))throw Error("Denne filen mangler en vei i det lokale kartet.")
 const local=graphs[id]||DrivGraph(Atlas[id],id),plan=DrivPlan(local)
 let refs=local.steps(o.path)
 refs[0].a=Number(o.from_m??0)
 refs.at(-1).b=Number(o.to_m??refs.at(-1).b)
 if(!Number.isFinite(refs[0].a)||!Number.isFinite(refs.at(-1).b))throw Error("Ugyldige delstrekninger.")
 const d=plan.total(refs)
 if(!(d>=70&&d<250000))throw Error("Velg en rute på minst 70 meter og under 250 km.")
 if(o.segments!=null&&(!Array.isArray(o.segments)||o.segments.length>4096))throw Error("Ugyldig antall mellomtider.")
 const segments=(Array.isArray(o.segments)?o.segments:[]).filter(s=>s.kind==="sprint"&&Number.isFinite(s.start)&&Number.isFinite(s.end)&&s.start>=0&&s.start<s.end&&s.end<=d+.02).map((m,i)=>({id:typeof m.id==="string"&&/^sprint-[a-z0-9-]{1,57}$/.test(m.id)?m.id:"sprint-"+(i+1),name:String(m.name||"Spurt").slice(0,36),kind:"sprint",start:m.start,end:m.end}))
 local.serialize({name:o.name,id:"custom-open",parts:refs,segments})
 let loaded={parts:refs,start:plan.target(refs[0],false),finish:true,laps:1,marks:segments}
 const editing=state||o.editor
 if(editing&&Number.isInteger(editing.laps)&&editing.laps>0&&editing.laps<=20&&Array.isArray(editing.parts)&&editing.parts.length<=o.path.length&&Array.isArray(editing.marks)&&editing.marks.length<=4096){
   const built=plan.assemble({name:o.name,id:"custom-open",parts:editing.parts,laps:editing.laps,segments:editing.marks})
   if(JSON.stringify(built.path)===JSON.stringify(o.path)&&built.from_m===o.from_m&&built.to_m===o.to_m&&JSON.stringify(built.segments)===JSON.stringify(o.segments)){
     loaded={parts:editing.parts,start:plan.target(editing.parts[0],false),finish:true,laps:editing.laps,marks:editing.marks}
   }
 }
 $("saved").close()
 question("Åpne "+o.name+"?",()=>{areaSetup(id);$("name").value=o.name.slice(0,58);restore(loaded);fit()})
}
$("open").onclick=()=>{
 const el=$("history"),list=stored();el.replaceChildren()
 if(!list.length){const p=document.createElement("p");p.textContent="Du har ingen lagrede ruter i denne nettleseren ennå.";el.append(p)}
 for(const {route,state}of list){
   const b=document.createElement("button")
   b.textContent=route.name+" · "+(names[route.area]||"Ukjent område")
   b.onclick=()=>{try{loadRoute(route,state)}catch(e){b.textContent=e.message}}
   el.append(b)
 }
 $("saved").showModal()
}
$("read").onclick=()=>$("upload").click()
$("upload").onchange=async e=>{
 const f=e.target.files[0];if(!f)return
 try{if(f.size>=2e6)throw Error("Rutefilen er for stor.");loadRoute(JSON.parse(await f.text()))}
 catch(err){$("saved").close();hint("Kunne ikke åpne ruten. "+err.message,true)}
 finally{e.target.value=""}
}
resize();areaSetup("oslo");new ResizeObserver(resize).observe(map)
})()


