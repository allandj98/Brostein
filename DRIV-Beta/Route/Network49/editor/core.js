/* Pure network operations shared by the editor and the offline smoke test. */
(function(ns){
"use strict";
function build(input,area) {
  const origin=input.origin || (area==="oslo"?[10.75,59.91,55945,111410]:area==="west"?[7.42,62.33,51810,111460]:null)
  if(!Array.isArray(origin)||origin.length!==4||!origin.every(Number.isFinite))throw new Error("Nettet mangler målestokk.")
  const xy=q=>[(q[0]-origin[0])*origin[2],(origin[1]-q[1])*origin[3],q[2]]
  const N={},E={},adj={};
  const sign=ref=>ref[0]==='-'
  const flip=ref=>sign(ref)?ref.slice(1):'-'+ref
  function node(k,p){if(!N[k]){N[k]={id:k,n:input.nodes[k]||k,p};adj[k]=[]}}
  for(const [k,e] of Object.entries(input.edges)){
    const p=e.points.map(xy), s=[0]
    for(let i=1;i<p.length;i++)s.push(s[i-1]+Math.hypot(p[i][0]-p[i-1][0],p[i][1]-p[i-1][1]))
    const l=s.at(-1), ferry=e.surface==="ferry"
    if(!(l>0))continue
    E[k]={...e,p,s,l,k,ferry}
    node(e.a,p[0]);node(e.b,p.at(-1))
    if(!e.missing){adj[e.a].push({to:e.b,cost:l,k});if(e.direction!=="forward")adj[e.b].push({to:e.a,cost:l,k:"-"+k})}
  }
  const edge=k=>E[k.replace(/^-/,"")]
  const len=k=>edge(k).l
  const steps=(path)=>path.map(k=>({k,a:0,b:len(k)}))
  // Reuse a mapped turnaround from the matching return ride when the same
  // junction would otherwise trigger a 180-degree turn on the finish line.
  const turnarounds={}
  for(const r of input.routes||[]){
    if(!r.base||!r.id.endsWith("-retour"))continue
    const a=input.routes.find(t=>t.id===r.base)?.path
    if(!a||a.length<2||a.some((k,i)=>r.path[i]!==k))continue
    const back=r.path.slice(a.length)
    const n=back.indexOf(flip(a.at(-2)))
    if(n>1&&!back.slice(0,n).includes(flip(a.at(-1))))turnarounds[a.at(-1)]=back.slice(0,n)
  }
  function serialize({name,segments=[],parts,id,description}){
    if(!name.trim())throw new Error('Gi ruten et navn.')
    if(!parts.length)throw new Error('Velg start og mål på veinettet.')
    const path=parts.map(p=>p.k), first=parts[0], last=parts.at(-1)
    const out={id,name:name.trim(),path,segments,description:description||"Egen rute",aliases:"",area}
    let dest
    parts.forEach(({k,a,b},i)=>{
      const e=edge(k),from=sign(k)?e.b:e.a
      if(e.missing || (sign(k)&&e.direction==="forward") || (i&&dest!==from))throw new Error("Turen har en manglende forbindelse.")
      dest=sign(k)?e.a:e.b
      if(a<0||b>e.l+.01||b<=a||(i&&a>.02)||(i<parts.length-1&&b<e.l-.02))throw new Error("En vending midt på en vei må flyttes til et kryss.")
    })
    if(first.a>.02)out.from_m=+first.a.toFixed(4)
    if(last.b<len(last.k)-.02)out.to_m=+last.b.toFixed(4)
    return out
  }
  return {N,E,adj,edge,len,sign,flip,steps,serialize,area,turnarounds}
}
ns.DrivGraph=build
})(globalThis);

