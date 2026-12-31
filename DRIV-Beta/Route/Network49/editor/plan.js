/* Build directed trips from stops fixed onto a road centre line.
   Emit only start/end subranges, merging every other split at the same chainage. */
(function(ns){
"use strict"
ns.DrivPlan=function(G){
 const {E,N,adj,edge,len,flip,sign}=G
 function reverse(parts){return parts.slice().reverse().map(({k,a,b})=>({k:flip(k),a:len(k)-b,b:len(k)-a}))}
 function endpoints(anchor,arrive=false){
   if(anchor.node)return [{n:anchor.node,cost:0,p:[]}]
   const t=anchor.t,e=E[anchor.road]
   if(!e||e.missing||e.ferry)throw Error("Velg en kjørbar vei eller en fergekai.")
   const options=[]
   if(!arrive||e.direction!=="forward")options.push({n:e.b,cost:e.l-t,p:[{k:e.k,a:t,b:e.l}]})
   if(arrive||e.direction!=="forward")options.push({n:e.a,cost:t,p:[{k:flip(e.k),a:e.l-t,b:e.l}]})
   return options
 }
 function shortest(A,B){
   if(A===B)return []
   const queue=new Set(Object.keys(N)),dist={[A]:0},back={}
   while(queue.size){
     let best,low=Infinity
     for(const k of queue)if(dist[k]<low){low=dist[k];best=k}
     if(!best||best===B)break
     queue.delete(best)
     for(const e of adj[best]){
       if(queue.has(e.to)&&low+e.cost<(dist[e.to]??Infinity)){
         back[e.to]={p:best,k:e.k};dist[e.to]=low+e.cost
       }
     }
   }
   if(!back[B])return null
   const seq=[]
   for(let n=B;n!==A;n=back[n].p)seq.unshift(back[n].k)
   return G.steps(seq)
 }
 function merge(parts){
   const out=[]
   for(const {k,a,b}of parts){
     if(b-a<.005)continue
     const p=out.at(-1)
     if(p && p.k===k && Math.abs(p.b-a)<.02)p.b=b
     else out.push({k,a,b})
   }
   return out
 }
 // Where a destination has its own surveyed turning loop, follow it on the return leg.
 function roundTrip(raw){
   const out=[]
   for(const q of raw){
     const prev=out.at(-1)
     if(prev&&prev.k===flip(q.k)&&prev.b>=len(prev.k)-.02&&q.a<.02){
       const loop=G.turnarounds[prev.k]
       if(loop&&q.b>=len(q.k)-.02){out.push(...G.steps(loop));continue}
       const turn=E[edge(prev.k).k+"-turn"]
       if(turn&&!turn.missing&&turn.a!==turn.b&&turn.a===target(prev).node&&target(q).node===turn.b){out.push({k:turn.k,a:0,b:turn.l});continue}
       if(turn&&!turn.missing&&turn.a===turn.b&&turn.a===target(prev).node){
         out.push({k:turn.k,a:0,b:turn.l})
       }
     }
     out.push(q)
   }
   return out
 }
 function same(A,B){return !!A&&!!B&&(A.node?A.node===B.node:A.road===B.road&&Math.abs(A.t-B.t)<.25)}
 function add(parts,A,B){
   if(same(A,B))return parts
   let best=null,low=Infinity
   function test(p){
     const cost=p.reduce((d,q)=>d+q.b-q.a,0)
     if(cost>=low)return
     const merged=merge([...parts,...p])
     for(let i=0;i<merged.length;i++){
       const q=merged[i]
       if((i&&q.a>.02)||(i<merged.length-1&&q.b<len(q.k)-.02))return
     }
     low=cost;best=roundTrip(merged)
   }
   if(A.road&&A.road===B.road){
     const e=E[A.road]
     if(B.t>A.t)test([{k:e.k,a:A.t,b:B.t}])
     else if(e.direction!=="forward")test([{k:flip(e.k),a:e.l-A.t,b:e.l-B.t}])
   }
   // The approach to a one-way destination starts at its entrance, even
   // when the selected finishing point is in the middle of the segment.
   for(const a of endpoints(A))for(const b of endpoints(B,true)){
     const middle=shortest(a.n,b.n)
     if(middle)test([...a.p,...middle,...reverse(b.p)])
   }
   if(!best)throw Error("Mangler forbindelse. Velg et kryss, eller angre siste punkt.")
   return best
 }
 function target(q,atEnd=true){
   const e=edge(q.k),t=sign(q.k)?e.l-(atEnd?q.b:q.a):(atEnd?q.b:q.a)
   if(t<=.02)return {node:e.a}
   if(t>=e.l-.02)return {node:e.b}
   return {road:e.k,t}
 }
 function point(e,t){
   let i=0,j=e.s.length-1
   while(j-i>1){const m=(i+j)>>1;if(e.s[m]<=t)i=m;else j=m}
   const f=(t-e.s[i])/(e.s[j]-e.s[i]||1)
   return e.p[i].map((a,k)=>a+(e.p[j][k]-a)*f)
 }
 function pos(anchor){return anchor.node?N[anchor.node].p:point(E[anchor.road],anchor.t)}
 function line(q){
   const e=edge(q.k),r=sign(q.k),a=r?e.l-q.b:q.a,b=r?e.l-q.a:q.b
   const S=[point(e,a)]
   for(let i=1;i<e.p.length-1;++i)if(e.s[i]>a+.01 && e.s[i]<b-.01)S.push(e.p[i])
   S.push(point(e,b));return r?S.reverse():S
 }
 function total(parts){return parts.reduce((a,p)=>a+(edge(p.k).ferry?0:p.b-p.a),0)}
 function repeat(parts,laps){
   if(laps===1)return parts
   if(laps<1||laps>20||!Number.isInteger(laps))throw Error("Velg 1 til 20 runder.")
   if(!parts.length||!same(target(parts[0],false),target(parts.at(-1))))throw Error("Lukk runden først.")
   const joined=merge(Array.from({length:laps},()=>parts).flat())
   for(let i=0;i<joined.length;i++)if((i&&joined[i].a>.02)||(i<joined.length-1&&joined[i].b<len(joined[i].k)-.02))throw Error("Velg et kryss som start for å snu ved rundepassering.")
   return joined
 }
 function measure(parts,power=220,weight=90){
   let km=0,h=0,sec=0,v=0
   const road={},profile=[],legs=[]
   function dot(q){profile.push([km,q[2]])}
   for(const piece of parts) {
     const e=edge(piece.k),p=line(piece),seg=e.surface||'asphalt'
     if(e.ferry){v=0;legs.push({piece,p,start:km,end:km});continue}
     const start=km
     const crr=seg==='gravel'?.013:.004+(seg==='cobble'?.00115*e.difficulty:0)
     dot(p[0])
     for(let i=1;i<p.length;i++){
       const a=p[i-1],b=p[i],d=Math.hypot(b[0]-a[0],b[1]-a[1])
       if(d<=.001)continue
       const grade=(b[2]-a[2])/d
       const f=(weight+8)*9.80665*(grade+crr)/Math.sqrt(1+grade*grade)
       const n=Math.max(1,Math.ceil(d/3)),ds=d/n
       let vmax=24
       if(i>1&&i<p.length-1){
         const A=p[i-2],C=p[i+1],ab=[b[0]-A[0],b[1]-A[1]],bc=[C[0]-b[0],C[1]-b[1]]
         const curve=2*Math.abs(ab[0]*bc[1]-ab[1]*bc[0])/Math.max(.1,Math.hypot(...ab)*Math.hypot(...bc)*Math.hypot(C[0]-A[0],C[1]-A[1]))
         if(curve>.007)vmax=Math.min(24,Math.sqrt(3.8/curve))
       }
       for(let t=0;t<n;t++){
         // Implicit energy step avoids the zero-speed singularity at a steep start.
         let lo=0,hi=Math.min(24,Math.sqrt(v*v+7*ds))
         for(let j=0;j<10;j++){
           const u=(lo+hi)*.5,w=(v+u)*.5
           if((weight+9.6)*(u*u-v*v)>.00001+2*ds*(.972*power/Math.max(w,.12)-f-.2057*w*w))hi=u
           else lo=u
         }
         const next=Math.min((lo+hi)*.5,Math.max(vmax,Math.sqrt(Math.max(0,v*v-7*ds))))
         sec+=2*ds/Math.max(.3,v+next);v=next
       }
       h+=Math.max(0,b[2]-a[2]);km+=d;dot(b)
     }
     road[seg]=(road[seg]||0)+(piece.b-piece.a)
     legs.push({piece,p,start,end:km})
   }
   return {m:total(parts),sec,h,road,profile,legs}
 }
 function assemble({parts,laps=1,segments=[],name,id}){
   if(!parts.length||total(parts)<70)throw Error("Ruten må være minst 70 meter.")
   const d=total(parts)
   if(d*laps>=250000)throw Error("Ruten er for lang. Kort ned til under 250 km.")
   const rows=repeat(parts,laps),marks=[]
   if(rows.length>8000)throw Error("Bruk høyst 8 000 veier, medregnet alle rundene.")
   if(segments.some(s=>s.lap&&(!Number.isInteger(s.lap)||s.lap<1||s.lap>laps)))throw Error("En spurt viser til en runde som mangler.")
   for(let i=0;i<laps;i++){
     for(const s of segments){
       if(s.lap && s.lap!==i+1)continue
       if(!(s.start>=0&&s.end<=d+.05&&s.start<s.end))throw Error("En spurt ligger utenfor ruten.")
       marks.push({...s,start:+(s.start+i*d).toFixed(2),end:+(s.end+i*d).toFixed(2)})
     }
     if(laps>1)marks.push({id:"lap-user",name:"Runde "+(i+1),kind:"lap",start:+(d*i).toFixed(2),end:+(d*(i+1)).toFixed(2)})
     if(marks.length>4096)throw Error("Bruk høyst 4 096 mellomtider, medregnet alle rundene.")
   }
   const saved={...G.serialize({id,name,parts:rows,segments:marks,description:laps>1?laps+" runder":"Egen rute"}),laps}
   // Keep the original unexpanded lap so opening an exported JSON remains
   // editable, even if the start cuts a road in two. The compiler uses the
   // explicit path and segment distances, never this display state.
   if(laps>1)saved.editor={parts,laps,marks:segments}
   return saved
 }
 return {target,point,pos,line,add,roundTrip,shortest,reverse,total,merge,same,repeat,measure,assemble}
}
})(globalThis);



