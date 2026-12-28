const assert=require("node:assert/strict");
const {nodes,edges,routes}=require('./network.json');
let grid=new Map(),faults=new Set;
const delta=(a,b)=>[b[0]-a[0],b[1]-a[1]];
const det=(a,b)=>a[0]*b[1]-a[1]*b[0];
const len=a=>Math.hypot(...a);
const bearing=(a,b)=>Math.atan2(b[1]-a[1],b[0]-a[0]);
let dirs=nodes.map(n=>[]),degree=nodes.map(n=>[]);
let radius=10000;
for(let [i,{points:P,a,b}] of edges.entries()){
  dirs[a].push(bearing(P[0],P[8]));dirs[b].push(bearing(P.at(-1),P.at(-9)));
  degree[a].push(b);degree[b].push(a);
  for(let j=1;j<P.length;j++){
    const A=P[j-1],B=P[j],u=delta(A,B);
    if(j>=4&&j+4<P.length){let v=delta(P[j-4],P[j]),w=delta(P[j],P[j+4]);
        radius=Math.min(radius,len(v)*len(w)*len(delta(P[j-4],P[j+4]))/2/Math.abs(det(v,w)))}
    let kx=Math.floor(A[0]/4),ky=Math.floor(A[1]/4);
    for(let l=kx-1;l<=kx+1;l++)for(let h=ky-1;h<=ky+1;h++){
        const nearby=grid.get(l*20000+h);
        if(nearby)for(const [f,k,C,v] of nearby){
          if(f===i&&Math.abs(k-j)<3)continue;
          let D=det(u,v),r=delta(A,C),s=det(r,v)/D,t=det(r,u)/D;
          if(s>1e-8&&s<1-1e-8&&t>1e-8&&t<1-1e-8)faults.add('crossing '+[f+1,i+1,A[0],A[1]].join(' '));
        }
    }
    const key=kx*20000+ky;
    if(!grid.has(key))grid.set(key,[]);
    grid.get(key).push([i,j,A,u]);
  }
}
for(let [i,v] of dirs.entries()){
  v.sort((a,b)=>a-b);
  const min=Math.min(...v.map((a,i)=>(v[(i+1)%v.length]-a+Math.PI*2)%(2*Math.PI)))*180/Math.PI;
  if(min<30)console.log('acute',i,nodes[i].name,min.toFixed(2),v.map(x=>Math.round(x*180/Math.PI)));
  assert(v.length>=2&&v.length<=5);
}
let reachable=new Set([0]);for(let i of reachable)for(let v of degree[i])reachable.add(v);
assert.equal(reachable.size,nodes.length);
console.log('Minimum bend radius',radius.toFixed(1),'m',faults);
assert.equal(faults.size,0);
assert.equal(nodes[32].z,2200);
assert(Math.abs(routes[1].length-80000)<=10);
for(let id of [13,16])assert.equal(edges[routes.find(r=>r.id===id).path.at(-1)-1].b,32);
